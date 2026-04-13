#include "can_mgr.h"
#include "candbc_set.h"
#include "../midware/flash/flash.h"
#include "semphr.h"
#include "../interface/canfd/canfd_interface.h"
#include "../app/tboxcan/can_nm_autosar.h"
#include "../midware/can/can.h"
#include "../midware/adc/adc.h"
#include "global.h"
#include "SBOX_V2.2_20250220.h"
#include "candbc_set.h"
#include "../midware/pm/power.h"
#include "../midware/rtc/rtc.h"
#include "../midware/cfg/cfg_api.h"
#include "../midware/cfg/cfg_para.h"
#include "../stcm/ecall.h"
#include "../bluetooth/ble_protocol.h"
#include "../stcm/ecall.h"

/*
*用于电压管理的参数
*/
#define VOL_MIN 6000
#define VOL_MAX 28000
#define VOL_RIGHT1 8000
#define VOL_RIGHT2 16000

/*
*用于发送周期报文的列表
*/
typedef int32_t (*can_send_cb_f)(void);
typedef PREPACK struct
{
    uint32_t can_id;
    uint8_t  dlc;
    can_send_cb_f fun;
}POSTPACK CAN_SEND_STRUCT;

static CAN_SEND_STRUCT can_send_list[] = {
    {0x5AB, 32, Set_SBox_CANID_0x5AB},
    {0x548, 32, Set_SBox_CANID_0x548},
};

/*
*用于存储解析过后的can数据
*/
__attribute__ ((section(".my_data"))) DBC_DATA        dbcdata;            //信号解析后的值（ MSD 解析后的值存在 msdevent_waning[0] 中）
__attribute__ ((section(".my_data1")))uint8_t         wraning_info_Req;
__attribute__ ((section(".my_data1")))uint8_t         old_wraning_info_Req;
__attribute__ ((section(".my_data1")))Postion_Info_t  last_pos;

/*
*用于表示can的状态
*/
bool   can_is_ok = true;           //电压异常时，通过该标志禁止发送can， true--->正常发送， false--->不发送

/*
*用于报文计数变量
*/
__attribute__ ((section(".my_data1")))rxcancnt_t cancnt = {0};

/*
*用于其它信息
*/
bool                once_time_sync = true;  //第一次上电使用时间同步标志
uint8_t             SET_VINVOL_PRINTF = 0;            //shell设置电压打印标志
#define             CanSendStatusCheck()  (!get_can_busoff_flag(0) && nm_can_state_get(0) && (g_APPTxFlag) && (can_is_ok == true))
static int can543lasttime = 0;
uint8_t StayInBattery = 0;

extern void cancb_ecu_lose(unsigned id, uint64_t time64);
extern void ecu_id_tmo_chk(uint64_t time64);

uint8_t EcallDefaultNumLen = 11;
uint8_t MsdInfoEcallPhoneNumLen = 11;
uint8_t PlatformNumNumLen = 11;

int gEcallTriggerTime = 0;

/*****************************************************************************
 *Function   :package_cycle
 *Description:周期报文组包成dbc文件结构
 *Notes      :
 * @param[in]            num  组包列表序号
 * @return              none
 ****************************************************************************/
void package_cycle(int num)
{
    if(num > 1)
    {
        return;
    }

	uint8_t data[64] = {0};
	uint8_t dlc = can_send_list[num].dlc;

	if (can_send_list[num].fun != NULL)
	{
		can_send_list[num].fun();
	}

	if(pack_message(can_send_list[num].can_id, data, &dlc) < 0)
	{
		Debug_Printf(PRINT_LEVEL_LOG, "pack can message failed, can id is 0x%04lx\r\n", can_send_list[num].can_id);
	}
	else
	{
	  CAN_dbc_data_t cansenddata = {0};
	  cansenddata.len = dlc;
	  cansenddata.isCANFDFrame = 1;
	  cansenddata.id = can_send_list[num].can_id;
	  memcpy(cansenddata.data, data, dlc);
	  xQueueSend(can_que_to_bus, &cansenddata, 1);
	}
}

/*****************************************************************************
 *Function   :can_send_scan_handler
 *Description:can 周期发送函数
 *Notes      :
 * @param[in]           can?周期发送广播报文函数
 * @return              none
 *****************************************************************************/

