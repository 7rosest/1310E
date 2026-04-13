#ifndef __CAN_NM_AUTOSAR_H__
#define __CAN_NM_AUTOSAR_H__

//#include "can.h"
#include "../include/global.h"
#include "../midware/can/can.h"
#include "can_mgr.h"
#include <stdint.h>
#include <stdio.h>

#include <stdlib.h>

#define T_NM_ImmediateCycleTime (20) // 快速发送PDU周期      √
#define T_NM_MessageCycle (1000)  // 正常发送PDU周期          √

#define N_ImmediateNM_TIMES  (11) // 快速发送PDU周期计数  √
#define T_REPEAT_MESSAGE   (3000 + 300)    //(1500)                √
#define T_WAIT_BUS_SLEEP   (1250)                          //√
#define T_NM_TIMEOUT       (2500 + 250)    //(3000)                √

#define T_WAIT_DIAG_REQ    (6000)    // uds定时器，5S

typedef enum
{
    NM_WAKEUP_PASSIVE                = 0,
    NM_WAKEUP_ACTIVE                 = 1,
} NM_ACTIVE_WAKEUP_BIT;
/*定义总线状态*/
/*其中，repeat msg状态分为NORMA和immediate两种情况*/
typedef enum
{
    NM_MODE_NONE                           = (0),      /*表示没有进入NM(网络管理)时的状态*/
    NM_MODE_BUS_SLEEP                = (1 << 0),   //1
    NM_MODE_PRE_SLEEP                = (1 << 1),   //2
    NM_MODE_REPEAT_MSG               = (1 << 2),   //4
    NM_MODE_REPEAT_MSG_IMMEDIATE     = (1 << 3),   //8
    NM_MODE_NORMAL                   = (1 << 4),   //16
    NM_MODE_READY_SLEEP              = (1 << 5),   //32

} NM_MODE;

#define CAN_PORT_MAX    (1)
#define MAX_PORT      (1)

#define STAT_NORMAL         0x00  
#define STAT_SILENT         0x01  //只收不发
#define STAT_BUSOFF         0x02

#define SILENT(_p)          (__send_stat[_p] & STAT_SILENT)   //判断是否静默，true-->1
#define BUSOFF(_p)          (__send_stat[_p] & STAT_BUSOFF)
#define SET_STAT(_p, _s)    do {__send_stat[_p] |= (_s);} while (0)
#define CLR_STAT(_p, _s)    do {__send_stat[_p] &= ~(_s);} while (0)
#define GET_STAT(_p)        (__send_stat[_p])

#define CHECK_NM_CAN_IF_SEND_OK_SRART()  if(((GET_STAT(0) == STAT_NORMAL) && get_can_nm_autosar_state_nm_state() != 1 ) && (can_is_ok == true )){
#define CHECK_NM_CAN_IF_SEND_OK_END()    };

#define    WAKEUP_SRC_DEFAULT                0
#define    WAKEUP_SRC_ON                    (1<<0)
#define    WAKEUP_SRC_VIRTUAL               (1<<1)
#define    WAKEUP_SRC_ACC                   (1<<2)

#define    NM_WAKEUP_SRC_DEFAULT                0
#define    NM_WAKEUP_SRC_WakedUpByNetwork      (0x1)
#define    NM_WAKEUP_SRC_ON                    (0x2)
#define    NM_WAKEUP_SRC_4G_5g                 (0x3)
#define    NM_WAKEUP_SRC_BLE                   (0x4)
#define    NM_WAKEUP_SRC_ACC                   (0x5)


typedef enum
{
    NM_SWITCH_DEFAULT                = 0,
    NM_SWITCH_RM_FROM_SLEEP         =(1 << 0),
    NM_SWITCH_RM_FROM_PRESLEEP      =(1 << 1),
    NM_SWITCH_NORMAL_FROM_RM        =(1 << 2),
    NM_SWITCH_NORMAL_FROM_READYSLEEP     =(1 << 3),
    NM_SWITCH_RM_FROM_READYSLEEP    =(1 << 4),
    NM_SWITCH_RM_FROM_NORMAL        =(1 << 5),
} NM_SWITCH_MODE;


