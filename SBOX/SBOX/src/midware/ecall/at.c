#include "FreeRTOS.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "global.h"
#include "queue.h"
#include <time.h>
#include "pdu_decode.h"
#include "global.h"
#include "../flash/flash.h"
#include <stdint.h>
#include "at_queue.h"
#include "at.h"
#include "semphr.h"
#include "../cfg/cfg_api.h"
#include "../cfg/cfg_para.h"
#include <stdint.h>
#include "candbc_set.h"
#include "global.h"

extern SemaphoreHandle_t dataMutex;
extern int SCM_START_FLAGE;
extern void SCM_UART_SEND(const char *buf, int len);
extern void BT_UART_SEND(const char *buf, int len);
extern SMS_Deliver_t* sms_deliver_parse(const char *data);
extern  Param_Info PamBuffer;
extern int WriteIntWorkFlash(uint8_t* buf, unsigned int addr, unsigned int WriteNum);
extern  xQueueHandle SCM_SMSQueue,que_to_BT;
extern void SCM_UART_SEND(const char *buf, int len);
//extern AT_CMD_RST at_rst[RST_MAX];
extern int SCM_START_FLAGE;
//extern int scm300b_status;
__attribute__ ((section(".my_data")))AT_INFO_T at_info;
MSD_STATE_t gSmsSendState = MSD_ST_INIT;
int gSmsSendTime = 0;
__attribute__ ((section(".my_data")))static AT_CMD_T cur_at;
int  at_log=0;
TickType_t TtStartRegTime = 0;
TickType_t TtEndRegTime = 0;
//#define SC300B_MODE  //select one mode
#define HUALI_MODE
#ifdef SC300B_MODE
const char MODE_STAET_CHECK[10]="+CGMR";
static const AT_CMD_SEND at_init_cmd[] =
{
    {AT_CREG,        "AT+CREG=1\r\n" }, 
    {AT_DSCI,    	"AT^DSCI=1\r\n" },  
    {AT_DCPI,       "AT^DCPI=1\r\n" },    
    {AT_CPMODE,      "AT^CPMODE=0\r\n" }, 
    //{AT_ARFCN,       "AT^ARFCN?\r\n" },  
   // {AT_TTLOG,       "AT^TTLOG=1\r\n" },
    {AT_CFUN,       "AT+CFUN=5\r\n" },
    {AT_CFUN,       "AT+CFUN=1\r\n" },
    //{AT_DCID,       "AT^DCID\r\n" },
};
const AT_CMD_SEND at_poll_cmd[] =
{
    {AT_CSQ,        "AT+CSQ\r\n" }, 
    {AT_COPS,        "AT+COPS?\r\n" }, 
    {AT_CFUN,       "AT+CFUN?\r\n" },
    {AT_DCID,       "AT^DCID\r\n" },
    {AT_CREG,       "AT+CREG?\r\n" },//AT^DUSIMR=
    {AT_DUSIMR,       "AT^DUSIMR=2\r\n" },
    {AT_CIMI,       "AT+CIMI\r\n" },
    //AT_CIMI   
};
#endif

#ifdef HUALI_MODE   //鐢变簬浣跨敤 mux 锛屾晠鍘绘帀鍏ㄩ儴鐨� \n
//^SIMST: 1
uint8_t at_error_cnt = 0;//记录平时使用中的ERROR
const char MODE_STAET_CHECK[10]="^SIMST: 1";
static const AT_CMD_SEND at_init_cmd_car[] =       //PCM璧癕UX
{
    {AT_CSQ,        "AT\r\n" },
    {AT_CFUN,       "AT+CFUN=1\r\n" },
    //{AT_CFUN,       "AT^VOICEMODE=0\r" },   //杞︽満
    {AT_CFUN,       "AT^VOICEMODE=1\r\n" },   //uart 16K
//    {AT_CIMI,       "AT+CIMI\r\n" },
//    {AT_DCID,       "AT+CCID\r\n" },
//    {AT_CGMR,       "AT+CGMR\r\n" },
    //{AT_CFUN,       "AT^VOICEMODE=5\r" },     //uart 8K
//    {AT_DSCI,       "AT^DSCI=1\r\n" },
//    {AT_DCPI,       "AT+CLIP=1\r\n" },
//    {AT_CPST,       "AT^CPST=1\r\n" },
    {AT_HVER,       "AT^HVER\r\n" },
//    {AT_CGSN,       "AT+CGSN\r\n" },
};

static const AT_CMD_SEND at_init_cmd[] =   //PCM璧拌溅鏈�
{
       {AT_CSQ,        "AT\r\n" },
	    {AT_CFUN,       "AT+CFUN=1\r\n" },
	    //{AT_CFUN,       "AT^VOICEMODE=0\r" },   //杞︽満
	    {AT_CFUN,       "AT^VOICEMODE=1\r\n" },   //uart 16K
//	    {AT_CIMI,       "AT+CIMI\r\n" },
//	    {AT_DCID,       "AT+CCID\r\n" },
//	    {AT_CGMR,       "AT+CGMR\r\n" },
//    {AT_CFUN,       "AT^VOICEMODE=0\r" },   //杞︽満
//    //{AT_CFUN,       "AT^VOICEMODE=1\r\n" },   //uart 16K
//    //{AT_CFUN,       "AT^VOICEMODE=5\r" },     //uart 8K
//    {AT_DSCI,       "AT^DSCI=1\r\n" },
//    {AT_DCPI,       "AT+CLIP=1\r\n" },
//    {AT_CPST,       "AT^CPST=1\r\n" },
    {AT_HVER,       "AT^HVER\r\n" },
//    {AT_CGSN,       "AT+CGSN\r\n" },
//    {AT_DCID,       "AT^PCMMODE=1,0,1,2,0,0,0\r\n" },
//    //{AT_POS,        "AT^POSITION\r"},
//        {AT_CSQ,        "AT+CSQ\r\n" }, 
//    {AT_COPS,        "AT+COPS?\r\n" }, 
//    {AT_CFUN,       "AT+CFUN?\r\n" },
//    {AT_DCID,       "AT^DCID\r\n" },
//    {AT_CREG,       "AT+CREG?\r\n" },//AT^DUSIMR=
//    {AT_DUSIMR,       "AT^DUSIMR=2\r\n" },
};

const AT_CMD_SEND at_poll_cmd[] =  //璇ュ懆鏈熷惊鐜彂閫佺殑AT鏆備笉浣跨敤锛屾尓绉昏嚦鍒濆鍖栨椂鍙戦�佷竴娆�
{
    //{AT_CSQ,        "AT+CSQ\r" },
//    {AT_DCID,       "AT^PCMMODE=1,0,1,2,0,0,0\r\n" },
//    //{AT_POS,        "AT^POSITION\r"},
//        {AT_CSQ,        "AT+CSQ\r\n" },
//        {AT_CFUN,       "AT+CFUN?\r\n" },
//         {AT_CIMI,       "AT+CIMI\r\n" },
//    {AT_DCID,       "AT+CCID\r\n" },
//    {AT_CGMR,       "AT+CGMR\r\n" },
//    {AT_COPS,        "AT+COPS?\r\n" }, 
//    {AT_CFUN,       "AT+CFUN?\r\n" },
//    {AT_DCID,       "AT^DCID\r\n" },
     {AT_CREG,       "AT+CREG?\r\n" },//AT^DUSIMR=
//	 {AT_HVER,       "AT^HVER\r\n" },
//    {AT_DUSIMR,       "AT^DUSIMR=2\r\n" },
    
};
#endif





void   at_test_mode()
{
  SCM_START_FLAGE=1;
  at_info.op_mode=1;
}
 /*****************************************************************************
 *Function   :       trans_date
 *Description:       鏃堕棿鎴宠浆鎹㈠嚱鏁�
 *****************************************************************************/
