#include "../app/stcm/mux_public.h"
#include "sbox_driver.h"
#include "./scm.h"
#include "../pm/power.h"
#include "../interface/uart/uart_interface.h"
#include "../interface/gpio/gpio_interface.h"

__attribute__ ((section(".my_data1")))static uint8_t recvPipe[SCM_BUFFER_LEN];
static uint16_t recvPtr = 0;
__attribute__ (( section (".non_cacheable_data"), aligned(8) )) uint8_t scm_uart_user_buffer[TT_UART_LEN];
int SCM_START_FLAGE=0;
extern xQueueHandle SCMCmdQueue;




 /*****************************************************************************
 *Function   :       scm_uart_rx_callback
 *Description:       SCM串口接收函数
 *****************************************************************************/
/* Asynchronously receive callback function. */
extern bool switch_mux_flag; 
extern ScmQueue scmdataqueuq;
extern bool open_mux_ok;
#include "../../app/stcm/cmux.h"
//uint8_t scm_uart_data[1024 * 16];
void scm_uart_rx_callback(uint8_t rx_data)
{
    uint8_t tempchar;
    static uint8_t lastchar;
    static uint8_t Is_F9_Once = 0;

    tempchar = rx_data;
    /* Transmit received data */

	if(muxorcar_select)
	{
//		scm_enqueue(&scmdataqueuq, tempchar);
		extern void cmux_uart_rx_callback(struct cmux *cmux, const uint8_t *data, size_t size);

		struct cmux *cmux = cmux_object_find("scm_uart");
        if (cmux != NULL)
        {
            // 将缓冲区数据传递给CMUX处理
            cmux_uart_rx_callback(cmux, &tempchar, 1);
        }
	}
	else
	{

	}
    
    lastchar = tempchar;

    return;
}

extern uint8_t scm_send_lock;
 /*****************************************************************************
 *Function   :       SCM_UART_SEND
 *Description:       SCM串口发送函数
 *****************************************************************************/
uint8_t SCM_UART_SEND(const char *buf, int len)
{
//	m_printf("TT send %s\r\n",buf);
    //if(SCM_START_FLAGE==1)
//	if(scm_send_lock==1)
    	while (uart_txfifo_empty_interface(SCM_UART) != true) {vTaskDelay(1);};
    		//uart_transmit_interface(SCM_UART, buf, len, 800000);
	    	Lpuart_Uart_Ip_StatusType ret;
	    	    	ret = LPUART_UART_IP_STATUS_ERROR;
	    	    	uint8_t cnt = 0;
	    	    	while(ret != LPUART_UART_IP_STATUS_SUCCESS)
	    	    	{

	    	    		ret = uart_transmit_interface(SCM_UART, buf, len, 10000);

	    	    		if(cnt >= 100)
	    	    		{
	    	    			m_printf("send TT failed\r\n");
//	    	    			ret = 0;
	    	    			break;
	    	    		}
	    				if(ret != LPUART_UART_IP_STATUS_SUCCESS)
	    				{
	    	//				m_printf("bt ret :%d,cnt :%d\r\n",ret,cnt);
	    					cnt++;
	    					vTaskDelay(10);
	    				}
	    				if(cnt%20 == 0)
	    				{
	    					toggle_gpio_output(WDI_PORT,WDI_PIN);
	    				}
	    	    	}
//	    	    	if(cnt != 0)
//	    	    	{
//	    	    		m_printf("TT send cnt :%d\r\n",cnt);
//	    	    	}
        Debug_Printf(PRINT_LEVEL_DEBUG,"--->SCM_send_start_\r\n");
        if(ret == LPUART_UART_IP_STATUS_SUCCESS)
        {
        	return 1;
    }
        else
    {
        	return 0;
    }
}
//主串口uart5  Y0,Y1,Y2,Y3:MUX6 UART5 CTSN,MUX6 UART5 RTSN,MUX4 UART5 TXD,MUX4 UART5 RXD
//备用口uart4  Y4,Y5:MUX4 UART6 TXD,MUX4 UART6 RXD
 /*****************************************************************************
 *Function   :       scm_uart_init
 *Description:       SCM串口初始化函数
 *****************************************************************************/
void scm_uart_init(void)
{
	uart_init_interface(SCM_UART);
}

 /*****************************************************************************
 *Function   :       scm_uart_init
 *Description:       SCM串口初始化函数
 *****************************************************************************/
void scm_uart_init_921600(void)
{
	Lpuart_Uart_Ip_SetBaudRate(SCM_UART,921600,40000000);
}


void scmup_uart_rx_callback(uint8_t rx_data)
{
    uint8_t tempchar;
    static uint8_t lastchar;
    static uint8_t Is_F9_Once = 0;
    static uint16_t recvPtr = 0;  // 使用16位指针以防止溢出

    tempchar = rx_data;

    scm_enqueue(&scmdataqueuq, tempchar);

    return;
}
