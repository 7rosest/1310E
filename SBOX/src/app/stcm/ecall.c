#include "FreeRTOS.h"
#include "at.h"
#include "queue.h"
#include "global.h"
#include <time.h>
#include "task.h"
#include "pdu_decode.h"
#include "ecall.h"
#include "../midware/flash/flash.h"
#include "../midware/rtc/rtc.h"
#include "timers.h"
#include "semphr.h"
#include "../midware/tt/scm.h"
#include "../midware/exflash/exflash.h"
#include "../app/stcm/cmux.h"
#include "../midware/cfg/cfg_api.h"
#include "../midware/cfg/cfg_para.h"
#include "../app/tboxcan/can_mgr.h"
#include "../app/bluetooth/ble_protocol.h"
#include "../../include/candbc_set.h"
#include "../midware/ecall/pdu_decode.h"
#include "../midware/ble/ble.h"

enum
{
	CAR_DISCONNECT = 0,
	CAR_CONNECT,
};

static sendMsdCnt = 0;
static int send_0x545_flag = STOP_SEND_0x545;//0;  //0 stop send, 1 satrt send

extern bool atdflag;
//char defalut_phone_number[15]="15586196038";
char sca_number[]="8613010811500";
static uint8_t connect_cnt = 0;
uint8_t icc_state = ICC_ACTIVE;//0;          //1:丢失   0:正常

//extern bool get_gps_state();
extern char defalut_sms_phone_number[20];
extern char defalut_call_phone_number[20];
extern int SCM_START_FLAGE;

//初始化的时候将flash存储的数据放到队列
__attribute__ ((section(".my_data")))static uint8_t msd[MSD_BUFFER_LEN]={0};
//__attribute__ ((section(".my_data")))static uint8_t shortmsg[S_MSG_BUFFER_LEN]={0};
__attribute__ ((section(".my_data")))static uint8_t pdu[SMS_BUFFER_LEN] ={0};

int     gMsdSendRetryTime = 0;
uint8_t gMsdSendRetryCnt = 0;
#define MSD_SEND_CNT   2

/*
 * msd retry cnt
 */
void add_msd_retry_cnt()
{
	gMsdSendRetryCnt++;
}

void cler_msd_retry_cnt()
{
	gMsdSendRetryCnt = 0;
}

uint8_t get_msd_retry_cnt()
{
	return gMsdSendRetryCnt;
}

void set_send_0x545_flag(int flag)
{
	send_0x545_flag = flag;
}

uint8_t get_send_0x545_flag()
{
	return send_0x545_flag;
}

void clear_all_ecall_flag()
{
	/*
	 * 用于TCAN触发ECALL时，清除ECALL所有标志
	 */
	ecall_msd_statues = 0;                  //msd发送状体
	cler_msd_retry_cnt();                   //msd当前已补发次数
	gSmsSendState = MSD_ST_INIT;            //msd 545 报文状态
	ecallStateWork = ECALL_ST_INTI0;        //ecall 545 报文状态
	set_send_0x545_flag(START_SEND_0x545);  //开始545 报文广播
}

/*****************************************************************************
 *Function   :       creat_sms_pdu
 *Description:       将短信信息进行pdu编码
 *Notes      :
 * @param[in] pdu   存储编码后的pdu编码数据
 * @param[in] sms_msg    发送短信的信息
 * @param[in] phone_number    发送短信的手机号
 * @return      
 *****************************************************************************/
void  creat_sms_pdu(uint8_t* pdu,uint8_t* sms_msg, char *phone_number)
{
	uint8_t temp[350] = {0};
	SMS_Submit_t* sms_pdu=NULL;
	Debug_Printf(PRINT_LEVEL_LOG,"----->send_sms_to%s   \n",phone_number);
	m_log("----->send_sms_to%s   \n",phone_number);
	sms_pdu=sms_submit_create_english_object(phone_number, sms_msg);
	sms_submit_create(*sms_pdu,temp);
	memcpy(pdu,temp,strlen(temp));
	sms_submit_free(sms_pdu);
	Debug_Printf(PRINT_LEVEL_LOG,"----->PDU[%d]=%s\n",strlen(pdu),pdu);
	m_log("----->PDU[%d]=%s\n",strlen(pdu),pdu);
}

/*****************************************************************************
 *Function   :       convertToTimestamp
 *Description:     将年月日的时间转换为时间戳
 *****************************************************************************/

time_t convertToTimestamp(int year, int month, int day, int hour, int minutes, int seconds) {
  struct tm timeinfo = {0};

  timeinfo.tm_year = year - 1900;   // 年份的偏移量为1900
  timeinfo.tm_mon = month - 1;      // 月份的偏移量为0
  timeinfo.tm_mday = day;
  timeinfo.tm_hour = hour;
  timeinfo.tm_min = minutes;
  timeinfo.tm_sec = seconds;

  return mktime(&timeinfo);
}

// 将16进制数转换为十进制浮点数
double hex_to_decimal(uint64_t hex_value) {
    int degrees = hex_value / 10000000;
    int minutes = hex_value % 10000000;                 // 获取低24位作为分数

    Debug_Printf(PRINT_LEVEL_LOG,"degrees   = %d \r\n", degrees);
    Debug_Printf(PRINT_LEVEL_LOG,"minutes   = %d \r\n", minutes);
    Debug_Printf(PRINT_LEVEL_LOG,"minutes2  = %lf \r\n", (double)minutes / 6000000.0);
    return degrees + minutes / 6000000.0;
}

double hex_to_decimal2(uint64_t hex_value) {
    // 提取度和分
    int degrees = hex_value / 100000000;
    int minutes = hex_value % 100000000;                 // 获取低24位作为分数

    Debug_Printf(PRINT_LEVEL_LOG,"degrees   = %d \r\n", degrees);
    Debug_Printf(PRINT_LEVEL_LOG,"minutes   = %d \r\n", minutes);
    Debug_Printf(PRINT_LEVEL_LOG,"minutes2  = %lf \r\n", (double)minutes / 60000000.0);
    return degrees + minutes / 60000000.0;
}

