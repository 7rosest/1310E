
#include "sbox_driver.h"
#include "global.h"
#include "../midware/pm/power.h"
#include "../midware/adc/adc.h"
#include "../battery/battery.h"
#include "../interface/gpio/gpio_interface.h"
#include "../interface/uart/uart_interface.h"
#include "candbc_set.h"
#include "../tboxcan/can_nm_autosar.h"
#include "../app/log/log.h"
#include "event_groups.h"

extern void charge(bool state);
extern int sys_start_time;
//void BAT_Task(void* pvParameters)
//{
//    Debug_Printf(PRINT_LEVEL_LOG,"BAT_Task running. task name:%s\r\n",pcTaskGetName(NULL));
//    while(Get_BAT_status() != BAK_NORMAL)
//    {
//        vTaskDelay(500UL);
//    }
//    BAT_POWER_OPEN();
//    while (1)
//    {
//    	BAT_charge_status_printf();
//        if(Get_BAT_status() == BAK_NORMAL)
//        {
//        	BAT_chargedischargeStrategy();
//        }
//        else
//        {
//            charge(false);
//            //bat_charge_off();
//            BAT_POWER_CLOSE();
//            while(Get_BAT_status() != BAK_NORMAL)
//            {
//                vTaskDelay(1000UL);
//            }
//            BAT_POWER_OPEN();
//        }
//        vTaskDelay(100UL);
//    }
//}

void ADC_Task(void* pvParameters)
{
    adc_init();
    ADC_EN();
//    charge(false);
    //PowerCtrlX(BAT_K, 1);

    while(1)
    {
        adc_run();
        BATTemperature_refresh();
        on_line_check();

        vTaskDelay(20UL);
    }
}

extern int cantx_status(unsigned port);
extern void can_busoff_manage_jl(uint8_t port, uint8_t state);
extern void busoff();

#ifdef CAN_BUSOFF_TEST
uint8_t once_debug_flag = 0;
extern int busoff_time;
#endif
void BUSOFF_Task(void* pvParameters)
{
    while(1)
    {
    	if((cantx_status(0) & STAT_BUSOFF) > 0)
    	{
#ifdef CAN_BUSOFF_TEST
    		if(once_debug_flag == 0)
    		{
    			Debug_Printf(PRINT_LEVEL_LOG, "busoff_time %d  (now : %d)\r\n", busoff_time, xTaskGetTickCount());
    			once_debug_flag = 1;
    		}
#endif
    		can_busoff_manage_jl(0, 0x02);
    	}

    	busoff();

        vTaskDelay(2UL);
    }
}

TimerHandle_t wdi_timer;
extern void rtc_init(void);
//static int dog_time = 0;
void wdi_handler(TimerHandle_t pxTimer)
{
//	Debug_Printf(PRINT_LEVEL_LOG,"dog_time = %d\r\n", xTaskGetTickCount() - dog_time);
//	dog_time = xTaskGetTickCount();
	toggle_gpio_output(WDI_PORT,WDI_PIN);
}
extern uint8_t wakeup_source_mask ;
extern uint8_t wakeup_source_mask_cycle ;
void bt_reset_event()
{
	if((wakeup_source_mask & BT_RESET_EVENT)  ? 1 : 0)
	{
		if((wakeup_source_mask_cycle & BT_WAKEUP_EVENT)  ? 1 : 0)
		{
		}
		else
		{
			Debug_Printf(PRINT_LEVEL_LOG,"BT reset\r\n");
			wakeup_source_mask &= ~BT_RESET_EVENT;
			PowerCtrlX(BT_PWR_EN,ON);
			vTaskDelay(100);
			PowerCtrlX(BT_PWR_EN,OFF);
		}
	}
}

