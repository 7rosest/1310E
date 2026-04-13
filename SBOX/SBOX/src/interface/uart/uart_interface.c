/*
 * Copyright (c) INTEST. All rights reserved
 * You should have received a copy of the License along with this program.
 * If not, see <http://www.intest.cn>.
 */
#include "stdbool.h"
#include "stdint.h"

#include "Lpuart_Uart_Ip.h"
#include "uart_interface.h"
#include "global.h"

extern uint8_t dbg_uart_user_buffer[100];
extern uint8_t ble_uart_user_buffer[1024];
extern uint8_t scm_uart_user_buffer[1024];
extern uint8_t gps_uart_user_buffer[150];

/*****************************************************************************
 *Function   :uart_txfifo_empty_interface
 *Description:串口发送队列为空判断
 *****************************************************************************/
bool uart_txfifo_empty_interface(uint32_t uart_id)
{
	uint32_t BytesRemaining;
	if(LPUART_UART_IP_STATUS_BUSY == Lpuart_Uart_Ip_GetTransmitStatus(uart_id, &BytesRemaining))
    {
        return 0;
    }
    else
    {
        return 1;
    }

}
volatile uint8_t debug_uart_err = 0;
volatile uint8_t scm_uart_err = 0;
volatile uint8_t bt_uart_err = 0;
volatile uint8_t gps_uart_err = 0;
extern uint8_t g_sleep_flag;
void uart_Async_transmit_interface(uint8_t uart_id, uint8_t *data, uint32_t size)
{
	Lpuart_Uart_Ip_AsyncSend(uart_id, data, size);
}
/*****************************************************************************
 *Function   :uart_transmit_interface
 *Description:串口发送
 *****************************************************************************/
Lpuart_Uart_Ip_StatusType uart_transmit_interface(uint8_t uart_id, uint8_t *data, uint32_t size, uint32_t Timeout)
{
	if(1 == g_sleep_flag)
	{
		return LPUART_UART_IP_STATUS_ERROR;
	}
	switch(uart_id)
	{
	case GPS_UART:
		if(gps_uart_err == 1)
		{
			return LPUART_UART_IP_STATUS_ERROR;
		}
		break;

	case BLUETOOTH_UART:
		if(bt_uart_err == 1)
		{
			return LPUART_UART_IP_STATUS_ERROR;
		}
		break;
	case SCM_UART:
		if(scm_uart_err == 1)
		{
			return LPUART_UART_IP_STATUS_ERROR;
		}
		break;
	case DEBUG_UART:
		if(debug_uart_err == 1)
		{
			return LPUART_UART_IP_STATUS_ERROR;
		}
		break;
	default:
		break;
	}
	return Lpuart_Uart_Ip_SyncSend(uart_id, data, size, Timeout);
}

/*****************************************************************************
 *Function   :uart_receive_interface
 *Description:串口接收
 *****************************************************************************/
void uart_receive_interface(uint8_t uart_id, uint8_t *data, uint32_t size)
{
    Lpuart_Uart_Ip_AsyncReceive(uart_id, data, size);
}

void uart_set_baudrate_interface(uint8_t uart_id,uint32_t baud)
{
	if(uart_id == BLUETOOTH_UART)
	{
		Lpuart_Uart_Ip_AbortReceivingData(BLUETOOTH_UART);
		Lpuart_Uart_Ip_SetBaudRate(BLUETOOTH_UART, baud, 30000000);
		uart_receive_interface(BLUETOOTH_UART, ble_uart_user_buffer, 1024);
	}
	else if(uart_id == SCM_UART)
	{
		Lpuart_Uart_Ip_AbortReceivingData(SCM_UART);
		Lpuart_Uart_Ip_SetBaudRate(SCM_UART, baud, 60000000);
		uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);
	}
	else if(uart_id == DEBUG_UART)
	{
		Lpuart_Uart_Ip_AbortReceivingData(DEBUG_UART);
		Lpuart_Uart_Ip_SetBaudRate(DEBUG_UART, baud, 30000000);
		uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 100);
	}
	else if(uart_id == GPS_UART)
	{
		Lpuart_Uart_Ip_AbortReceivingData(GPS_UART);
		Lpuart_Uart_Ip_SetBaudRate(GPS_UART, baud, 30000000);
		uart_receive_interface(GPS_UART, gps_uart_user_buffer, 100);
	}
}

void uart_abortrcv_interface(uint8_t uart_id)
{
	Lpuart_Uart_Ip_AbortReceivingData(uart_id);
}
void uart_dbg_rec_init()
{
	uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 100);
}
/*****************************************************************************
 *Function   :uart_init_interface
 *Description:串口初始化
 *****************************************************************************/