int send_app_can_cnt = 0;
uint8_t can_1s_off = 0;
uint8_t can_500ms_off = 1;
uint8_t can_1s_cycle = 10;
uint8_t can_500ms_cycle = 5;
void can_send_scan_handler(TimerHandle_t pxTimer)
{
	if(CanSendStatusCheck())
	{
		if((send_app_can_cnt % (can_1s_cycle + can_1s_off)) == can_1s_off)
		{
			// 发送1s报文
			package_cycle(0);
		}

		if(((send_app_can_cnt % (can_500ms_cycle)) == can_500ms_off))
		{
			// 发送500ms报文
			package_cycle(1);
		}

		if(START_SEND_0x545 == get_send_0x545_flag() && ((send_app_can_cnt % 5) == 0))
		{
			Set_SBox_CANID_0x545(gSmsSendState, ecallStateWork);
		}
	}

	send_app_can_cnt++;

    if(EcuResetFlag)
    {
    	extern void log_close();
        EcuResetFlag = false;
    	log_close();
        sys_reset();
    }
}

void cannm_send_once_handler0(TimerHandle_t pxTimer)
{
	uint8_t data[64] = {0};
	uint8_t dlc = 32;

	CAN_dbc_data_t cansenddata = {0};
	cansenddata.len = dlc;
	cansenddata.isCANFDFrame = 1;
	cansenddata.id = 0x5AB;
	memcpy(cansenddata.data, data, dlc);
	cansenddata.data[0] = 0x02;
	cansenddata.data[1] = 0xC8;
	xQueueSend(can_que_to_bus, &cansenddata, 1);

	cansenddata.id = 0x548;
	cansenddata.data[0] = 0x00;
	cansenddata.data[0] = 0x01;
	xQueueSend(can_que_to_bus, &cansenddata, 1);
}

/*****************************************************************************
 *Function   :cancb_CANDBC
 *Description:根据原始can报文，参考dbc文件解包，生成对应的信号值
 *Notes      :
 * @param[in]           rawcan_t 类型的参
                        uint32_t msid;
                        uint32_t size;
                        uint32_t time;
                        uint8_t  data[64];
 * @return              none
 *****************************************************************************/
static void cancb_CANDBC(rawcan_t arg1)
{
    rawcan_t rawcan;
    rawcan = arg1;

    if((rawcan.msid & 0x60000000) != 0 || rawcan.size > 64)
    {
        Debug_Printf(PRINT_LEVEL_DEBUG, "id or size error\r\n");
        return;
    }
    unpack_message(rawcan.msid, rawcan.data, (uint8_t)rawcan.size, rawcan.time);
    update_current_dbcdata(rawcan);
}

static void handle_can_508(rawcan_t* pack_rawcan)
{
	cancnt.can508++;

	/* 校时 */
	if(once_time_sync && xTaskGetTickCount() > 5000)
	{
         struct app_rtc_time app_tm1;
         rtc_time_get(&app_tm1);
         unsigned int timeslocal = Rtc_ConvertTimeDateToSeconds(&app_tm1);
         struct app_rtc_time tmptm;

		tmptm.tm_year = dbcdata.Postion.ldtTYear;
		tmptm.tm_mon = dbcdata.Postion.ldtTMonth;
		tmptm.tm_mday = dbcdata.Postion.ldtTDay;
		tmptm.tm_hour = dbcdata.Postion.ldtTHour;
		tmptm.tm_min = dbcdata.Postion.ldtTMinute;
		tmptm.tm_sec = dbcdata.Postion.ldtTSencond;

        unsigned int timescan = Rtc_ConvertTimeDateToSeconds(&tmptm);
        bool time_set_flag = 0;
        if(timescan > timeslocal)
        {
        	if((timescan - timeslocal) > 2) time_set_flag = 1;
        }
        else
        {
        	if((timeslocal - timescan) > 2) time_set_flag = 1;
        }
        if(time_set_flag)
        {
        	rtc_time_set(&tmptm);
        }
		once_time_sync = false;

		Debug_Printf(PRINT_LEVEL_LOG, "time sync by tbox.\r\n");
		m_log("time sync by tbox[%d-%d-%d %d:%d:%d].\r\n", tmptm.tm_year,
			tmptm.tm_mon, tmptm.tm_mday, tmptm.tm_hour, tmptm.tm_min, tmptm.tm_sec);
	}
}