void ecall_msd_printf(Msd_Info_t date)
{
	Debug_Printf(PRINT_LEVEL_LOG,"----->AUTO MSD DBC: \r\n");
	Debug_Printf(PRINT_LEVEL_LOG,"MsdVersion          : %x\n", date.MsdVersion);
	Debug_Printf(PRINT_LEVEL_LOG,"MessageID           : %x\n", date.MessageID);
	Debug_Printf(PRINT_LEVEL_LOG,"AutomaticActivation : %x\n", date.AutomaticActivation);
	Debug_Printf(PRINT_LEVEL_LOG,"TestCall            : %x\n", date.TestCall);
	Debug_Printf(PRINT_LEVEL_LOG,"PositionCanBeTrustd : %x\n", date.PositionCanBeTrustd);
	Debug_Printf(PRINT_LEVEL_LOG,"TimeStamp           : %x\n", date.TimeStamp);
	Debug_Printf(PRINT_LEVEL_LOG,"PositionLatitude    : %x(%lf-real)\n", date.PositionLatitude, (date.PositionLatitude / 1000000) + (double)((date.PositionLatitude % 1000000) / 1000000.0) - 90.0);
	Debug_Printf(PRINT_LEVEL_LOG,"PositionLongitude   : %x(%lf-real)\n", date.PositionLongitude, (date.PositionLongitude / 1000000) + (double)((date.PositionLongitude % 1000000) / 1000000.0) - 180.0);
	Debug_Printf(PRINT_LEVEL_LOG,"VehicleDirection    : %x(%lf-real)\n", date.VehicleDirection, (double)(date.VehicleDirection*  1.5));
	Debug_Printf(PRINT_LEVEL_LOG,"ImpactPosition      : %x\n", date.ImpactPosition);
	Debug_Printf(PRINT_LEVEL_LOG,"GpsValid            : %x\n", date.GpsValid);
	Debug_Printf(PRINT_LEVEL_LOG,"VehicleSpeed        : %x\n", date.VehicleSpeed);
	Debug_Printf(PRINT_LEVEL_LOG,"VehicleCrashed      : %x\n", date.VehicleCrashed);

	m_log("----->AUTO MSD DBC: \r\n");
	m_log("MsdVersion          : %x\n", date.MsdVersion);
	m_log("MessageID           : %x\n", date.MessageID);
	m_log("AutomaticActivation : %x\n", date.AutomaticActivation);
	m_log("TestCall            : %x\n", date.TestCall);
	m_log("PositionCanBeTrustd : %x\n", date.PositionCanBeTrustd);
	m_log("TimeStamp           : %x\n", date.TimeStamp);
	m_log("PositionLatitude    : %x\n", date.PositionLatitude);
	m_log("PositionLongitude   : %x\n", date.PositionLongitude);
	m_log("VehicleDirection    : %x\n", date.VehicleDirection);
	m_log("ImpactPosition      : %x\n", date.ImpactPosition);
	m_log("GpsValid            : %x\n", date.GpsValid);
	m_log("VehicleSpeed        : %x\n", date.VehicleSpeed);
	m_log("VehicleCrashed      : %x\n", date.VehicleCrashed);
}

void sos_msd_printf(MSD_JIETU msd_temp)
{
	Debug_Printf(PRINT_LEVEL_LOG,"----->MANUAL MSD DBC: \r\n");
	Debug_Printf(PRINT_LEVEL_LOG,"MsdVersion          : %x\n", msd_temp.MsdVersion);
	Debug_Printf(PRINT_LEVEL_LOG,"MessageID           : %x\n", msd_temp.MessageId);
    Debug_Printf(PRINT_LEVEL_LOG,"AutomaticActivation : %x\n", msd_temp.TriggerType);
	Debug_Printf(PRINT_LEVEL_LOG,"TestCall            : %x\n", msd_temp.TestCall);
	Debug_Printf(PRINT_LEVEL_LOG,"PositionCanBeTrustd : %x\n", msd_temp.PositionCanBeTrustd);
	Debug_Printf(PRINT_LEVEL_LOG,"TimeStamp           : %x\n", msd_temp.TimeStamp);
	Debug_Printf(PRINT_LEVEL_LOG,"PositionLatitude    : %x(%lf-real)\n", msd_temp.latitude, (msd_temp.latitude / 1000000) + (double)((msd_temp.latitude % 1000000) / 1000000.0) - 90.0);
	Debug_Printf(PRINT_LEVEL_LOG,"PositionLongitude   : %x(%lf-real)\n", msd_temp.longitude, (msd_temp.longitude / 1000000) + (double)((msd_temp.longitude % 1000000) / 1000000.0) - 180.0);

	Debug_Printf(PRINT_LEVEL_LOG,"VehicleDirection    : %x(%lf-real)\n", msd_temp.VehicleDirection, (double)(msd_temp.VehicleDirection*  1.5));
	Debug_Printf(PRINT_LEVEL_LOG,"ImpactPosition      : %x\n", msd_temp.Impactposition);
	Debug_Printf(PRINT_LEVEL_LOG,"GpsValid            : %x\n", msd_temp.GpsState);
	Debug_Printf(PRINT_LEVEL_LOG,"VehicleSpeed        : %x(%f)\n", msd_temp.Speed, dbcdata.VehicleSpeed.Speed);
	Debug_Printf(PRINT_LEVEL_LOG,"VehicleCrashed      : %x\n", msd_temp.VehicleCrashed);

	m_log("----->MANUAL MSD DBC: \r\n");
	m_log("MsdVersion          : %x\n", msd_temp.MsdVersion);
	m_log("MessageID           : %x\n", msd_temp.MessageId);
	m_log("AutomaticActivation : %x\n", msd_temp.TriggerType);
	m_log("TestCall            : %x\n", msd_temp.TestCall);
	m_log("PositionCanBeTrustd : %x\n", msd_temp.PositionCanBeTrustd);
	m_log("TimeStamp           : %x\n", msd_temp.TimeStamp);
	m_log("PositionLatitude    : %x\n", msd_temp.latitude);
	m_log("PositionLongitude   : %x\n", msd_temp.longitude);

	m_log("VehicleDirection    : %x\n", msd_temp.VehicleDirection);
	m_log("ImpactPosition      : %x\n", msd_temp.Impactposition);
	m_log("GpsValid            : %x\n", msd_temp.GpsState);
	m_log("VehicleSpeed        : %x(%f)\n", msd_temp.Speed, dbcdata.VehicleSpeed.Speed);
	m_log("VehicleCrashed      : %x\n", msd_temp.VehicleCrashed);
}

/*****************************************************************************
 *Function   :       encode_msd
 *Description:       在有tcam数据的情况下进行组包
 *Notes      :
 * @param[in] str   存储组包后的msd数据
 * @param[in] date    tcam提供的msd数据
 * @param[in] alarm_type    报警类型
 * @return      
 *****************************************************************************/
