
#include "sbox_driver.h"
#include "global.h"
#include "../midware/pm/power.h"

#include "../interface/gpio/gpio_interface.h"


void PM_Task(void* pvParameters)
{
    Debug_Printf(PRINT_LEVEL_LOG,"PM_Task running. task name:%s\r\n",pcTaskGetName(NULL));
    PowerInit();

    while (1)
    {
    	toggle_gpio_output(WDI_PORT,WDI_PIN);
          vTaskDelay(250UL);
    }
}
