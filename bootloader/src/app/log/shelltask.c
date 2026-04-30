#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include "global.h"
#include "ringbuffer_ex.h"
#include "../midware/dbg/dbg.h"
//#include "../midware/cfg/cfg_para.h"

#include "../midware/cfg/cfg_para.h"


extern void InitParamBuf(void);
extern int SpiFlash_Init(void);





extern void uart_dbg_rec_init();
void Shell_Task(void *pvParameters)
{
    Debug_Printf(PRINT_LEVEL_LOG,"Shell_Task running. task name:%s\r\n",pcTaskGetName(NULL));
    ShellInit();
    RingbufferInit();
    
	uart_dbg_rec_init();
//    cfg_init_para();

    while (1) {
        checkcmd();

        vTaskDelay(10UL);
        //WDOG_Refresh();
    }
}