static void  trans_date(time_t timestamp,int year,int month,int day,int hour,int minute,int second)
{

    struct tm timeinfo = {0};
    timeinfo.tm_year = year - 1900;  // 骞翠唤鏄粠1900骞村紑濮嬭绠楃殑
    timeinfo.tm_mon = month - 1;     // 鏈堜唤浠�0寮�濮嬶紙0琛ㄧず1鏈堬級
    timeinfo.tm_mday = day;
    timeinfo.tm_hour = hour;
    timeinfo.tm_min = minute;
    timeinfo.tm_sec = second;

    timestamp = mktime(&timeinfo);
}
//+CFUN: 1, card_ret=-1069053758
 /*****************************************************************************
 *Function   :       rsp_cfun_fn
 *Description:       瀵笰T鎸囦护杩斿洖鍊� +CFUN鐨勮В鏋愬嚱鏁�
 *****************************************************************************/
extern uint8_t first_cfun1;
extern void module_id_rcvtime_update(unsigned id, uint64_t time64);
extern uint8_t rcv_cfun1;
static void rsp_cfun_fn(const char *response, AT_CMD_ID cmd_id)
{
	unsigned int cfun_temp;
    if (sscanf((char const *)response, "+CFUN: %d,%*s", &cfun_temp))
    {
    	if(at_info.cfun!=cfun_temp)
    	{
    		m_printf("\r\nCFUN change%d->%d;\r\n",at_info.cfun,cfun_temp);
			m_log("\r\nCFUN change%d->%d;\r\n",at_info.cfun,cfun_temp);
			if((at_info.cfun == 0) && (cfun_temp == 1))
			{
				first_cfun1 = 1;
			}
    	}
       // Debug_Printf(PRINT_LEVEL_LOG,"---->CFUN\n" );
    	at_info.cfun=cfun_temp;
    	if(cfun_temp == 0)
		{
			rcv_cfun1 = 0;
		}
    	module_id_rcvtime_update(MODULE_LOST_ID_TT, xTaskGetTickCount());
    }
}
//鎺ユ敹鍒扮煭淇″悗锛屽厛瑙ｇ爜锛岀劧鍚庡彂閫佸埌娑堟伅闃熷垪
//SMS_Deliver_t* sms_deliver_parse(const char *data)
 /*****************************************************************************
 *Function   :       rsp_getcms_fn
 *Description:       瀵笰T鎸囦护杩斿洖鍊� +CMT鐨勮В鏋愬嚱鏁�
 *****************************************************************************/
static void rsp_getcms_fn(const char *response, AT_CMD_ID cmd_id)
{//    sscanf(str, "+CMT: \"\",%d\r\n%[^\n]", &len, data);
  if (sscanf((char const *)response, "+CMT: \"\",%d\r\n%[^\n]",&at_info.sms_len, at_info.sms))
  {
    //log_i(LOG_AT, "CFUN=%d", at_fct.cfun);
    SMS_Deliver_t* SMS_TEMP=NULL;
    SMS_TEMP=sms_deliver_parse(at_info.sms);
    if(SMS_TEMP==NULL){
      Debug_Printf(PRINT_LEVEL_LOG,"DECODE_PDU_ERROR\n" );
      return;
    }
    SMS_HEARD temp;
    strcpy(temp.phnoe_number,SMS_TEMP->oa.number);
    strcpy(temp.data,SMS_TEMP->user_data);
    temp.type=0;
    // temp.time=SMS_TEMP->scts;  闇�瑕佸啀杞崲涓烘椂闂存埑
    //char temp_phone[20]={0};
    snprintf(temp.time,15,"20%02d%02dT%02d%02d%02d",SMS_TEMP->scts.year,SMS_TEMP->scts.month,SMS_TEMP->scts.day,SMS_TEMP->scts.hour,SMS_TEMP->scts.minute,SMS_TEMP->scts.second);
    //scanf(temp_phone,"%d",temp.phnoe_number);
    xQueueSend(SCM_SMSQueue, &temp, 1);
    msg_heard testsms;
    testsms.type=SMS;
    testsms.len=0;
    
    //20230808T190606
    //strcpy(testsms.data,"sms_test");
    xQueueSend(que_to_BT, &testsms, 1);
    sms_deliver_free(SMS_TEMP);
    
  }
}
//"+CLIP: \"15081861005\",160,"",,"",0";

 /*****************************************************************************
 *Function   :       rsp_ata_fn
 *Description:       瀵笰T鎸囦护杩斿洖鍊� +CLIP鐨勮В鏋愬嚱鏁�
 *****************************************************************************/
static void rsp_ata_fn(const char *response, AT_CMD_ID cmd_id)

{
  char  temp[20];
  unsigned long temp_phone_number;
  if (sscanf((char const *)response, "+CLIP: \"%[^\"]", temp))
  {
    msg_heard msg_send;
    msg_send.type=CALL;
    //msg_send.len=strlen(recvmsg.data);
   // sprintf(msg_send.data,"%ld",temp_phone_number);
    strcpy(msg_send.data,temp);
    xQueueSend(que_to_BT, &msg_send, 1);
    //xQueueReceive(que_to_BT, &SCM_STATUS, 1)
      
  }
}
//+CREG:1  
 /*****************************************************************************
 *Function   :       rsp_creg_fn
 *Description:       瀵笰T鎸囦护杩斿洖鍊� +CREG鐨勮В鏋愬嚱鏁�
 *****************************************************************************/
static void rsp_creg_fn(const char *response, AT_CMD_ID cmd_id)
{
#if 1
  static bool once_flag = true;
  unsigned int op_mode_temp;
  if (sscanf((char const *)response, "+CREG: 1,%d", &op_mode_temp))
  {
  	module_id_rcvtime_update(MODULE_LOST_ID_TT, xTaskGetTickCount());
	  if(at_info.op_mode != op_mode_temp)
	  {
		  m_printf("\r\nCREG change%d->%d;\r\n",at_info.op_mode,op_mode_temp);
		  m_log("\r\nCREG change%d->%d;\r\n",at_info.op_mode,op_mode_temp);
	  }
	  at_info.op_mode = op_mode_temp;

	  if(op_mode_temp == 1)
	  {
		  UpdateSboxStatus(SBOX_ST_TTNETWORK, 4);
	  }
	  else if((at_info.cfun == 1) && (3 != GetSboxStatus(SBOX_ST_TTNETWORK))
			  && (4 != GetSboxStatus(SBOX_ST_TTNETWORK)))
	  {
		  if(GetSboxStatus(SBOX_ST_TTNETWORK) != 2)
		  {
			  TtStartRegTime = xTaskGetTickCount();
			  Debug_Printf(PRINT_LEVEL_LOG, "TtStartRegTime = %d \r\n", TtStartRegTime);
		  }

		  UpdateSboxStatus(SBOX_ST_TTNETWORK, 2);
	  }
	  else if(((at_info.op_mode == 0) || (at_info.op_mode == 2)) && (at_info.cfun == 0))
	  {
		  UpdateSboxStatus(SBOX_ST_TTNETWORK, 1);
	  }
//	  Debug_Printf(PRINT_LEVEL_LOG, "CREG: 1,%d", at_info.op_mode);
//    if (at_info.op_mode==1){
//      memcpy(at_info.op_name, "succeed", 7);

//      TickType_t TtEndRegTime = xTaskGetTickCount();
//      UpdateSboxStatus(SBOX_ST_TTNETWORK, 4);
//      UpdateSboxStatus(SBOX_ST_TTREGTIME, (uint16_t)((TtEndRegTime - TtStartRegTime) / 1000));
//      UpdateSboxStatus(SBOX_ST_WORK, 2);
//      Debug_Printf(PRINT_LEVEL_LOG,"AT+CREG sucess\n" );
//      once_flag = true;
//    }
  }
//  else if(sscanf((char const *)response, "+CREG: 0,%d", &at_info.op_mode))
//  {
//	if(at_info.op_mode == 0)
//	{
//		UpdateSboxStatus(SBOX_ST_TTNETWORK, 1);   //保持状态，不进行注网
//		return;
//	}
//	else if(at_info.op_mode==1)
//	{
//	      memcpy(at_info.op_name, "succeed", 7);
//
//	      TtEndRegTime = xTaskGetTickCount();
//	      UpdateSboxStatus(SBOX_ST_TTNETWORK, 4);
//	      UpdateSboxStatus(SBOX_ST_TTREGTIME, (uint16_t)((TtEndRegTime - TtStartRegTime) / 1000));
//	      UpdateSboxStatus(SBOX_ST_WORK, 2);
////	      Debug_Printf(PRINT_LEVEL_LOG,"AT+CREG sucess\n" );
//	      once_flag = true;
//	}
//	else if(at_info.op_mode == 2 && (GetSboxStatus(SBOX_ST_TTNETWORK) == 1 || GetSboxStatus(SBOX_ST_TTNETWORK) == 3))
//	{
//		if(GetSboxStatus(SBOX_ST_TTNETWORK) == 1)
//		{
//			UpdateSboxStatus(SBOX_ST_TTNETWORK, 2);
//		}
//
////		TtStartRegTime = xTaskGetTickCount();
//	}
//	else if(at_info.op_mode == 2 && (GetSboxStatus(SBOX_ST_TTNETWORK) == 4))
//	{
//		UpdateSboxStatus(SBOX_ST_TTNETWORK, 1);
//	}
//
//
//	TtEndRegTime = xTaskGetTickCount();
//
////	if(once_flag)
////		Debug_Printf(PRINT_LEVEL_LOG,"TtEndRegTime = %d, TtStartRegTime = %d\r\n",TtEndRegTime/1000 ,TtStartRegTime/1000 - 30);
//
//	extern int sys_start_time;
//	if(((TtEndRegTime - sys_start_time) >= (2*60*1000) && once_flag))
//	{
//		once_flag = false;
//		if(GetSboxStatus(SBOX_ST_TTNETWORK) != 4 && GetSboxStatus(SBOX_ST_WORK) != 2)
//		{
//			UpdateSboxStatus(SBOX_ST_TTNETWORK, 3);
//			UpdateSboxStatus(SBOX_ST_TTREGTIME, 120);
//			UpdateSboxStatus(SBOX_ST_WORK, 1);
//		}
////		Debug_Printf(PRINT_LEVEL_LOG,"SBOX NOR REGISTER OVER 2 min\r\n" );
//	}
//     // at_info.net_status=1;
//  }
#endif
}
 /*****************************************************************************
 *Function   :       rsp_csq_fn
 *Description:       瀵笰T鎸囦护杩斿洖鍊� +CSQ鐨勮В鏋愬嚱鏁�
 *****************************************************************************/
