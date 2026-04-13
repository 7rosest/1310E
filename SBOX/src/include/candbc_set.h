#ifndef CANDBC_H_
#define CANDBC_H_

#include <stdint.h>
#include "global.h"
#include "../app/tboxcan/can_mgr.h"

int32_t Set_SBox_CANID_0x5AB(void);
int32_t Set_SBox_CANID_0x548(void);
int32_t Set_SBox_CANID_Test(void);
int32_t Send_SBox_CANID_0x547(void);
int32_t Set_SBox_CANID_0x545(uint8_t msdstate, ECALL_STATE_t ecallstate);
void req_ivi_bt_connect();
void Send_SBox_CANID_0x54E_MAC(uint8_t mode);
void Send_SBox_CANID_0x54E_VIN(uint8_t mode);
void UpdateSboxStatus(SBOX_ST st, short val);
short GetSboxStatus(SBOX_ST st);
int update_current_dbcdata(rawcan_t arg1);

extern uint8_t EcallDefaultNum_CAN_REAL[11];
extern uint8_t MsdInfoEcallPhone_CNA_REAL[11];
extern uint8_t PlatformNum_CAN_REAL[20];
extern void get_IccMac();

#endif // !CANDBC_H_
