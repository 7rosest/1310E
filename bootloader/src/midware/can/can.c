#include "./can.h"
#include <FreeRTOS.h>
#include <task.h>
#include "semphr.h"
#include "../interface/canfd/canfd_interface.h"
#include "sbox_driver.h"
#include "../app/update/uds_define.h"


 xQueueHandle can_que_to_dbc, can_que_to_bus;
 extern xQueueHandle can_que_to_uds;






 void test_can_que_printf(CAN_dbc_data_t da, uint8_t handle, uint8_t direction)
 {
     #if QUE_PRINTF
     uint8_t str[50];
     if(handle)
     {
         ShellPrintf (0, DEBUG_UART, "can_que_to_bus", strlen("can_que_to_bus"));
     }
     else
     {
         ShellPrintf (0, DEBUG_UART, "can_que_to_dbc", strlen("can_que_to_dbc"));
     }

     if(direction)
     {
         ShellPrintf (0, DEBUG_UART, "è?áD\r\n", strlen("è?áD\r\n"));
     }
     else
     {
         ShellPrintf (0, DEBUG_UART, "3?áD\r\n", strlen("3?áD\r\n"));
     }

     int len = sprintf(str, "data id: %x\r\n", da.id);
     ShellPrintf (0, DEBUG_UART, str, len);
     len = sprintf(str, "data len: %d\r\n", da.len);
     ShellPrintf (0, DEBUG_UART, str, len);
     len = sprintf(str, "data type: %d\r\n", da.type);
     ShellPrintf (0, DEBUG_UART, str, len);
     len = sprintf(str, "data time: %d\r\n", da.time);
     ShellPrintf (0, DEBUG_UART, str, len);
     len = sprintf(str, "data format: %d\r\n", da.format);
     ShellPrintf (0, DEBUG_UART, str, len);
     len = sprintf(str, "data CANFDFrame: %d\r\n", da.isCANFDFrame);
     ShellPrintf (0, DEBUG_UART, str, len);

     ShellPrintf (0, DEBUG_UART, "data: \r\n", strlen("data: \r\n"));
     for(int i = 0; i < da.len; i++)
     {
         len = sprintf(str, "0x%x  ", da.data[i]);
         ShellPrintf (0, DEBUG_UART, str, len);
         if(((i % 8) == 0) && (i != 0))
         {
             ShellPrintf (0, DEBUG_UART, "\r\n", strlen("\r\n"));
         }
     }
     ShellPrintf (0, DEBUG_UART, "\r\n", strlen("\r\n"));
     #endif
 }
Flexcan_Ip_MsgBuffType rxData;
void can_recv(uint8 instance,uint32 buffIdx, Flexcan_Ip_StateType * flexcanState)
{
	FlexCAN_Ip_Receive(instance, RX_MB_IDX, &rxData, FALSE);
	switch(buffIdx)
	{
	case 2 :FlexCAN_Ip_Receive(INST_FLEXCAN_4, 2, &rxData, FALSE);
		break;
	case 3 :FlexCAN_Ip_Receive(INST_FLEXCAN_4, 3, &rxData, FALSE);
		break;
	case 4 :FlexCAN_Ip_Receive(INST_FLEXCAN_4, 4, &rxData, FALSE);
		break;
	case 5 :FlexCAN_Ip_Receive(INST_FLEXCAN_4, 5, &rxData, FALSE);
		break;
	case 6 :FlexCAN_Ip_Receive(INST_FLEXCAN_4, 6, &rxData, FALSE);
		break;
	default:break;
	}

	CAN_dbc_data_t can_da = {0};
	can_da.id = rxData.msgId;
	can_da.len = rxData.dataLen;
	can_da.time = xTaskGetTickCount();
	memcpy(can_da.data, rxData.data, can_da.len);
	test_can_que_printf(can_da, 0, 1);

	if(can_da.id == UDS_CAN_ID_PHY || can_da.id == UDS_CAN_ID_FUN)
	{
		xQueueSendFromISR(can_que_to_uds, &can_da, NULL);
	}
	else
	{
//		xQueueSendFromISR(can_que_to_dbc, &can_da, NULL);
	}
}