extern uint8_t tt_reset_cnt;
static void rsp_csq_fn(const char *response, AT_CMD_ID cmd_id)
{                               
    if (sscanf(response, "+CSQ: %d,%*d", &at_info.sig_level))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
    {
    	UpdateSboxStatus(SBOX_ST_TTSIGNAL, at_info.sig_level);
        module_id_rcvtime_update(MODULE_LOST_ID_TT, xTaskGetTickCount());
        tt_reset_cnt = 0;
      //  Debug_Printf(PRINT_LEVEL_LOG, "Get $sigStrength=%d", at_info.sig_level);
    }
}
 /*****************************************************************************
 *Function   :       rsp_cops_fn
 *Description:       瀵笰T鎸囦护杩斿洖鍊� +COPS鐨勮В鏋愬嚱鏁�,鐩墠涓嶉渶瑕佽В鏋怌OPS锛屽洜姝ら鐣欐帴鍙�
 *****************************************************************************/
static void rsp_cops_fn(const char *response, AT_CMD_ID cmd_id)
{
//    int scanf_ret = 0;
//
//  //  memset(at_info.op_name, 0, sizeof(at_info.op_name));
//    /*
//     +COPS: <mode>[,<format>[,<oper>][,<Act>]]
//     Example: +COPS: 0,0,閿熸枻鎷稢HN-UNICOM閿熸枻鎷�,0
//     Act:
//     0          GSM
//     2          UTRAN
//     3          GSM W/EGPRS
//     4          UTRAN W/HSDPA
//     5          UTRAN W/HSUPA
//     6          UTRAN W/HSDPA and HSUPA
//     7          E-UTRAN
//     100        CDMA
//     */
//  //  scanf_ret = sscanf(response, "+COPS: %*[^,],%*[^,],\"%[^\"]\",%d", at_info.op_name,
//                       //&at_info.op_rat);
//
//    if (scanf_ret == 2)
//    {
//       // log_i(LOG_AT, "Get $Op_name=%s", at_info.op_name);
//        //log_i(LOG_AT, "Get $Op_rat=%d", at_info.op_rat);
//    }
//    else
//    {
//      //  memcpy(at_info.op_name, "UNKNOW", 6);
//       // at_info.op_rat = 0x10;
//       // log_i(LOG_AT, "SET $Op_name=%s", at_info.op_name);
//       // log_i(LOG_AT, "SET $Op_rat=%d", at_info.op_rat);
//      //  log_i(LOG_AT, "Get $scanf_ret=%d", scanf_ret);
//    }
}
//^DCID: "89860449602301501147"
 /*****************************************************************************
 *Function   :       rsp_dcid_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊� +DCID鐨勮В鏋愬嚱鏁�,鐩墠涓嶉渶瑕佽В鏋怌OPS锛屽洜姝ら鐣欐帴鍙�
 *****************************************************************************/
extern uint8_t iccidValid, imsiValid;
static void rsp_dcid_fn(const char *response, AT_CMD_ID cmd_id)
{

      char temp[25]={0};
      memset(at_info.uicc_num, 0, sizeof(at_info.uicc_num));
    if (sscanf(response, "+CCID: %s", temp))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
    {
        memcpy(at_info.uicc_num,temp,strlen(temp));

        Debug_Printf(PRINT_LEVEL_LOG, "iccid_19byte[%x]:%s", temp[19], temp);

//        for(uint8_t i = 0; i < 30; i++)
//        {
//        	Debug_Printf(PRINT_LEVEL_LOG, "%02x ", temp[i]);
//        }

        if(temp[19] != 0x00)
        {
        	iccidValid = 1;
        	unsigned int tmp_len = 25;
        	uint8_t tmp_iccid[25] = {0x00};
        	cfg_get_para(CFG_ITEM_ICCID, tmp_iccid, &tmp_len);
        	if(memcmp(temp, tmp_iccid, 20) != 0)
        	{
        		Debug_Printf(PRINT_LEVEL_LOG, "iccid diff\r\n");
        		m_log("new iccid:%s\r\n",temp);
        		del_enter(CFG_ITEM_ICCID, 25, temp);
        	}
        	else
        	{
        		Debug_Printf(PRINT_LEVEL_LOG, "iccid same\r\n");
        	}
        }

        memset(temp,0,20);
    }
}

//^DUSIMU: 1
//rsp_susimr_fn
 /*****************************************************************************
 *Function   :       rsp_dcid_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊� +DCID鐨勮В鏋愬嚱鏁�,鐩墠涓嶉渶瑕佽В鏋怌OPS锛屽洜姝ら鐣欐帴鍙�
 *****************************************************************************/
static void rsp_susimr_fn(const char *response, AT_CMD_ID cmd_id)
{
 
    if (sscanf(response, "^DUSIMU: %d", &at_info.sim_status))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
    {
       Debug_Printf(PRINT_LEVEL_LOG, "GetDUSIMR");
    }

}
 /*****************************************************************************
 *Function   :       rsp_dsci_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊� +DSCI鐨勮В鏋愬嚱鏁�
 *****************************************************************************/