static void handle_can_543(rawcan_t* pack_rawcan)
{
	off_sleep_fwdg();//ecall时刷新

	cancnt.can543++;

	int can543time = xTaskGetTickCount();

	if((can543time - can543lasttime) > 10000 || can543lasttime == 0)
	{
		if((ecallState >= ECALL_ST_MSD_SEND) &&
				(ecallState <= ECALL_ST_OK))
		{
			/*
			 * 连续触发ECALL时，若上轮ECALL处于发送和通话中，则放弃本次ECALL触发
			 */
			Debug_Printf(PRINT_LEVEL_LOG, "ecalling.. trigger ecall invalid!\r\n");
			m_log("ecalling.. trigger ecall invalid!\r\n");
			return;
		}

		gEcallTriggerTime = xTaskGetTickCount();
		can543lasttime = can543time;

		ecallState = ECALL_ST_INIT;

		clear_all_ecall_flag();

		/* 通知ECALL触发短信及紧急呼叫业务 */
		Debug_Printf(PRINT_LEVEL_LOG, "ecall queue num %d\r\n", ecall_state_get_num());
		if(ecall_state_get_num() == 0)
		{
			ecall_state_rigger();
		}

		Debug_Printf(PRINT_LEVEL_LOG, "trigger auto ecall!!! %d\r\n", ecall_state_get_num());
		m_log("trigger auto ecall!!!");
		m_log("ECALL MSD[id-%x][time-%d]: %02x %02x %02x %02x %02x %02x %02x %02x - %02x %02x %02x %02x %02x %02x %02x %02x- %02x %02x %02x %02x %02x %02x %02x %02x - %02x %02x %02x %02x %02x %02x %02x %02x.\r\n,",
				pack_rawcan->msid, pack_rawcan->time,
				pack_rawcan->data[0], pack_rawcan->data[1], pack_rawcan->data[2], pack_rawcan->data[3], pack_rawcan->data[4], pack_rawcan->data[5], pack_rawcan->data[6], pack_rawcan->data[7],
				pack_rawcan->data[8], pack_rawcan->data[9], pack_rawcan->data[10], pack_rawcan->data[11], pack_rawcan->data[12], pack_rawcan->data[13], pack_rawcan->data[14], pack_rawcan->data[15],
				pack_rawcan->data[16], pack_rawcan->data[17], pack_rawcan->data[18], pack_rawcan->data[19], pack_rawcan->data[20], pack_rawcan->data[21], pack_rawcan->data[22], pack_rawcan->data[23],
				pack_rawcan->data[24], pack_rawcan->data[25], pack_rawcan->data[26], pack_rawcan->data[27], pack_rawcan->data[28], pack_rawcan->data[29], pack_rawcan->data[30], pack_rawcan->data[31]);
	}

	if(dbcdata.MsdInfo.AutomaticActivation == 1 ||
			dbcdata.MsdInfo.ImpactPosition != 0 || dbcdata.MsdInfo.VehicleCrashed == 1)
	{
		StayInBattery = 1;
		gReturnEcallToApp |= ECALL_CRASH;
	}
	else if(dbcdata.MsdInfo.AutomaticActivation == 0)
	{
		gReturnEcallToApp |= ECALL_SOS_KEY;
	}

	if(uds_diag_is_uncfm_dtc_valid(DIAG_ITEM_ICCLOST))
	{
		icc_state = ICC_LOST;  //车机丢了
	}
	else
	{
		icc_state = ICC_ACTIVE;
	}
}

