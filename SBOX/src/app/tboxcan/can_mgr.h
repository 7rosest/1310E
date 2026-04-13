#ifndef CAN_MGR_H_
#define CAN_MGR_H_


#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include "global.h"
#include <stdio.h>
#include <string.h>
#include "timers.h"

typedef struct {
    uint32_t msid;
    uint32_t size;
    uint32_t time;
    uint8_t  data[64];
} rawcan_t;

typedef struct {
	int cannum;
	int can508;
	int can543;
	int can592;
	int can021;
	int can509;
	int can54c;
	int can54a;
    int can48a;
    int can4b4;
    int uds_688_cnt;
    int uds_689_cnt;
    int uds_689_timeout;
} rxcancnt_t;

extern void can_send_scan_handler(TimerHandle_t pxTimer);
extern int recv_from_rawcan();
extern void CAN_test();
extern void dbc_test();
extern void CAN_SEND();
extern void voltage_manage(VIN_POWER_STATUS ret);
extern void get_voltag_period_1s();
extern void warningmanage();
extern rxcancnt_t cancnt;

extern bool can_is_ok;
extern uint8_t g_APPTxFlag;
extern bool EcuResetFlag;

extern uint8_t EcallDefaultNumLen;
extern uint8_t MsdInfoEcallPhoneNumLen;
extern uint8_t PlatformNumNumLen;

extern DBC_DATA  dbcdata;
extern int gEcallTriggerTime;

#endif