void uart_init_interface(uint8_t uart_id)
{
    if(uart_id == DEBUG_UART)
    {
    	Lpuart_Uart_Ip_Init(DEBUG_UART, &Lpuart_Uart_Ip_xHwConfigPB_5);

//		vTaskDelay(100);

//    	uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 100);
    }
	if(uart_id == BLUETOOTH_UART)
	{
		Lpuart_Uart_Ip_Init(BLUETOOTH_UART, &Lpuart_Uart_Ip_xHwConfigPB_1);
		vTaskDelay(500);
		uart_set_baudrate_interface(BLUETOOTH_UART, 500000);
		vTaskDelay(100);
		IP_LPUART_1->MODIR = (1 << 3) | (1 << 0);
		IP_LPUART_1->FIFO = IP_LPUART_1->FIFO | (1<<3);
		vTaskDelay(100);
		uart_receive_interface(BLUETOOTH_UART, ble_uart_user_buffer, 1024);
	}
	if(uart_id == SCM_UART)
	{
		Lpuart_Uart_Ip_Init(SCM_UART, &Lpuart_Uart_Ip_xHwConfigPB_0);
		vTaskDelay(500);
		IP_LPUART_0->MODIR = (1 << 3) | (1 << 0);  //开流控
		IP_LPUART_0->CTRL = IP_LPUART_0->CTRL | LPUART_CTRL_IDLECFG(4);
		//Lpuart_Uart_Ip_SetBaudRate(SCM_UART, 115200, 60000000);
		vTaskDelay(100);
		uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);
	}
	if(uart_id == GPS_UART)
	{
		Lpuart_Uart_Ip_Init(GPS_UART, &Lpuart_Uart_Ip_xHwConfigPB_3);
		vTaskDelay(100);
		uart_receive_interface(GPS_UART, gps_uart_user_buffer, 150);
	}
}

extern void dbg_uart_rx_callback(uint8_t rx_data);
extern void ble_uart_rx_callback(uint8_t rx_data);
extern void scm_uart_rx_callback(uint8_t rx_data);
extern void scmup_uart_rx_callback(uint8_t rx_data);
extern void gps_uart_rx_callback(uint8_t rx_data);
extern uint32_t Downlink_data1;
extern  uint32_t bt_rcv1 ;
extern uint8_t scm_ota_start;
uint8_t g_BT_rebootcount = 0;