static void handle_can_592(rawcan_t* pack_rawcan)
{
	cancnt.can592++;

	uint8_t tmp_len = 20;
	uint8_t tmpdata[20] = {0};
	/* 存ECALL默认号码及SBOX手机号 */
	if((dbcdata.EcallDefaultInfo.EcallDefaultNumValid) && (xTaskGetTickCount() > 30000))
	{
		/* 有效才存，更改才存，注意此处是周期报文 */

	    cfg_get_para(CFG_ITEM_ECALL_PHONE, tmpdata, &tmp_len);

	    uint8_t realnum[20] = {0};

	    for(uint8_t i = 0; i < 11; i++)
	    {
	    	if(EcallDefaultNum_CAN_REAL[i] == 0xF)
	    	{
	    		EcallDefaultNumLen = i;
	    		break;
	    	}

	    	realnum[i] = dbcdata.EcallDefaultInfo.EcallDefaultNum[i] + 0x30;
	    }

	    if(memcmp(tmpdata, realnum, 11))
	    {
		    cfg_set_para(CFG_ITEM_ECALL_PHONE, realnum, 20);

	    	Debug_Printf(PRINT_LEVEL_LOG, "EcallDefaultNum changde %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x.\r\n,", \
				realnum[0], realnum[1], realnum[2], realnum[3], realnum[4], realnum[5], realnum[6], \
				realnum[7], realnum[8], realnum[9], realnum[10], realnum[11], realnum[12], realnum[13], \
				realnum[14], realnum[15], realnum[16], realnum[17], realnum[18], realnum[19]);
	    }
	}

	memset(tmpdata, 0, 20);

	if((dbcdata.SimInfo.SimNumValid) && (xTaskGetTickCount() > 30000))
	{
		/* 有效就存，更改才存，注意此处是周期报文 */
	    cfg_get_para(CFG_ITEM_SBOX_PHONE, tmpdata, &tmp_len);

	    uint8_t realnum[20] = {0};
		for(uint8_t i = 0; i < 11; i++)
		{
			realnum[i] = dbcdata.SimInfo.SimNum[i] + 0x30;
		}
	    if(memcmp(tmpdata, realnum, 11))
	    {
	    	memset(tmpdata, 0, 20);
			memcpy(tmpdata, realnum, 11);
		    cfg_set_para(CFG_ITEM_SBOX_PHONE, tmpdata, 20);//dsafdsafdsafas
	    }
	}
}

static void handle_can_509(rawcan_t* pack_rawcan)
{
	cancnt.can509++;

	if(dbcdata.BtConnect == 4)
	{
		extern void req_ivi_bt_connect_stop();
		req_ivi_bt_connect_stop();
	}
}

static void handle_can_54c(rawcan_t* pack_rawcan)
{
	cancnt.can54c++;

	uint8_t tmp_len = 20;
	uint8_t tmpdata[20] = {0};

	if(dbcdata.ActiveStatus.ActiveType != 0x00)
	{
		if(dbcdata.ActiveStatus.ActiveType == 0x01)
		{
			if(dbcdata.ActiveStatus.SimACtiveFlag == 0x02)
				UpdateSboxStatus(SBOX_ST_SIMACTION, 1);
			else
				UpdateSboxStatus(SBOX_ST_SIMACTION, 0);
		}
		else if(dbcdata.ActiveStatus.ActiveType == 0x02)
		{
			if(dbcdata.ActiveStatus.TspACtiveFlag == 0x02)
				UpdateSboxStatus(SBOX_ST_TSPACTION, 1);
			else
				UpdateSboxStatus(SBOX_ST_TSPACTION, 0);
		}
		else if(dbcdata.ActiveStatus.ActiveType == 0x03)
		{
			if(dbcdata.ActiveStatus.SimACtiveFlag == 0x02)
				UpdateSboxStatus(SBOX_ST_SIMACTION, 1);
			else
				UpdateSboxStatus(SBOX_ST_SIMACTION, 0);

			if(dbcdata.ActiveStatus.TspACtiveFlag == 0x02)
				UpdateSboxStatus(SBOX_ST_TSPACTION, 1);
			else
				UpdateSboxStatus(SBOX_ST_TSPACTION, 0);
		}

		PamBuffer.SinReg = (uint8_t*)GetSboxStatus(SBOX_ST_SIMACTION);
		PamBuffer.TspReg = (uint8_t*)GetSboxStatus(SBOX_ST_TSPACTION);
		write_param();
	}

	set_can_signal(SIGID_SBOX_ActiveTsp_Res, 0, PamBuffer.TspReg);
	set_can_signal(SIGID_SBOX_ActiveSim_Res, 0, PamBuffer.SinReg);

    if((dbcdata.ConfigQuery.PlatformNumValid) && (xTaskGetTickCount() > 30000))
    {
    	cfg_get_para(CFG_ITEM_SMS_NUMBER, tmpdata, &tmp_len);
    	uint8_t realnum[20] = {0};
		for(uint8_t i = 0; i < 20; i++)
		{
	    	if(PlatformNum_CAN_REAL[i] == 0xF)
			{
	    		PlatformNumNumLen = i;
				break;
			}

			realnum[i] = dbcdata.ConfigQuery.PlatformNum[i] + 0x30;
		}

    	if(memcmp(tmpdata, realnum, 20))
    	{
	    	Debug_Printf(PRINT_LEVEL_LOG, "PlatformNum changde %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x.\r\n,", \
				realnum[0], realnum[1], realnum[2], realnum[3], realnum[4], realnum[5], realnum[6], \
				realnum[7], realnum[8], realnum[9], realnum[10], realnum[11], realnum[12], realnum[13], \
				realnum[14], realnum[15], realnum[16], realnum[17], realnum[18], realnum[19]);

    		memset(tmpdata, 0, 20);
			memcpy(tmpdata, realnum, 20);

		    cfg_set_para(CFG_ITEM_SMS_NUMBER, tmpdata, 20);//ddsadsasafsa
    	}
    	set_can_signal(SIGID_SBOX_GetPlatformNumberRes, 0, 1);
    }
    else
    {
    	set_can_signal(SIGID_SBOX_GetPlatformNumberRes, 0, 0);
    }

    if(dbcdata.ConfigQuery.BtMacReq)
    {
    	Send_SBox_CANID_0x54E_MAC(1);
    }
    else
    {
    	Send_SBox_CANID_0x54E_MAC(0);
    }

    if(dbcdata.ConfigQuery.VinAndIccid)
    {
    	Send_SBox_CANID_0x54E_VIN(1);
    }
    else
    {
    	Send_SBox_CANID_0x54E_VIN(0);
    }
}

