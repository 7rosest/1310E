#include "global.h"
#include "sbox_driver.h"

#include "./interface/uart/uart_interface.h"
#include "../interface/gpio/gpio_interface.h"
#include "./midware/dbg/dbg.h"
#include "./interface/rtc/rtc_interface.h"
#include "./midware/wdg/wdg.h"
#include "./midware/exflash/exflash.h"
#include "./midware/flash/flash.h"

#include "./midware/can/can.h"
#include "../midware/pm/power.h"
#include "../app/tboxcan/can_nm_autosar.h"
#include "./midware/hse/HseTest.h"
#include "candbc_set.h"
#include "./midware/adc/adc.h"
#include "./midware/cfg/cfg_api.h"
#include "../interface/gpio/gpio_interface.h"
#include "../cm_backtrace/cm_backtrace.h"

__attribute__ ((section(".my_heap"))) uint8_t ucHeap[RTOS_HEAP_SIZE_BLOCK1];
uint8_t ucHeap2[RTOS_HEAP_SIZE_BLOCK2];
HeapRegion_t xHeapRegions[] =
{
	{ ( uint8_t * )ucHeap, RTOS_HEAP_SIZE_BLOCK1 },
    { ( uint8_t * )ucHeap2, RTOS_HEAP_SIZE_BLOCK2 },
    { NULL, 0 }
};

C40_Ip_StatusType C40_Ip_Status ;
C40_Ip_VirtualSectorsType vSector ;
int sys_start_time;

TaskHandle_t InitTask_Handle = NULL;
TaskHandle_t HSETask_Handle = NULL;
TaskHandle_t ScmTask_Handle = NULL;
extern void log_init();
extern void fatfs_init();
extern void log_systeminit();
extern uint8_t wakeup_source_mask;
uint8_t AllIsOk_GoToUpdateBoot = 0;
extern uint8_t g_sleep_flag;

//void HSE_Task(void *pvParameters)
//{
//    hse_init();
//    hse_demo();
//
//    while(1)
//    {
//    	vTaskDelete(HSETask_Handle);
//    }
//}

/**
 * @brief FakeSwitchPart() 更改分区切换标志
 * @param null
 *
 * @return null
 *     -<em>false</em> fail
 *     -<em>true</em> succeed
 */
extern int copytoboot(int update_retry);
extern void BackupCopy();
void FakeSwitchPart()
{
//    uint8_t ReqSwitchPart[8] = {0};               //第二次复位
//	FLASH_READ(0x1000A000, 8, ReqSwitchPart);
//	if(ReqSwitchPart[0] == 0xA2)           //刷写完后，复位，先进入分区A，发起分区切换申请，再复位，进入分区B
//	{
//		Flash_SE(0x1000A000);
//
//		uint8_t data[8] = {0};
//		Flash_WriteBufferDirect(data, 0x10002000, 8);
//
//	    uint8_t CurrentPart = 0;
//	    uint8_t CurrentPartLen = 1;
//	    cfg_get_para(CFG_ITEM_CURRENT_PART, &CurrentPart, &CurrentPartLen);
//
//	    if(CurrentPart == 0x41)
//	    {
//		    uint8_t TmpCurrentPart = 0x42;
//		    cfg_set_para(CFG_ITEM_CURRENT_PART, &TmpCurrentPart, 1);
//	    }
//	    else if(CurrentPart == 0x42)
//	    {
//		    uint8_t TmpCurrentPart = 0x41;
//	  	    cfg_set_para(CFG_ITEM_CURRENT_PART, &TmpCurrentPart, 1);
//	    }
//
//	    Debug_Printf(PRINT_LEVEL_LOG,"Switch part Ok.\r\n");
//	}

#if 1 //boot update
//    AllIsOk_GoToUpdateBoot = 1;
//    PamBuffer.BootValid = 0x01;

	if(PamBuffer.BootValid == 0x01 || PamBuffer.BootValid == 0x02 /*&& AllIsOk_GoToUpdateBoot*/)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate copy boot start. %d\r\n", xTaskGetTickCount());
		if(memcmp(PamBuffer.BootHash256, PamBuffer.BootLastHash256, 32))
		{
			Debug_Printf(PRINT_LEVEL_LOG,"BootHash256 diff.\r\n");
			vTaskDelay(1000UL);
			PamBuffer.BootValid = 0x02;
			// copytoboot();

			memcpy(PamBuffer.BootLastHash256, PamBuffer.BootHash256, 32);
			WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
		}
		else
		{
			Debug_Printf(PRINT_LEVEL_LOG,"BootHash256 same.\r\n");
			PamBuffer.BootValid = 0x03;   //APP升级后改为 03; 01是有效; 00是无效;02是升级中
			WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
		}
		Debug_Printf(PRINT_LEVEL_LOG,"update copy boot end. %d\r\n\r\n", xTaskGetTickCount());

		AllIsOk_GoToUpdateBoot = 0;
	}