typedef struct
{   
    union
    {
        unsigned char data[8];    
        
        struct
        {
            struct
            {
                unsigned char ecu_add  : 8;  

            }byte0;
            struct
            {
                union
                {
                    unsigned char control_vct : 8;
                    struct
                    {
                        unsigned char repeat_msg_req  : 1;  //0:no req;1:req
                        unsigned char reservedbit1_3 : 3;
                        unsigned char active_wakeup : 1;    //Active Wakeup Bit
                        unsigned char reservedbit5_7  : 3;
                    };
                };
                
            }byte1;
            struct
            {
//                unsigned char wakeup_reason;
            	union {
            		unsigned char wakeup_reason : 8;

            		struct
					{
                        unsigned char wakeup_reason_kl15  : 1;  //0:no req;1:req
                        unsigned char wakeup_reason_nm : 1;
                        unsigned char wakeup_reason_bt : 1;    //Active Wakeup Bit
                        unsigned char reservedbit3 : 1;
                        unsigned char wakeup_reason_acc  : 1;
                        unsigned char reservedbit4_7  : 3;
					};
            	};
                /*
                  0x00:Default
                  0x01:KL15//NM PDU Received
                  0x02:NM PDU Received
                  0x03:BLE
                */
            }byte2;
            struct
            {
                unsigned char network_management_state  : 1;    //it's only used for test
                /*
                  0x0:Repeat Message State
                  0x1:Normal Operation State
                */
                unsigned char reservedbit1_7  : 7;
            }byte3;
            struct
            {
                unsigned char reservedbit1 : 1;
                unsigned char kl_15 : 1;
                unsigned char rf_signal : 1;
                unsigned char reservedbit3_5 : 3;
                unsigned char diag_server_in_progress : 1;
                unsigned char reservedbit7 : 1;
            }byte4;
            struct
            {
//                unsigned char poweron : 1;
//                unsigned char reservedbit1 : 1;
//                unsigned char diag : 1;
            	union{
            		unsigned char awakeup_reason : 8;

            		struct
					{
                  	  unsigned char awakeup_source_kl15 : 1;
                  	  unsigned char awakeup_source_nm : 1;
                  	  unsigned char awakeup_source_diag : 1;
                  	  unsigned char awakeup_source_bt : 1;
                  	  unsigned char reservedbit4  : 1;
                  	  unsigned char awakeup_source_acc : 1;
                  	  unsigned char reservedbit6_7  : 2;
					};
            	};
            }byte5;
            struct
            {
                unsigned char reservedbit0_7 : 7;
            }byte6;
            struct
            {
                unsigned char reservedbit0_7 : 7;
            }byte7;
        };
    };
} can_nm_pdu_t;


typedef struct
{
    unsigned  nm_timer;   //用于记录网络管理的定时器
    unsigned  repeat_timer;  //用于记录重复消息的定时器
    unsigned  uds_timer;  //用于记录 UDS (Unified Diagnostic Service) 的定时器
    unsigned  waitbussleep_timer;  //用于记录等待总线休眠的定时器
} can_nm_timer_t;

typedef struct
{
    unsigned  timeout;  //用于记录 CAN 网络管理的传输超时时间
    unsigned char  enble;  //用于表示是否启用了 CAN 网络管理的传输功能
    unsigned char  cnt;  //用于记录 CAN 网络管理的传输计数
} can_nm_pdu_tx_t;


typedef struct
{
    unsigned int  base_id;
//    unsigned char  local_id;
    unsigned int  max_id;
    unsigned int  min_id;

} can_nm_cfg_t;

typedef struct
{
    unsigned char  nm_state;   //当前 NM 模块的状态
    unsigned char  last_nm_state;  //上一个 NM 模块的状态
    unsigned char  nm_state_switch;  //NM 模块状态切换的标志位
    unsigned int   wakeup_source;       // 唤醒原因
    unsigned int   remainwakeup_source;  // 保持唤醒原因
    unsigned char  AWB;
    unsigned int   local_wakeup_source;  //本地唤醒原因
    union
    {
        unsigned short word;    
        struct
        {
//            unsigned short can_port_state : 1;
            unsigned short comm_volt_state : 1;  //用于表示通信电压状态
            unsigned short can_rx_err : 1;  //用于表示CAN接收错误
            unsigned short rx_nm_pdus_flag : 1;  //用于表示接收到网络管理PDU的标志
            unsigned short rx_rmb_flag : 1;  //用于表示接收到RMB（保留消息盒）的标志
            unsigned short request_nm_repeat_msg_flag: 1;  //用于表示请求网络管理重复消息的标志
            unsigned short rx_uds_flag: 1;  //用于表示接收到UDS消息的标志
            unsigned short during_uds_flag: 1;  //用于表示正在进行UDS通信的标志
            unsigned short immediate_msg_flag: 1;  //用于表示立即发送消息的标志
        };
    };
} can_nm_state_t;


typedef struct
{
    can_nm_cfg_t cfg;
    can_nm_state_t state;
    can_nm_timer_t timer;
    can_nm_pdu_tx_t pdu_tx;
} can_nm_autosar_t;


extern can_nm_autosar_t can_nm_autosar;
extern uint8_t skip_last_frame;
extern char unsigned __send_stat[MAX_PORT];
extern int recv_nm_time;
extern uint8_t StayInBattery;
extern bool DiagFlag;
extern uint32_t UDS_GetCANTxStatus(void);
extern uint8_t g_NMTxFlag, g_APPTxFlag;

int nm_can_state_get(unsigned port);
int cantx_status(unsigned port);
char get_can_busoff_flag(int port);
void can_rxer_autosar(rawcan_t *candata);
uint8_t get_can_nm_autosar_state_nm_state();
int can_D_stop(unsigned char port);
int can_D_Init(unsigned char port);
void cantx_silent(unsigned port, int silent);
unsigned int time_msec( void );
int time_leftms(unsigned time);
int nm_can_state_get(unsigned port);
unsigned char ACC_wakeup_state_check(void);

#endif
