#include <stdio.h>
#include "global.h"
#include "queue.h"
#include "semphr.h"
#include "../midware/can/can.h"
xQueueHandle send_sms_que,SCM_SMSQueue, que_to_SCM, que_to_BT, que_dbc_to_ecall, que_ecall_to_dbc,que_to_ECALL, can_que_to_uds, messageQueue, uds_que_data;
//xQueueHandle BleCmdQueue, que_to_SCM, que_to_BT, que_mail_ptr_to_BT, que_mail_ptr_to_SCM;
int InitQueue(void)
{
    que_to_SCM = xQueueCreate( 3, sizeof(msg_heard) );
    que_to_BT = xQueueCreate( 3, sizeof(msg_heard));
    que_dbc_to_ecall = xQueueCreate( 3, sizeof(msg_heard) );
    //que_ecall_to_dbc = xQueueCreate( 3, sizeof(msg_heard) );
    que_to_ECALL=xQueueCreate( 3, sizeof(msg_heard) );
    SCM_SMSQueue=xQueueCreate( 1, sizeof(SMS_HEARD));
    send_sms_que=xQueueCreate( 1, sizeof(BT_MAIL));
    can_que_to_uds = xQueueCreate(10, sizeof(CAN_dbc_data_t));
    messageQueue = xQueueCreate(3, SMS_BUFFER_LEN);

    /*
     * 20250115 大小 2048 + 2 可行
     */
    uds_que_data = xQueueCreate(2, 4096 + 2);
    return 0;
}

xSemaphoreHandle LOG_MUTEX, NOT_VIN_SLEEP_SEM;
void InitSemaphore()
{
    NOT_VIN_SLEEP_SEM = xSemaphoreCreateBinary();
    LOG_MUTEX = xSemaphoreCreateMutex();
    xSemaphoreGive(NOT_VIN_SLEEP_SEM);
}

