#include <FreeRTOS.h>
#include <task.h>
#include "global.h"

#include "uds_define.h"
#include "timers.h"
#include "../midware/uds_new/uds_s.h"
#include "../midware/uds_new/uds_a.h"
#include "../midware/uds_new/can_api.h"
#include "queue.h"
#include "../midware/can/can.h"
#include "../midware/uds_new/uds_l.h"
#include "uds_diag.h"
#include "uds_server.h"
#include "uds_define.h"
#include "uds_eflash.h"
#include "../../midware/exflash/exflash.h"

extern xQueueHandle can_que_to_uds;
extern int uds_l_bus_icom(int ch, CAN_MSG *msg);
bool uds_recv_is_ok = false;
static int (*ucom_proc[4])(unsigned char *msg, int len);

typedef int (*ucom_handlefun)(unsigned char *msg, int len);
    
extern uds_s_t uds_ses;
//extern uint8_t recv_uds_data[4096];
extern int recv_uds_len;
//TimerHandle_t uds_diag_timer;
//void uds_server_timer_t(TimerHandle_t pxTimer)
//{
//    //Debug_Printf(PRINT_LEVEL_LOG,"uds_diag_all_devices()..........\r\n");
//    uds_diag_all_devices();
//}

int ucom_reg_proc_fun(unsigned char chn, ucom_handlefun fun)
{
    if(fun == NULL)
    {
        return -1;
    }
    if(chn >= 4)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"channel is valid, chn:%u\r\n", chn);
        return -1;
    }

    ucom_proc[chn] = fun;

    return 0;
}

void ProgramResponse()
{
	uint8_t data[8] = {0};
	uint8_t temp_data = 0;

	data[0] = 0x06;
	data[1] = 0x50;
	data[2] = 0x02;

	temp_data = UDS_P2_SERVER_T;    	/* unit ms */
    data[3] = temp_data >> 8;
    data[4] = temp_data;
    temp_data = UDS_P2E_SERVER_T/10;	/* unit 10ms */

    data[5] = temp_data >> 8;
    data[6] = temp_data;
    data[7] = 0xCC;

    CAN_dbc_data_t can_buf = {0};
    can_buf.id      = 0x689;
    can_buf.len        = 8;
    can_buf.type       = 0;
    can_buf.format     = 0;
    can_buf.isCANFDFrame      = 1;
    can_buf.time = 0;
	memcpy(can_buf.data, data, 8);
    can_send(can_buf);
}

#define UDSAPPBUFSIZ  4096//4096  16384
__attribute__ ((section(".my_data1")))static  uint8_t res[UDSAPPBUFSIZ];
bool DiagFlag = false;
extern uds_s_t uds_ses;
extern xQueueHandle uds_que_data;
/*
 * 20250115 大小 2048 + 2 可行
 */
uint8_t  uds_buff[4096 + 2];//6144 8192
void UDS_Task(void* pvParameters)
{
//	vTaskDelay(1000UL);
    uds_init(); 
//    uds_diag_init();
   // uint8_t res[4095];
    
//    uds_diag_timer = xTimerCreate("uds_diag", pdMS_TO_TICKS(1000), pdTRUE, 0, uds_server_timer_t);    // 创建定时器句柄
//    if (uds_diag_timer != NULL)
//    {
//        xTimerStart(uds_diag_timer, 0);    // 启动定时器
//    }
    Debug_Printf(PRINT_LEVEL_LOG,"UDS_Task running. task name:%s\r\n",pcTaskGetName(NULL));

    uds_eflash_set_opt_st(EFLASH_C_CHECKPRO, 1);
    uds_eflash_set_opt_st(EFLASH_REQ_TRANSFER, 0);

    Set_Seesion_Program();
    Clear_SecurityAccess();

    vTaskDelay(2000UL);
    static TickType_t RecvUdsTime;
    ProgramResponse();
    while (1) 
    {  
        CAN_dbc_data_t canrecvdata;
        CAN_MSG can_buf;
        uint32_t Count = uxQueueMessagesWaiting(can_que_to_uds);

        for(int i = 0 ;i < Count; i++)
        {
            if(xQueueReceive(can_que_to_uds, &canrecvdata, 1))
            {
                can_buf.MsgID      = canrecvdata.id;
                can_buf.dlc        = canrecvdata.len;
                can_buf.type       = canrecvdata.type;
                can_buf.format     = canrecvdata.format;
                can_buf.canFD      = canrecvdata.isCANFDFrame;
                can_buf.miscUptime = canrecvdata.time;
                memcpy(can_buf.Data, canrecvdata.data, 64);

                uds_l_bus_icom(0, &can_buf);   //UDS接收数据
            }
        }


        uds_poll();

        if(uds_recv_is_ok)
        {
//        	Debug_Printf(PRINT_LEVEL_LOG,"uds_recv_is_ok %d recv_uds_len = %d\r\n", uds_recv_is_ok, recv_uds_len);
            uds_recv_is_ok = false;
            int rdl = 0;

//            Debug_Printf(PRINT_LEVEL_LOG,"can_buf.MsgID = %x\r\n", can_buf.MsgID);
//            Debug_Printf(PRINT_LEVEL_LOG,"data[%d]:\r\n", recv_uds_len);

            uint32_t Count = uxQueueMessagesWaiting(uds_que_data);

            for(int i = 0 ;i < Count; i++)
            {
            	if(xQueueReceive(uds_que_data, uds_buff, 1))
            	{
//					for(uint8_t i =  0; i < 8; i++)
//					{
//						Debug_Printf(PRINT_LEVEL_LOG,"%02x ", uds_buff[i]);
//					}
//					Debug_Printf(PRINT_LEVEL_LOG,"\r\n");

					if(can_buf.MsgID == UDS_CAN_ID_PHY)
					  rdl = uds_server_proc(0, uds_buff/*uds_ses.buff*/, recv_uds_len, res, UDSAPPBUFSIZ);
					else if(can_buf.MsgID == UDS_CAN_ID_FUN)
					  rdl = uds_server_proc(1, uds_buff/*uds_ses.buff*/, recv_uds_len, res, UDSAPPBUFSIZ);

					ucom_proc[0](res, rdl);
            	}
//            	else
//            	{
//            		Debug_Printf(PRINT_LEVEL_LOG,"queue is empty\r\n");
//            	}
            }
        }

        vTaskDelay(1UL);
    }
}