static void handle_can_54a(rawcan_t* pack_rawcan)
{
	cancnt.can54a++;

	uint8_t tmpdata[32];
	memset(tmpdata, 0x00, 32);
	if(memcmp(tmpdata, pack_rawcan->data, 32))
	{
		PamBuffer.msg_state.MsgTotal = dbcdata.MsgConfig.MsgTotal;
		PamBuffer.msg_state.MSDTotal = dbcdata.MsgConfig.MSDTotal;
		PamBuffer.msg_state.CallTimeThreshold = dbcdata.MsgConfig.CallTimeThreshold;
		PamBuffer.msg_state.TodayCallTimeThreshold = dbcdata.MsgConfig.TodayCallTimeThreshold;
		PamBuffer.msg_state.CurretnCallTime = dbcdata.MsgConfig.CurretnCallTime;
		PamBuffer.msg_state.CurretnMsgThreshold = dbcdata.MsgConfig.CurretnMsgThreshold;
		PamBuffer.msg_state.MsgTotalThreshold = dbcdata.MsgConfig.MsgTotalThreshold;
		PamBuffer.msg_state.MsdThreshold = dbcdata.MsgConfig.MsdThreshold;
		PamBuffer.msg_state.CurrenMsdCnt = dbcdata.MsgConfig.CurrenMsdCnt;
		PamBuffer.msg_state.CustomMsgThreshold = dbcdata.MsgConfig.CustomMsgThreshold;
		PamBuffer.msg_state.CurrentCustomMsgCnt = dbcdata.MsgConfig.CurrentCustomMsgCnt;

		write_param();

		Send_SBox_CANID_0x547();
	}
	else
	{
		Send_SBox_CANID_0x547();
	}
}

/*****************************************************************************
 *Function   :recv_from_rawcan
 *Description:can报文接收处理
 *Notes      :
 * @param[in]           none
 * @return              none
 ****************************************************************************/
