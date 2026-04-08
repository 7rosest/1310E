#include <FreeRTOS.h>
#include <task.h>
#include "global.h"
#include "uds_define.h"
#include "timers.h"
#include "../midware/uds_new/uds_s.h"
#include "../midware/uds_new/uds_a.h"
#include "../midware/uds_new/can_api.h"
#include "queue.h"
#include "../app/tboxcan/can_mgr.h"
#include "../midware/can/can.h"
#include "../midware/uds_new/uds_l.h"
#include "uds_diag.h"
#include "uds_server.h"
#include "uds_define.h"
#include "../midware/flash/flash.h"
#include "../tboxcan/can_nm_autosar.h"

static int (*ucom_proc[4])(unsigned char *msg, int len);
typedef int (*ucom_handlefun)(unsigned char *msg, int len);
    
extern Boot_Info BootBuffer;
extern bool NM_ON_FLAG;
extern uint32_t Get_VIN_VOL();

int flag = 0;
TimerHandle_t uds_diag_timer;

void uds_server_timer_t(TimerHandle_t pxTimer)
{
    if(NM_ON_FLAG)
    {
        if ((xTaskGetTickCount() > 30 * 1000) && (PamBuffer.BootValid == 0x02 || PamBuffer.BootValid == 0x01))//boot拷贝中
        {
            Debug_Printf(PRINT_LEVEL_LOG,"[%s]:%d Boot copying is nok!!!\r\n", __FILE__, __LINE__);
            return;
        }

        if ((xTaskGetTickCount() > 30 * 1000) && (PamBuffer.BackUpValid == 0x01 || PamBuffer.BackUpValid == 0x01))//备份拷贝中
        {
        	Debug_Printf(PRINT_LEVEL_LOG,"[%s]:%d BackUp copying is nok!!!\r\n", __FILE__, __LINE__);
            return;
        }

        flag++;
        if(flag>5)   //while循环一秒一次   上ON电后5秒再去检测DTC
        {
        	if((Get_VIN_VOL() > 9000) && (Get_VIN_VOL() < 16000))
        	{
        		uds_diag_all_devices();
        	}
        	else
        	{
        		uds_diag_vin();
        	}
            flag = 6;
        }
    }
    else
    {
        flag = 0;
    }
}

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

__attribute__ ((section(".my_data1")))static  uint8_t res[UDSAPPBUFSIZ];
bool DiagFlag = false;
void UDS_Task(void* pvParameters)
{
//	vTaskDelay(1000UL);
    uds_init(); 
    uds_diag_init();
    
    uds_diag_timer = xTimerCreate("uds_diag", pdMS_TO_TICKS(1000), pdTRUE, 0, uds_server_timer_t);    // 创建定时器句柄
    if (uds_diag_timer != NULL) 
    {   
        xTimerStart(uds_diag_timer, 0);    // 启动定时器 
    }
    Debug_Printf(PRINT_LEVEL_LOG,"UDS_Task running. task name:%s\r\n",pcTaskGetName(NULL));

    static TickType_t RecvUdsTime;
    while (1) 
    {  
        CAN_dbc_data_t canrecvdata = {0x00};
        CAN_MSG can_buf;
        unsigned long Count1 = uxQueueMessagesWaiting(can_que_to_uds);

        for(int i = 0 ;i < Count1; i++)
        {
        	DiagFlag = true;
            if(xQueueReceive(can_que_to_uds, &canrecvdata, 1))
            {
            	if(get_can_nm_autosar_state_nm_state() == NM_MODE_BUS_SLEEP
            			|| get_can_nm_autosar_state_nm_state() == NM_MODE_PRE_SLEEP)
            	{
            		break;
            	}

                can_buf.MsgID      = canrecvdata.id;
                can_buf.dlc        = canrecvdata.len;
                can_buf.type       = canrecvdata.type;
                can_buf.format     = canrecvdata.format;
                can_buf.canFD      = canrecvdata.isCANFDFrame;
                can_buf.miscUptime = canrecvdata.time;
                memcpy(can_buf.Data, canrecvdata.data, 64);

                uds_l_bus_icom(0, &can_buf);   //UDS接收数据
            }
            RecvUdsTime = xTaskGetTickCount();
        }

        if((xTaskGetTickCount() - RecvUdsTime) > 6000)
        {
        	DiagFlag = false;  //nm专用
        }

        uds_poll();

        unsigned long Count2 = uxQueueMessagesWaiting(uds_que_data);
        if(Count2 > 100)
        {
            Count2 = 20;
            Debug_Printf(PRINT_LEVEL_LOG,"error Queue\r\n");
            m_log("error Queue\r\n");
        }

            for(int i = 0 ;i < Count2; i++)
            {
                uds_pack_t *received_pack = NULL;
            	if (xQueueReceive(uds_que_data, &received_pack, 1) == pdTRUE) {
                    if (received_pack) {
                    	cancnt.uds_688_cnt++;
                        int rdl = 0;
//                        m_log("can_buf.MsgID = %x,count[%lu]\r\n", received_pack->docan_msgId,Count2);
//                        m_log("data[%d]:\r\n", received_pack->uds_recv_len);
//                        for(uint8_t i =  0; i < received_pack->uds_recv_len && i < 24; i++)
//                        {
//                        	m_log("%02x ", received_pack->docan_data[i]);
//                        }
//                        m_printf("\r\n");

                        if(received_pack->docan_msgId == UDS_CAN_ID_PHY){
                            // m_printf("id--phy recv_uds_len = %d\r\n",received_pack->uds_recv_len);
                            rdl = uds_server_proc(0, received_pack->docan_data/*uds_ses.buff*/, received_pack->uds_recv_len, res, UDSAPPBUFSIZ);
                        }else if(received_pack->docan_msgId == UDS_CAN_ID_FUN){                        
                            rdl = uds_server_proc(1, received_pack->docan_data/*uds_ses.buff*/, received_pack->uds_recv_len, res, UDSAPPBUFSIZ);
                        }
                        

                        ucom_proc[0](res, rdl);

                        vPortFree(received_pack->docan_data);
                        vPortFree(received_pack);
                        received_pack = NULL;
                    }
                    else
                    {
                        Debug_Printf(PRINT_LEVEL_LOG,"mem is nok\r\n");
                        m_log("mem is nok\r\n");
                    }
            	}
//            	else
//            	{
//            		Debug_Printf(PRINT_LEVEL_LOG,"queue is empty\r\n");
//            	}
            }

        vTaskDelay(10UL);
    }
}
