#ifndef UART_INTERFACE_H_
#define UART_INTERFACE_H_

extern bool uart_txfifo_empty_interface(uint32_t uart_id);
extern void uart_transmit_interface(uint8_t uart_id, uint8_t *data, uint32_t size, uint32_t Timeout);
extern void uart_receive_interface(uint8_t uart_id, uint8_t *data, uint32_t size);
extern void uart_init_interface(uint8_t uart_id);
extern void uart_set_baudrate_interface(uint8_t uart_id,uint32_t baud);
void uart_set_baudrate_interface(uint8_t uart_id,uint32_t baud);
#endif /* UART_INTERFACE_H_ */
