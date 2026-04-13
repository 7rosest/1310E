#include "global.h"
#include "candbc_set.h"
#include "can_mgr.h"
#include "../app/update/uds_diag.h"
#include "SBOX_V2.2_20250220.h"
#include "semphr.h"
#include "../midware/adc/adc.h"
#include "../midware/flash/flash.h"
#include "../midware/can/can.h"
#include "../midware/cfg/cfg_api.h"
#include "../midware/cfg/cfg_para.h"
#include "../include/at.h"

extern xQueueHandle can_que_to_bus;
extern AT_INFO_T at_info;

int32_t Set_SBox_CANID_0x5AB(void)
{
	if(Get_BAT_status() == BAK_OPEN)
		UpdateSboxStatus(SBOX_ST_BAT, 2);
	else if(Get_BAT_status() == BAK_NORMAL)
		UpdateSboxStatus(SBOX_ST_BAT, 0);
	else if(Get_BAT_status() == BAK_SHORT)
		UpdateSboxStatus(SBOX_ST_BAT, 1);

	if(check_gps_ant() == GNSS_ANT_STATUS_OPEN)
		UpdateSboxStatus(SBOX_ST_GPSANT, 2);
	else if(check_gps_ant() == GNSS_ANT_STATUS_OK)
		UpdateSboxStatus(SBOX_ST_GPSANT, 0);
	else if(check_gps_ant() == GNSS_ANT_STATUS_SHORT)
		UpdateSboxStatus(SBOX_ST_GPSANT, 1);

	if(check_TT_ant() == TT_ANT_STATUS_OPEN)
		UpdateSboxStatus(SBOX_ST_TTANT, 2);
	else if(check_TT_ant() == TT_ANT_STATUS_OK)
		UpdateSboxStatus(SBOX_ST_TTANT, 0);
	else if(check_TT_ant() == TT_ANT_STATUS_SHORT)
		UpdateSboxStatus(SBOX_ST_TTANT, 1);

	if(at_info.op_mode == 1)
	{
		UpdateSboxStatus(SBOX_ST_TTNETWORK, 4);
	}
	else if((at_info.cfun == 1) && (3 != GetSboxStatus(SBOX_ST_TTNETWORK))
					  && (4 != GetSboxStatus(SBOX_ST_TTNETWORK)))
	{
		UpdateSboxStatus(SBOX_ST_TTNETWORK, 2);
	}
	else if(((at_info.op_mode == 0) || (at_info.op_mode == 2)) && (at_info.cfun == 0))
	{
		  UpdateSboxStatus(SBOX_ST_TTNETWORK, 1);
	}

	set_can_signal(SIGID_SBOX_GNSS_ANT_State, 0, GetSboxStatus(SBOX_ST_GPSANT));
	set_can_signal(SIGID_SBOX_SIM_State, 0, GetSboxStatus(SBOX_ST_SIM));
	set_can_signal(SIGID_SBOX_BT_State, 0, GetSboxStatus(SBOX_ST_BTMODULE));
	set_can_signal(SIGID_SBOX_TT_State, 0, GetSboxStatus(SBOX_ST_TTMODULE));
	set_can_signal(SIGID_SBOX_TT_ANT_State, 0, GetSboxStatus(SBOX_ST_TTANT));
	set_can_signal(SIGID_SBOX_BatterState, 0, GetSboxStatus(SBOX_ST_BAT));
	set_can_signal(SIGID_SBOX_PowerState, 0, GetSboxStatus(SBOX_ST_VIN));
	set_can_signal(SIGID_SBOX_SimActivation, 0, PamBuffer.SinReg );
	set_can_signal(SIGID_SBOX_TspActivation, 0,  PamBuffer.TspReg);
	set_can_signal(SIGID_SBOX_SatelliteStatus, 0, GetSboxStatus(SBOX_ST_TTNETWORK));
	set_can_signal(SIGID_SBOX_BtConState, 0, GetSboxStatus(SBOX_ST_BTCONNECT));
	set_can_signal(SIGID_SBOX_SelfCheck, 0, GetSboxStatus(SBOX_ST_WORK));
	set_can_signal(SIGID_SBOX_SatelliteSignalValue, 0, GetSboxStatus(SBOX_ST_TTSIGNAL));
	set_can_signal(SIGID_SBOX_BatTemp, 0, GetSboxStatus(SBOX_ST_BATTEMP));
	set_can_signal(SIGID_SBOX_TimeSpentOnline, 0, GetSboxStatus(SBOX_ST_TTREGTIME));
	set_can_signal(SIGID_SBOX_RunTime, 0, GetSboxStatus(SBOX_ST_RUNTIME));
	set_can_signal(SIGID_SBOX_EcallState, 0, GetSboxStatus(SBOX_ST_ECALL));

    return 0;
}

/*
 * 请求车机连接SBOX蓝牙，用于触发被动ECALL
 */
