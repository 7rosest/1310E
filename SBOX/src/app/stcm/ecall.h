





#ifndef ECALL_MW_H_
#define ECALL_MW_H_

#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include "global.h"

enum
{
    STOP_SEND_0x545 = 0,
    START_SEND_0x545 = 1,
};

extern ECALL_STATE_t ecallStateWork;
extern MSD_STATE_t gSmsSendState;
void set_send_0x545_flag(int flag);
uint8_t get_send_0x545_flag();
void clear_all_ecall_flag();
UBaseType_t ecall_state_get_num();
void ecall_state_rigger();
void req_ivi_bt_connect_start();
void req_ivi_bt_connect_stop();

void sms_enqueue(char* data,int len);
int sms_dequeue(uint8_t date[SMS_BUFFER_LEN]);
void ecall_run();
void save_old_msd_handle();
void  register_net();
void creat_short_msg(uint8_t* msd_string,uint32_t msd_len ,uint8_t* shortmsg,uint8_t type);

extern uint8_t icc_state;
extern AUTO_ECALL_STATE_t ecallState;
extern uint8_t gMsdEcallState;
extern void ecall_state_reset();

#endif 