extern void ble_protocol_send1(uint8_t *data, uint8_t len);
//extern bool NowIsCallMustCloseDebugPrintf;
//extern MSD_STATE_t msdState;
extern AUTO_ECALL_STATE_t ecallState;
uint8_t call_orig = 0;
//extern void update_bt_recv_time();
static void rsp_dsci_fn(const char *response, AT_CMD_ID cmd_id)
{
    Debug_Printf(PRINT_LEVEL_LOG,"rsp_dsci_fn\r\n");
    int a,type,status;
    char number[20]={0};
//    char temp[25]={0};
    if (sscanf(response, "^DSCI: %d,%d,%d,%*[^,],%*[^,],\"%[^\"]\"",&a,&type,&status,number))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
    {
    	call_orig = status;
        Debug_Printf(PRINT_LEVEL_LOG,"GET_DSCI:a=%d  type=%d  status=%d number=%s\r\n",a,type,status,number);
        m_log("%s", response);
        m_log("DSCI:a=%d  type=%d  status=%d number=%s\r\n",a,type,status,number);

//        if(call_orig == 2)
//        {
//        	//ATD拨号状态
//        	update_bt_recv_time();
//        }
//        if( status==0 ) //call phone  -CW
//        {
//            NowIsCallMustCloseDebugPrintf = true;
//            if(ecallState != ECALL_ST_INIT)
//            {
//            	Set_SBox_CANID_0x545(msdState, ECALL_ST_LINE);
//            }
//        }
//        else if(status==6)//无论是主动挂断还是被动挂断都要返回挂断
//        {
//            NowIsCallMustCloseDebugPrintf = false;
//            if(ecallState != ECALL_ST_INIT)
//            {
//            	Set_SBox_CANID_0x545(msdState, ECALL_ST_HANGUP);
//            }
//            ecallState = ECALL_ST_INIT;
//            Debug_Printf(PRINT_LEVEL_LOG,"call down from rsp_dsci_fn... \r\n");
//        }
//        else if(status==2)
//        {
//        	if(ecallState != ECALL_ST_INIT)
//        	{
//            	Set_SBox_CANID_0x545(msdState, ECALL_ST_DIALING);
//        	}
//        }
//        else if(status==3)
//        {
//        	if(ecallState != ECALL_ST_INIT)
//        	{
//        		Set_SBox_CANID_0x545(msdState, ECALL_ST_RING);
//        	}
//        }
    }
}

 /*****************************************************************************
 *Function   :       rsp_cimi_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊� +CIMI鐨勮В鏋愬嚱鏁�
 *****************************************************************************/
extern bool atdflag;
static void rsp_cimi_fn(const char *response, AT_CMD_ID cmd_id)
{
	char temp[20] = {0x00};
	memset(at_info.imsi_num,0,sizeof(at_info.imsi_num));
    if (sscanf(response, "+CIMI: %s", temp))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
    {
        memcpy(at_info.imsi_num,temp,strlen(temp));
        
        Debug_Printf(PRINT_LEVEL_LOG, "imsi_15byte[%x]:%s", temp[14], temp);

//        for(uint8_t i = 0; i < 30; i++)
//        {
//        	Debug_Printf(PRINT_LEVEL_LOG, "%02x ", temp[i]);
//        }
        if(temp[14] != 0x00)
        {
        	imsiValid = 1;
        	unsigned int tmp_len = 20;
        	uint8_t tmp_imsi[20] = {0x00};
        	cfg_get_para(CFG_ITEM_IMSI, tmp_imsi, &tmp_len);
        	if(memcmp(temp, tmp_imsi, 16) != 0)
        	{
        		Debug_Printf(PRINT_LEVEL_LOG, "imsi diff\r\n");
        		m_log("new imsi:%s\r\n", at_info.imsi_num);
        		del_enter(CFG_ITEM_IMSI, 20, at_info.imsi_num);
        	}
        	else
        	{
        		Debug_Printf(PRINT_LEVEL_LOG, "imsi same\r\n");
        	}
        }

        memset(temp,0,20);
//        unsigned int length = 20;
//        uint8_t tmp_imsi[20] = {0x00};
//
//        cfg_get_para(CFG_ITEM_IMSI, tmp_imsi, &length);
//        if(strncmp(tmp_imsi, at_info.imsi_num, strlen(at_info.imsi_num) - 2))
//        {
//        	Debug_Printf(PRINT_LEVEL_LOG,"save imsi info.\r\n");
//        	del_enter(CFG_ITEM_IMSI, 20, at_info.imsi_num);
//        }
    }

}
//rsp_cgmr_fn
//       memcpy(at_info.version_of_scm,p+6,(strlen(p)-6));
//       Debug_Printf(PRINT_LEVEL_LOG, "at_info.version_of_scm:%s",at_info.version_of_scm);
      //+CGMR:MSC06A_HLS_VS1.0.45_B6823724_2307251412
//       if (sscanf(buf, "%*[^+]CGMR:%[^\"]", temp))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
//    {
//
//
//       memset(temp,0,20);
//    }
static void rsp_cgmr_fn(const char *response, AT_CMD_ID cmd_id)
{
//  char temp[50]={0};
  //memset(&at_info.version_of_scm,sizeof(at_info.version_of_scm));
  //+CGMR: HWA BP HS 2.1.0.240520
  // +CGMR: HWA BP HS 2.1.0.240520
   memcpy(at_info.version_of_scm,&response[7],strlen(response)-7);

   unsigned int length = 30;
   uint8_t tmp_version[30] = {0x00};

   cfg_get_para(CFG_ITEM_TT_SW_VERSION, tmp_version, &length);

   if(memcmp(tmp_version, at_info.version_of_scm, strlen(at_info.version_of_scm) - 8))
   {
	   Debug_Printf(PRINT_LEVEL_LOG,"old tt soft version %s\r\n", tmp_version);
	   Debug_Printf(PRINT_LEVEL_LOG,"new tt soft version %s\r\n", at_info.version_of_scm);
	   Debug_Printf(PRINT_LEVEL_LOG,"save tt soft version.\r\n");
	   m_log("old tt soft version %s\r\n", tmp_version);
	   m_log("new tt soft version %s\r\n", at_info.version_of_scm);
	   del_enter(CFG_ITEM_TT_SW_VERSION, 30, at_info.version_of_scm);
   }
}

static void rsp_hver_fn(const char *response, AT_CMD_ID cmd_id)
{
    char temp[30]={0};
    memcpy(temp,&response[7], strlen(response) - 7);

    unsigned int length = 30;
    uint8_t tmp_version[30] = {0x00};

    cfg_get_para(CFG_ITEM_TT_HW_VERSION, tmp_version, &length);

    if(memcmp(tmp_version, temp, strlen(temp) - 8))
    {
        Debug_Printf(PRINT_LEVEL_LOG,"old tt hard version %s\r\n", tmp_version);
        Debug_Printf(PRINT_LEVEL_LOG,"new tt hard version %s\r\n", temp);
    	Debug_Printf(PRINT_LEVEL_LOG,"save tt hard version.\r\n");
    	m_log("old tt hard version %s\r\n", tmp_version);
    	m_log("new tt hard version %s\r\n", temp);
    	del_enter(CFG_ITEM_TT_HW_VERSION, 30, temp);
    }
}

/*
 * ^MODE: 15,0 ---->注网中，可认为开始注网
 * ^MODE: 15,8 ---->注网成功
 */
static void rsp_mode_fn(const char *response, AT_CMD_ID cmd_id)
{
	uint8_t regstates = 1;
	if (sscanf((char const *)response, "^MODE: 15,%d", &regstates))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "^MODE: 15,%d\r\n", regstates);
		m_log("^MODE: 15,%d\r\n", regstates);
		if(regstates == 0)
		{
			at_info.op_mode = 0;
			UpdateSboxStatus(SBOX_ST_TTNETWORK, 2);
			TtStartRegTime = xTaskGetTickCount();
		}
		else if(regstates == 8)
		{
			at_info.op_mode = 1;
			TtEndRegTime = xTaskGetTickCount();
			UpdateSboxStatus(SBOX_ST_TTNETWORK, 4);
//			UpdateSboxStatus(SBOX_ST_WORK, 2);
			Debug_Printf(PRINT_LEVEL_LOG, "TtEndRegTime = %d \r\n", TtEndRegTime);
			Debug_Printf(PRINT_LEVEL_LOG, "Reg time = %d \r\n", (uint16_t)((TtEndRegTime - TtStartRegTime) / 1000));
			UpdateSboxStatus(SBOX_ST_TTREGTIME, (uint16_t)((TtEndRegTime - TtStartRegTime) / 1000));
		}
	}
}

/*
 * ^NWREJ: ---->注网失败
 */
static void rsp_nwrej_fn(const char *response, AT_CMD_ID cmd_id)
{
	uint8_t regstates = 1;
	if (memcmp(response, "^NWREJ:", strlen("^NWREJ:")) == 0)
	{
//		UpdateSboxStatus(SBOX_ST_WORK, 1);
		UpdateSboxStatus(SBOX_ST_TTNETWORK, 3);
		UpdateSboxStatus(SBOX_ST_TTREGTIME, 0);
	}
	m_log("%s", response);
}