void encode_msd(uint8_t* str, Msd_Info_t date, unsigned char alarm_type)
{
    unsigned int tmp_len = 17;
    uint8_t vin[18] = {0};
    cfg_get_para(CFG_ITEM_VIN, vin, &tmp_len);

	if(alarm_type == 6)
	{
		sendMsdCnt = date.MessageID;

		ecall_msd_printf(date);

		snprintf(str, 123,"%02X %02x %02X %02X %02X %08X %08X %08X %02X %02X %02X %04X %02X %s",     //%02X %08X %08X %04X %02X",
				date.MsdVersion, date.MessageID, date.AutomaticActivation, date.TestCall, date.PositionCanBeTrustd,
				date.TimeStamp, date.PositionLatitude, date.PositionLongitude, date.VehicleDirection, date.ImpactPosition,
				date.GpsValid, date.VehicleSpeed, date.VehicleCrashed, vin);

		Debug_Printf(PRINT_LEVEL_LOG,"----->AUTO MSD[%d]:%s\n", strlen(str),str);
		m_log("----->AUTO MSD[%d]:%s\n", strlen(str),str);
	}
	else if(alarm_type == 5)
	{
		++sendMsdCnt;

		MSD_JIETU msd_temp = {
				  .MsdVersion = 0x02,
				  .MessageId = sendMsdCnt,
				  .TriggerType = 0x00,        //0: manual  / 1: auto
				  .TestCall = 0x00,           //0: msd有效   / 1: msd无效
				  .PositionCanBeTrustd = 0x00,//0: >150m   / 1: <= 150m
				  .TimeStamp = 0x00000000,          //UTC--0
				  .longitude = 0x00000000,          //经度
				  .latitude =  0x00000000,           //纬度
				  .VehicleDirection = 0x00,   //车辆方位,未知
				  .Impactposition = 0x00,     //撞击位置
				  .GpsState = 0x00,           //GPS状态
				  .Speed = 0x0000,              //车速
				  .VehicleCrashed = 0x00,     //安全气囊状态，未知
		};

		if(1 == dbcdata.Postion.posCanBeTrusted)
		{
			if(0 == dbcdata.Postion.longitude && 0 == dbcdata.Postion.latitude)
			{
				msd_temp.GpsState = 0x00;
			}
			else
			{
				msd_temp.GpsState = 0x01;
			}

			msd_temp.PositionCanBeTrustd = dbcdata.Postion.posCanBeTrusted;
			msd_temp.longitude = dbcdata.Postion.longitude;
			msd_temp.latitude = dbcdata.Postion.latitude;

			Debug_Printf(PRINT_LEVEL_LOG,"CAN posCanBeTrusted is true, Now use can data!!!\n");
		}
		else
		{
			msd_temp.GpsState = 0x00;
			msd_temp.PositionCanBeTrustd = 0x00;
			msd_temp.longitude = dbcdata.Postion.longitude;
			msd_temp.latitude = dbcdata.Postion.latitude;
			Debug_Printf(PRINT_LEVEL_LOG,"CAN posCanBeTrusted is false, Now use can default data!!!\n");
		}

		msd_temp.Impactposition = dbcdata.CrashOutputSts;

		if(dbcdata.VehicleSpeed.Speed > 0)
		{
			msd_temp.Speed = (uint16_t)((dbcdata.VehicleSpeed.Speed * 10000) / 625);
		}

		struct app_rtc_time tm;
		uint8_t ret = rtc_time_get(&tm);
		if (ret < 0) {
			Debug_Printf(PRINT_LEVEL_LOG, "%s ret get time fialed\r\n", __func__);
		}
		else
		{
		    Debug_Printf(PRINT_LEVEL_LOG, "time info %d-%d-%d %d:%d:%d\r\n",
		                tm.tm_year, tm.tm_mon, tm.tm_mday, tm.tm_hour, tm.tm_min,
		                tm.tm_sec);

			time_t  timestack = convertToTimestamp(tm.tm_year,tm.tm_mon,tm.tm_mday,tm.tm_hour,tm.tm_min, tm.tm_sec);
			msd_temp.TimeStamp = (uint32_t)(timestack);
		}

		sos_msd_printf(msd_temp);

		snprintf(str, 123,"%02X %02x %02X %02X %02X %08X %08X %08X %04X %02X %02X %04X %02X %s",     //%02X %08X %08X %04X %02X",
				msd_temp.MsdVersion, msd_temp.MessageId, msd_temp.TriggerType, msd_temp.TestCall, msd_temp.PositionCanBeTrustd,
				msd_temp.TimeStamp, msd_temp.latitude, msd_temp.longitude, msd_temp.VehicleDirection, msd_temp.Impactposition,
				msd_temp.GpsState, msd_temp.Speed, msd_temp.VehicleCrashed, vin);

		Debug_Printf(PRINT_LEVEL_LOG,"----->MANUAL MSD[%d]:%s\n", strlen(str),str);
		m_log("----->MANUAL MSD[%d]:%s\n", strlen(str),str);
	}
}

/*****************************************************************************
 *Function   :       creat_msd
 *Description:       在有tcam数据的情况下进行组包
 *Notes      :
 * @param[in] str   存储组包后的msd数据
 * @param[in] type    报警类型
 * @return      
 *****************************************************************************/
extern DBC_DATA  dbcdata;
void creat_msd(uint8_t* str,uint8_t type)
{
	encode_msd(str, dbcdata.MsdInfo, type);
}

extern void MyDLCUihFrameSendApp(void);
extern void HTDM1310_CFUN(uint8_t val);

extern uint8_t callstate;  //0未通话，1通话
AUTO_ECALL_STATE_t ecallState = ECALL_ST_INIT;
AUTO_ECALL_STATE_t ecallLastState = ECALL_ST_INIT;
extern uint8_t g_IfSendMsd;
extern resend_hangup();
char sreg_phonenum[12] = "10659401";
void reg_send(uint8_t *data,int len)
{
	sbox_cmgs_state = 1;
	m_printf("sreg len[%d];\r\n",len);
	for(int i=0;i<len;i++)
	{
		m_printf("%02x ",data[i]);
	}
	m_printf("\r\n\r\n");
	if(len > MSD_BUFFER_LEN)
	{
		sbox_cmgs_state = 0;
		Debug_Printf(PRINT_LEVEL_LOG,"regmsg too long\r\n");
		return ;
	}
	memcpy(msd, data, len);
	m_printf("sreg msd:[%s]\r\n",msd);
	creat_sms_pdu(pdu,msd, sreg_phonenum);
	/*
	 * 组包MSD
	 * 拨打ECALL
	 */

	uint8_t date[250]={0};//待发送AT缓存
	uint32_t temp=(strlen(pdu)/2)-1;
	snprintf(date, 250, "AT+CMGS=%d\r\n%s", temp,pdu);
	m_printf("aotu ecall debug - 10\r\n");
	uint8_t end_code[4]={0x1A,0x0D,0x0A,0};
	strcat(date,end_code);
	MyDLCUihFrameCreate(date,strlen(date),3,0);//短信发送
	m_printf("**reg SMS sended[%d]!\r\n",strlen(date));
	m_printf("%s\r\n",date);
}

/*
 * return 0 --> ecall invalid
 * return 1 --> msd   invalid
 * return 2 --> msd   send
 */