#include "../../app/stcm/cmux.h"
void UART_callback(const uint8 HwInstance, const Lpuart_Uart_Ip_EventType Event, void *UserData)
{
	uint32_t BytesRemaining;
	uint32_t len;
	if(HwInstance == DEBUG_UART)
	{
		if(Event == LPUART_UART_IP_EVENT_END_TRANSFER)
		{
			Lpuart_Uart_Ip_AbortReceivingData(DEBUG_UART);
			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, DBG_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_IDLE_STATE)
		{
			Lpuart_Uart_Ip_GetReceiveStatus(HwInstance,&BytesRemaining);
			len = DBG_UART_LEN - BytesRemaining;
			for(int i = 0; i < len; i++)
			{
				dbg_uart_rx_callback(dbg_uart_user_buffer[i]);
			}

			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, DBG_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_RX_FULL)
		{
			Lpuart_Uart_Ip_AbortReceivingData(DEBUG_UART);
			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, DBG_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_ERROR)
		{
			Lpuart_Uart_Ip_AbortReceivingData(DEBUG_UART);
//			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 256);
			debug_uart_err = 1;
		}
	}
	else if(HwInstance == BLUETOOTH_UART)
	{
		if(Event == LPUART_UART_IP_EVENT_END_TRANSFER)
		{
			Lpuart_Uart_Ip_AbortReceivingData(BLUETOOTH_UART);
			uart_receive_interface(BLUETOOTH_UART, ble_uart_user_buffer, 1024);
		}
		else if(Event == LPUART_UART_IP_EVENT_IDLE_STATE)
		{
			Lpuart_Uart_Ip_GetReceiveStatus(HwInstance,&BytesRemaining);
			len = 1024 - BytesRemaining;
			bt_rcv1 += len;
			if(len > 8)
			{
				if(memcmp(ble_uart_user_buffer,"MWITST40",8)==0)
				{
					g_BT_rebootcount++;
				}
			}

			for(int i = 0; i < len; i++)
			{
				ble_uart_rx_callback(ble_uart_user_buffer[i]);
			}
			uart_receive_interface(BLUETOOTH_UART, ble_uart_user_buffer, 1024);
		}
		else if(Event == LPUART_UART_IP_EVENT_RX_FULL)
		{
			Lpuart_Uart_Ip_AbortReceivingData(BLUETOOTH_UART);
			uart_receive_interface(BLUETOOTH_UART, ble_uart_user_buffer, 1024);
		}
		else if(Event == LPUART_UART_IP_EVENT_ERROR)
		{
			Lpuart_Uart_Ip_AbortReceivingData(BLUETOOTH_UART);
//			uart_receive_interface(BLUETOOTH_UART, ble_uart_user_buffer, 256);
			bt_uart_err = 1;
		}

	}
	else if(HwInstance == SCM_UART)
	{
		if(Event == LPUART_UART_IP_EVENT_END_TRANSFER)
		{
			Lpuart_Uart_Ip_AbortReceivingData(SCM_UART);
			uart_receive_interface(SCM_UART, scm_uart_user_buffer, TT_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_IDLE_STATE)
		{
			Lpuart_Uart_Ip_GetReceiveStatus(HwInstance,&BytesRemaining);
			len = TT_UART_LEN - BytesRemaining;
#if 1
			extern void cmux_uart_rx_callback(struct cmux *cmux, const uint8_t *data, size_t size);

			if (scm_ota_start)
			{
				struct cmux *cmux = cmux_object_find("scm_uart");
				if (cmux != NULL)
				{
					// 将缓冲区数据传递给CMUX处理
					cmux_uart_rx_callback(cmux, scm_uart_user_buffer, len);
				}
			}
			else
			{
				for(int i = 0; i < len; i++)
				{
					scmup_uart_rx_callback(scm_uart_user_buffer[i]);
				}
			}

#else
			for(int i = 0; i < len; i++)
			{
				if (scm_ota_start)
				{
//					scm_uart_rx_callback(scm_uart_user_buffer[i]);
				}
				else{
					scmup_uart_rx_callback(scm_uart_user_buffer[i]);
				}
			}
#endif
			if(scm_ota_start)
			{
				scmup_uart_rx_callback('\n');
			}
			Downlink_data1+=len;
			uart_receive_interface(SCM_UART, scm_uart_user_buffer, TT_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_RX_FULL)
		{
			Lpuart_Uart_Ip_AbortReceivingData(SCM_UART);
			uart_receive_interface(SCM_UART, scm_uart_user_buffer, TT_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_ERROR)
		{
			Lpuart_Uart_Ip_AbortReceivingData(SCM_UART);
//			uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);
			scm_uart_err = 1;
		}
	}
	else if(HwInstance == GPS_UART)
	{
		if(Event == LPUART_UART_IP_EVENT_END_TRANSFER)
		{
			Lpuart_Uart_Ip_AbortReceivingData(GPS_UART);
			uart_receive_interface(GPS_UART, gps_uart_user_buffer, GPS_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_IDLE_STATE)
		{
			Lpuart_Uart_Ip_GetReceiveStatus(HwInstance,&BytesRemaining);
			len = GPS_UART_LEN - BytesRemaining;
			for(int i = 0; i < len; i++)
			{
				gps_uart_rx_callback(gps_uart_user_buffer[i]);
			}

			uart_receive_interface(GPS_UART, gps_uart_user_buffer, GPS_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_RX_FULL)
		{
			Lpuart_Uart_Ip_AbortReceivingData(GPS_UART);
			uart_receive_interface(GPS_UART, gps_uart_user_buffer, GPS_UART_LEN);
		}
		else if(Event == LPUART_UART_IP_EVENT_ERROR)
		{
			Lpuart_Uart_Ip_AbortReceivingData(GPS_UART);
//			uart_receive_interface(GPS_UART, gps_uart_user_buffer, 150);
			gps_uart_err = 1;
		}
	}
}
void uart_error_event()
{
	if(1 == debug_uart_err)
	{
		uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, DBG_UART_LEN);
		debug_uart_err = 0;
	}
	if(1 == scm_uart_err)
	{
		uart_receive_interface(SCM_UART, scm_uart_user_buffer, TT_UART_LEN);
		scm_uart_err = 0;
	}
	if(1 == bt_uart_err)
	{
		uart_receive_interface(BLUETOOTH_UART, ble_uart_user_buffer, 1024);
		bt_uart_err = 0;
	}
	if(1 == gps_uart_err)
	{
		uart_receive_interface(GPS_UART, gps_uart_user_buffer, GPS_UART_LEN);
		gps_uart_err = 0;
	}
}