extern uint8_t imeiValid;
uint8_t set_tt_imei = 0;
static void rsp_cgsn_fn(const char *response, AT_CMD_ID cmd_id)
{
/*目前无法读出IMEI*/
    char temp[20]={0};
    if (sscanf(response, "+CGSN: %s", strlen("+CGSN:")))
    {
    	memcpy(temp, &response[7], 16);
    	Debug_Printf(PRINT_LEVEL_LOG, "imei:%s\0", temp);
    	if(memcmp(temp, "86994008", 8) == 0)
    	{
    		imeiValid = 1;
    		set_tt_imei = 0;
        	unsigned int tmp_len = 16;
        	uint8_t tmp_imei[20] = {0};
        	cfg_get_para(CFG_ITEM_IMEI_TT, tmp_imei, &tmp_len);
		   if(memcmp(tmp_imei, temp, 16))
		   {
			   Debug_Printf(PRINT_LEVEL_LOG,"old tt imei %s\r\n", tmp_imei);
			   Debug_Printf(PRINT_LEVEL_LOG,"new tt imei %s\r\n", temp);
			   Debug_Printf(PRINT_LEVEL_LOG,"save tt imei.\r\n");
			   m_log("old tt imei %s\r\n", tmp_imei);
			   m_log("new tt imei %s\r\n", temp);
			   cfg_set_para(CFG_ITEM_IMEI_TT, temp, 16);
		   }
    	}
    	else
    	{
    		set_tt_imei = 1;
    	}
    }
}

uint8_t sim_tmp_status = 0;
extern uint8_t tt_sim_reset_cnt;
uint8_t sim0_cnt = 0;
static void rsp_simst_fn(const char *response, AT_CMD_ID cmd_id)
{
	uint8_t simst = 0;
    if (sscanf(response, "^SIMST: %d", &simst))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
    {
    	module_id_rcvtime_update(MODULE_LOST_ID_TT, xTaskGetTickCount());
    	if(simst == 1)
    	{
    		UpdateSboxStatus(SBOX_ST_SIM, 0);
    		sim_tmp_status = 0;
    	}
    	else
    	{
    		if(sim0_cnt <= 5)
    		{
    			sim0_cnt++;
    		}
    		else
    		{
    			sim0_cnt = 0;
    			sim_tmp_status = 1;

        		if(tt_sim_reset_cnt > 0)
        		{
        			 UpdateSboxStatus(SBOX_ST_SIM, 1);
        		}
    		}
    	}
    }
//    Debug_Printf(PRINT_LEVEL_LOG,"recv simst = %d\r\n", simst);
/*目前无法读出IMEI*/
//    char temp[20]={0};
//    memcpy(temp,&response[7], 20);
//    del_enter(CFG_ITEM_IMEI, 20, temp);
}
static void rsp_cpexcept_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "^CPEXCEPT:", strlen("^CPEXCEPT:")) == 0)
	{
//		UpdateSboxStatus(SBOX_ST_WORK, 1);
		UpdateSboxStatus(SBOX_ST_TTNETWORK, 3);
		UpdateSboxStatus(SBOX_ST_TTREGTIME, 0);
		tt_reset_flag = true;//发现^CPEXCEPT直接重启模组
	}
	m_log("%s", response);
	m_printf("%s", response);
}

uint8_t ecall_msd_statues = 0;
static void rsp_cmgs_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "+CMGS:", strlen("+CMGS:")) == 0)
	{
		Debug_Printf(PRINT_LEVEL_LOG, "send message ok. by cmgs\r\n", response);
		m_log("send message ok. by cmgs %s\r\n", response);
		send_cmgs_error_cnt = 0;
		gSmsSendState = MSD_ST_OK;

		if((ecallState > ECALL_ST_INIT) && (ecallState < ECALL_ST_END))
		{
			ecall_msd_statues = 1;
		}
	}
}

static void rsp_cds_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "CDS:", strlen("CDS:")) == 0)
	{
		Debug_Printf(PRINT_LEVEL_LOG, "send message ok. by cds\r\n");
		gSmsSendState = MSD_ST_OK;
		m_log("send message ok. by cds %s\r\n", response);
		send_cmgs_error_cnt = 0;

		if((ecallState > ECALL_ST_INIT) && (ecallState < ECALL_ST_END))
		{
			ecall_msd_statues = 1;
		}
	}
}

static void rsp_cpst_fn(const char *response, AT_CMD_ID cmd_id)
{
	//^CPST: 99,0,1,93
	if (memcmp(response, "^CPST:", strlen("^CPST:")) == 0)
//	uint8_t signal = 0;
//	uint8_t par_2 = 0;
//	uint8_t par_3 = 0;
//	uint8_t par_4 = 0;
//	if (sscanf((char const *)response, "^CPST: %d,%d,%d,%d", &signal, &par_2, &par_3, &par_4))
	{
		if(14 < strlen(response))
		{
			m_log("%s", response);
		}
	}
}

static void rst_cms_error_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "+CMS ERROR:", strlen("+CMS ERROR:")) == 0)
	{
		m_log("%s", response);
		m_printf("\r\n%s", response);
	}
}

static void rst_cme_error_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "+CME ERROR:", strlen("+CME ERROR:")) == 0)
	{
		m_log("%s", response);
		m_printf("\r\n%s", response);
	}
}

static void rsp_error_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "ERROR", strlen("ERROR")) == 0)
	{
		scm_error_cnt++;
		m_log("%s", response);
			m_printf("\r\n---->SCMrcv:%s", response);
			m_printf("\r\n");
		if(SCM_START_FLAGE == 1)
		{
			if(rcv_cmgs == 1) //app发短信
			{
				send_cmgs_error_cnt++;
			}
			else
			{
				at_error_cnt++;
			}
		}
		if(send_cmgs_error_cnt >1)
		{
			m_printf("send cmgs error,do tt rst!\r\n");
			m_log("send cmgs error,do tt rst!\r\n");
			tt_reset_flag = true;
			send_cmgs_error_cnt = 0;
		}
		if(at_error_cnt >2)
		{
			m_printf("scm at error,do tt rst!\r\n");
			m_log("scm at error,do tt rst!\r\n");
			tt_reset_flag = true;
			at_error_cnt = 0;
		}
	}
}

static void rsp_srchrslt_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "^SRCHRSLT", strlen("^SRCHRSLT")) == 0)
	{
		m_log("%s", response);
	}
}
static void rsp_ok_fn(const char *response, AT_CMD_ID cmd_id)
{
	if (memcmp(response, "OK", strlen("OK")) == 0)
	{
		at_error_cnt = 0;
	}
}

