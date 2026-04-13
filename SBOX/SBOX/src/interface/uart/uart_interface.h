#include "global.h"
#ifndef UART_INTERFACE_H_
#define UART_INTERFACE_H_

#define DBG_UART_LEN  (100U)
#define TT_UART_LEN   (1024U)
#define BT_UART_LEN   (256U)
#define GPS_UART_LEN  (150U)


extern bool uart_txfifo_empty_interface(uint32_t uart_id);
extern Lpuart_Uart_Ip_StatusType uart_transmit_interface(uint8_t uart_id, uint8_t *data, uint32_t size, uint32_t Timeout);
extern void uart_receive_interface(uint8_t uart_id, uint8_t *data, uint32_t size);
extern void uart_init_interface(uint8_t uart_id);
extern void uart_set_baudrate_interface(uint8_t uart_id,uint32_t baud);
void uart_set_baudrate_interface(uint8_t uart_id,uint32_t baud);
void uart_abortrcv_interface(uint8_t uart_id);
void uart_error_event();
#endif /* UART_INTERFACE_H_ */
