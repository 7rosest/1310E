#ifndef DBG_MW_H_
#define DBG_MW_H_

#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>


extern void ShellInit( void );
extern void checkcmd(void);
extern void RingbufferInit( void );
extern void debuguart_init(void);

extern int  at_log;
extern int ble_print_flage;
#endif /* DBG_MW_H_ */
