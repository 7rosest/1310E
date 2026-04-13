/*
 * ble_protocol.h
 *
 *  Created on: 2024年11月12日
 *      Author: Administrator
 */

#ifndef APP_BLUETOOTH_BLE_PROTOCOL_H_
#define APP_BLUETOOTH_BLE_PROTOCOL_H_

#include "../midware/ble/ble.h"

#include <stdio.h>
#include <stdint.h>
#include "timers.h"
#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include "global.h"
#include "ringbuffer_ex.h"
#include "../midware/flash/flash.h"
#include "global.h"
#include "../midware/pm/power.h"
#include "semphr.h"
#include "../midware/fatfs/ff.h"
#include "../stcm/mux_public.h"
#include "../midware/exflash/exflash.h"

typedef struct BLE_protocol
{
    //帧头
    uint8_t  start;  //启动内容 0x68
    uint32_t len;     //数据帧总长度： 帧头 +  数据 + 帧尾, 即整帧长度
    uint8_t  cmd;

    uint8_t  data[190];

    //帧尾
    uint32_t crc32;
    uint8_t  end;
}BLE_protocol_t;

typedef struct packet_format
{
    uint8_t  cmd;
    uint16_t len;     //数据帧总长度： opcode +  length + data, 即整帧长度 data根据length变化
    uint8_t  data[64];
}Packet_format_t;



typedef struct LOG_querry_response
{
	union{
		struct{
			uint32_t log_size;    //日志文件大小
			uint32_t log_bagnum;  //包总数
			uint16_t bag_len;     //分包长度
			uint8_t  MD5[32];     //MD5 （待定）
                        uint8_t filepath[20];
		};
		uint8_t log[62];
	};
}LOG_querry_response_t;

typedef struct LOG_transmit
{
	union{
		struct{
			uint32_t num;          //分包号
			uint8_t len;          //分包长度
			uint8_t  data[128];     //分包数据
		};
		uint8_t log_data[133];
	};
}LOG_transmit_t;


typedef struct BLE_OTA_REQUEST
{
    uint8_t  type;  //设备码
    uint8_t ver[4];     //版本
    uint32_t size;      //升级文件总大小
    uint32_t  len;       //每包长度
    uint32_t bagnum;    //包数
}BLE_ota_request_t;
extern FIL         fp;
uint32_t getIntBy4Bytes(uint8_t *bytes);
unsigned short GetCRC16(unsigned char *puchMsg, unsigned short usDataLen);

extern int  at_log;
void spp_protocol_send(uint8_t *data, uint8_t len);
extern void ble_protocol_send1(uint8_t *data, uint8_t len);
extern uint8_t app_test_mode_switch;//默认测试模式关闭
extern uint8_t bt_up1_flag;
extern uint8_t rcv_cfun;
extern uint8_t rcv_cfun0;
void Ble_update(void);
void bt_uart_ota(uint32_t size);
extern uint8_t APP_cmgs_flag;
extern void rcv_cmgs_reset();
extern uint8_t into_up1_flag;
extern uint8_t OB_state ;
extern uint8_t UP_state ;
extern uint8_t L1_flag ;
extern uint8_t callstate;
extern void sms_reg_handle(void );
extern void tt_ota_start();
extern void bt_dic_handle();
extern uint64_t bt_act_time;
extern uint8_t is_spp_con;
extern uint8_t mcu_recv;
extern uint8_t rcv_cfun1;
extern bool BatUpFlag;
extern unsigned char can_KL15_state_check(void);
extern void off_sleep_fwdg();
extern void all_pow_close();
extern void MyDLCUihFrameSendApp(void);
extern void POWER_close_mode();
extern uint8_t gReturnEcallToApp;
extern uint8_t app_test_mode_switch;//默认测试模式关闭
extern volatile uint8_t is_carbt_connected;//当前是否车机在连
extern void HTDM1310_CFUN(uint8_t val);
extern uint8_t StayInBattery;
extern bool sys_reset_flag;
#endif /* APP_BLUETOOTH_BLE_PROTOCOL_H_ */