uint8_t autoEcall_Msd()
{
	/* 当前正在通话
	 * 挂断当前通话
	 * 再触发ECALL
	 */
	if(callstate == 1)
	{
		UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));
		Debug_Printf(PRINT_LEVEL_LOG, "Hang up the current call and then trigger ECALL.\n" );
		m_log("Hang up the current call and then trigger ECALL.\n");

		resend_hangup();
	}

	vTaskDelay(3000);
	unsigned int len = 20;
	cfg_get_para(CFG_ITEM_SMS_NUMBER, defalut_sms_phone_number, &len);
	cfg_get_para(CFG_ITEM_ECALL_PHONE, defalut_call_phone_number,&len);
	MyDLCUihFrameSendApp();
	Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL MSD:()\n");

	uint8_t defaultnum[20] = {0x00};
	memset(defaultnum, 0x20, 20);

	if((1 == dbcdata.MsdInfo.EcallnumValid) &&
			(0 == memcmp(defalut_call_phone_number, defaultnum, 20)))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL INVALID, CALL NUMBER EMPTY!!!\n" );
		m_log("---->AUTO ECALL INVALID, CALL NUMBER EMPTY!!!\n");

		return 0;
	}

	if(0 == memcmp(defalut_sms_phone_number, defaultnum, 20))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL INVALID, SMS NUMBER EMPTY!!!\n" );
		m_log("---->AUTO ECALL INVALID, SMS NUMBER EMPTY!!!\n");

		return 1;
	}
	else
	{
		creat_msd(msd, AUTOECALL);

		creat_sms_pdu(pdu,msd, defalut_sms_phone_number);

		g_IfSendMsd = 1;
		uint8_t date[199]={0};//待发送AT缓存
		uint32_t temp=(strlen(pdu)/2)-1;

		snprintf(date, 199, "AT+CMGS=%d\r\n%s", temp,pdu);
		uint8_t end_code[4]={0x1A,0x0D,0x0A,0};
		strcat(date,end_code);
		MyDLCUihFrameCreate(date,strlen(date),3,0);//锟斤拷锟脚凤拷锟斤拷
		gSmsSendTime = xTaskGetTickCount();

		vTaskDelay(3000);
		g_IfSendMsd = 0;

		return 2;
	}
}

uint8_t autoEcall_MsdRetry()
{
	/* 当前正在通话
	 * 挂断当前通话
	 * 再触发ECALL
	 */
	if(callstate == 1)
	{
		UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));
		Debug_Printf(PRINT_LEVEL_LOG, "Hang up the current call and then trigger ECALL.\n" );
		m_log("Hang up the current call and then trigger ECALL.\n");

		resend_hangup();
	}

	sbox_cmgs_state = 1;  //复用短信自注册标识,告知APP当前禁止操作

	vTaskDelay(3500);
	unsigned int len = 20;
	cfg_get_para(CFG_ITEM_SMS_NUMBER, defalut_sms_phone_number, &len);
	cfg_get_para(CFG_ITEM_ECALL_PHONE, defalut_call_phone_number,&len);

	Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL MSD:()\n");

	uint8_t defaultnum[20] = {0x00};
	memset(defaultnum, 0x20, 20);

	if(0 == memcmp(defalut_call_phone_number, defaultnum, 20))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL INVALID, CALL NUMBER EMPTY(Retry)!!!\n" );
		m_log("---->AUTO ECALL INVALID, CALL NUMBER EMPTY(Retry)!!!\n");

		return 0;
	}

	if(0 == memcmp(defalut_sms_phone_number, defaultnum, 20))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL INVALID, SMS NUMBER EMPTY(Retry)!!!\n" );
		m_log("---->AUTO ECALL INVALID, SMS NUMBER EMPTY(Retry)!!!\n");

		return 1;
	}
	else
	{
		memset(msd, 0, MSD_BUFFER_LEN);
		creat_msd(msd, AUTOECALL);

		creat_sms_pdu(pdu,msd, defalut_sms_phone_number);

		g_IfSendMsd = 1;
		uint8_t date[250]={0};//待发送AT缓存
		uint32_t temp=(strlen(pdu)/2)-1;

		snprintf(date, 250, "AT+CMGS=%d\r\n%s", temp,pdu);
		uint8_t end_code[4]={0x1A,0x0D,0x0A,0};
		strcat(date,end_code);
		MyDLCUihFrameCreate(date,strlen(date),3,0);//短信发送
		gSmsSendTime = xTaskGetTickCount();

		vTaskDelay(5000);
		g_IfSendMsd = 0;

		return 2;
	}
}

void autoEcall_Call()
{
	uint8_t defaultnum[20] = {0x00};
	memset(defaultnum, 0x20, 20);

	if((1 == dbcdata.MsdInfo.EcallnumValid) &&
			(0 == memcmp(defalut_call_phone_number, defaultnum, 20)))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL INVALID, CALL NUMBER EMPTY!!!\n" );
		m_log("---->AUTO ECALL INVALID, CALL NUMBER EMPTY!!!\n");

		ecallState = ECALL_ST_FAILD;
		return;
	}

	//VOICE设置：
	static bool soscallflag = 1;//call前设置一次
	if(soscallflag)
	{
		soscallflag = 0;
		atdflag = 0;
		MyDLCUihFrameCreate("AT^VOICEMODE=1\r\n",strlen("AT^VOICEMODE=1\r\n"),1,0);
	}
	//执行SOS电话：
	char soscall[18] = "ATD";
	const char *suffix = ";\r\n";
	if (strlen("ATD") + strlen(dbcdata.MsdInfo.EcallPhone) + strlen(suffix) >= 18) {
			Debug_Printf(PRINT_LEVEL_LOG, "Resulting string would exceed buffer size.\n");
		return;
	}
	uint8_t phonenumber[12]={0};
	for(int i=0;i<11;i++)
	{
    	if(MsdInfoEcallPhone_CNA_REAL[i] == 0xF)
		{
    		MsdInfoEcallPhoneNumLen = i;
			break;
		}

		phonenumber[i] = dbcdata.MsdInfo.EcallPhone[i] + 0x30;
	}

	if(dbcdata.MsdInfo.EcallnumValid == 0)
	{
		strncat(soscall, phonenumber,11);
	}
	else
	{
		m_log("---->AUTO ECALL INVALID(CAN), USE DEFAULT NUMBER!!!\n");
		if(0 == memcmp(defalut_call_phone_number, defaultnum, 20))
		{
			Debug_Printf(PRINT_LEVEL_LOG, "---->AUTO ECALL INVALID, CALL NUMBER EMPTY!!!\n" );
			m_log("---->AUTO ECALL INVALID, CALL NUMBER EMPTY!!!\n");

			return;
		}
		strcat(soscall, defalut_call_phone_number);
	}
	strcat(soscall, suffix);

	Debug_Printf(PRINT_LEVEL_LOG, "\n**AUTOECALL CALL to:%s...\n",soscall);
	UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));vTaskDelay(500UL);
	m_log("\n**AUTOECALL CALL to:%s...\n",soscall);
	MyDLCUihFrameCreate(soscall,strlen(soscall),2,0);
}

void ecall_state_rigger()
{
	msg_heard ecall;
	ecall.type = AUTOECALL;
	ecall.len = 0;
	xQueueSend(que_to_ECALL, &ecall, 1);
	memset(&ecall, 0, sizeof(msg_heard));
}

void ecall_state_reset()
{
	xQueueReset(que_to_ECALL);
}

UBaseType_t ecall_state_get_num()
{
	return uxQueueMessagesWaiting(que_to_ECALL);
}

extern TimerHandle_t req_bt_connect;
void req_ivi_bt_connect_start()
{
	if( (req_bt_connect != NULL) && (xTimerIsTimerActive(req_bt_connect) == pdFALSE) )
	{
		xTimerStart(req_bt_connect, 0);
	}
}

void req_ivi_bt_connect_stop()
{
	if( (req_bt_connect != NULL) && (xTimerIsTimerActive(req_bt_connect) == pdTRUE) )
	{
		xTimerStop(req_bt_connect, 0);
	}
}