extern uint8_t uds_27_seed_flag;
extern uint8_t  __attribute__((section(".dtcm_bss")))seed[16];
extern FIL         fp;
uint8_t can_log_cnt = 0;
extern int g_can_send_buzy_cnt;
extern int can_send_buzy_id[10];
extern uint8_t wakeup_source_mask_cycle;
extern EventGroupHandle_t xSysEvents;
void PM_Task(void* pvParameters)
{
    Debug_Printf(PRINT_LEVEL_LOG,"PM_Task running. task name:%s\r\n",pcTaskGetName(NULL));
    PowerInit();
    xTaskCreate(ADC_Task, "ADCTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(BUSOFF_Task, "BUSOFFTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
//    xTaskCreate(BAT_Task, "BATTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
    wdi_timer = xTimerCreate("WDITimer", pdMS_TO_TICKS(500), pdTRUE, 4, wdi_handler);
	if (wdi_timer != NULL)
	{
		xTimerStart(wdi_timer, 0);    // 启动定时器
	}
	rtc_init();
    BAT_POWER_OPEN();
	charge(true);
//    BAT_POWER_CLOSE();   //现场关闭电池
    vTaskDelay(100);
//	BAT_check_health_time();
    VIN_POWER_STATUS vol, vol_temp;
    vol_temp  = VIN_POWER_STATUS_NORMAL;
    vol =  VIN_POWER_STATUS_NORMAL;
    uint8_t vin_status = 0;
    uint8_t ON_status = wakeup_source_mask_cycle;
    while (1)
    {
    	bt_reset_event();
    	uart_error_event();
//    	BAT_temp_check();
    	getwakeup();

    	if(uds_27_seed_flag == 1)
    	{
    		uds_27_seed_flag = 0;
//			for(uint8_t i = 0; i < 16; i++)
//			{
//				m_log("%02x ", seed[i]);
//			}
			m_log("(uds rand): %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x \r\n",
					seed[0], seed[1], seed[2], seed[3], seed[4], seed[5], seed[6], seed[7],
					seed[8], seed[9], seed[10], seed[11], seed[12], seed[13], seed[14], seed[15]);
    	}
		if(Get_VIN_VOL() <= 5000)
    	{
    		if(0 == vin_status)
    		{
				m_log("not vin\r\n");
				f_sync(&fp);
				vin_status = 1;
    		}
    	}
		else
		{
			vin_status = 0;
		}
    	vol = check_vin_power_status();
    	if(vol != vol_temp)
    	{
    		vol_temp = vol;
    		m_log("vin:%d\r\n",Get_VIN_VOL());
    	}
    	if(ON_status != wakeup_source_mask_cycle)
    	{
    		ON_status = wakeup_source_mask_cycle;
    		m_log("wakeup:%d\r\n",ON_status);
    	}
    	if(g_can_send_buzy_cnt > 0)
    	{
    		if(can_log_cnt < 10)
    		{
    			if(can_send_buzy_id[can_log_cnt] != 0)
    			{
    				m_log("can_send_buzy_id:%x\r\n",can_send_buzy_id[can_log_cnt]);
    				can_log_cnt++;
    			}
    		}

    	}
//        unsigned long Count1 = uxQueueMessagesWaiting(can_log_que);
//        for(int i = 0 ;i < Count1; i++)
//        {
//     	   CAN_dbc_data_t canrecvdata = {0x00};
//
//     	   if(xQueueReceive(can_log_que, &canrecvdata, 1))
//     	   {
////     		   m_log("uds data[%d](%x) %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x",
////     				   canrecvdata.time, canrecvdata.id, canrecvdata.data[0], canrecvdata.data[1], canrecvdata.data[2],
////					   canrecvdata.data[3], canrecvdata.data[4], canrecvdata.data[5], canrecvdata.data[6], canrecvdata.data[7],
////					   canrecvdata.data[8], canrecvdata.data[9], canrecvdata.data[10], canrecvdata.data[11], canrecvdata.data[12],
////					   canrecvdata.data[13], canrecvdata.data[14], canrecvdata.data[15], canrecvdata.data[16], canrecvdata.data[17],
////					   canrecvdata.data[18], canrecvdata.data[19], canrecvdata.data[20], canrecvdata.data[21], canrecvdata.data[22],
////					   canrecvdata.data[23], canrecvdata.data[24], canrecvdata.data[25], canrecvdata.data[26], canrecvdata.data[27],
////					   canrecvdata.data[28], canrecvdata.data[29], canrecvdata.data[30], canrecvdata.data[31]);
//     	   }
//        }

    	UpdateSboxStatus(SBOX_ST_RUNTIME, (uint16_t)((xTaskGetTickCount() - sys_start_time) / (1000 * 60)));
        vTaskDelay(250UL);
    }
}