extern char get_can_busoff_flag(int port);
extern int nm_can_state_get(unsigned port);
extern uint8_t g_APPTxFlag;
extern bool   can_is_ok;
void req_ivi_bt_connect()
{
	static int i = 0;
	if(!get_can_busoff_flag(0) && nm_can_state_get(0) && (g_APPTxFlag) && (can_is_ok == true))
	{
		i++;
		if(((i % 30) == 0 || (i % 30) == 1 || (i % 30) == 2) && i != 0)   //100ms 30
		{
				extern void ConverStrToHex(const char *src, unsigned char *dest);

				unsigned int length = 20;
				uint8_t tmp_mac[20] = {0x00};
				uint8_t real_mac[11] = {0x00};

				cfg_get_para(CFG_ITEM_MAC, tmp_mac, &length);

				ConverStrToHex(tmp_mac, real_mac);

				if((i % 30) == 1)
				{
					set_can_signal(0, SIGNAME_SBOX_ICC_MACReq,0);
				}
				else
				{
					set_can_signal(0, SIGNAME_SBOX_ICC_MACReq,1);
				}
				set_can_signal(0, SIGNAME_SBOX_MAC_Req0,real_mac[0]);
				set_can_signal(0, SIGNAME_SBOX_MAC_Req1,real_mac[1]);
				set_can_signal(0, SIGNAME_SBOX_MAC_Req2,real_mac[2]);
				set_can_signal(0, SIGNAME_SBOX_MAC_Req3,real_mac[3]);
				set_can_signal(0, SIGNAME_SBOX_MAC_Req4,real_mac[4]);
				set_can_signal(0, SIGNAME_SBOX_MAC_Req5,real_mac[5]);

				uint8_t data[64] = {0};
				uint8_t dlc = 32;
				if(pack_message(0x549, data, &dlc) < 0)
				{
					Debug_Printf(PRINT_LEVEL_LOG, "pack can message failed, can id is 0x549\r\n");
				}
				else
				{
				  CAN_dbc_data_t cansenddata = {0};
				  cansenddata.len = dlc;
				  cansenddata.isCANFDFrame = 1;
				  cansenddata.id = 0x549;
				  memcpy(cansenddata.data, data, dlc);
			//	  cansenddata.data[0] = 0x01;
				  xQueueSend(can_que_to_bus, &cansenddata, 1);
				}
		}
	}
}

//extern AUTO_ECALL_STATE_t ecallState;
int32_t Set_SBox_CANID_0x545(uint8_t msdstate, ECALL_STATE_t ecall)
{
    set_can_signal(SIGID_SBOX_MSD_Res, 0, msdstate);
    set_can_signal(SIGID_SBOX_Ecallphonenub_Res, 0, ecall);

    uint8_t data[64] = {0};
	uint8_t dlc = 32;
	if(pack_message(0x545, data, &dlc) < 0)
	{
		Debug_Printf(PRINT_LEVEL_LOG, "pack can message failed, can id is 0x545\r\n");
	}
	else
	{
		CAN_dbc_data_t cansenddata = {0};
		cansenddata.len = dlc;
		cansenddata.isCANFDFrame = 1;
		cansenddata.id = 0x545;
		memcpy(cansenddata.data, data, dlc);
		xQueueSend(can_que_to_bus, &cansenddata, 1);
	}
}

int32_t Set_SBox_CANID_Test(void)
{
	extern void ConverStrToHex(const char *src, unsigned char *dest);

    unsigned int length = 20;
    uint8_t tmp_mac[20] = {0x00};
    uint8_t real_mac[11] = {0x00};


    cfg_get_para(CFG_ITEM_MAC, tmp_mac, &length);

    ConverStrToHex(tmp_mac, real_mac);

    set_can_signal(0, SIGNAME_SBOX_ICC_MACReq,1);
    set_can_signal(0, SIGNAME_SBOX_MAC_Req0,real_mac[0]);
    set_can_signal(0, SIGNAME_SBOX_MAC_Req1,real_mac[1]);
    set_can_signal(0, SIGNAME_SBOX_MAC_Req2,real_mac[2]);
    set_can_signal(0, SIGNAME_SBOX_MAC_Req3,real_mac[3]);
    set_can_signal(0, SIGNAME_SBOX_MAC_Req4,real_mac[4]);
    set_can_signal(0, SIGNAME_SBOX_MAC_Req5,real_mac[5]);
}

int32_t Set_SBox_CANID_0x548(void)
{
	uint8_t i = 0;
		uint8_t cnt = 0;

		set_can_signal(SIGID_SBOX_TotalFaultNum, 0, uds_diag_get_cfm_dtc_num()/*uds_diag_get_uncfm_dtc_num()*/);
		set_can_signal(SIGID_SBOX_FrameIndex, 0, 1);
		set_can_signal(SIGID_SBOX_SupplierNum, 0, 0);

	    for (i = 0; i < DIAG_ITEM_NUM; i++)
	    {
	//    	uint8_t tmp = uds_diag_is_cfm_dtc_valid(i);
	//    	Debug_Printf(PRINT_LEVEL_LOG,"tmp[%d] = %d\r\n", i, tmp);
	    	set_can_signal(SIGID_SBOX_FaultNum1 + i, 0, 0x00);

	        if (uds_diag_is_cfm_dtc_valid(i)/*uds_diag_is_uncfm_dtc_valid(i)*/)
	        {
	        	switch(i)
	        	{
	        	case 0:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x01);
	        		break;
	        	case 1:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x02);
	        		break;
	        	case 2:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x03);
	        		break;
	        	case 3:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x04);
	        		break;
	        	case 4:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x05);
	        		break;
	        	case 5:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x06);
	        		break;
	        	case 6:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x07);
	        		break;
	        	case 7:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x08);
	        		break;
	        	case 8:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x09);
	        		break;
	        	case 9:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x0A);
	        		break;
	        	case 10:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x0B);
	        		break;
	        	case 11:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x0C);
	        		break;
	        	case 12:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x0D);
	        		break;
	        	case 13:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x0F);
	        		break;
	        	case 14:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x10);
	        		break;
	        	case 15:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x11);
	        		break;
	        	case 16:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x12);
	        		break;
	        	case 17:
	        		set_can_signal(SIGID_SBOX_FaultNum1 + cnt, 0, 0x13);
	        		break;

	        	default:break;
	        	}

	        	cnt++;
	        }
	    }

	    return 0;
}