uint8_t ecall_trigger_bt_refresh()
{
    return (GetSboxStatus(SBOX_ST_BTCONNECT));
}

uint8_t ecall_trigger_tt_refresh()
{
    return (GetSboxStatus(SBOX_ST_TTNETWORK));
}

void ecall_trigger_init()
{
	/* 判断是否是车机连接 */
	if(ecall_trigger_bt_refresh() == 1)
	{
		if(CAR_CONNECT == is_carbt_connected)
		{
			connect_cnt = 0;
			ecallState = ECALL_ST_BTCONNECT;
		}
		else
		{
			ecallState = ECALL_ST_BTDISCONNECT;
		}
	}
	else if(ecall_trigger_bt_refresh() == 0)
	{
		ecallState = ECALL_ST_BTDISCONNECT;
	}

	ecall_state_rigger();
}

void ecall_trigger_bt_disconnect()
{
	if(ecallState != ecallLastState)
	{
		if(ICC_ACTIVE == icc_state)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> bt disconnect.\r\n");
			m_log("auto ecall trigger--> bt disconnect.\r\n");
		}
		else if(ICC_LOST == icc_state)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> bt disconnect.\r\n");
			m_log("(icc lost)auto ecall trigger--> bt disconnect.\r\n");
		}
	}
    req_ivi_bt_connect_start();
    ecallState = ECALL_ST_BTCONNECTING;
    ecall_state_rigger();
}

void ecall_trigger_bt_connecting()
{
    /* 判断是否是车机连接 */
	if(ecall_trigger_bt_refresh() == 1)
	{
		if(CAR_DISCONNECT == is_carbt_connected && connect_cnt <= 50)
		{
			ecallState = ECALL_ST_BTCONNECTING;
			connect_cnt++;
		}
		else if(CAR_DISCONNECT == is_carbt_connected && connect_cnt > 50)
		{
			connect_cnt = 0;
			Debug_Printf(PRINT_LEVEL_LOG,"is not car, AT#CD!!!\r\n");
			BT_UART_SEND("AT#CD\r\n", strlen("AT#CD\r\n"));//断连
			m_log("is not car, AT#CD!!!\r\n");
			if(ecallState != ECALL_ST_INIT)
			{
				ecallState = ECALL_ST_BTDISCONNECT; //一轮ecall并未进入到请求车机连接蓝牙状态，即未发送549报文，导致110s，并无拉起动作
			}
			else
			{
				ecallState = ECALL_ST_INIT;
			}
		}
		else if(CAR_CONNECT == is_carbt_connected)
		{
			connect_cnt = 0;
			ecallState = ECALL_ST_BTCONNECT;
		}
	}
	else
	{
		req_ivi_bt_connect_start();
	}

    ecall_state_rigger();
}

void ecall_trigger_bt_connect()
{
	if(ecallState != ecallLastState)
	{
		if(ICC_ACTIVE == icc_state)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> bt connect.\r\n");
			m_log("auto ecall trigger--> bt connect.\r\n");
		}
		else if(ICC_LOST == icc_state)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> bt connect.\r\n");
			m_log("(icc lost)auto ecall trigger--> bt connect.\r\n");
		}
	}

    if(ecall_trigger_tt_refresh() == 1)
    {
        ecallState = ECALL_ST_NOTREGISTER;
    }
    else if(ecall_trigger_tt_refresh() == 2)
    {
        ecallState = ECALL_ST_REGISTERING;
    }
    else if(ecall_trigger_tt_refresh() == 3)
    {
        ecallState = ECALL_ST_REGISTERFAIL;
    }
    else if(ecall_trigger_tt_refresh() == 4)
    {
        ecallState = ECALL_ST_REGISTER;
    }

    ecall_state_rigger();
}
void ecall_trigger_do_cfun1()
{
    if(at_info.cfun == 0)
    {
    	if(ICC_ACTIVE == icc_state)
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> do :CFUN=1.\r\n");
    		m_log("auto ecall trigger--> do :CFUN=1.\r\n");
    	}
    	else if(ICC_LOST == icc_state)
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> do :CFUN=1.\r\n");
    		m_log("(icc lost)auto ecall trigger--> do :CFUN=1.\r\n");
    	}

        HTDM1310_CFUN(1);
    }
    else
    {
    	if(ICC_ACTIVE == icc_state)
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> now CFUN=1.\r\n");
    		m_log("auto ecall trigger--> now CFUN=1.\r\n");
    	}
    	else if(ICC_LOST == icc_state)
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> now CFUN=1.\r\n");
    		m_log("(icc lost)auto ecall trigger--> now CFUN=1.\r\n");
    	}
    }

    if(ecallState != ECALL_ST_INIT)
    {
    	ecallState = ECALL_ST_REGISTERING;
    }
    else
    {
    	ecallState = ECALL_ST_INIT;
		ecall_state_reset();
    }

    ecall_state_rigger();
}

void ecall_trigger_wait_registering()
{
	if(ecallState != ecallLastState)
	{
		if(ICC_ACTIVE == icc_state)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> registering...\r\n");
			m_log("auto ecall trigger--> registering...\r\n");
		}
    	else if(ICC_LOST == icc_state)
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> registering...\r\n");
    		m_log("(icc lost)auto ecall trigger--> registering...\r\n");
    	}
	}

	static int cfun0_cnt = 0;
	cfun0_cnt++;

    if(ecall_trigger_tt_refresh() == 4)
    {
        ecallState = ECALL_ST_REGISTER;
        cfun0_cnt = 0;
        ecall_state_rigger();
    }
    else if((at_info.cfun == 0) && (1 == SCM_START_FLAGE) &&
    		(cfun0_cnt % 300 == 0) && (cfun0_cnt != 0))
    {
    	if(ICC_ACTIVE == icc_state)
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> cfun0, now do cfun1.\r\n");
    		m_log("auto ecall trigger--> cfun0, now do cfun1.\r\n");
    	}
    	else if(ICC_LOST == icc_state)
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> cfun0, now do cfun1.\r\n");
    		m_log("(icc lost)auto ecall trigger--> cfun0, now do cfun1.\r\n");
    	}
    	/* 模组异常重启导致CFUN0 */
        ecallState = ECALL_ST_NOTREGISTER;
        ecall_state_rigger();
    }
    else if(ecall_trigger_tt_refresh() == 3)
    {
    	cfun0_cnt = 0;
        ecallState = ECALL_ST_REGISTERFAIL;
		ecall_state_rigger();
    }
    else
    {
    	ecall_state_rigger();
    }
}

void ecall_trigger_no_register()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> not register.\r\n");
		m_log("auto ecall trigger--> not register.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> not register.\r\n");
		m_log("(icc lost)auto ecall trigger--> not register.\r\n");
	}
    ecallState = ECALL_ST_CFUN1;
	ecall_state_rigger();
}

