/*************************************************************************
 * Copyright (c) 2004 - 2022 by INTEST, All Rights Reserved.
 * FilePath   : app/can_mgr/can_busoff.c
 * Date       : 2022-08-06 14:38:34
 * Author     :
 * Description:
*************************************************************************/
#include <stdio.h>
#include <FreeRTOS.h>
#include "global.h"
#include <task.h>
#include "can_busoff.h"
#include "can_nm_autosar.h"
#include "can_nm_autosar.h"

extern unsigned int time_msec( void );
extern char can_busoff_flag[1];
extern int time_leftms(unsigned time);
static unsigned char stopCansend = 0;

#define STATE_Z                 0
#define STATE_OK            (1<<0)
#define STATE_BUSOFF        (1<<1)
#define STATE_ERR           (1<<2)
#define STATE_LOST          (1<<3)
#define STATE_RECEIVE       (1<<6)
#define STATE_SEND          (1<<7)

CAN_RECOVER_STRATEGY str_canport_recover[CFG_CANIO_MAX_PORT];

void can_recover_jl0(int handle);

volatile uint32_t timervalue[CFG_CANIO_MAX_PORT] = {0};

/*************************************************************************
 * function:    can_recover_init
 * description:
 * param:       (void)
 * return:      (void)
*************************************************************************/
void can_recover_init(void)
{

}

/*************************************************************************
 * function:    startCanSend
 * description:
 * param:       (unsigned char) a
 * return:      (void)
*************************************************************************/
void startCanSend(unsigned       char a)
{
    stopCansend &= ~a;

    return;
}

/*************************************************************************
 * function:    stopCanSend
 * description:
 * param:       (unsigned char) a
 * return:      (void)
*************************************************************************/
void stopCanSend(unsigned       char a)
{
    stopCansend |= a;

    return;
}

/*************************************************************************
 * function:    get_can_send_enable_st
 * description:
 * param:       (void)
 * return:      (unsigned char)
*************************************************************************/
unsigned char get_can_send_enable_st(void)
{
    return stopCansend;
}

static int count_busoff_port[CFG_CANIO_MAX_PORT] = {0};


int get_cnt_busoff()
{
	return count_busoff_port[0];
}

void set_cnt_busoff()
{
	count_busoff_port[0]++;
}

/*************************************************************************
 * function:    can_recover_jl0
 * description:
 * param:       (int) handle
 * return:      (void)
*************************************************************************/
void can_recover_jl0(int handle)
{

    str_canport_recover[0].cL1ToL2++;

    if (str_canport_recover[0].cL1ToL2 <= L1TOL2)
    {
        if (str_canport_recover[0].cL1ToL2 == L1TOL2)
        {
        	Debug_Printf(PRINT_LEVEL_LOG,"enter slow .\r\n");
            timervalue[0] = L2RECOVER;
        }
        else
        {

        }
    }
    else
    {

    }
}

//static volatile signed char can_busoff_flag[3] = { 0, 0, 0};
/*************************************************************************
 * function:    can_busoff_manage_jl
 * description:
 * param:       (uint8_t) port
 * param:       (uint8_t) state
 * return:      (void)
*************************************************************************/
extern TimerHandle_t timer2;
void can_busoff_manage_jl(uint8_t port, uint8_t state)
{
    if (STATE_BUSOFF == state)
    {
        if (1 != can_busoff_flag[port])
        {
            #if 1
            stopCanSend(STATE_BUSOFF);
            #endif
            Debug_Printf(PRINT_LEVEL_LOG,"can is in BUSOFF\r\n");
            can_busoff_flag[port] = 1;
            timervalue[port] = L1RECOVER;
        }
/**
        can设备初始化。
        can_init(port, can_baud.baud[port]);
**/
        count_busoff_port[port]++;

    }
    else if(STATE_SEND == state)
    {
        if (can_busoff_flag[port] == 1)
        {
            can_busoff_flag[port] = 0;
            timervalue[port] = 0;
            #if 1
            Debug_Printf(PRINT_LEVEL_LOG,"can exit BUSOFF\r\n");
            startCanSend(STATE_BUSOFF);
            #endif

            count_busoff_port[port] = 0;
            str_canport_recover[port].cL1ToL2 = 0;

        }
    }
}

/****
return , 0:不处于can busoff，1：处于can busoff, 2 fail

****/
char get_can_busoff_flag(int port)
{
    if (port >= CFG_CANIO_MAX_PORT)
    {
        return 2;
    }
    return can_busoff_flag[port];
}