const AT_CMD_RSP at_map[AT_CMD_ID_MAX] =
{
    /*CMD_ID*/      /*CMD_NAME*/    /*RSP_STR*/     /*timeout*/  /*rsp_fn*/
    {ATE,           "ATE",         NULL,           AT_TIMEOUT1, NULL    },
    {ATI,           "ATI",          "Revision:",    AT_TIMEOUT1, NULL    },
    {ATD,           "ATD",          NULL,           AT_TIMEOUT1, NULL    },
    {ATA,           "ATA",          "+CLIP",           AT_TIMEOUT1, rsp_ata_fn  },
    {ATH,           "ATH",          NULL,           AT_TIMEOUT1, NULL   },
    {AT_CFUN,       "AT+CFUN",      "+CFUN",           AT_TIMEOUT1, rsp_cfun_fn},
    {AT_CMGS,        "AT+CMGS",      "+CMGS:",      AT_TIMEOUT1, rsp_cmgs_fn   },
    {CMT,                "AT+CMGS",      "+CMT:",      AT_TIMEOUT1, rsp_getcms_fn   },
    {AT_CREG,           "AT+CREG",         "+CREG",           AT_TIMEOUT1, rsp_creg_fn    },
    {AT_DSCI,           "AT^DSCI",         "^DSCI:",           AT_TIMEOUT1, rsp_dsci_fn    },
    {AT_DCPI,           "AT^DCPI",         NULL,           AT_TIMEOUT1, NULL    },
    {AT_CPMODE,           "AT^CPMODE?",         NULL,           AT_TIMEOUT1, NULL    },
    {AT_ARFCN,           "AT^ARFCN",         NULL,           AT_TIMEOUT1, NULL    },
    {AT_TTLOG,           "AT^TTLOG",         NULL,           AT_TIMEOUT1, NULL    },
    {AT_CSQ,           "AT+CSQ",         "+CSQ:",           AT_TIMEOUT1, rsp_csq_fn    },
    {AT_COPS,           "AT+COPS?",         "+COPS:",           AT_TIMEOUT1, rsp_cops_fn    },
    {AT_DCID,           "AT+CCID",         "+CCID",           AT_TIMEOUT1, rsp_dcid_fn    },
    {AT_CMGF,           "AT+CMGF",         NULL,           AT_TIMEOUT1, NULL    },
    {AT_DUSIMR,           "AT^DUSIMR",         "^DUSIMU",           AT_TIMEOUT1, rsp_susimr_fn    },
    {AT_CIMI,           "AT+CIMI",         "+CIMI:",           AT_TIMEOUT1, rsp_cimi_fn    },//AT_CGMR
    {AT_CGMR,           "AT+CGMR",         "+CGMR:",           AT_TIMEOUT1, rsp_cgmr_fn    },
    {AT_HVER,           "AT^HVER",         "^HVER:",           AT_TIMEOUT1, rsp_hver_fn    },
    {AT_CGSN,           "AT+CGSN",         "+CGSN:",           AT_TIMEOUT1, rsp_cgsn_fn    },
    {AT_MODE,           "AT^MODE",         "^MODE:",          AT_TIMEOUT1, rsp_mode_fn    },
	{AT_NWREJ,           "AT^NWREJ:",       "^NWREJ:",     AT_TIMEOUT1, rsp_nwrej_fn    },
	{AT_SIMST,           "^SIMST:",         "^SIMST:",        AT_TIMEOUT1, rsp_simst_fn    },
	{AT_ERROR,           "^CPEXCEPT:",       "^CPEXCEPT:",        AT_TIMEOUT1, rsp_cpexcept_fn    },
	{AT_CDS,             "CDS:",              "CDS:",        AT_TIMEOUT1, rsp_cds_fn    },
	{AT_CPST,            "^CPST:",          "^CPST:",        AT_TIMEOUT1, rsp_cpst_fn    },
	{AT_CME_ERR,        "+CME ERROR:",     "+CME ERROR:",        AT_TIMEOUT1, rst_cme_error_fn    },
	{AT_CMS_ERR,        "+CMS ERROR:",     "+CMS ERROR:",        AT_TIMEOUT1, rst_cms_error_fn    },
	{AT_ERR,            "ERROR",          "ERROR",        AT_TIMEOUT1, rsp_error_fn    },
	{AT_SRCH,           "^SRCHRSLT",     "^SRCHRSLT",        AT_TIMEOUT1, rsp_srchrslt_fn    },
	{AT_OK,           "OK",     "OK",        AT_TIMEOUT1, rsp_ok_fn    },
    //{AT_POS,            "AT^POSITION",      "^POSITION:",     AT_TIMEOUT1, rsp_pos_fn    },
};
 /*****************************************************************************
 *Function   :       rst_ok_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊奸敊璇俊鎭负OK鐨勫鐞嗗嚱鏁帮紝棰勭暀鎺ュ彛
 *****************************************************************************/
static void rst_ok_fn(const char *response, AT_CMD_ID cmd_id)
{
    if (cmd_id == ATD)
    {
        //at_call.atd_err_cnt = 0;
    }


    return;
}
 /*****************************************************************************
 *Function   :       rst_error_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊奸敊璇俊鎭负ERROR鐨勫鐞嗗嚱鏁帮紝棰勭暀鎺ュ彛
 *****************************************************************************/
static void rst_error_fn(const char *response, AT_CMD_ID cmd_id)
{
    if (cmd_id == ATD)
    {
       // at_call.atd_err_cnt++;
    }

    return;
}
 /*****************************************************************************
 *Function   :       rst_call_error_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊奸敊璇俊鎭负NO CARRIER鐨勫鐞嗗嚱鏁帮紝棰勭暀鎺ュ彛
 *****************************************************************************/
static void rst_call_error_fn(const char *response, AT_CMD_ID cmd_id)
{
    if (cmd_id == ATD)
    {
        //at_call.atd_err_cnt++;
    }

    return;
}
 /*****************************************************************************
 *Function   :       rst_cms_error_fn
 *Description:      瀵笰T鎸囦护杩斿洖鍊奸敊璇俊鎭负+CMS ERROR鐨勫鐞嗗嚱鏁帮紝棰勭暀鎺ュ彛
 *****************************************************************************/
//static void rst_cms_error_fn(const char *response, AT_CMD_ID cmd_id)
//{
    //unsigned int code;


  
//    if (sscanf((char const *) response, "+CMS ERROR: %u", &code) == 1)
//    {
//        printf( "+CMS ERROR: %u", code);
//
//        if (310 == code || 313 == code || 315 == code)
//        {
//            // 2: sim fault
//            //at_set_sim_status(2);
//        }
//    }
//}


const AT_CMD_RST at_rst[RST_MAX] =
{
    /*RST_ID*/      /*RST_STR*/     /*rst_fn*/
    {RST_OK,        "OK",           rst_ok_fn,          },
    {RST_CMS_ERR,   "+CMS ERROR:",  rst_cms_error_fn,   },
    {RST_CME_ERR,   "+CME ERROR:",  NULL,   },
    {RST_ERR,       "ERROR",        rst_error_fn,       },
    {RST_CALL_ERR,  "NO CARRIER",   rst_call_error_fn,  },
};



 /*****************************************************************************
 *Function   :       at_poll_cmd_proc
 *Description:      閫氳繃at_poll_cmd鍒楄〃鎻愬嚭棰勮寰幆鍙戦�佺殑AT鎸囦护姹犵殑鍑芥暟
 *****************************************************************************/
void at_poll_cmd_proc(void)
{
    static uint8_t step_max = sizeof(at_poll_cmd) / sizeof(at_poll_cmd[0]);
    static uint8_t poll_step = 0;

    AT_CMD_T AT;
    memset(&AT, 0, sizeof(AT_CMD_T));

    AT.id  = at_poll_cmd[poll_step].id;
    AT.len = strlen((uint8_t const *) at_poll_cmd[poll_step].name);
    snprintf((uint8_t *) AT.str, AT_CMD_SIZE_MAX, (uint8_t const *) at_poll_cmd[poll_step].name);

	uint8_t respond[10];
	uint8_t expect[3]="OK";
	//send_at(NULL,at_poll_cmd[poll_step].name,expect,respond,10,1);
    at_send_enable(&AT, AT_HIGH_PRI);
    poll_step = (poll_step + 1) % step_max;

    return;
}

#include "../midware/pm/power.h"
extern void HuaLi_power_off();
extern void TT_init();
extern void bt_power_init();
extern void sys_reset(void);
extern void PowerCtrlX(MCU_DEVICE device,POWER_STATE state);
 /*****************************************************************************
 *Function   :       TT_MUX_RESET
 *Description:      MUX閫氶亾鏈缓绔嬫垚鍔熸椂锛孴T澶嶄綅锛岃摑鐗欏浣嶏紝MCU閲嶅惎
 *****************************************************************************/
void TT_MUX_RESET()
{
    HuaLi_power_off();
    //TT_init();
    
    PowerCtrlX(BT_PWR_EN,OFF);
    //bt_power_init();
    
    sys_reset();
}

 /*****************************************************************************
 *Function   :       auto_at_check
 *Description:      寰幆璋冪敤at_poll_cmd_proc()鍑芥暟鍙戦�侀璁続T鎸囦护
 *****************************************************************************/