void ecall_trigger_register()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> register.\r\n");
		m_log("auto ecall trigger--> register.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> register.\r\n");
		m_log("(icc lost)auto ecall trigger--> register.\r\n");
	}
	ecallState = ECALL_ST_MSD_SEND;
	ecall_state_rigger();
}

void ecall_trigger_register_fail()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> register faild.\r\n");
		m_log("auto ecall trigger--> register faild.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> register faild.\r\n");
		m_log("(icc lost)auto ecall trigger--> register faild.\r\n");
	}
    ecallState = ECALL_ST_FAILD;
}

void ecall_trigger_msd_send()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> send msd...\r\n");
		m_log("auto ecall trigger--> send msd...\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> send msd...\r\n");
		m_log("(icc lost)auto ecall trigger--> send msd...\r\n");
	}
	uint8_t ret = autoEcall_Msd();
	ecall_msd_statues = 0;

	if(ecallState != ECALL_ST_INIT)
	{
		if(ret == 0)
		{
			ecallState = ECALL_ST_FAILD;
		}
		else if(ret == 1)
		{
			ecallState = ECALL_ST_CALL;
		}
		else if(ret == 2)
		{
			ecallState = ECALL_ST_MSD_RECV;
		}
	}
	else
	{
		ecallState = ECALL_ST_INIT;
		ecall_state_reset();
	}

	ecall_state_rigger();

	Debug_Printf(PRINT_LEVEL_LOG,"msd send ret = %d.\r\n", ret);
}

void ecall_trigger_msd_recv()
{
	/*
	 * 20251009 更新策略
	 * 1、前提:配置完短信平台号码;
	 * 2、短信发送后,不管成功失败,均会执行拨号流程;
	 * 3、短信默认发送成功,can报文不进行短信发送失败展示;以免多次重播;
	 */
	vTaskDelay(10000);
	if(ecallState != ECALL_ST_INIT)
	{
		ecallState = ECALL_ST_CALL;
	}
	else
	{
		ecallState = ECALL_ST_INIT;
	}

	ecall_state_reset();
	ecall_state_rigger();
}

void ecall_trigger_call()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> call...\r\n");
		m_log("auto ecall trigger--> call...\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> call...\r\n");
		m_log("(icc lost)auto ecall trigger--> call...\r\n");
	}
    autoEcall_Call();
}

void ecall_trigger_fail()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> ecall faild.\r\n");
		m_log("auto ecall trigger--> ecall faild.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> ecall faild.\r\n");
		m_log("(icc lost)auto ecall trigger--> ecall faild.\r\n");
	}
}

void ecall_trigger_ok()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> ecall ok.\r\n");
		m_log("auto ecall trigger--> ecall ok.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> ecall ok.\r\n");
		m_log("(icc lost)auto ecall trigger--> ecall ok.\r\n");
	}
}

void ecall_trigger_call_end()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> call end.\r\n");
		m_log("auto ecall trigger--> call end.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> call end.\r\n");
		m_log("(icc lost)auto ecall trigger--> call end.\r\n");
	}

	/*
	 * 通话正常结束后，进入下一个状态判断MSD是否发送成功
	 * 进行补发MSD
	 * 1s,用于等待定时器发送挂断值
	 */
	vTaskDelay(1000);
	if(ecallState != ECALL_ST_INIT)
	{
		ecallState = ECALL_ST_CHECKMSD;
	}
	else
	{
		ecallState = ECALL_ST_INIT;
		ecall_state_reset();
	}
	ecall_state_rigger();
}

void ecall_trigger_check_msd()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> check msd.\r\n");
		m_log("auto ecall trigger--> check msd.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> check msd.\r\n");
		m_log("(icc lost)auto ecall trigger--> check msd.\r\n");
	}

	if((MSD_ST_OK == gSmsSendState) && (1 == ecall_msd_statues))
	{
		sbox_cmgs_state = 0;  //MSD发送成功时清除APP禁止点击状态
		ecallState = ECALL_ST_END;
	}
	else
	{
		if(get_msd_retry_cnt() < MSD_SEND_CNT)
		{
			ecallState = ECALL_ST_MSD_SEND_RETRY;
		}
		else
		{
			sbox_cmgs_state = 0;  //MSD重发超时清除APP禁止点击状态
			ecallState = ECALL_ST_END;
			Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> msd send retry %d timeout, go end.\r\n", MSD_SEND_CNT);
			m_log("auto ecall trigger--> msd send retry %d timeout go end.\r\n", MSD_SEND_CNT);
		}
	}

	ecall_state_rigger();
}

extern void start_cmgs_timer();
void ecall_trigger_msd_send_retry()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> msd send retry.\r\n");
		m_log("auto ecall trigger--> msd send retry.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> msd send retry.\r\n");
		m_log("(icc lost)auto ecall trigger--> msd send retry.\r\n");
	}

	uint8_t ret = autoEcall_MsdRetry();
	ecall_msd_statues = 0;
	if(ecallState != ECALL_ST_INIT)
	{
		if(ret == 0)
		{
			sbox_cmgs_state = 0;  //失败清除APP禁止点击状态
			ecallState = ECALL_ST_FAILD;
		}
		else if(ret == 1)
		{
			sbox_cmgs_state = 0;  //结束清除APP禁止点击状态
			ecallState = ECALL_ST_END;
		}
		else if(ret == 2)
		{
			if(gMsdSendRetryCnt == 0)
			{
				Debug_Printf(PRINT_LEVEL_LOG,"init 2min ecall time, to clear sbox_cmgs_state.\r\n");
				m_log("init 2min ecall time, to clear sbox_cmgs_state.\r\n");
				start_cmgs_timer();
			}

			add_msd_retry_cnt();
			ecallState = ECALL_ST_MSD_RECV_RETRY;
		}
	}
	else
	{
		ecallState = ECALL_ST_INIT;
		ecall_state_reset();
	}

	gMsdSendRetryTime = xTaskGetTickCount();

	ecall_state_rigger();

	Debug_Printf(PRINT_LEVEL_LOG,"msd send retry ret = %d.\r\n", ret);
}

void ecall_trigger_msd_recv_retry()
{
	if(ecallState != ecallLastState)
	{
		if(ICC_ACTIVE == icc_state)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> msd recv retry.\r\n");
			m_log("auto ecall trigger--> msd recv retry.\r\n");
		}
		else if(ICC_LOST == icc_state)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> msd recv retry.\r\n");
			m_log("(icc lost)auto ecall trigger--> msd recv retry.\r\n");
		}
	}

	if((xTaskGetTickCount() - gMsdSendRetryTime) > 60000)
	{
		ecallState = ECALL_ST_CHECKMSD;
	}

	ecall_state_rigger();
}

void ecall_trigger_end()
{
	if(ICC_ACTIVE == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"auto ecall trigger--> ecall end.\r\n");
		m_log("auto ecall trigger--> ecall end.\r\n");
	}
	else if(ICC_LOST == icc_state)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"(icc lost)auto ecall trigger--> ecall end.\r\n");
		m_log("(icc lost)auto ecall trigger--> ecall end.\r\n");
	}

	gMsdEcallState = G_ECALL_END;
	set_send_0x545_flag(STOP_SEND_0x545);
	req_ivi_bt_connect_stop();
}

