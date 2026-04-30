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
/*****************************************************************************
 *Function   :uart_transmit_interface
 *Description:串口发送
 *****************************************************************************/
void uart_transmit_interface(uint8_t uart_id, uint8_t *data, uint32_t size, uint32_t Timeout)
{
	Lpuart_Uart_Ip_SyncSend(uart_id, data, size, Timeout);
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
		Lpuart_Uart_Ip_SetBaudRate(BLUETOOTH_UART, baud, 30000000);
	}
	else if(uart_id == SCM_UART)
	{
		Lpuart_Uart_Ip_SetBaudRate(SCM_UART, baud, 60000000);
	}
}

/*****************************************************************************
 *Function   :uart_init_interface
 *Description:串口初始化
 *****************************************************************************/
extern uint8_t dbg_uart_user_buffer[256];
void uart_dbg_rec_init()
{
	uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 2048);
}
void uart_init_interface(uint8_t uart_id)
{
    if(uart_id == DEBUG_UART)
    {
    	Lpuart_Uart_Ip_Init(DEBUG_UART, &Lpuart_Uart_Ip_xHwConfigPB_5);

		//vTaskDelay(100);

    	//uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 2048);
    }

}

extern void dbg_uart_rx_callback(uint8_t rx_data);

void UART_callback(const uint8 HwInstance, const Lpuart_Uart_Ip_EventType Event, void *UserData)
{
	uint32_t BytesRemaining;
	uint32_t len;
	if(HwInstance == DEBUG_UART)
	{
		if(Event == LPUART_UART_IP_EVENT_END_TRANSFER)
		{
			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 2048);
		}
		else if(Event == LPUART_UART_IP_EVENT_IDLE_STATE)
		{
			Lpuart_Uart_Ip_GetReceiveStatus(HwInstance,&BytesRemaining);
			len = 2048 - BytesRemaining;
			for(int i = 0; i < len; i++)
			{
				dbg_uart_rx_callback(dbg_uart_user_buffer[i]);
			}

			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 2048);
		}
		else if(Event == LPUART_UART_IP_EVENT_RX_FULL)
		{
			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 2048);
		}
		else if(Event == LPUART_UART_IP_EVENT_ERROR)
		{
			uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 2048);
		}
	}

}