extern void DLC_init();
extern bool open_mux_ok;
void  auto_at_check()
{
    static uint8_t mux_fail_cnt= 0;
  uint8_t cnt = sizeof(at_poll_cmd) / sizeof(at_poll_cmd[0]);

    for(int i=0;i<cnt;i++)
    {
    	if(atdflag)//atd后不再发
    	{
      at_poll_cmd_proc();
    	}
    }
    
//    if(open_mux_ok == false)
//    {
//        mux_fail_cnt++;
//        Debug_Printf(PRINT_LEVEL_LOG,"MUX Number of initialization failures %d!!!\r\n", mux_fail_cnt);
//        DLC_init();
//        
//        if(mux_fail_cnt > 3)
//        {
//            Debug_Printf(PRINT_LEVEL_LOG,"TT BT MCU modules are powered off!!!\r\n");
//
//            TT_MUX_RESET();
//        }
//      //open_mux_ok = true;
//    }
}

 /*****************************************************************************
 *Function   :       at_cfun
 *Description:      鍙戦�丄T鎸囦护锛氳缃ā鍧楁ā寮忥紝0涓烘渶灏忓姛鑳芥ā寮忥紝1涓烘甯稿伐浣滄ā寮�
 *****************************************************************************/
void at_cfun(AT_CMD_T *at, uint32_t *op)
{
    if (NULL == op)
    {
        snprintf((uint8_t *)at->str, AT_CMD_SIZE_MAX, "%s?\r\n", at_map[AT_CFUN].name);
    }
    else
    {
        snprintf((uint8_t *)at->str, AT_CMD_SIZE_MAX, "%s=%u\r\n", at_map[AT_CFUN].name, *op);
    }

    at->id  = AT_CFUN;
    at->len = strlen((const uint8_t *)at->str);
}
 /*****************************************************************************
 *Function   :       at_atd
 *Description:      鍙戦�丄T鎸囦护锛氭嫧鎵撴寚瀹氱數璇濆彿鐮�
 *****************************************************************************/
void at_atd(AT_CMD_T *at, uint8_t *op)
{
    if (NULL == op)
    {
        snprintf((uint8_t *)at->str, AT_CMD_SIZE_MAX, "%s10086\r\n", at_map[ATD].name);
    }
    else
    {
        snprintf((uint8_t *)at->str, AT_CMD_SIZE_MAX, "%s%s\r\n", at_map[ATD].name, op);
    }

    at->id  = ATD;
    at->len = strlen((const uint8_t *)at->str);
}
 /*****************************************************************************
 *Function   :       at_cmgs
 *Description:      鍙戦�丄T鎸囦护锛氬彂閫佹寚瀹氱煭淇�
 *****************************************************************************/
void at_cmgs(AT_CMD_T *at, uint8_t *op,uint32_t len)
{
    memset(at->str,0,sizeof(at->str));
    uint32_t temp=(len/2)-1;
    snprintf((uint8_t *)at->str, AT_CMD_SIZE_MAX, "%s=%d \r\n%s", at_map[AT_CMGS].name, temp,op);
    
   // SCM_UART_SEND(at->str,strlen((const uint8_t *)at->str));
    char end_code[2]={0x1A,'\0'};
    strcat(at->str,end_code);
   // SCM_UART_SEND(end_code,strlen(end_code));
    
    
    at->id  = AT_CMGS;
    at->len = strlen((const uint8_t *)at->str);
}
 /*****************************************************************************
 *Function   :       at_ata
 *Description:      鍙戦�丄T鎸囦护锛氬簲绛旀潵鐢电數璇�
 *****************************************************************************/
void at_ata(AT_CMD_T *at)
{

    snprintf((uint8_t *)at->str, AT_CMD_SIZE_MAX, "%s\r\n", at_map[ATA].name);

    at->id  = AT_CMGS;
    at->len = strlen((const uint8_t *)at->str);
}
 /*****************************************************************************
 *Function   :       at_ath
 *Description:      鍙戦�丄T鎸囦护锛氭寕鏂綋鍓嶇殑閫氳瘽
 *****************************************************************************/
void at_ath(AT_CMD_T *at)
{

    snprintf((uint8_t *)at->str, AT_CMD_SIZE_MAX, "%s\r\n", at_map[ATH].name);

    at->id  = AT_CMGS;
    at->len = strlen((const uint8_t *)at->str);
}







 /*****************************************************************************
 *Function   :       at_init_cmd_proc
 *Description:      杩愯鍒濆鍖朅T鎸囦护闆�
 *****************************************************************************/
void at_init_cmd_proc(void)
{

    static unsigned char step_max = sizeof(at_init_cmd_car) / sizeof(at_init_cmd_car[0]);
    static unsigned char init_step = 0;
    at_init_queue();
    AT_CMD_T AT;
    at_info.send_sms_cnt=PamBuffer.config_param.num_message;
    memset(&at_info,0,sizeof(at_info));
    memset(&AT, 0, sizeof(AT_CMD_T));
    int i;
   for(i=0;i<step_max;i++)
   { 
    if(muxorcar_select)
    {
       AT.id = at_init_cmd[i].id;
       AT.len = strlen((char const *) at_init_cmd[i].name);
       snprintf((char *) AT.str, AT_CMD_SIZE_MAX,(char const *) at_init_cmd[i].name);
    }
    else 
    {
       AT.id = at_init_cmd_car[i].id;
       AT.len = strlen((char const *) at_init_cmd_car[i].name);
       snprintf((char *) AT.str, AT_CMD_SIZE_MAX,(char const *) at_init_cmd_car[i].name);
    }

    at_send_enable(&AT, AT_HIGH_PRI);
   }
    return;
}





 /*****************************************************************************
 *Function   :       at_port_dev_send
 *Description:      鍙戦�丄T鎸囦护鍒版寚瀹氫覆鍙�
 *****************************************************************************/
static int at_port_dev_send(unsigned char *buf, unsigned int len)
{

      while(1)
      {
        if(xSemaphoreTake(dataMutex, portMAX_DELAY) == pdTRUE)
        {
          SCM_UART_SEND(buf,len);
          if(at_log==1){
         // Debug_Printf(PRINT_LEVEL_LOG,"----->send_at:%s", buf);
          }
          //memset(buf,0,len);
//          scm300b_status=1;
          
          xSemaphoreGive(dataMutex);
          return 1;
        
        }
        vTaskDelay(5000 / portTICK_PERIOD_MS); 
        
      }
      
      
      
    
}

 /*****************************************************************************
 *Function   :       at_send_enable
 *Description:      鏍规嵁浼樺厛绾ц繘琛屽叆闃熸搷浣滃嚱鏁�
 *****************************************************************************/
void at_send_enable(const AT_CMD_T *at, AT_PRIORITY prior)
{
    if (NULL == at)
    {
        return;
    }
    if (prior == AT_HIGH_PRI && !at_is_full(&at_high))
    {
        at_enqueue(&at_high, at);
    }
//    else if (prior == AT_NOR_PRI && !at_is_full(&at_normal))
//    {
//       // at_enqueue(&at_normal, at);
//    }
    else
    {
       if(prior == AT_HIGH_PRI)
        {
            Debug_Printf(PRINT_LEVEL_LOG,"at queue[%u] [%d] [%d] is full!", prior,at_high.head,at_high.tail);

       }
//       else
//        {
//           //DEBUG("at queue[%u] [%d] [%d] is full!", prior,at_normal.head,at_normal.tail);
//			Debug_Printf(PRINT_LEVEL_LOG,"at queue[%u] [%d] [%d] is full!", prior,at_normal.head,at_normal.tail);
//        }
       }
    return;
}

 /*****************************************************************************
 *Function   :       at_send_proc
 *Description:      鏍规嵁浼樺厛绾ц繘琛屽嚭闃熸搷浣滃嚱鏁�
 *****************************************************************************/