uint8_t current_creg = 1;
uint8_t last_creg = 0;
uint8_t current_bt = 0;
uint8_t last_bt = 1;
/*
 * 注网成功后出现断网情况，拉回状态
 * 此处针对注网成功后，通话正常挂断前，若注网状态变化则拉回
 */
void tt_register_check()
{
    current_creg = ecall_trigger_tt_refresh();

    /* 通话前的流程可回拉。正常挂断后，处于短信补发状态，不进行回拉 */
    if((current_creg != last_creg) && (ecallState >= ECALL_ST_REGISTER)
    		&& (ecallState < ECALL_ST_CALLEND))
    {
        switch(current_creg)
        {
            case 2:
                ecallState = ECALL_ST_REGISTERING;
                break;
            case 3:
                ecallState = ECALL_ST_REGISTERFAIL;
                break;
            case 4:
            {
            	if(ecallState != ECALL_ST_MSD_SEND
            			|| ecallState != ECALL_ST_CALL)
            	{
            		ecallState = ECALL_ST_REGISTER;
            	}
                break;
            }
            case 1:
                ecallState = ECALL_ST_NOTREGISTER;
                break;
            default:
            	break;
        }

        /* 防止110s超时时，处于cfun1或发送短信阶段（带有延时），此时状态机出来会导致状态覆盖
         * 下次进入时，直接跳转至END状态
         */
        if((MSD_ST_NOSIGN == gSmsSendState) && (ECALL_ST_NOSIGN == ecallStateWork))
        {
        	ecallState = ECALL_ST_END;
        	Debug_Printf(PRINT_LEVEL_LOG,"110s go to ecall_end.\r\n");
        }

        Debug_Printf(PRINT_LEVEL_LOG,"tt_register_check() ecallState %d.\r\n", ecallState);
    }
}

void bt_connect_check()
{
	current_bt = ecall_trigger_bt_refresh();
	if(((current_bt != last_bt) || (ecallState == ECALL_ST_INIT))
		&& (ecallState != ECALL_ST_FAILD) && (ecallState != ECALL_ST_END))
	{
		Debug_Printf(PRINT_LEVEL_LOG,"bt_connect_check() %d-%d.\r\n", current_bt, last_bt);

		switch(current_bt)
		{
			case 1:
				ecallState = ECALL_ST_BTCONNECTING;
				break;
 			case 0:
				ecallState = ECALL_ST_BTDISCONNECT;
				break;
			default:
				break;
		}
	}
}

uint8_t last_cfun = 0;
void printf_bt_tt_state()
{
	if((current_bt != last_bt) || (current_creg != last_creg) || (at_info.cfun != last_cfun) || (ecallState != ecallLastState))
	{
		Debug_Printf(PRINT_LEVEL_LOG,"bt %d, cfun %d, ttnetwork %d, csq %d, ecallState %d\r\n", current_bt, at_info.cfun, current_creg, at_info.sig_level, ecallState);
		m_log("bt %d, cfun %d, ttnetwork %d, csq %d, ecallState %d\r\n", current_bt, at_info.cfun, current_creg, at_info.sig_level, ecallState);
	}
	//Debug_Printf(PRINT_LEVEL_LOG,"ecallState %d\r\n", ecallState);

	last_cfun = at_info.cfun;
	last_bt = current_bt;
	last_creg = current_creg;
}

void autoecall_icc_ready()
{
	bt_connect_check();
	tt_register_check();

	printf_bt_tt_state();

    switch(ecallState)
    {
        case ECALL_ST_INIT:
        	ecall_trigger_init();
            break;
        case ECALL_ST_BTDISCONNECT:
            ecall_trigger_bt_disconnect();
            break;
        case ECALL_ST_BTCONNECTING:
            ecall_trigger_bt_connecting();
            break;
        case ECALL_ST_BTCONNECT:
            ecall_trigger_bt_connect();
            break;
        case ECALL_ST_NOTREGISTER:
        	ecall_trigger_no_register();
            break;
        case ECALL_ST_CFUN1:
        	ecall_trigger_do_cfun1();
            break;
        case ECALL_ST_REGISTERING:
            ecall_trigger_wait_registering();
            break;
        case ECALL_ST_REGISTER:
        	ecall_trigger_register();
            break;
        case ECALL_ST_REGISTERFAIL:
        	ecall_trigger_register_fail();
            break;
        case ECALL_ST_MSD_SEND:
        	ecall_trigger_msd_send();
            break;
        case ECALL_ST_MSD_RECV:
            ecall_trigger_msd_recv();
            break;
        case ECALL_ST_CALL:
        	ecall_trigger_call();
            break;
        case ECALL_ST_FAILD:
        	ecall_trigger_fail();
            break;
        case ECALL_ST_OK:
        	ecall_trigger_ok();
            break;

        /*20260112 新增*/
        case ECALL_ST_CALLEND:
			ecall_trigger_call_end();
			break;
		case ECALL_ST_CHECKMSD:
			ecall_trigger_check_msd();
			break;
		case ECALL_ST_MSD_SEND_RETRY:
			ecall_trigger_msd_send_retry();
			break;
		case ECALL_ST_MSD_RECV_RETRY:
			ecall_trigger_msd_recv_retry();
			break;

        case ECALL_ST_END:
        	ecall_trigger_end();
            break;
        default:
            break;
    }

    ecallLastState = ecallState;
}

void autoecall_noicc_ready()
{
	tt_register_check();

	printf_bt_tt_state();

    switch(ecallState)
    {
        case ECALL_ST_INIT:
        	ecall_trigger_no_register();
            break;
        case ECALL_ST_BTDISCONNECT:
        {
        	ecallState = ECALL_ST_BTCONNECT;
        	ecall_state_rigger();
            break;
        }
        case ECALL_ST_BTCONNECTING:
        {
        	ecallState = ECALL_ST_BTCONNECT;
        	ecall_state_rigger();
            break;
        }
        case ECALL_ST_BTCONNECT:
            ecall_trigger_bt_connect();
            break;
        case ECALL_ST_NOTREGISTER:
        	ecall_trigger_no_register();
            break;
        case ECALL_ST_CFUN1:
        	ecall_trigger_do_cfun1();
            break;
        case ECALL_ST_REGISTERING:
            ecall_trigger_wait_registering();
            break;
        case ECALL_ST_REGISTER:
        	ecall_trigger_register();
            break;
        case ECALL_ST_REGISTERFAIL:
        	ecall_trigger_register_fail();
            break;
        case ECALL_ST_MSD_SEND:
        	ecall_trigger_msd_send();
            break;
        case ECALL_ST_MSD_RECV:
        	ecall_trigger_msd_recv();
            break;
        case ECALL_ST_CALL:
        	ecall_trigger_call();
            break;
        case ECALL_ST_FAILD:
        	ecall_trigger_fail();
            break;
        case ECALL_ST_OK:
        	ecall_trigger_ok();
            break;
			
	    /*20260112 新增*/
        case ECALL_ST_CALLEND:
        	ecall_trigger_call_end();
            break;
        case ECALL_ST_CHECKMSD:
        	ecall_trigger_check_msd();
        	break;
        case ECALL_ST_MSD_SEND_RETRY:
        	ecall_trigger_msd_send_retry();
        	break;
        case ECALL_ST_MSD_RECV_RETRY:
        	ecall_trigger_msd_recv_retry();
        	break;
			
        case ECALL_ST_END:
        	ecall_trigger_end();
            break;
        default:
            break;
    }

    ecallLastState = ecallState;
}