/*****************************************************************************
 *Function   :can_init
 *Description:can初始化
 *Notes      :
 * @param[in]           none
 * @return              none
 *****************************************************************************/
void can_init()
{
    can_init_interface();
}

void Can_ReInit(void)
{
	Flexcan_Ip_StatusType status;
	Flexcan_Ip_StatusType freeze_status;

	//尝试修复bus_off
	status = FlexCAN_Ip_ManualBusOffRecovery(INST_FLEXCAN_4);
	if(FLEXCAN_STATUS_SUCCESS != status)
	{
		//关闭所有can中断，失能can
		freeze_status = FlexCAN_Ip_EnterFreezeMode_Privileged(INST_FLEXCAN_4);
		if(freeze_status == FLEXCAN_STATUS_SUCCESS)
		{
			FlexCAN_Ip_Deinit_Privileged(INST_FLEXCAN_4);
		}
		FlexCAN_Ip_ExitFreezeMode_Privileged(INST_FLEXCAN_4);

		//重新使能can
		can_init();
	}

}

/*
 * 0 --  NORMAL_MODE
 * 1 -- LISTEN_ONLY_MODE
 */
void can_set_mode(CanSendRecvMode mode)
{
	if(mode == CAN_NORMAL_MODE)
	{
		can_set_mode_interface(false);
		Debug_Printf(PRINT_LEVEL_LOG, "set can normal mode!\r\n");
	}
	else
	{
		can_set_mode_interface(true);
		Debug_Printf(PRINT_LEVEL_LOG, "set can listin mode!\r\n");
	}
}



void can_callback(uint8 instance, Flexcan_Ip_EventType eventType,
                  uint32 buffIdx, Flexcan_Ip_StateType * flexcanState)
{

	if (eventType == FLEXCAN_EVENT_RX_COMPLETE )
	{
		can_recv(instance, buffIdx, flexcanState);

//		if(GET_STAT(0) == 0x02)
//		{
//			can_init();
//			Debug_Printf(PRINT_LEVEL_LOG, "can_callback can_init\r\n");
//		}
//		uint32_t tmp = 0;
//		tmp = FlexCAN_Ip_GetErrorStatus(INST_FLEXCAN_4);
//		Debug_Printf(PRINT_LEVEL_LOG, "STAT_NORMAL!!!tmp = %x\r\n", tmp);
	}
}

#include<stdlib.h>
void can_error_callback(uint8 instance,
		Flexcan_Ip_EventType eventType,
        uint32 u32ErrStatus,
        const Flexcan_Ip_StateType * flexcanState
       )
{
	if(eventType == FLEXCAN_EVENT_BUSOFF)
	{

		//can_deinit();
		//Debug_Printf(PRINT_LEVEL_LOG, "error BusOff!!!\r\n");
		Can_ReInit();  //也可直接 FlexCAN_Ip_ManualBusOffRecovery(INST_FLEXCAN_4);
//		FlexCAN_Ip_ManualBusOffRecovery(INST_FLEXCAN_4);
//		uint32 tmp = 0;
//		uint8_t data[33] = {0x00};
//		tmp = FlexCAN_Ip_GetErrorStatus(INST_FLEXCAN_4);
//
//		//can_deinit();
//		//Debug_Printf(PRINT_LEVEL_LOG, "can_error_callback can_deinit\r\n");
//		//itoa(tmp, data, 2);
//		Debug_Printf(PRINT_LEVEL_LOG, "can_error_callback tmp = %x\r\n", data);
	}
}

 /*****************************************************************************
  *Function   :CAN_SEND
  *Description:can向总线发送数据
  *Notes      :
  * @param[in]           none
  * @return              none
  ****************************************************************************/
 void can_send(CAN_dbc_data_t can_rec_da)
 {
	flexcan_send_interface(can_rec_da);
 }