int32_t Set_SBox_CANID_TEST(void)
{
	set_can_signal(0, SIGID_SBOX_Vin16, 0xff);

    return 0;
}

int32_t Send_SBox_CANID_0x547(void)
{
	set_can_signal(SIGID_SBOX_SetMsgTotal, 0, PamBuffer.msg_state.MsgTotal);
	set_can_signal(SIGID_SBOX_SetMSDTotal, 0, PamBuffer.msg_state.MSDTotal);
	set_can_signal(SIGID_SBOX_SetCallTimeThreshold, 0, PamBuffer.msg_state.CallTimeThreshold);
	set_can_signal(SIGID_SBOX_SetTodayCallTimeThreshold, 0, PamBuffer.msg_state.TodayCallTimeThreshold);
	set_can_signal(SIGID_SBOX_SetCurretnCallTime, 0, PamBuffer.msg_state.CurretnCallTime);
	set_can_signal(SIGID_SBOX_SetCurretnMsgThreshold, 0, PamBuffer.msg_state.CurretnMsgThreshold);
	set_can_signal(SIGID_SBOX_SetMsgTotalThreshold, 0, PamBuffer.msg_state.MsgTotalThreshold);
	set_can_signal(SIGID_SBOX_SetMsdThreshold, 0, PamBuffer.msg_state.MsdThreshold);
	set_can_signal(SIGID_SBOX_SetCurrenMsdCnt, 0, PamBuffer.msg_state.CurrenMsdCnt);
	set_can_signal(SIGID_SBOX_SetCustomMsgThreshold, 0, PamBuffer.msg_state.CustomMsgThreshold);
	set_can_signal(SIGID_SBOX_SetCurrentCustomMsgCnt, 0, PamBuffer.msg_state.CurrentCustomMsgCnt);

	uint8_t data[64] = {0};
	uint8_t dlc = 32;
	if(pack_message(0x547, data, &dlc) < 0)
	{
		Debug_Printf(PRINT_LEVEL_LOG, "pack can message failed, can id is 0x547\r\n");
	}
	else
	{
	  CAN_dbc_data_t cansenddata = {0};
	  cansenddata.len = dlc;
	  cansenddata.isCANFDFrame = 1;
	  cansenddata.id = 0x547;
	  memcpy(cansenddata.data, data, dlc);
//	  cansenddata.data[0] = 0x01;
	  xQueueSend(can_que_to_bus, &cansenddata, 1);
	}
}

void Send_SBox_CANID_0x54E_MAC(uint8_t mode)
{
	if(mode == 1)
	{
	    unsigned int length = 20;
		uint8_t tmp_mac[20] = {0x00};
		uint8_t real_mac[11] = {0x00};

		cfg_get_para(CFG_ITEM_MAC, tmp_mac, &length);

		extern void ConverStrToHex(const char *src, unsigned char *dest);
		ConverStrToHex(tmp_mac, real_mac);

		set_can_signal(SIGID_SBOX_Mac_Res0, 0, real_mac[0]);
		set_can_signal(SIGID_SBOX_Mac_Res1, 0, real_mac[1]);
		set_can_signal(SIGID_SBOX_Mac_Res2, 0, real_mac[2]);
		set_can_signal(SIGID_SBOX_Mac_Res3, 0, real_mac[3]);
		set_can_signal(SIGID_SBOX_Mac_Res4, 0, real_mac[4]);
		set_can_signal(SIGID_SBOX_Mac_Res5, 0, real_mac[5]);
	}
	else if(mode == 0)
	{
		set_can_signal(SIGID_SBOX_Mac_Res0, 0, 0);
		set_can_signal(SIGID_SBOX_Mac_Res1, 0, 0);
		set_can_signal(SIGID_SBOX_Mac_Res2, 0, 0);
		set_can_signal(SIGID_SBOX_Mac_Res3, 0, 0);
		set_can_signal(SIGID_SBOX_Mac_Res4, 0, 0);
		set_can_signal(SIGID_SBOX_Mac_Res5, 0, 0);
	}
}