#endif
}

void bt_update()
{
	// if(PamBuffer.Btvalid == 0x01)
	// {
	// 	Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate bt start. %d\r\n", xTaskGetTickCount());
	// 	PamBuffer.Btvalid = 0;
	// 	write_workflash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
	// }
}

extern void SysManage_Task();
void InitSystem_Entry(void *pvParameters)
{
	debuguart_init();
	cm_backtrace_init("SBOX", "1.0", "1.0");
	InitQueue();
	/* initializes Semaphore */
	InitSemaphore();

	SpiFlash_Init();
	
	cfg_init_para();

	xTaskCreate(CANFD_Task, "CANFDTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
	xTaskCreate(CAN_NM_task, "CAN_NM_task", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);   //网络报文管理
	toggle_gpio_output(WDI_PORT,WDI_PIN);
	extern void dcache_deinit();
		dcache_deinit();
	vTaskDelay(230UL);

//	SpiFlash_Init();
	InitParamBuf();

	sys_start_time = xTaskGetTickCount();

	xTaskCreate(Shell_Task, "ShellTask", configMINIMAL_STACK_SIZE * 4, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(Ble_Task, "BTTask", configMINIMAL_STACK_SIZE*3, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(SCM300B_Task, "SCM300BTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), &ScmTask_Handle);
    xTaskCreate(SysManage_Task, "SysTask", configMINIMAL_STACK_SIZE*2, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(PM_Task, "PowerManagerTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(ECALL_Task, "ECALLTask", configMINIMAL_STACK_SIZE*3, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(UDS_Task, "UDSTask", configMINIMAL_STACK_SIZE*3, NULL, (tskIDLE_PRIORITY + 2), NULL);
//    xTaskCreate(can_busoff, "BusOffTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
//    xTaskCreate(HSE_Task, "HSETask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 1), &HSETask_Handle);
//    xTaskCreate(sms_reg_Task, "sms_reg_Task", configMINIMAL_STACK_SIZE*2, NULL, tskIDLE_PRIORITY + 2, NULL);

    vTaskPrioritySet(InitTask_Handle, (tskIDLE_PRIORITY + 1));
	while (check_vin_status() != VIN_STATUS_OK)
	{
        vTaskDelay(100UL);
	}

//	IntCtrl_Ip_EnableIrq(HSE_MU0_RX_IRQn);
//	IntCtrl_Ip_EnableIrq(HSE_MU0_ORED_IRQn);
//	IntCtrl_Ip_SetPriority(HSE_MU0_RX_IRQn,1);
//	IntCtrl_Ip_SetPriority(HSE_MU0_ORED_IRQn,1);
//	hse_init();
//	hse_demo();
    fatfs_init();
    log_init();
    log_systeminit();
//	hse_init();
//	hse_demo();

	/* 获取本地时间 */
    struct app_rtc_time tm;
    rtc_time_get(&tm);
    Debug_Printf(PRINT_LEVEL_LOG, "sys time %d-%d-%d %d:%d:%d\r\n",
                tm.tm_year, tm.tm_mon, tm.tm_mday, tm.tm_hour, tm.tm_min,
                tm.tm_sec);

    Debug_Printf(PRINT_LEVEL_LOG, "sys version %s %s\r\n", S_VER, MINOR_VER);
    Debug_Printf(PRINT_LEVEL_LOG, "wake up %d\r\n", wakeup_source_mask);

	PamBuffer.upgrade_event.tm.tm_year = tm.tm_year;
	PamBuffer.upgrade_event.tm.tm_mon = tm.tm_mon;
	PamBuffer.upgrade_event.tm.tm_mday = tm.tm_mday;
	PamBuffer.upgrade_event.tm.tm_hour = tm.tm_hour;
	PamBuffer.upgrade_event.tm.tm_min = tm.tm_min;
	PamBuffer.upgrade_event.tm.tm_sec = tm.tm_sec;

    BackUp_Info BackUp = {0};
	BackUp_read(&BackUp);       //回滚标志

	if(PamBuffer.ScmValid == 0x0A)
	{
		/*
		 * 0x0A升级失败一次，第二次上电加1
		 */
		PamBuffer.ScmValid = 0x0B;
	}

	if(PamBuffer.Btvalid == 0x0A)
	{
		/*
		 * 0x0A升级失败一次，第二次上电加1
		 */
		PamBuffer.Btvalid = 0x0B;
	}

	if(PamBuffer.Appvalid == 0x00)
	{
		/* APP无效时，BOOT也无效 */
		PamBuffer.BootValid = 0x00;
		Debug_Printf(PRINT_LEVEL_LOG,"app invalid, Prohibit update.\r\n");
		m_log("app invalid, Prohibit update.\r\n");
	}
	else if(PamBuffer.Appvalid == 0x01 || PamBuffer.Appvalid == 0x02)
	{
		/* APP未升级时，BOOT也无效 */
		PamBuffer.BootValid = 0x00;
		Debug_Printf(PRINT_LEVEL_LOG,"The app has exited unexpectedly during the boot upgrade process.\r\n");
		m_log("The app has exited unexpectedly during the boot upgrade process.\r\n");
	}

	PamBuffer.Appvalid = 0x04;//app正常运行


	if(BackUp.info >= 0xA5 && BackUp.info <= 0xA8)
	{
		if (PamBuffer.upgrade_event.fail_code == writeapp_destroy)//执行到写app，但是未写坏
		{
			Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate success,clear back up flag\r\n\r\n");
			//m_log("\r\n\r\nupdate success,clear back up flag\r\n\r\n");
			PamBuffer.upgrade_event.fail_code = 0;

			m_log("\r\n\r\nupdate success,time[%d-%d-%d %d:%d:%d]\r\n\r\n",PamBuffer.upgrade_event.fail_code,
	                PamBuffer.upgrade_event.tm.tm_year, PamBuffer.upgrade_event.tm.tm_mon, PamBuffer.upgrade_event.tm.tm_mday,
					PamBuffer.upgrade_event.tm.tm_hour, PamBuffer.upgrade_event.tm.tm_min, PamBuffer.upgrade_event.tm.tm_sec);

			write_param();
		}
		else
		{
			//
		}
	}
	else if (BackUp.info > 0xA8)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate error, back up app!!!\r\n\r\n");

		m_log("\r\n\r\nupdate error, back up app!!!,time[%d-%d-%d %d:%d:%d]\r\n\r\n",PamBuffer.upgrade_event.fail_code,
				PamBuffer.upgrade_event.tm.tm_year, PamBuffer.upgrade_event.tm.tm_mon, PamBuffer.upgrade_event.tm.tm_mday,
				PamBuffer.upgrade_event.tm.tm_hour, PamBuffer.upgrade_event.tm.tm_min, PamBuffer.upgrade_event.tm.tm_sec);

		//BackUp_Info data1 = {0x00};
		//BackUp_write(&data1);
	}

	if (PamBuffer.upgrade_event.fail_code)
	{
		if(PamBuffer.upgrade_event.fail_code >= Pack_Appconsistent)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate bag is same,reason[0x%02x],time[%d-%d-%d %d:%d:%d]\r\n\r\n",PamBuffer.upgrade_event.fail_code,
	                PamBuffer.upgrade_event.tm.tm_year, PamBuffer.upgrade_event.tm.tm_mon, PamBuffer.upgrade_event.tm.tm_mday,
					PamBuffer.upgrade_event.tm.tm_hour, PamBuffer.upgrade_event.tm.tm_min, PamBuffer.upgrade_event.tm.tm_sec);

			m_log("\r\n\r\nupdate bag is same,reason[0x%02x],time[%d-%d-%d %d:%d:%d]\r\n\r\n",PamBuffer.upgrade_event.fail_code,
	                PamBuffer.upgrade_event.tm.tm_year, PamBuffer.upgrade_event.tm.tm_mon, PamBuffer.upgrade_event.tm.tm_mday,
					PamBuffer.upgrade_event.tm.tm_hour, PamBuffer.upgrade_event.tm.tm_min, PamBuffer.upgrade_event.tm.tm_sec);
		}
		else if(PamBuffer.upgrade_event.fail_code != btdownload_fail && PamBuffer.upgrade_event.fail_code != scmdownload_fail)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate fail,reason[0x%02x],time[%d-%d-%d %d:%d:%d]\r\n\r\n",PamBuffer.upgrade_event.fail_code,
					PamBuffer.upgrade_event.tm.tm_year, PamBuffer.upgrade_event.tm.tm_mon, PamBuffer.upgrade_event.tm.tm_mday,
					PamBuffer.upgrade_event.tm.tm_hour, PamBuffer.upgrade_event.tm.tm_min, PamBuffer.upgrade_event.tm.tm_sec);

			 m_log("\r\n\r\nupdate fail,reason[0x%02x],time[%d-%d-%d %d:%d:%d]\r\n\r\n",PamBuffer.upgrade_event.fail_code,
			         PamBuffer.upgrade_event.tm.tm_year, PamBuffer.upgrade_event.tm.tm_mon, PamBuffer.upgrade_event.tm.tm_mday,
			 		PamBuffer.upgrade_event.tm.tm_hour, PamBuffer.upgrade_event.tm.tm_min, PamBuffer.upgrade_event.tm.tm_sec);
		}
		memset(&PamBuffer.upgrade_event,0,sizeof(PamBuffer.upgrade_event));
		write_param();
	}
	
	Debug_Printf(PRINT_LEVEL_LOG, "\r\nBootValid(%d). BackUpValid(%d). AppValid(%d)\r\n\r\n",
			PamBuffer.BootValid, PamBuffer.BackUpValid, PamBuffer.Appvalid);

	m_log("\r\nBootValid(%d). BackUpValid(%d). AppValid(%d)\r\n\r\n",
			PamBuffer.BootValid, PamBuffer.BackUpValid, PamBuffer.Appvalid);

	AUTO_PART_Info AutoPart = {0};
	AutoPart_read(&AutoPart);
	if(AutoPart.cnt != 0)
	{
		AutoPart.info = 0;
		AutoPart.cnt = 0;
		AutoPart_write(&AutoPart);
	}

    //FakeSwitchPart();

	vTaskDelete(InitTask_Handle);
}

uint8_t g_add_bt_flag = 0;
int main(void)
{



    /* 失能和清除API中断，否则上电启动进入中断 */
//    Rtc_Ip_DisableInterrupt(RTC_INST, RTC_IP_API_INTERRUPT);

	/* Initialize Clock */
	    Clock_Ip_StatusType Status_Init_Clock = CLOCK_IP_ERROR;
	    Status_Init_Clock = Clock_Ip_Init(Clock_Ip_aClockConfig);
	    if (Status_Init_Clock != CLOCK_IP_SUCCESS)
	    {
	//        while(1); /* Error during initialization. */
	    }

    /* Initialize all pins using the Port driver */
    Siul2_Port_Ip_PortStatusType Status_Init_Port = SIUL2_PORT_ERROR;
    Status_Init_Port = Siul2_Port_Ip_Init(NUM_OF_CONFIGURED_PINS_PortContainer_0_BOARD_InitPeripherals, g_pin_mux_InitConfigArr_PortContainer_0_BOARD_InitPeripherals);
    if(Status_Init_Port != SIUL2_PORT_SUCCESS)
    {
//        while(1); /* Error during initialization. */
    }
    PowerCtrlX(V3V3_EN,ON);
    getwakeup_once();
    getwakeup();
    PowerCtrlX(CAN_EN_1043,ON);
    PowerCtrlX(CAN_STB_1042,ON);
    uint8_t addr[3] = {0};
    addr[0] = read_gpio(HW_ADD0_PORT, HW_ADD0_PIN);
    addr[1] = read_gpio(HW_ADD1_PORT, HW_ADD1_PIN);
    addr[2] = read_gpio(HW_ADD2_PORT, HW_ADD2_PIN);
    if((addr[0] == 0) && (addr[1] == 1) && (addr[2] == 1))
    {

    	g_add_bt_flag = 1;
    }

    if((addr[0] == 1) && (addr[1] == 0) && (addr[2] == 1))
    {
    	g_add_bt_flag = 1;
    }

    /*  初始化PMC,关闭引脚保持功能 */
	Power_Ip_Init(&Power_Ip_HwIPsConfigPB);
	Power_Ip_SetMode(&Power_Ip_aModeConfigPB[0]);

	/* 初始化中断路由 */
	IntCtrl_Ip_Init(&IntCtrlConfig_0);

//        IntCtrl_Ip_InstallHandler(HSE_MU0_RX_IRQn, &Mu_Ip_Mu0_OredRx_Isr, NULL_PTR);
//        IntCtrl_Ip_InstallHandler(HSE_MU0_ORED_IRQn, &Mu_Ip_Mu0_OredGP_Isr, NULL_PTR);
        //Hse_Ip_RegisterGenericCallback(0, 0xFFFFFFFFF, Hse_Mu0_GP_Callback);

//        IntCtrl_Ip_EnableIrq(HSE_MU0_RX_IRQn);
//        IntCtrl_Ip_EnableIrq(HSE_MU0_ORED_IRQn);
//    	IntCtrl_Ip_ConfigIrqRouting(&intRouteConfig);

	Rm_Init(NULL_PTR);

//        hse_init();

	/* 初始化DMA */
	Dma_Ip_Init(&Dma_Ip_xDmaInitPB);
	/* 初始化DMA中断 */
	IntCtrl_Ip_InstallHandler(DMATCD0_IRQn, Dma0_Ch0_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD0_IRQn);
	IntCtrl_Ip_InstallHandler(DMATCD1_IRQn, Dma0_Ch1_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD1_IRQn);
			
	IntCtrl_Ip_InstallHandler(DMATCD2_IRQn, Dma0_Ch2_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD2_IRQn);
	IntCtrl_Ip_InstallHandler(DMATCD3_IRQn, Dma0_Ch3_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD3_IRQn);
	
    //初始化fls
	C40_Ip_Status = C40_Ip_Init(&C40_Ip_InitCfg);
//	while(C40_IP_STATUS_SUCCESS != C40_Ip_Status);

//    /*initializes WDG1*/
//	driverWDGInit();
//	/*disable WDG1*/
//	driverWDGDisable();
//	PowerCtrlX(WDI_EN,ON);
	toggle_gpio_output(WDI_PORT,WDI_PIN);
	vPortDefineHeapRegions(xHeapRegions);
	g_sleep_flag = 0;
    /* Create  task */
	xTaskCreate(InitSystem_Entry, "InitSystem_Entry", configMINIMAL_STACK_SIZE * 2, NULL,(tskIDLE_PRIORITY + 2), &InitTask_Handle);
    vTaskStartScheduler();

    for( ;; );

    return 0;
}



/** @} */