static void at_send_proc()
{
    AT_CMD_T AT;
    //memset(&AT, 0, sizeof(AT_CMD_T));


    if (!at_is_empty(&at_high))
    {
        at_dequeue(&at_high, &AT);
    }
//    else if (!at_is_empty(&at_normal))
//    {
//        at_dequeue(&at_normal, &AT);
//    }
    else
    {
        //log("at queue is empty");
		//Debug_Printf(PRINT_LEVEL_LOG,"at queue is empty");
        return;
    }

    //Debug_Printf(PRINT_LEVEL_LOG,"at queue num =[%d,%d]", at_queue_get_len(&at_normal),
    //at_queue_get_len(&at_high);

//
//    cur_at.id  = AT.id;
//    cur_at.len = AT.len;
//
//    memset(cur_at.str, 0, sizeof(cur_at.str));
//    memcpy(cur_at.str, AT.str, AT.len);
  //  Debug_Printf(PRINT_LEVEL_LOG,"AT:%s    len:%d", AT.str,AT.len);
//    if(AT.id == AT_CFUN)
//    {
//    	UpdateSboxStatus(SBOX_ST_TTNETWORK, 2);
//    	TtStartRegTime = xTaskGetTickCount();
//    }
    at_port_dev_send((unsigned char *) AT.str, AT.len);
    
   

}


static int  start_flage=0;
 /*****************************************************************************
 *Function   :       at_handler_from_port
 *Description:      鏍规嵁涓插彛杩斿洖鍊煎垽鏂槸鍚︽ā鍧楀紑鏈猴紝骞惰В鏋愪覆鍙ｈ繑鍥炲��
 *****************************************************************************/
void at_handler_from_port(unsigned char *buf, unsigned int len)
{
    unsigned int i = 0;
    char *p = NULL;
    if (NULL == buf || (strlen("\r\n") >= len))
    {
        return;
    }
    p =strstr((char *) buf, MODE_STAET_CHECK);
    if(p && start_flage ==0)
    {
      SCM_START_FLAGE=1;
      UpdateSboxStatus(SBOX_ST_SIM, 0);
      start_flage =1;
      Debug_Printf(PRINT_LEVEL_LOG,"--->SCM_OPEN!!!!!!--------------------------\r\n");   
      at_info.sim_status=1;
      at_init_cmd_proc();
     // char temp[50]={0};
//       memcpy(at_info.version_of_scm,p+6,(strlen(p)-6));
//       Debug_Printf(PRINT_LEVEL_LOG, "at_info.version_of_scm:%s",at_info.version_of_scm);
      //+CGMR:MSC06A_HLS_VS1.0.45_B6823724_2307251412
//       if (sscanf(buf, "%*[^+]CGMR:%[^\"]", temp))  //閸欐牔绔存稉顏勬嫹閻ｃ儰绔存稉?
//    {
//      
//       
//       memset(temp,0,20);
//    }
    }
    
    //閲嶇偣姝ｇ‘杩斿洖鎯呭喌  1.ATD纭繚鎺ュ惉浜嗕箣鍚庯紝璁╄摑鐗欐ā鍧楀彂閫丄T#CI
    /* at result parse  鍏堣В鏋愭姤閿欑殑鎯呭喌 */
//    for (i = 0; i < RST_MAX; i++)
//    {
//        p = strstr((char *) buf, (char *) at_rst[i].rst_str);
//
//        if (p)
//        {
//            at_rst[i].rst_fn(p, cur_at.id);
//            //at_port_recv_result();
//            /* at cmd is over */
//            return;
//        }
//    }

    /* at respone parse   閬嶅巻鎵�鏈夊彲鑳界殑杩斿洖鎯呭喌*/
    for (i = 0; i < AT_CMD_ID_MAX; i++)
    {
        if (NULL != at_map[i].rsp_fn && NULL != at_map[i].rsp_str)
        {
            p = strstr((char *) buf, (char *) at_map[i].rsp_str);

            if (p )
            {
                at_map[i].rsp_fn(p, cur_at.id);
                break;
            }

            if(('+' != buf[0]) && (5 == i) && (47 < buf[0]) && (58 > buf[0]))
            {
                at_map[i].rsp_fn((char *)buf, cur_at.id);
                break;
            }
        }
    }

//    UpdateSboxStatus(SBOX_ST_TTMODULE, 0);

    /* urc parse */
    if (i == AT_CMD_ID_MAX)
    {
        //at_recv_urc((char const *) buf);
    }

    return;
}

//uint8_t at_respond[64] = {0};
void at_parse(unsigned char *buf, unsigned int len)
{
    unsigned int i = 0;
    char *p = NULL;
    if (NULL == buf || (strlen("\r\n") >= len))
    {
    	Debug_Printf(PRINT_LEVEL_LOG,"strlen > len\r\n");
        return;
    }
    p =strstr((char *) buf, MODE_STAET_CHECK);
    if(p && start_flage ==0)
    {
      SCM_START_FLAGE=1;
      UpdateSboxStatus(SBOX_ST_SIM, 0);
      start_flage =1;
      Debug_Printf(PRINT_LEVEL_LOG,"--->SCM_OPEN!!!!!!--------------------------\r\n");
      at_info.sim_status=1;
//      at_init_cmd_proc();
    }

    /* at respone parse */
    for (i = 0; i < AT_CMD_ID_MAX; i++)
    {
        if (NULL != at_map[i].rsp_fn && NULL != at_map[i].rsp_str)
        {
            p = strstr((char *) buf, (char *) at_map[i].rsp_str);

            if (p )
            {
                at_map[i].rsp_fn(p, cur_at.id);
                break;
            }

            if(('+' != buf[0]) && (5 == i) && (47 < buf[0]) && (58 > buf[0]))
            {
                at_map[i].rsp_fn((char *)buf, cur_at.id);
                break;
            }
        }
    }

    /* at result parse */
//    for (i = 0; i < RST_MAX; i++)
//    {
//        p = strstr((char *) buf, (char *) at_rst[i].rst_str);
//
//        memset(at_respond, 0 ,64);
//        if (p)
//        {
//        	memcpy(at_respond, p, 64);
////            at_rst[i].rst_fn(p, cur_at.id);
//            //at_port_recv_result();
//            /* at cmd is over */
//            return;
//        }
//    }

    return;
}


 /*****************************************************************************
 *Function   :       at_date_handle
 *Description:      灏佽 at_send_proc()鍑芥暟
 *****************************************************************************/
void at_date_handle()
{
 at_send_proc();
}









 /*****************************************************************************
 *Function   :       printf_at_info
 *Description:      鎵撳嵃涓嶴C300B鏈夊叧鐨勪俊鎭�
 *****************************************************************************/
void  printf_at_info()
{
 // Debug_Printf(PRINT_LEVEL_LOG,"AT:NET_CONNECT_STATUS:%d\r\n", at_info.op_mode);//1琛ㄧず杩炴帴鍒扮綉缁�
  Debug_Printf(PRINT_LEVEL_LOG,"AT:cfun:%d\r\n", at_info.cfun);  
  Debug_Printf(PRINT_LEVEL_LOG,"AT:sig_level:%d\r\n", at_info.sig_level);//淇″彿寮哄害
  //Debug_Printf(PRINT_LEVEL_LOG,"AT:send_sms_cnt:%d\r\n", at_info.send_sms_cnt);
//  Debug_Printf(PRINT_LEVEL_LOG,"AT:sms:%s\r\n", at_info.sms);
//  Debug_Printf(PRINT_LEVEL_LOG,"AT:sms_len:%d\r\n", at_info.sms_len);
//  Debug_Printf(PRINT_LEVEL_LOG,"AT:sim_status:%d\r\n", at_info.sim_status);  //1琛ㄧず璇嗗埆浜哠IM鍗�
  Debug_Printf(PRINT_LEVEL_LOG,"AT:iccid_num:%s\r\n", at_info.uicc_num);    //鎵撳嵃ICCID
//  Debug_Printf(PRINT_LEVEL_LOG,"AT:telno:%s\r\n", at_info.telno);
 //at_info.version_of_scm
  Debug_Printf(PRINT_LEVEL_LOG,"AT:imsi_num:%s\r\n", at_info.imsi_num);    //鎵撳嵃IMSIid
  Debug_Printf(PRINT_LEVEL_LOG,"AT:version_of_scm:%s\r\n", at_info.version_of_scm); //鎵撳嵃鐗堟湰鍙�
  //Debug_Printf(PRINT_LEVEL_LOG,"AT:version_of_bt:%s\r\n", at_info.version_of_scm)  ;
}