int recv_from_rawcan()
{
    rawcan_t pack_rawcan;

    static uint16_t tmpid;
    static TickType_t tixk_time = 0;
    static bool wan_to_sleep_once_save = true;

    CAN_dbc_data_t canrecvdata;

    uint32_t messageCount = uxQueueMessagesWaiting(can_que_to_dbc);
    for(int i = 0 ;i <  messageCount; i++){
    if(xQueueReceive(can_que_to_dbc, &canrecvdata, 1))
    {
    	cancnt.cannum++;

        pack_rawcan.size = canrecvdata.len;
        pack_rawcan.msid = canrecvdata.id;
        pack_rawcan.time = canrecvdata.time;
        memcpy(pack_rawcan.data, canrecvdata.data, 64);

        if((0x600 <= (pack_rawcan.msid & 0x7FF))
        		&&(0x67f >= (pack_rawcan.msid & 0x7FF))
				&& cantx_status(0) == STAT_SILENT)
        {
        	can_D_Init(0);
        	Debug_Printf(PRINT_LEVEL_LOG, "recv canid %x, can_D_Init...\n", pack_rawcan.msid);
        }

        cancb_CANDBC(pack_rawcan);

        cancb_ecu_lose(pack_rawcan.msid, pack_rawcan.time);

        can_rxer_autosar(&pack_rawcan); //网络报文管理，用于唤醒，目前唤醒逻辑有问题

        switch(pack_rawcan.msid)
        {
			case 0x508:
			{
				handle_can_508(&pack_rawcan);
				break;
			}
			case 0x543:
			{
				handle_can_543(&pack_rawcan);
				break;
			}
			case 0x592:
			{
				handle_can_592(&pack_rawcan);
				break;
			}
			case 0x021:
			{
				cancnt.can021++;
				break;
			}
			case 0x509:
			{
				handle_can_509(&pack_rawcan);
				break;
			}
			case 0x54c:
			{
				handle_can_54c(&pack_rawcan);
				break;
			}
			case 0x54a:
			{
				handle_can_54a(&pack_rawcan);
				break;
			}
			case 0x48a:
			{
				cancnt.can48a++;
				break;
			}
			case 0x4b4:
			{
				cancnt.can4b4++;
				break;
			}
			default:break;
        }
      }
    }

    if(can_nm_autosar.state.rx_nm_pdus_flag == true)
    {
    	if(xTaskGetTickCount() - recv_nm_time > 1100)
    	{
    		can_nm_autosar.state.rx_nm_pdus_flag = false;
    	}
    }

    int tmp_time = xTaskGetTickCount();
    ecu_id_tmo_chk(tmp_time);

    return 1;
}

/*****************************************************************************
 *Function   :CAN_SEND
 *Description:can向总线发送数据
 *Notes      :
 * @param[in]           none
 * @return              none
 ****************************************************************************/
static bool send_once = false;
static bool once_flag = false;
void CAN_SEND()
{
    CAN_dbc_data_t can_rec_da;

    if(xQueueReceive(can_que_to_bus, &can_rec_da, 1))
    {
        if(!once_flag && skip_last_frame == 1)
        {
            once_flag = true;
            skip_last_frame = 0;
            return;
        }

        if(can_nm_autosar.state.nm_state > 8)
        {
        	once_flag = false;
        }

        can_send(can_rec_da);
    }
}

/*****************************************************************************
 *Function   :get_voltage_state
 *Description:获取当前的电压状态
 *Notes      :
 * @param[in]           none
 * @return              int
                        0 ---> 无
                        1 ---> vol < 6
                        2 ---> 6 <= vol <= 8
                        3 ---> 8 <= vol <= 16
                        4 ---> 16 <= vol <= 28
                        5 ---> vol >= 28
 ****************************************************************************/