void manual_sos_ready()
{
	UpdateSboxStatus(SBOX_ST_ECALL, 1);
	Debug_Printf(PRINT_LEVEL_LOG, "---->MANUAL ECALL:\n" );

	unsigned int len = 20;
	cfg_get_para(CFG_ITEM_ECALL_PHONE, defalut_call_phone_number,&len);
	cfg_get_para(CFG_ITEM_SMS_NUMBER, defalut_sms_phone_number,&len);

	uint8_t defaultnum[20] = {0x00};
	memset(defaultnum, 0x20, 20);
	if(0 == memcmp(defalut_call_phone_number, defaultnum, 20))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "---->MANUAL ECALL INVALID, CALL NUMBER EMPTY!!!\n" );
		m_log("---->MANUAL ECALL INVALID, CALL NUMBER EMPTY!!!\n");

		return;
	}

	if(0 == memcmp(defalut_sms_phone_number, defaultnum, 20))
	{
		Debug_Printf(PRINT_LEVEL_LOG, "---->MANUAL ECALL INVALID, SMS NUMBER EMPTY!!!\n" );
		m_log("---->MANUAL ECALL INVALID, SMS NUMBER EMPTY!!!\n");
	}
	else
	{
		creat_msd(msd, MANUALECACLL);
		creat_sms_pdu(pdu,msd, defalut_sms_phone_number);

		/*
		 * 组包MSD
		 * 拨打ECALL
		 */
		g_IfSendMsd = 1;
		uint8_t date[199]={0};//待发送AT缓存
		uint32_t temp=(strlen(pdu)/2)-1;

		snprintf(date, 199, "AT+CMGS=%d \r\n%s", temp,pdu);
		uint8_t end_code[4]={0x1A,0x0D,0x0A,0};
		strcat(date,end_code);
		MyDLCUihFrameCreate(date,strlen(date),3,0);//短信发送

		g_IfSendMsd = 0;
	}
	//短信、电话之间延时
	vTaskDelay(5000);
	//VOICE设置：
	static bool soscallflag = 1;//call前设置一次
	if(soscallflag)
	{
		soscallflag = 0;
		atdflag = 0;
		MyDLCUihFrameCreate("AT^VOICEMODE=1\r\n",strlen("AT^VOICEMODE=1\r\n"),1,0);
	}
	//执行SOS电话：
	char soscall[18] = "ATD";
	const char *suffix = ";\r\n";
	if (strlen("ATD") + strlen(defalut_call_phone_number) + strlen(suffix) >= 18) {
			Debug_Printf(PRINT_LEVEL_LOG, "Resulting string would exceed buffer size.\n");
		return;
	}
	strcat(soscall, defalut_call_phone_number);
	strcat(soscall, suffix);
	m_log("\n**MANUAL ECALL CALL to:%s...\n",soscall);
	m_printf("\n**MANUAL ECALL CALL to:%s...\n",soscall);
	UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));vTaskDelay(500UL);

	MyDLCUihFrameCreate(soscall,strlen(soscall),2,0);
}

/*****************************************************************************
 *Function   :       can_task_at
 *Description:       根据其他模块发送的消息队列信息，进行不同的处理
 *Notes      :
 * @param[in] msd_string   存储组包后的msd数据
 * @param[in] type    报警类型
 * @return
 *****************************************************************************/
static void  ecall_statue_func()
{
  msg_heard  recvmsg;
  if(xQueueReceive(que_to_ECALL, &recvmsg,1))
  {
    switch (recvmsg.type)
    {    
		case  MANUALECACLL:
		{
			manual_sos_ready();
			break;
		}
		case  AUTOECALL:
		{
			UpdateSboxStatus(SBOX_ST_ECALL, 1);

			/*
			 * 区分车机是否丢失
			 */
			if(ICC_LOST == icc_state || uds_diag_is_uncfm_dtc_valid(DIAG_ITEM_ICCLOST))
			{
				/*
				 * 1、车机丢了
				 * 2、触发时车机就丢了，则后面一直在该状态内
				 * 3、若触发时车机正常，后面发现车机丢了，则后面一直在该状态
				 */
				icc_state = ICC_LOST;
				gMsdEcallState = G_ECALL_START;
				autoecall_noicc_ready();
			}
			else if(ICC_ACTIVE == icc_state)
			{
				/*
				 * 1、车机正常
				 */
				gMsdEcallState = G_ECALL_START;
				autoecall_icc_ready();
			}

			break;
		}
		default:
			break;
    }
  }
  
}

/*****************************************************************************
 *Function   :       ecall_run
 *Description:     给需要循环调用的函数提供的接口
 *****************************************************************************/
void ecall_run()
{
  ecall_statue_func();
}


/*****************************************************************************
 *Function   :       creat_short_msg
 *Description:       日志写入
 *Notes      :
 * @param[in] msd_string   需要进行短消息编码的msd数据
 * @param[in] msd_len    msd数据长度
 * @param[in] shortmsg    存储编码后的短消息信息
 * @param[in] type    载荷类型
 * @return      
 *****************************************************************************/
void creat_short_msg(uint8_t* msd_string,uint32_t msd_len ,uint8_t* shortmsg,uint8_t type)
{
	short_msg  msg;
	int ret=0;
	msg.package_type=0x36;
	msg.remaining_length=msd_len+13;//0x4a
	msg.time=0x04D99FA0; //需改改变的地方
	msg.longitude=0;
	msg.latitude=0;  //weidu
	msg.payload_type=type;//负载格式也需要更改  0-MSD 1-短信 2-注册
	time_t  timestack = 0;
	struct app_rtc_time tm;

	ret = rtc_time_get(&tm);

	if (ret < 0) {
		Debug_Printf(PRINT_LEVEL_LOG, "%s ret get time fialed\r\n", __func__);
	}
	else
	{
		timestack=convertToTimestamp(tm.tm_year+1900,tm.tm_mon+1,tm.tm_mday,tm.tm_hour,tm.tm_min, tm.tm_sec);
		//Debug_Printf(PRINT_LEVEL_LOG, "--->short_msg_timestap  %d\r\n", timestack);
	}

	if(msd_string==NULL)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"----->MSD is empty");
	}
	memcpy(msg.payload_content,msd_string,msd_len);
	snprintf(shortmsg,31+msd_len,"%02X%02X%08X%08X%08X%02X%s",msg.package_type
		   ,msg.remaining_length,(uint32_t)(timestack &0xFFFFFFFF),msg.longitude,msg.latitude,msg.payload_type,msd_string
			 );
	return ;
}