void Send_SBox_CANID_0x54E_VIN(uint8_t mode)
{
	if(mode == 1)
	{
	    unsigned int tmp_len = 17;
	    uint8_t tmp_vin[18] = {0};
	    cfg_get_para(CFG_ITEM_VIN, tmp_vin, &tmp_len);

	    unsigned int length = 25;
	    uint8_t tmp_iccid[25] = {0};
	    cfg_get_para(CFG_ITEM_ICCID, tmp_iccid, &length);

		set_can_signal(SIGID_SBOX_ICCId_Res0, 0, tmp_iccid[0] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res1, 0, tmp_iccid[1] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res2, 0, tmp_iccid[2] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res3, 0, tmp_iccid[3] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res4, 0, tmp_iccid[4] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res5, 0, tmp_iccid[5] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res6, 0, tmp_iccid[6] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res7, 0, tmp_iccid[7] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res8, 0, tmp_iccid[8] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res9, 0, tmp_iccid[9] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res10, 0, tmp_iccid[10] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res11, 0, tmp_iccid[11] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res12, 0, tmp_iccid[12] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res13, 0, tmp_iccid[13] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res14, 0, tmp_iccid[14] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res15, 0, tmp_iccid[15] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res16, 0, tmp_iccid[16] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res17, 0, tmp_iccid[17] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res18, 0, tmp_iccid[18] - 0x30);
		set_can_signal(SIGID_SBOX_ICCId_Res19, 0, tmp_iccid[19] - 0x30);

		set_can_signal(SIGID_SBOX_Vin0, 0, tmp_vin[0]);
		set_can_signal(SIGID_SBOX_Vin1, 0, tmp_vin[1]);
		set_can_signal(SIGID_SBOX_Vin2, 0, tmp_vin[2]);
		set_can_signal(SIGID_SBOX_Vin3, 0, tmp_vin[3]);
		set_can_signal(SIGID_SBOX_Vin4, 0, tmp_vin[4]);
		set_can_signal(SIGID_SBOX_Vin5, 0, tmp_vin[5]);
		set_can_signal(SIGID_SBOX_Vin6, 0, tmp_vin[6]);
		set_can_signal(SIGID_SBOX_Vin7, 0, tmp_vin[7]);
		set_can_signal(SIGID_SBOX_Vin8, 0, tmp_vin[8]);
		set_can_signal(SIGID_SBOX_Vin9, 0, tmp_vin[9]);
		set_can_signal(SIGID_SBOX_Vin10, 0, tmp_vin[10]);
		set_can_signal(SIGID_SBOX_Vin11, 0, tmp_vin[11]);
		set_can_signal(SIGID_SBOX_Vin12, 0, tmp_vin[12]);
		set_can_signal(SIGID_SBOX_Vin13, 0, tmp_vin[13]);
		set_can_signal(SIGID_SBOX_Vin14, 0, tmp_vin[14]);
		set_can_signal(SIGID_SBOX_Vin15, 0, tmp_vin[15]);
		set_can_signal(SIGID_SBOX_Vin16, 0, tmp_vin[16]);
	}
	else if(mode == 0)
	{
		set_can_signal(SIGID_SBOX_ICCId_Res0, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res1, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res2, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res3, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res4, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res5, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res6, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res7, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res8, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res9, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res10, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res11, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res12, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res13, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res14, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res15, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res16, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res17, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res18, 0, 0);
		set_can_signal(SIGID_SBOX_ICCId_Res19, 0, 0);

		set_can_signal(SIGID_SBOX_Vin0, 0, 0);
		set_can_signal(SIGID_SBOX_Vin1, 0, 0);
		set_can_signal(SIGID_SBOX_Vin2, 0, 0);
		set_can_signal(SIGID_SBOX_Vin3, 0, 0);
		set_can_signal(SIGID_SBOX_Vin4, 0, 0);
		set_can_signal(SIGID_SBOX_Vin5, 0, 0);
		set_can_signal(SIGID_SBOX_Vin6, 0, 0);
		set_can_signal(SIGID_SBOX_Vin7, 0, 0);
		set_can_signal(SIGID_SBOX_Vin8, 0, 0);
		set_can_signal(SIGID_SBOX_Vin9, 0, 0);
		set_can_signal(SIGID_SBOX_Vin10, 0, 0);
		set_can_signal(SIGID_SBOX_Vin11, 0, 0);
		set_can_signal(SIGID_SBOX_Vin12, 0, 0);
		set_can_signal(SIGID_SBOX_Vin13, 0, 0);
		set_can_signal(SIGID_SBOX_Vin14, 0, 0);
		set_can_signal(SIGID_SBOX_Vin15, 0, 0);
		set_can_signal(SIGID_SBOX_Vin16, 0, 0);
	}

	uint8_t data[64] = {0};
	uint8_t dlc = 64;
	if(pack_message(0x54E, data, &dlc) < 0)
	{
		Debug_Printf(PRINT_LEVEL_LOG, "pack can message failed, can id is 0x547\r\n");
	}
	else
	{
	  CAN_dbc_data_t cansenddata = {0};
	  cansenddata.len = dlc;
	  cansenddata.isCANFDFrame = 1;
	  cansenddata.id = 0x54E;
	  memcpy(cansenddata.data, data, dlc);
//	  cansenddata.data[0] = 0x01;
	  xQueueSend(can_que_to_bus, &cansenddata, 1);
	}
}

/*****************************************************************************
 *Function   :update_current_dbcdata
 *Description:根据canid，将对应的信号值解析成所需要的数据
 *Notes      :
 * @param[in]           rawcan_t 类型的参
                        uint32_t msid;
                        uint32_t size;
                        uint32_t time;
                        uint8_t  data[64];
 * @return              none
 *****************************************************************************/
