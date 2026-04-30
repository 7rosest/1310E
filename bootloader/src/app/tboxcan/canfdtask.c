#include <FreeRTOS.h>
#include <task.h>
#include "global.h"
#include "../midware/can/can.h"
#include "timers.h"
#include "semphr.h"
#include "../midware/pm/power.h"


portTickType xLastWakeTime1;
extern  xQueueHandle can_que_to_bus;

void get_can_busoff_flag()
{

}

//TimerHandle_t reset_timer;
//extern bool   EcuResetFlag;
//void reset_timer_t(TimerHandle_t pxTimer)
//{
//	if(EcuResetFlag)
//		sys_reset();
//}

void CANFD_Task(void* pvParameters)
{
    Debug_Printf(PRINT_LEVEL_LOG,"CANFD_Task running. task name:%s\r\n",pcTaskGetName(NULL));

    can_que_to_bus = xQueueCreate(20, sizeof(CAN_dbc_data_t));
    can_init();

//    reset_timer = xTimerCreate("uds_diag", pdMS_TO_TICKS(1000), pdTRUE, 0, reset_timer_t);    // 创建定时器句柄
//	if (reset_timer != NULL)
//	{
//		xTimerStart(reset_timer, 0);    // 启动定时器
//	}

    while (1) 
    {     
        CAN_dbc_data_t can_rec_da;

        if(xQueueReceive(can_que_to_bus, &can_rec_da, 1))
        {
            test_can_que_printf(can_rec_da, 1, 0);
            can_send(can_rec_da);
        }

        xLastWakeTime1 = xTaskGetTickCount();
        vTaskDelayUntil(&xLastWakeTime1, (1000/portTICK_RATE_MS)/1000); //1ms
    }
}