__attribute__ ((section(".my_data1")))int BatModeTtRegister = 0;
bool BatUpFlag = true;
void get_voltage_state()
{
	static int cnt = 0;
	VIN_POWER_STATUS vol = check_vin_power_status();
    if((Get_VIN_VOL() <= 5000 || vol == VIN_POWER_STATUS_LV2) && Get_BAT_VOL() > 10 && BatUpFlag)
    {
    	app_test_mode_switch = 1;  //紧急模式放开蓝牙连接限制
    	BatModeTtRegister = xTaskGetTickCount();
    	BatUpFlag = false;
    }
    else if(BatUpFlag == false)
    {
    	off_sleep_fwdg();//紧急模式时刷新
    	if(check_vin_status())
		{
    		cnt = 0;
        	BatUpFlag = true;
    	}
    	else if(GetSboxStatus(SBOX_ST_TTNETWORK) == 4)
    	{
    		BatModeTtRegister = xTaskGetTickCount();
    	}
    	else if(GetSboxStatus(SBOX_ST_TTNETWORK) != 4)
    	{
    		cnt ++;
    	    if(StayInBattery == 1)
    	    {
    			if(cnt % 20 ==0)
    			{
    				/* 10s 一次, 由网管负责打印*/
    				Debug_Printf(PRINT_LEVEL_DEBUG,"Collision, emergency power supply!!!\r\n");
    			}
    	    }
    		else
    		{
				if(cnt % 2 ==0)
					Debug_Printf(PRINT_LEVEL_LOG,"Countdown 15 minutes!!! %d s\r\n", (xTaskGetTickCount() - BatModeTtRegister) / 1000);

				if((xTaskGetTickCount() - BatModeTtRegister) > 15*60*1000)
				{
					static once_flag = true;
					if(once_flag)
					{
						once_flag = false;
						if(xSemaphoreTake(NOT_VIN_SLEEP_SEM,10))
						{
							POWER_close_mode();
						}
					}
				}
    		}
    	}
    }
    else if(Get_VIN_VOL() <= VOL_MIN || Get_VIN_VOL() >= VOL_MAX)
    {
    	if(can_is_ok)
    	{
        	can_is_ok = false;
        	Debug_Printf(PRINT_LEVEL_LOG, "close can...\r\n", Get_VIN_VOL());
        	m_log("close can...\r\n");
    	}
    }
    else if((Get_VIN_VOL() > (VOL_MIN + 500)) && (Get_VIN_VOL() < VOL_MAX))
    {
    	if(can_is_ok == false)
    	{
        	can_is_ok = true;
        	Debug_Printf(PRINT_LEVEL_LOG, "open can...\r\n", Get_VIN_VOL());
        	m_log("open can...\r\n");
    	}
    }

    if(SET_VINVOL_PRINTF)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "VIN_VOL:  %dmv\r\n", Get_VIN_VOL());
    }
    voltage_manage(vol);
}

/*****************************************************************************
 *Function   :voltage_manage
 *Description:电压管理，根据get_voltage_state（）返回的状态，执行对应的操作
 *Notes      :
 * @param[in]           int
 * @return              none
 ****************************************************************************/
void voltage_manage(VIN_POWER_STATUS ret)
{
    switch(ret)
    {
    case VIN_POWER_STATUS_NORMAL:
      {
          if(SET_VINVOL_PRINTF)
          {
              Debug_Printf(PRINT_LEVEL_LOG,"now, 9 < voltage < 16, voltage ok!!!\r\n");
              SET_VINVOL_PRINTF = false;
          }
          can_is_ok = true;
          UpdateSboxStatus(SBOX_ST_VIN, 0);

          break;
      }
    case VIN_POWER_STATUS_HIGH_LV1:
      {
          if(SET_VINVOL_PRINTF)
          {
              Debug_Printf(PRINT_LEVEL_LOG,"now, 16 <= voltage < 28 , high voltage warning!!!\r\n",pcTaskGetName(NULL));
              SET_VINVOL_PRINTF = false;
          }
          UpdateSboxStatus(SBOX_ST_VIN, 1);

          break;
      }
    case VIN_POWER_STATUS_HIGH_LV2:
      {
          if(SET_VINVOL_PRINTF)
          {
              Debug_Printf(PRINT_LEVEL_LOG,"voltage >= 28 , high voltage warning!!!\r\n",pcTaskGetName(NULL));
              SET_VINVOL_PRINTF = false;
          }
          UpdateSboxStatus(SBOX_ST_VIN, 1);

          break;
      }
    case VIN_POWER_STATUS_LOW_LV1:
      {
          if(SET_VINVOL_PRINTF)
          {
              Debug_Printf(PRINT_LEVEL_LOG,"now, 1 < voltage <= 9 , low voltage warning!!!\r\n",pcTaskGetName(NULL));
              SET_VINVOL_PRINTF = false;
          }
          UpdateSboxStatus(SBOX_ST_VIN, 2);

          break;
      }
    case VIN_POWER_STATUS_LV2:
      {
          if(SET_VINVOL_PRINTF)
          {
              Debug_Printf(PRINT_LEVEL_LOG,"now, voltage <= 1 , low voltage warning!!!\r\n",pcTaskGetName(NULL));
              SET_VINVOL_PRINTF = false;
          }
          UpdateSboxStatus(SBOX_ST_VIN, 2);

          break;
      }
    default:
    	break;
    }
}