extern DBC_DATA dbcdata;
uint8_t EcallDefaultNum_CAN_REAL[11] = {0x00};
uint8_t MsdInfoEcallPhone_CNA_REAL[11] = {0x00};
uint8_t PlatformNum_CAN_REAL[20] = {0x00};
int update_current_dbcdata(rawcan_t arg1)  
{       
    rawcan_t tmp;
    tmp = arg1;
    int mix = 0, max = 0; 
    static can_signal_struct data;
    
    switch(tmp.msid)
    {
    case 0x509:
      {
         mix = SIGID_ICC_BtConFlag;
         max = SIGID_ICC_BtConFlag;
         break;
      }
    case 0x54a:
      {
         mix = SIGID_ICC_SetMsgTotal;
         max = SIGID_ICC_SetCurrentCustomMsgCnt;
         break;
      }
    case 0x54c:
      {
         mix = SIGID_ICC_flag;
         max = SIGID_ICC_Mac_Flag;
         break;
      }
    case 0x4b4:
      {
         mix = SIGID_VCU_1_G_PRNDGearAct;
         max = SIGID_VCU_1_G_PRNDGearAct;
         break;
      }
    case 0x508:
      {
         mix = SIGID_CurrentTimeYear;
         max = SIGID_CurrentTimeSecond;
         break;
      }
    case 0x48a:
      {
         mix = SIGID_VehicleSpeedVSOSig;
         max = SIGID_VehicleSpeedVSOSigValidData;
         break;
      }
    case 0x021:
      {
         mix = SIGID_ACU_3_CrashOutputSts;
         max = SIGID_ACU_3_CrashOutputSts;
         break;
      }
    case 0x543:
      {
         mix = SIGID_TBOX_EcallnumValidFlag;
         max = SIGID_TBOX_Ecallphonenub11;
         break;
      }
    case 0x592:
      {
         mix = SIGID_TBOX_GPS_valid_flag;
         max = SIGID_TBOX_Sim_phonenub11;
         break;
      }

    default:
      {
    	  return 0;
      }
    }
    
    for ( ; mix <= max; mix++)
    {
        memset(&data, 0, sizeof(can_signal_struct));
        get_can_signal(mix, NULL, &data);  
        
        switch(data.sigid)
        {
			case SIGID_ICC_BtConFlag: dbcdata.BtConnect = (uint8_t)data.value;break;
			case SIGID_ICC_SetMsgTotal: dbcdata.MsgConfig.MsgTotal = (uint32_t)data.value;break;
			case SIGID_ICC_SetMSDTotal: dbcdata.MsgConfig.MSDTotal = (uint32_t)data.value;break;
			case SIGID_ICC_SetCallTimeThreshold: dbcdata.MsgConfig.CallTimeThreshold = (uint32_t)data.value;break;
			case SIGID_ICC_SetTodayCallTimeThreshold: dbcdata.MsgConfig.TodayCallTimeThreshold = (uint32_t)data.value;break;
			case SIGID_ICC_SetCurretnCallTime: dbcdata.MsgConfig.CurretnCallTime = (uint32_t)data.value;break;
			case SIGID_ICC_SetCurretnMsgThreshold: dbcdata.MsgConfig.CurretnMsgThreshold = (uint32_t)data.value;break;
			case SIGID_ICC_SetMsgTotalThreshold: dbcdata.MsgConfig.MsgTotalThreshold = (uint32_t)data.value;break;
			case SIGID_ICC_SetMsdThreshold: dbcdata.MsgConfig.MsdThreshold = (uint32_t)data.value;break;
			case SIGID_ICC_SetCurrenMsdCnt: dbcdata.MsgConfig.CurrenMsdCnt = (uint32_t)data.value;break;
			case SIGID_ICC_SetCustomMsgThreshold: dbcdata.MsgConfig.CustomMsgThreshold = (uint32_t)data.value;break;
			case SIGID_ICC_SetCurrentCustomMsgCnt: dbcdata.MsgConfig.CurrentCustomMsgCnt = (uint32_t)data.value;break;
			case SIGID_ICC_flag: dbcdata.ActiveStatus.ActiveType = (uint8_t)data.value;break;
			case SIGID_ICC_ActiveTsp_Req: dbcdata.ActiveStatus.TspACtiveFlag = (uint8_t)data.value;break;
			case SIGID_ICC_ActiveSim_Req: dbcdata.ActiveStatus.SimACtiveFlag = (uint8_t)data.value;break;
			case SIGID_ICC_GetMac_req: dbcdata.ConfigQuery.BtMacReq = (uint8_t)data.value;break;
			case SIGID_ICC_GetIccid_Vin: dbcdata.ConfigQuery.VinAndIccid = (uint8_t)data.value;break;
			case SIGID_ICC_Platform_Phonenub1:
				{
					dbcdata.ConfigQuery.PlatformNum[0] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[0] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub2:
				{
					dbcdata.ConfigQuery.PlatformNum[1] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[1] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub3:
				{
					dbcdata.ConfigQuery.PlatformNum[2] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[2] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub4:
				{
					dbcdata.ConfigQuery.PlatformNum[3] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[3] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub5:
				{
					dbcdata.ConfigQuery.PlatformNum[4] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[4] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub6:
				{
					dbcdata.ConfigQuery.PlatformNum[5] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[5] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub7:
				{
					dbcdata.ConfigQuery.PlatformNum[6] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[6] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub8:
				{
					dbcdata.ConfigQuery.PlatformNum[7] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[7] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub9:
				{
					dbcdata.ConfigQuery.PlatformNum[8] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[8] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub10:
				{
					dbcdata.ConfigQuery.PlatformNum[9] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[9] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub11:
				{
					dbcdata.ConfigQuery.PlatformNum[10] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[10] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub12:
				{
					dbcdata.ConfigQuery.PlatformNum[11] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[11] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub13:
				{
					dbcdata.ConfigQuery.PlatformNum[12] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[12] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub14:
				{
					dbcdata.ConfigQuery.PlatformNum[13] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[13] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub15:
				{
					dbcdata.ConfigQuery.PlatformNum[14] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[14] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub16:
				{
					dbcdata.ConfigQuery.PlatformNum[15] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[15] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub17:
				{
					dbcdata.ConfigQuery.PlatformNum[16] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[16] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub18:
				{
					dbcdata.ConfigQuery.PlatformNum[17] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[17] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub19:
				{
					dbcdata.ConfigQuery.PlatformNum[18] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[18] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Platform_Phonenub20:
				{
					dbcdata.ConfigQuery.PlatformNum[19] = (uint8_t)data.value;
					PlatformNum_CAN_REAL[19] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_ICC_Mac0: dbcdata.ConfigQuery.IccMac[0] = (uint8_t)data.value;break;
			case SIGID_ICC_Mac1: dbcdata.ConfigQuery.IccMac[1] = (uint8_t)data.value;break;
			case SIGID_ICC_Mac2: dbcdata.ConfigQuery.IccMac[2] = (uint8_t)data.value;break;
			case SIGID_ICC_Mac3: dbcdata.ConfigQuery.IccMac[3] = (uint8_t)data.value;break;
			case SIGID_ICC_Mac4: dbcdata.ConfigQuery.IccMac[4] = (uint8_t)data.value;break;
			case SIGID_ICC_Mac5: dbcdata.ConfigQuery.IccMac[5] = (uint8_t)data.value;break;
			case SIGID_ICC_GivePlatformNumber_Flag: dbcdata.ConfigQuery.PlatformNumValid = (uint8_t)data.value;break;
			case SIGID_ICC_Mac_Flag: dbcdata.ConfigQuery.MacFlag = (uint8_t)data.value;break;
			case SIGID_VCU_1_G_PRNDGearAct: dbcdata.PRNDGearAct = (uint8_t)data.value;break;
			//case SIGID_Diag_Functional_REQ                                 167
			case SIGID_CurrentTimeYear: dbcdata.Postion.ldtTYear = (uint32_t)data.value;break;
			case SIGID_CurrentTimeMonth: dbcdata.Postion.ldtTMonth = (uint32_t)data.value;break;
			case SIGID_CurrentTimeDay: dbcdata.Postion.ldtTDay = (uint32_t)data.value;break;
			case SIGID_CurrentTimeHour: dbcdata.Postion.ldtTHour = (uint32_t)data.value;break;
			case SIGID_CurrentTimeMinute: dbcdata.Postion.ldtTMinute = (uint32_t)data.value;break;
			case SIGID_CurrentTimeSecond: dbcdata.Postion.ldtTSencond = (uint32_t)data.value;break;
			case SIGID_VehicleSpeedVSOSig: dbcdata.VehicleSpeed.Speed = (float)data.value;break;
			case SIGID_VehicleSpeedVSOSigValidData: dbcdata.VehicleSpeed.SpeedValid = (uint32_t)data.value;break;
			case SIGID_ACU_3_CrashOutputSts: dbcdata.CrashOutputSts = (uint8_t)data.value;break;
			case SIGID_TBOX_EcallnumValidFlag: dbcdata.MsdInfo.EcallnumValid = (uint8_t)data.value;break;
			case SIGID_TBOX_MSDValidFlag: dbcdata.MsdInfo.MsdValid = (uint8_t)data.value;break;
			case SIGID_TBOX_MSDVersion: dbcdata.MsdInfo.MsdVersion = (uint8_t)data.value;break;
			case SIGID_TBOX_MessageID: dbcdata.MsdInfo.MessageID = (uint8_t)data.value;break;
			case SIGID_TBOX_AutomaticActivation: dbcdata.MsdInfo.AutomaticActivation = (uint8_t)data.value;break;
			case SIGID_TBOX_TestCall: dbcdata.MsdInfo.TestCall = (uint8_t)data.value;break;
			case SIGID_TBOX_PositionCanBeTrustd: dbcdata.MsdInfo.PositionCanBeTrustd = (uint8_t)data.value;break;
			case SIGID_TBOX_TimeStamp: dbcdata.MsdInfo.TimeStamp = (uint32_t)data.value;break;
			case SIGID_TBOX_PositionLatitude: dbcdata.MsdInfo.PositionLatitude = (uint32_t)data.value;break;
			case SIGID_TBOX_PositionLongitude: dbcdata.MsdInfo.PositionLongitude = (uint32_t)data.value;break;
			case SIGID_TBOX_VehicleDirection: dbcdata.MsdInfo.VehicleDirection = (uint8_t)data.value;break;
			case SIGID_TBOX_Impactposition: dbcdata.MsdInfo.ImpactPosition = (uint8_t)data.value;break;
			case SIGID_TBOX_STAT_GPS: dbcdata.MsdInfo.GpsValid = (uint8_t)data.value;break;
			case SIGID_TBOX_Veh_Speed: dbcdata.MsdInfo.VehicleSpeed = (uint16_t)data.value;break;
			case SIGID_TBOX_STAT_VehicleCrashed: dbcdata.MsdInfo.VehicleCrashed = (uint8_t)data.value;break;
			case SIGID_TBOX_Ecallphonenub1:
				{
					dbcdata.MsdInfo.EcallPhone[0] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[0] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub2:
				{
					dbcdata.MsdInfo.EcallPhone[1] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[1] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub3:
				{
					dbcdata.MsdInfo.EcallPhone[2] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[2] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub4:
				{
					dbcdata.MsdInfo.EcallPhone[3] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[3] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub5:
				{
					dbcdata.MsdInfo.EcallPhone[4] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[4] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub6:
				{
					dbcdata.MsdInfo.EcallPhone[5] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[5] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub7:
				{
					dbcdata.MsdInfo.EcallPhone[6] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[6] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub8:
				{
					dbcdata.MsdInfo.EcallPhone[7] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[7] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub9:
				{
					dbcdata.MsdInfo.EcallPhone[8] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[8] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub10:
				{
					dbcdata.MsdInfo.EcallPhone[9] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[9] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecallphonenub11:
				{
					dbcdata.MsdInfo.EcallPhone[10] = (uint8_t)data.value;
					MsdInfoEcallPhone_CNA_REAL[10] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_GPS_valid_flag: dbcdata.Postion.posCanBeTrusted = (uint8_t)data.value;break;
			case SIGID_TBOX_Cur_marsCoordinates: dbcdata.Postion.marsCoordinates = (uint8_t)data.value;break;
			case SIGID_TBOX_Ecall_default_number_flag: dbcdata.EcallDefaultInfo.EcallDefaultNumValid = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phone_flag: dbcdata.SimInfo.SimNumValid = (uint8_t)data.value;break;
			case SIGID_TBOX_Cur_latitude: dbcdata.Postion.latitude = (uint32_t)data.value;break;
			case SIGID_TBOX_Cur_longitude: dbcdata.Postion.longitude = (uint32_t)data.value;break;
			case SIGID_TBOX_Cur_altitude: dbcdata.Postion.altitude = (float)data.value;break;
			case SIGID_TBOX_Ecall_default_phonenub1:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[0] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[0] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub2:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[1] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[1] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub3:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[2] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[2] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub4:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[3] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[3] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub5:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[4] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[4] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub6:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[5] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[5] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub7:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[6] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[6] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub8:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[7] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[7] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub9:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[8] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[8] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub10:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[9] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[9] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Ecall_default_phonenub11:
				{
					dbcdata.EcallDefaultInfo.EcallDefaultNum[10] = (uint8_t)data.value;
					EcallDefaultNum_CAN_REAL[10] = (uint8_t)data.raw_value;
					break;
				}
			case SIGID_TBOX_Sim_phonenub1: dbcdata.SimInfo.SimNum[0] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub2: dbcdata.SimInfo.SimNum[1] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub3: dbcdata.SimInfo.SimNum[2] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub4: dbcdata.SimInfo.SimNum[3] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub5: dbcdata.SimInfo.SimNum[4] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub6: dbcdata.SimInfo.SimNum[5] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub7: dbcdata.SimInfo.SimNum[6] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub8: dbcdata.SimInfo.SimNum[7] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub9: dbcdata.SimInfo.SimNum[8] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub10: dbcdata.SimInfo.SimNum[9] = (uint8_t)data.value;break;
			case SIGID_TBOX_Sim_phonenub11: dbcdata.SimInfo.SimNum[10] = (uint8_t)data.value;break;
        	default: return DBCC_SIG_STAT_ERROR_E;
        }
    }

    return 0;
}

extern xSemaphoreHandle SboxStatusMutex;
__attribute__ ((section(".my_data1"))) short sbox_status[SBOX_ST_MAX] = {0};
void UpdateSboxStatus(SBOX_ST st, short val)
{
	xSemaphoreTakeRecursive(SboxStatusMutex, portMAX_DELAY);
	switch(st)
	{
		case SBOX_ST_GPSANT:
			sbox_status[SBOX_ST_GPSANT] = val;
			break;
		case SBOX_ST_SIM:
			sbox_status[SBOX_ST_SIM] = val;
			break;
		case SBOX_ST_BTMODULE:
			sbox_status[SBOX_ST_BTMODULE] = val;
			break;
		case SBOX_ST_TTMODULE:
			sbox_status[SBOX_ST_TTMODULE] = val;
			break;
		case SBOX_ST_GPSMODULE:
			sbox_status[SBOX_ST_GPSMODULE] = val;
			break;
		case SBOX_ST_TTANT:
			sbox_status[SBOX_ST_TTANT] = val;
			break;
		case SBOX_ST_BAT:
			sbox_status[SBOX_ST_BAT] = val;
			break;
		case SBOX_ST_VIN:
			sbox_status[SBOX_ST_VIN] = val;
			break;
		case SBOX_ST_SIMACTION:
			sbox_status[SBOX_ST_SIMACTION] = val;
			break;
		case SBOX_ST_TSPACTION:
			sbox_status[SBOX_ST_TSPACTION] = val;
			break;
		case SBOX_ST_TTNETWORK:
			sbox_status[SBOX_ST_TTNETWORK] = val;
			break;
		case SBOX_ST_TTSIGNAL:
			sbox_status[SBOX_ST_TTSIGNAL] = val;
			break;
		case SBOX_ST_BATTEMP:
			sbox_status[SBOX_ST_BATTEMP] = val;
			break;
		case SBOX_ST_BTCONNECT:
			sbox_status[SBOX_ST_BTCONNECT] = val;
			break;
		case SBOX_ST_TTREGTIME:
			sbox_status[SBOX_ST_TTREGTIME] = val;
			break;
		case SBOX_ST_RUNTIME:
			sbox_status[SBOX_ST_RUNTIME] = val;
			break;
		case SBOX_ST_WORK:
			sbox_status[SBOX_ST_WORK] = val;
			break;
		case SBOX_ST_ECALL:
			sbox_status[SBOX_ST_ECALL] = val;
			break;

		default:
			break;
	}
	xSemaphoreGiveRecursive(SboxStatusMutex);
}

short GetSboxStatus(SBOX_ST st)
{
	xSemaphoreTakeRecursive(SboxStatusMutex, portMAX_DELAY);

	short val = 0;
	switch(st)
	{
		case SBOX_ST_GPSANT:
			val = sbox_status[SBOX_ST_GPSANT];
			break;
		case SBOX_ST_SIM:
			val = sbox_status[SBOX_ST_SIM];
			break;
		case SBOX_ST_BTMODULE:
			val = sbox_status[SBOX_ST_BTMODULE];
			break;
		case SBOX_ST_TTMODULE:
			val = sbox_status[SBOX_ST_TTMODULE];
			break;
		case SBOX_ST_GPSMODULE:
			val = sbox_status[SBOX_ST_GPSMODULE];
			break;
		case SBOX_ST_TTANT:
			val = sbox_status[SBOX_ST_TTANT];
			break;
		case SBOX_ST_BAT:
			val = sbox_status[SBOX_ST_BAT];
			break;
		case SBOX_ST_VIN:
			val = sbox_status[SBOX_ST_VIN];
			break;
		case SBOX_ST_SIMACTION:
			val = sbox_status[SBOX_ST_SIMACTION];
			break;
		case SBOX_ST_TSPACTION:
			val = sbox_status[SBOX_ST_TSPACTION];
			break;
		case SBOX_ST_TTNETWORK:
			val = sbox_status[SBOX_ST_TTNETWORK];
			break;
		case SBOX_ST_TTSIGNAL:
			val = sbox_status[SBOX_ST_TTSIGNAL];
			break;
		case SBOX_ST_BATTEMP:
			val = sbox_status[SBOX_ST_BATTEMP];
			break;
		case SBOX_ST_BTCONNECT:
			val = sbox_status[SBOX_ST_BTCONNECT];
			break;
		case SBOX_ST_TTREGTIME:
			val = sbox_status[SBOX_ST_TTREGTIME];
			break;
		case SBOX_ST_RUNTIME:
			val = sbox_status[SBOX_ST_RUNTIME];
			break;
		case SBOX_ST_WORK:
			val = sbox_status[SBOX_ST_WORK];
			break;
		case SBOX_ST_ECALL:
			val = sbox_status[SBOX_ST_ECALL];
			break;

		default:
			break;
	}

	xSemaphoreGiveRecursive(SboxStatusMutex);

	return val;
}

void print_IccMac()
{
	Debug_Printf(PRINT_LEVEL_LOG,"\r\n");
	for(uint8_t i = 0;i<6;i++)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"%02X ",dbcdata.ConfigQuery.IccMac[i]);
	}
	Debug_Printf(PRINT_LEVEL_LOG,"\r\n");
}

char hexToChar(unsigned char value)
{
    if (value >= 0 && value <= 9)
    {
        return '0' + value;  // 0-9 对应 '0'-'9'
    }
    else if (value >= 10 && value <= 15)
    {
        return 'a' + (value - 10);  // 10-15 对应 'a'-'f'
    }
    else
    {
        // 如果值不在0-15范围内，返回一个特殊字符
        return '?';
    }
}

void get_IccMac()
{
#if 0 //测试数据
	dbcdata.ConfigQuery.IccMac[0] = 0x22 ;
	dbcdata.ConfigQuery.IccMac[1] = 0x22 ;
	dbcdata.ConfigQuery.IccMac[2] = 0x30 ;
	dbcdata.ConfigQuery.IccMac[3] = 0xdd ;
	dbcdata.ConfigQuery.IccMac[4] = 0x32 ;
	dbcdata.ConfigQuery.IccMac[5] = 0x5b ;
#endif
	if(dbcdata.ConfigQuery.MacFlag == 1)
	{
		uint8_t tmp_carmac[12] = {0};
		for(uint8_t i = 0;i<6;i++)
		{
			tmp_carmac[2*i] = hexToChar( (dbcdata.ConfigQuery.IccMac[i]>> 4) & 0x0F );
			tmp_carmac[2*i+1] = hexToChar( dbcdata.ConfigQuery.IccMac[i] & 0x0F );
		}

		if(memcmp(tmp_carmac, PamBuffer.Carappaddr, 12))
		{
			Debug_Printf(PRINT_LEVEL_LOG,"car mac diff.\r\n");
			memcpy(PamBuffer.Carappaddr, tmp_carmac, 12);
			write_param();
//			PamBuffer.Carappaddr[2*i] = hexToChar( (dbcdata.ConfigQuery.IccMac[i]>> 4) & 0x0F );
//			PamBuffer.Carappaddr[2*i+1] = hexToChar( dbcdata.ConfigQuery.IccMac[i] & 0x0F );
		}
	}

}
