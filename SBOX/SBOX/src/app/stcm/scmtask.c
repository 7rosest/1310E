#include <FreeRTOS.h>
#include "cmux.h"
#include "mux_public.h"
#include <task.h>
#include "timers.h"
#include <queue.h>
#include "global.h"
#include "at.h"
#include "../midware/tt/scm.h"
#include "../midware/flash/flash.h"
#include "../app/bluetooth/ble_protocol.h"
#include "../midware/pm/power.h"
#include "semphr.h"
#include "candbc_set.h"
#include "../interface/uart/uart_interface.h"
#include "../../include/at.h"
#include "scmup.h"
#include "../midware/cfg/cfg_api.h"
#include "ecall.h"
#define SCM_Excp_1 "Attempt to read non page-aligned data"
#define SCM_Excp_2 "Attempt to read outside the flash area"
#define SCM_Excp_3 "NAND read from offset"
#define SCM_Excp_4 "decomprssion file size :"
size_t len_SCM_Excp_1 = strlen(SCM_Excp_1);
size_t len_SCM_Excp_2 = strlen(SCM_Excp_2);
size_t len_SCM_Excp_3 = strlen(SCM_Excp_3);
size_t len_SCM_Excp_4 = strlen(SCM_Excp_4);
TimerHandle_t  atTimer;
extern AT_INFO_T at_info;
extern bool tt_reset_flag;
extern uint8_t spp_connet_sta;
SemaphoreHandle_t dataMutex;
//TimerHandle_t  atTimer;
uint8_t APP_cmgs_flag = 0;//APP发短信 0-未发 1-发
uint8_t scm_error_cnt = 0;//
uint8_t sbox_cmgs_state = 0;//sbox短信状态 0-未发 1-发送中

uint8_t iccidValid = 0;
uint8_t imsiValid = 0;
uint8_t rcv_cfun0 = 0;

extern uint8_t is_spp_con;
extern uint8_t authentication_mode;
extern void spp_protocol_send(uint8_t *data, uint8_t len);
extern uint8_t ATD_copy[23];
extern uint8_t ATD_len;
extern uint8_t app_ATDed;

uint8_t first_cfun1 = 0;//是否第一次进行注网
uint8_t rcv_cfun = 0;
uint8_t scm_dbg = 0;
uint8_t scm_send_lock = 0;
uint8_t ATD_nok_cunt = 0;
uint8_t ATD_noack_cunt = 0;//为ATD应答

volatile uint32_t Downlink_data1 = 0;
volatile uint32_t Downlink_data2 = 0;
volatile uint32_t Downlink_data3 = 0;
volatile uint32_t Downlink_data4 = 0;
volatile uint32_t scm_enqueue_cunt = 0;
volatile uint32_t scm_cunt_subtract = 0;
volatile uint32_t scm_enqueue_cunt2 = 0;
volatile uint32_t send_while_cunt = 0;
volatile uint32_t send_error_cunt = 0;
volatile uint32_t send_to_app_cunt = 0;
volatile uint32_t bt_rcv1 = 0;
volatile uint32_t bt_rcv2 = 0;

uint8_t cend_flag=0;//通话结束标志
uint8_t atok_flag=0;//天通回ok标志

uint8_t call_end_flag = 0;//通话结束标志
extern uint8_t scm_uart_user_buffer[1024];
extern ScmQueue scmdataqueuq;
extern int  at_log;
xQueueHandle SCMCmdQueue;
extern void BT_UART_SEND(const char *buf, int len);
extern xQueueHandle SCM_SMSQueue;
extern void  at_task_normal_mode();
extern void auto_at_check();
extern void    creat_sms_pdu(uint8_t* pdu,uint8_t* sms_msg, char *phone_number);
//msg_heard  msgheard;
extern xQueueHandle send_sms_que,BTCmdQueue, que_to_SCM, que_to_BT,que_dbc_to_ecall,que_ecall_to_dbc,que_to_ECALL,SCM_SMSQueue,SCMCmdQueue,BleCmdQueue;
extern char* defalut_phone_number;
extern uint32_t Get_VIN_VOL();
extern unsigned char on_statue_check(void);
extern bool atdflag;//atd标识 打电话为0
extern int SCM_START_FLAGE;
extern AUTO_ECALL_STATE_t ecallState;
//extern MSD_STATE_t msdState;
char defalut_sms_phone_number[20] = "";
char defalut_call_phone_number[20]= "";
extern bool tt_reset_flag;
/*****天通升级*****/
extern uint8_t scm_ota_start;
extern SCM_UpgradeSt upgrade_status;
/**********天通异常检测自动重启功能***********/
bool sys_reset_flag = false;
uint64_t scm_now_time=0; //当前时刻
uint64_t scm_rcv_time=0; //上次有天通数据的时刻
uint8_t timeout_cunt = 0;//连续超时次数
uint8_t scm_failed_cunt = 0;//天通重启失效次数

uint64_t atd_now_time=0; //atd响应的时刻
uint64_t atd_rcv_time=0; //app下发atd的时刻

uint8_t atd_timeout_cunt = 0;//连续超时次数
uint8_t creg_fail = 0;//注网状态与cfun状态不符情况的计数，目前设计为连续不符5分钟则重启模组
void scm_rst();
/********************************************/

TimerHandle_t  at_poll_timer;
extern AT_INFO_T at_info;
extern  Param_Info PamBuffer;
//int scm300b_status=0;
//int BT_status=0;
//int CAN_status=0;
//int GNSS_status=0;
int my_poll_at = 0;
 /*****************************************************************************
 *Function   :       check_mode_status
 *Description:       SCM.蓝牙，can'，gnss四个模块状态检测函数
 *****************************************************************************/
//void check_mode_status(TimerHandle_t xTimer)
//{
//  Debug_Printf(PRINT_LEVEL_LOG,"--->SCM300B_status:%d \r\n",scm300b_status);
//  Debug_Printf(PRINT_LEVEL_LOG,"--->BT_status:%d \r\n",BT_status);
//  Debug_Printf(PRINT_LEVEL_LOG,"--->CAN_status:%d \r\n",CAN_status);
//  Debug_Printf(PRINT_LEVEL_LOG,"--->GNSS_status:%d \r\n",GNSS_status);
//  scm300b_status=0;
//  BT_status=0;
//  CAN_status=0;
//  GNSS_status=0;
//}

 /*****************************************************************************
 *Function   :       scm_cmd_queue_init
 *Description:       SCM消息队列初始化函数
 *****************************************************************************/
void scm_cmd_queue_init(void)
{
    SCMCmdQueue = xQueueCreate( 5, SCM_BUFFER_LEN );
}

 /*****************************************************************************
 *Function   :       scm_cmd_queue_asnsy
 *Description:       SCM串口数据处理函数
 *****************************************************************************/
extern char *MuxHex2Char(char *pString, unsigned short len);
extern bool switch_mux_flag;
bool send_once_flag = false;
static int data_cnt = 0;
bool open_mux_ok = false;
bool net_is_ok = false;
extern void ble_protocol_send1(uint8_t *data, uint8_t len);
uint8_t CSQ[5] = {0x2b, 0x43, 0x53, 0x51, 0x3a};
//char check[6] = "^CPST:";
//char check_pos[] = "^POSITION:";
//char check_mode[] = "^MODE: 15,8";
extern bool atdflag;
#define test_len 1024

uint8_t VOICEFORMAT[27]={0xf9,0x09,0xef,0x2b,0x0d,0x0a,0x5e,0x56,0x4f,0x49,0x43,0x45,0x46,0x4f,0x52,0x4d,0x41,0x54,0x3a,0x20,0x31,0x2c,0x30,0x0d,0x0a,0x00,0xf9};
uint8_t CONN[19] = {0xf9,0x09,0xef,0x1b,0x0d,0x0a,0x5e,0x43,0x4f,0x4e,0x4e,0x3a,0x31,0x2c,0x30,0x0d,0x0a,0x00,0xf9};//CONN
uint8_t CEND[27] = {0xF9,0x09,0xEF,0x2B,0x0D,0x0A,0x5E,0x43,0x45,0x4E,0x44,0x3A,0x31,0x2C,0x2C,0x31,0x30,0x34,0x2C,0x31,0x36,0x2C,0x30,0x0D,0x0A,0x00,0xF9};//CEND

TT_MOUDLE_STATE_t ttMoudleState = TT_MOUDLE_ST_INIT;

__attribute__ ((section(".my_data")))uint8_t tmpdata[test_len] = {0};
void scmsendtest(uint8_t flag)
{
	switch(flag)
	{
	    case 1:
	    	spp_protocol_send(VOICEFORMAT, 27);
	    	break;
	    case 2:
	    	spp_protocol_send(CONN, 19);
			break;
	    case 3:
//	    	spp_protocol_send(CEND, 27);
			break;
	    default:
	    	break;
	}
}

extern uint8_t callstate;
/*
 * 所有通话状态；
 */
CALL_STATE_t allCallState = CALL_ST_INIT;

/*
 * 触发ECALL后，通话及MSD状态改变时的枚举值；
 */
ECALL_STATE_t ecallStateWork = ECALL_ST_INTI0;  //ecall通话状态；

/*
 * 0 未触发MSD 紧急救援，通话状态变化时不发送报文;
 * 1 触发MSD 紧急救援，通话状态变化时发送报文；
 * 用于触发ECALL时，通话及MSD状态改变时发送事件报文标志；
 * 所有的需要判断ecall是否执行，均根据改标志判断
 */
uint8_t gMsdEcallState = G_ECALL_END;
extern MSD_STATE_t gSmsSendState;
extern void ecall_state_rigger();
//extern void update_bt_recv_time();
void scm_cmd_queue_asnsy()
{
	uint8_t frame_flag=0;//补帧标志
	uint8_t atd_ack=0;//atd是否应答标志

	int len = scmdataqueuq.count;

	if(len > 0)
	{
		if(len > 960)at_log=0;
		scm_rcv_time = xTaskGetTickCount();
		for(int i = 0; i < len; i++)
		{
		  tmpdata[i] = scm_dequeue(&scmdataqueuq);
		}
		Downlink_data2 +=len;
		scm_dequeue(&scmdataqueuq);

#if 01
		for(int i = 0; i < len; i++)
		{
			if((i+5 <= len) && strncmp(&tmpdata[i], "CEND:", 5) == 0)
			{
				m_log("CEND\r\n");
//				/* 呼叫结束 */

				if((G_ECALL_START == gMsdEcallState) && (ecallState != ECALL_ST_INIT)
						&& (allCallState == CALL_ST_CONN || allCallState == CALL_ST_VOICEFORMAT))
				{
					ecallStateWork = ECALL_ST_HANGUP;
					ecallState = ECALL_ST_CALLEND;
					ecall_state_rigger();
				}

	            allCallState = CALL_ST_CEND;

				callstate = 0;
				m_printf("\n**scm_rcv[CEND]!!**\r\n");
				frame_flag=3;
				cend_flag=1;
				ATD_nok_cunt =0;//从挂断开始计数
				spp_protocol_send(CEND, 27);
				break;
			}
			else if((i+5 <= len) && strncmp(&tmpdata[i], "CONN:", 5) == 0)
			{
				m_log("CONN\r\n");
				/* 通话中 */

				if((G_ECALL_START == gMsdEcallState) && (ecallState != ECALL_ST_INIT))
				{
					gSmsSendState = MSD_ST_OK;   //20251009 更新策略，短信发送失败不关注
					ecallState = ECALL_ST_OK;
					ecallStateWork = ECALL_ST_LINE;
					ecall_state_rigger();
				}

	            allCallState = CALL_ST_CONN;

				m_printf("\n**scm_rcv[CONN]!!**\r\n");
				frame_flag=2;
				callstate = 1;
				spp_protocol_send(CONN, 19);//多次补发提高概率
				break;
			}
			else if((i+11 <= len) && strncmp(&tmpdata[i], "VOICEFORMAT", 11) == 0)
			{
				m_log("VOICEFORMAT\r\n");
				/* 振铃中 */

				if((G_ECALL_START == gMsdEcallState) && (ecallState != ECALL_ST_INIT))
				{
					gSmsSendState = MSD_ST_OK;    //20251009 更新策略，短信发送失败不关注
					ecallState = ECALL_ST_OK;
					ecallStateWork = ECALL_ST_RING;
					ecall_state_rigger();
				}

	        	allCallState = CALL_ST_VOICEFORMAT;

				callstate = 1;
				m_printf("\n**scm_rcv[VOICEFORMAT]!!**\r\n");
				frame_flag=1;
				spp_protocol_send(VOICEFORMAT, 27);
				UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));
				break;
			}
		}

		if(first_cfun1 == 0)
		{
			for(int i = 0; i < len; i++)
			{
				if(((test_len - i) >= len_SCM_Excp_1) && (strncmp(&tmpdata[i], SCM_Excp_1, len_SCM_Excp_1) == 0))
				{
					m_log("Attempt to read non page-aligned data\r\n");
					m_printf("\nSCM_Excp:Attempt to read non page-aligned data;\r\n");
				}
				else if(((test_len - i) >= len_SCM_Excp_2) && (strncmp(&tmpdata[i], SCM_Excp_2, len_SCM_Excp_2) == 0))
				{
					m_log("Attempt to read outside the flash area\r\n");
					m_printf("\nSCM_Excp:Attempt to read outside the flash area;\r\n");
				}
				else if(((test_len - i) >= len_SCM_Excp_3) && (strncmp(&tmpdata[i], SCM_Excp_3, len_SCM_Excp_3) == 0))
				{
					m_log("NAND read from offset failed\r\n");
					m_printf("\nSCM_Excp:NAND read from offset failed;\r\n");
				}
				else if(((test_len - i) >= len_SCM_Excp_4) && (strncmp(&tmpdata[i], SCM_Excp_4, len_SCM_Excp_4) == 0))
				{
					m_log("decomprssion file size error!\r\n");
					m_printf("\nSCM_Excp:decomprssion file size error!\r\n");
				}
			}
		}
		if(callstate == 0)
		{
			for(int i = 0; i < len; i++)
			{
				if((i+4 <= len) && strncmp(&tmpdata[i], "OK\r\n", 4) == 0)
				{
					at_error_cnt=0;
				}
			}
		}
#endif

		if(at_log==1)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"--->SCM300B:[%d]",len);
			uart_transmit_interface(5, tmpdata, len, 0xffff);
		}

//		if( (PamBuffer.SinReg == 1) && (PamBuffer.TspReg==1) )
//		{
			if(len<162)
			{
				spp_protocol_send(tmpdata, len);//直接发给蓝牙
			}
			else
			{
				uint8_t Len = len / 162;
				for(int i = 0; i < Len; i++)
				{
					spp_protocol_send(&tmpdata[162 * i], 162);//直接发给蓝牙
				}
				if(len % 162 > 0)
				{
					spp_protocol_send(&tmpdata[162 * Len], len - 162 * Len);
				}
			}
//		}
		if((callstate == 0) && (len < 350))
		{
//			UartMuxDataInd(tmpdata, len);
		}
	}
}
 /*****************************************************************************
 *Function   :       set_mode_check
 *Description:       控制check_mode_status定时器函数的函数
 *****************************************************************************/
void set_mode_check( uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
//    int data;
//    sscanf((char const*)argv[0], "%u", &data );
//    if(data==0)
//    {
//      xTimerStop(mode_check, 0);
//      return;
//    }
//    else if(data == 1)
//    {
//      xTimerStart(mode_check,0);
//      return;
//
//
//    }
//     Debug_Printf(PRINT_LEVEL_LOG,"  set_mode_check 0 - close printf   set_mode_check 1 -open printf\r\n");
}


/*****************************************************************************
 *Function   :       at_set_cfun
 *Description:       设置CFUN状态
 *Notes      :          0-最小功能状态 1-正常工作状态
 * @param[in] enable   具体的CFUN状态
 * @return     void
 *****************************************************************************/
void at_set_cfun(uint32_t enable)
{
    AT_CMD_T at;
    memset(&at, 0, sizeof(AT_CMD_T));
    at_cfun(&at, &enable);
    //log(at.str);
    at_send_enable(&at, AT_NOR_PRI);
}
/*****************************************************************************
 *Function   :       at_call_phone
 *Description:       输入电话号码并播打电话
 *Notes      :
 * @param[in] enable   电话号码
 * @return     void
 *****************************************************************************/
void at_call_phone(uint8_t* enable)
{
    AT_CMD_T at;
  //  char buf[]="AT^AUDIOCFG=2,16,8000,0,1,0,0,0\r\n";
  //  SCM_UART_SEND(buf,strlen(buf));
   // Debug_Printf(PRINT_LEVEL_LOG,"---->PCM_CFG:  AT^AUDIOCFG=2,16,8000,0,1,0,0,0\r\n" );
    memset(&at, 0, sizeof(AT_CMD_T));
    at_atd(&at, enable);
    at_send_enable(&at, AT_HIGH_PRI);
}
/*****************************************************************************
 *Function   :       at_ans_phone
 *Description:       接电话
 *Notes      :
 * @param[in] void
 * @return     void
 *****************************************************************************/
void at_ans_phone()
{
    AT_CMD_T at;
    memset(&at, 0, sizeof(AT_CMD_T));
    at_ata(&at);
    at_send_enable(&at, AT_HIGH_PRI);
}
/*****************************************************************************
 *Function   :       at_close_phone
 *Description:       挂断电话
 *Notes      :
 * @param[in] void
 * @return     void
 *****************************************************************************/
void at_close_phone()
{
    AT_CMD_T at;
    memset(&at, 0, sizeof(AT_CMD_T));
    at_ath(&at);
    at_send_enable(&at, AT_HIGH_PRI);
}

/*****************************************************************************
 *Function   :       at_send_sms
 *Description:       以PDU格式发送短信
 *Notes      :
 * @param[in] enable   PDU短信数据
* @param[in] len        数据长度
 * @return     void
 *****************************************************************************/
void at_send_sms(uint8_t* enable,uint32_t len)
{

    if(PamBuffer.config_param.val_message>=0)
    {
        AT_CMD_T at;
        memset(&at, 0, sizeof(AT_CMD_T));
        at_cmgs(&at, enable,len);
        at_send_enable(&at, AT_HIGH_PRI);
        Debug_Printf(PRINT_LEVEL_LOG,"sms_cnt:%d  \n",PamBuffer.config_param.val_message);
        PamBuffer.config_param.val_message--;
        at_info.send_sms_cnt=500-PamBuffer.config_param.val_message;
    }
    else{

      Debug_Printf(PRINT_LEVEL_LOG,"sms_cnt  is empty,need pay phone bill   \n");

    }
  }
    //WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
    //Debug_Printf(PRINT_LEVEL_LOG,"at send sms test end\n");




/*****************************************************************************
 *Function   :       close_at_mode
 *Description:       软关机
 *****************************************************************************/
void close_at_mode()
{
    at_set_cfun(0);


}

 /*****************************************************************************
 *Function   :       at_get_at_info
 *Description:      状态管理函数
 *Notes      网络状态  1-注册网络成功  其他情况为为注册成
             存储信号状态     为99时候表示无信号，正常情况值越大越好
              存储sim卡状态 1-读到卡  0-没读卡
 * @param[in] net_status   网络状态
 * @param[in] sig_status    存储信号状态
 * @param[in] sim_card_status    存储sim卡状态
 * @return
 *****************************************************************************/
void  at_get_at_info(unsigned int net_statue,unsigned int sig_statue,unsigned int sim_card_statue)
{
  net_statue= at_info.op_mode;
  sig_statue=at_info.sig_level;
  sim_card_statue=at_info.sim_status;
}

/*以下的 connect_DLC1~9 别动，虽然好像只使用了 1 和 9，但咱还是参考华力的建议开 1 2 3 和 9*/
/*
*DLC的建链流程，写死了的，别动
*/
void connect_DLC1()
{
    char mux_cmd1[6] = {0xf9, 0x07, 0x3f, 0x01, 0xde, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x07, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC2()
{
    char mux_cmd1[6] = {0xf9, 0x0b, 0x3f, 0x01, 0x59, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x0b, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC3()
{
    char mux_cmd1[6] = {0xf9, 0x0f, 0x3f, 0x01, 0x9b, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x0f, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC4()
{
    char mux_cmd1[6] = {0xf9, 0x13, 0x3f, 0x01, 0x96, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x13, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC5()
{
    char mux_cmd1[6] = {0xf9, 0x17, 0x3f, 0x01, 0x54, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x17, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC6()
{
    char mux_cmd1[6] = {0xf9, 0x1b, 0x3f, 0x01, 0xd3, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x1b, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC9()
{
    char mux_cmd1[6] = {0xf9, 0x27, 0x3f, 0x01, 0x0b, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x27, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_all_dlc()
{
	connect_DLC1();
	connect_DLC2();
	connect_DLC3();
	connect_DLC9();
}

/*
*开启 mux
*/
void open_mux()
{
    char mux_cmd[30]="AT+CMUX=0,0,5,1600\r\n";
    SCM_UART_SEND(mux_cmd, strlen(mux_cmd));
    Debug_Printf(PRINT_LEVEL_LOG,"send mux open cmd : %s \r\n", mux_cmd);
    vTaskDelay(2000UL);  //开启后过一段时间发送建链流程，防止建链失败
}

/*
*本来是打算用于建链失败后，定时器周期创建的，但好像没建链失败，先放在这里
*/
void DLC_init()
{
    open_mux();
    connect_DLC1();
    connect_DLC2();
    connect_DLC3();
    connect_DLC9();
}

void send_at_once(TimerHandle_t pxTimer)
{
    char at_cmd[30]={0};

    snprintf(at_cmd,30,"AT+CIMI\r\n\0");
    SCM_UART_SEND(at_cmd,strlen(at_cmd));

    snprintf(at_cmd,30,"AT+CCID\r\n\0");
    SCM_UART_SEND(at_cmd,strlen(at_cmd));

    snprintf(at_cmd,30,"AT+CGMR\r\n\0");
    SCM_UART_SEND(at_cmd,strlen(at_cmd));
}

#if 1 //add module check 20250121
uint8_t callstate = 0;  //0未通话，1通话
module_lose_t module_tbl[MODULE_LOST_ID_MAX] = {
        { MODULE_LOST_ID_BT,  0, 5000, 0, 0},
        { MODULE_LOST_ID_TT,  0, 5000, 0, 0},
//        { MODULE_LOST_ID_GPS, 0, 5000, 0, 0},
};

void module_id_rcvtime_update(unsigned id, uint64_t time64)
{
    for (int i = 0; i < MODULE_LOST_ID_MAX; i++)
    {
        if (id == module_tbl[i].id)
        {
        	module_tbl[i].rcvtime = time64;
            break;
        }
    }
}

extern uint8_t bt_reset_cnt;

extern uint8_t bt_moudle_curretn_error;

extern uint8_t scm_failed_cunt;//天通重启失效次数
extern uint8_t tt_reset_cnt;
extern bool tt_reset_flag;
//return 1:lose,0:normal
extern uint8_t update_flag;
int module_flt_check(int id)
{
    if (id >= MODULE_LOST_ID_MAX)
    {
        return 1;
    }

    if(module_tbl[id].fltcnt < 15)
    {
    	UpdateSboxStatus(id + 2, 0);
		if (module_tbl[id].fltcnt % 10 == 1)
		{
			if(module_tbl[id].fltcnt != 1)
			{
				Debug_Printf(PRINT_LEVEL_LOG,"module %d is ok, cnt = %d \r\n", id, module_tbl[id].fltcnt);
			}

   			if(!callstate && (id == 0) && update_flag != 1)
   			{
   				BT_UART_SEND("AT#MM\r\n", strlen("AT#MM\r\n"));
   			}
		}

		if((id == MODULE_LOST_ID_BT))
		{
			bt_moudle_curretn_error = 0;
		}

    	return 0;
    }

    if(module_tbl[id].istmo == 2)
    {
		if((id == MODULE_LOST_ID_BT) && (bt_reset_cnt >= 2))
		{
			UpdateSboxStatus(id + 2, 1);
		}
		else if((id == MODULE_LOST_ID_TT) && (tt_reset_cnt >= 2))
		{
			UpdateSboxStatus(id + 2, 1);
		}

		if((id == MODULE_LOST_ID_BT))
		{
			bt_moudle_curretn_error = 1;
		}

		if (module_tbl[id].fltcnt % 10 == 1)
		{
   			Debug_Printf(PRINT_LEVEL_LOG,"module %d is error, cnt = %d \r\n", id, module_tbl[id].fltcnt);
		}
		return 1;
    }
//    else
//    {
//    	UpdateSboxStatus(id + 2, 0);
//    	return 0;
//    }
    Debug_Printf(PRINT_LEVEL_LOG,"111 return 0\r\n");
	return 0;
//    return (module_tbl[id].istmo==2?1:0);
}

extern bool gEnginnerModeFlag;
extern uint8_t bt_reset_flag;
extern uint8_t scm_ota_start;
void module_id_tmo_chk(uint64_t time64)
{
    unsigned ret = 0;
    unsigned onst = 0;
    unsigned voltg = 0;

    onst = on_statue_check();
    voltg = Get_VIN_VOL();

    ret |= (!onst ? 1 << 0 : 0);
    ret |= (voltg < 9000 ? 1 << 1 : (voltg > 16000 ? 1 << 2 : 0));
//    ret |= (!atdflag ? 1 << 3 : 0);
    ret |= (callstate ? 1 << 3 : 0);
    ret |= (gEnginnerModeFlag ? 1 << 4 : 0);
    ret |= (update_flag ? 1 << 5 : 0);
    ret |= (!scm_ota_start ? 1 << 6 : 0);
	ret |= (bt_reset_flag ? 1 << 7 : 0);
	ret |= (tt_reset_flag ? 1 << 8 : 0);
	ret |= (!SCM_START_FLAGE ? 1 << 9 : 0);

    for (int i = 0; i < MODULE_LOST_ID_MAX; i++)
    {
        if (ret)
        {
        	module_tbl[i].istmo = 0;
        	module_tbl[i].rcvtime = time64;
        	module_tbl[i].fltcnt = 0;
        }
        else if (time64 > (module_tbl[i].rcvtime + module_tbl[i].tmotime))
        {
        	module_tbl[i].istmo = 2;
        	module_tbl[i].fltcnt++;
        }
        else
        {
        	module_tbl[i].istmo = 1;
        	module_tbl[i].fltcnt = 0;
        }

        module_flt_check(i);
    }
}

extern char full_imei[16];
extern void IMER_Create(char *snr);
uint8_t g_IfSendMsd = 0;
extern bool gEnginnerModeFlag;
extern uint8_t tt_gps[50];
//extern bool get_gps_state();
extern uint8_t up0_flag;
extern uint8_t L1_flag;
uint8_t tt_reset_cnt = 0;
uint8_t imeiValid = 0;
extern uint8_t set_tt_imei;
extern void bt_state_handle();
void send_at_and_bt(TimerHandle_t pxTimer)
{
	if(g_IfSendMsd || gEnginnerModeFlag)
	{
		return;
	}

	if(!callstate)
	{
		if(SCM_START_FLAGE)
		{
			//天通以 AT+CSQ 信号强度作为判断丢失标志
			MyDLCUihFrameCreate("AT+CSQ\r\n", sizeof("AT+CSQ\r\n"),1,0);
				if(rcv_cfun == 1)
				{
					rcv_cfun = 0;
				}
				else
			{
				MyDLCUihFrameCreate("AT+CFUN?\r\n", sizeof("AT+CFUN?\r\n"),1,0);
				if(((first_cfun1 == 0) || (at_info.cfun == 1)) && (rcv_cfun0 == 0))
				{
					MyDLCUihFrameCreate("AT^SIMST?\r\n", sizeof("AT^SIMST?\r\n"),1,0);
				}
			}
			MyDLCUihFrameCreate("AT+CREG?\r\n", sizeof("AT+CREG?\r\n"),1,0);

			MyDLCUihFrameCreate("AT+CGMR\r\n", sizeof("AT+CGMR\r\n"),1,0);
			MyDLCUihFrameCreate("AT^HVER\r\n", sizeof("AT^HVER\r\n"),1,0);
//			if(get_gps_state() == 1)
			{
				MyDLCUihFrameCreate(tt_gps,sizeof(tt_gps) ,1,0);
			}
			if(iccidValid == 0)
			{
				UihFrameCreate("AT+CCID\r\n", sizeof("AT+CCID\r\n"));
			}
			else if(imsiValid == 0)
			{
				UihFrameCreate("AT+CIMI\r\n", sizeof("AT+CIMI\r\n"));
			}
			else if(imeiValid == 0)
			{
				UihFrameCreate("AT+CGSN\r\n", sizeof("AT+CGSN\r\n"));
			}
			if(set_tt_imei == 1)
			{
				set_tt_imei = 0;
				unsigned int len = 16;
				uint8_t imei[16] = {0};
			    cfg_get_para(CFG_ITEM_IMEI, imei, &len);   //本地IMEI值，出厂会配置
			    uint8_t tmp_at[50] = "";
			    if(memcmp(imei, "86994008", 8) == 0)
			    {
				    snprintf(tmp_at, sizeof(tmp_at) ,"AT^CGSN=\"%s\"\r\n", imei);
				    UihFrameCreate(tmp_at, 26);
				    m_printf("send at,imei(1-local imei valid) %s\r\n", tmp_at);
			    }
			    else
			    {
					unsigned int len = 25;
					uint8_t iccid[26] = {0};
					if(iccidValid == 1)
					{
						cfg_get_para(CFG_ITEM_ICCID, iccid, &len);
						uint8_t imei_tmp[7] = {0};
						memcpy(imei_tmp, &iccid[14], 6);
						IMER_Create(imei_tmp);
						cfg_set_para(CFG_ITEM_IMEI, full_imei, 16);
						snprintf(tmp_at, sizeof(tmp_at) ,"AT^CGSN=\"%s\"\r\n", full_imei);
						UihFrameCreate(tmp_at, 26);
						m_printf("send at,imei(2-local imei invalid, use iccid) %s\r\n", tmp_at);
					}
			    }
			}
		}

		if(update_flag != 1)
		{
			//蓝牙以 AT#MM 蓝牙名称作为判断丢失标志
			BT_UART_SEND("AT#MM\r\n", strlen("AT#MM\r\n"));
		}
		bt_state_handle();
//		if(callstate == 0 && update_flag != 1) //且未连接时
//		{
//			BT_UART_SEND("AT#CS0\r\n", strlen("AT#CS0\r\n"));
//		}

	scm_now_time = xTaskGetTickCount();//取当前时间进行判断
	if (scm_now_time > (scm_rcv_time + 5500))
	{
		if(SCM_START_FLAGE)
		{
			timeout_cunt++;
			m_printf("\r\nSCM timeout!\r\n");
		}
	}
	else
	{
		if(module_tbl[MODULE_LOST_ID_TT].fltcnt >= 15)
		{
			timeout_cunt = 20;
			module_tbl[MODULE_LOST_ID_TT].fltcnt = 0;
			m_printf("\r\nSCM timeout fltcnt > 15 %d\r\n", timeout_cunt);
		}
		else
		{
			timeout_cunt=0;
			scm_failed_cunt=0;
		}
	}
	if(timeout_cunt > 15)//cunt6=30秒
	{
		scm_failed_cunt++;//天通连续重启次数记录
		timeout_cunt=0;
//		m_printf("\r\nSCM error,do tt_rst!\r\n");

		if(scm_failed_cunt <= 2)
		{
			tt_reset_flag = true;
			m_printf("\r\nSCM error,do tt_rst! %d\r\n", scm_failed_cunt);
			tt_reset_cnt++;
		}
	}
	if(scm_failed_cunt>6)
	{
		m_printf("\r\nSCM rst failed,do sys_rst!\r\n");
//		m_log("SCM rst failed,do sys_rst!\n");
		sys_reset_flag = true;//天通完全失效时重启系统
	}
		if(at_info.cfun==1)
		{
			if(at_info.op_mode == 1)//cfun1且creg1
			{
				creg_fail = 0;
			}
			else
			{
				creg_fail++;
			}
		}
		else
		{
			creg_fail = 0;
		}

		if((creg_fail > 60) && (at_info.sig_level < 34))//注网异常状态持续5分钟且有信号则认为模组异常执行重启
		{
			creg_fail = 0;
			tt_reset_flag = true;
			m_printf("\r\ncreg fail,do tt_rst!\r\n");
//			m_log("\r\ncreg fail,do tt_rst!\r\n");
		}
//		if(is_spp_con == 0 && update_flag != 1)
//		{
//			BT_UART_SEND("AT#CS0\r\n",strlen("AT#CS0\r\n"));
//		}
//		else if(is_spp_con == 1)
//		{
//			if(bt_up1_flag == 0 && update_flag != 1)
//			{
//				BT_UART_SEND("AT#CS3\r\n",strlen("AT#CS3\r\n"));
//			}
//		}
	}
	module_id_tmo_chk(xTaskGetTickCount());
}
#endif

extern uint8_t rcv_cfun1;
//天通模组开关机接口 —— AT+CFUN命令
void HTDM1310_CFUN(uint8_t val)
{
	rcv_cfun = 1;
	if(val == 0)
	{
//		UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));//关机先挂断
//		rcv_cfun = 1;
	}

	vTaskDelay(1000UL);
	char at_cmd[30]={0};
    snprintf(at_cmd,30,"AT+CFUN=%d\r\n\0",val);
    MyDLCUihFrameCreate(at_cmd,strlen(at_cmd),1,0);

    vTaskDelay(500UL);
	if(val == 1)
	{
		rcv_cfun1 = 1;
//		UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));//每次起来都配一下
	}
}
 /*****************************************************************************
 *Function   :       SCM300B_Task
 *Description:       SCM300B任务函数
 *****************************************************************************/
extern int  at_log;
//extern ScmQueue scmdataqueuq;
extern void hexToAscii(char* hexStr, int length);
extern void ble_protocol_send_spp(uint8_t *data, uint8_t len);
extern void ble_protocol_send_new(uint8_t *data, uint8_t len);
TickType_t SCM_TIME_START = 0;

static bool ulock_muxorcar_mode = 0;  //0是车机，1是APP
extern int SCM_START_FLAGE;
extern void uart_receive_interface(uint8_t uart_id, uint8_t *data, uint32_t size);
void scm_mux_init(void)
{
	ttMoudleState = TT_MOUDLE_ST_INITING;
//	MuxInit();
//	AtMuxStartReq();/* XQF ADD */
	vTaskDelay(8000UL);
	scm_send_lock=1;
	SCM_UART_SEND("AT^BAUD=0\r\n", sizeof("AT^BAUD=0\r\n"));   //天通模块波特率不支持掉电保存，默认115200
	vTaskDelay(2000UL);
//	vTaskDelay(500UL);
	uart_abortrcv_interface(SCM_UART);
	vTaskDelay(500);
	uart_set_baudrate_interface(SCM_UART, 921600);
	vTaskDelay(500);
	uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);
	vTaskDelay(500);
	open_mux();
//	set_dlc0_statues();
	connect_all_dlc();
	vTaskDelay(500UL);
	UihFrameCreate("AT^PCMMODE=1,0,1,2,0,0,0\r\n", sizeof("AT^PCMMODE=1,0,1,2,0,0,0\r\n"));
	SCM_START_FLAGE=1;
	vTaskDelay(2000UL);
//	vTaskDelay(500UL);
	if(GetSboxStatus(SBOX_ST_BTCONNECT)==1)
	{
//		UihFrameCreate("AT+CFUN=1\r\n", sizeof("AT+CFUN=1\r\n"));vTaskDelay(500UL);
	}
	UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^USIMTYPE=1\r\n", sizeof("AT^USIMTYPE=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^CPST=1\r\n", sizeof("AT^CPST=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DSCI=1\r\n", sizeof("AT^DSCI=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CNMI=1,2,2,1,1\r\n", sizeof("AT+CNMI=1,2,2,1,1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CREG=1\r\n", sizeof("AT+CREG=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DRXENABLE=0\r\n", sizeof("AT^DRXENABLE=0\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DETACH=0\r\n", sizeof("AT^DETACH=0\r\n"));vTaskDelay(500UL);
	vTaskDelay(500UL);
//	UihFrameCreate("AT+CCID\r\n", sizeof("AT+CCID\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CGMR\r\n", sizeof("AT+CGMR\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CIMI\r\n", sizeof("AT+CIMI\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CGSN\r\n", sizeof("AT+CGSN\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT^HVER\r\n", sizeof("AT^HVER\r\n"));vTaskDelay(500UL);
	SCM_START_FLAGE=1;
	ttMoudleState = TT_MOUDLE_ST_OK;
}
extern void HuaLi_power_off();
void stop_tt_timer()
{
	if( (atTimer != NULL) && (xTimerIsTimerActive(atTimer) == pdTRUE) )
	{
		xTimerStop(atTimer, 0);//重启时暂停定时器
	}
}

void clear_moudle_error()
{
	for (int i = 0; i < MODULE_LOST_ID_MAX; i++)
	{
		module_tbl[i].istmo = 0;
		module_tbl[i].rcvtime = xTaskGetTickCount();
		module_tbl[i].fltcnt = 0;
	}
}
uint8_t cfun_ste_flag = 0;//保存旧cfun状态
void scm_rst()
{
	if(1 == at_info.cfun)
	{
		cfun_ste_flag = 1;
	}
	stop_tt_timer();
	UpdateSboxStatus(SBOX_ST_TTNETWORK, 1);
	at_info.cfun =  0;
	at_info.sig_level = 0;
	/********天通重启清所有标志！！********/
	callstate = 0;//重启时通话状态置为未通话
	atdflag = 1; //重启后需要重新配pcmmode
//	at_info_clear();//清除cfun等AT状态
//	scm_test_flag = 0;
	/*************************************/

	ttMoudleState = TT_MOUDLE_ST_RESTING;
	atdflag = 1;
	Debug_Printf(PRINT_LEVEL_LOG,"\n*****do tt power_off...\r\n");
	IntCtrl_Ip_DisableIrq(LPUART0_IRQn);
	HuaLi_power_off();//下电
	at_info.cfun =  0;
	at_info.sig_level = 0;
	SCM_START_FLAGE=0;
	clear_moudle_error();
	vTaskDelay(1000UL);
	scm_send_lock=0;
//	domuxfree();
	Debug_Printf(PRINT_LEVEL_LOG,"\n*****do tt power_on...\r\n");
	TT_init();//上电
	vTaskDelay(8000UL);
#if 01
	//波特率改为和tt相同：
	uart_abortrcv_interface(SCM_UART);
	vTaskDelay(500);
	uart_set_baudrate_interface(SCM_UART, 115200);
	vTaskDelay(500);
	uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);

	scm_send_lock=1;
	//改tt波特率：
	SCM_UART_SEND("AT^BAUD=0\r\n", sizeof("AT^BAUD=0\r\n"));   //天通模块波特率不支持掉电保存，默认115200
//	vTaskDelay(1000UL);
	vTaskDelay(500UL);
	scm_send_lock=0;
	uart_abortrcv_interface(SCM_UART);
	vTaskDelay(500);
	uart_set_baudrate_interface(SCM_UART, 921600);
	vTaskDelay(500);
	uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);
	vTaskDelay(500);

	Debug_Printf(PRINT_LEVEL_LOG,"\n*****do mux init...\r\n");
	scm_send_lock=1;
	IntCtrl_Ip_EnableIrq(LPUART0_IRQn);
	//配mux
	open_mux();
//	set_dlc0_statues();
	connect_all_dlc();
	vTaskDelay(500UL);
	UihFrameCreate("AT^PCMMODE=1,0,1,2,0,0,0\r\n", sizeof("AT^PCMMODE=1,0,1,2,0,0,0\r\n"));
//	vTaskDelay(2000UL);
	vTaskDelay(500UL);
	if(GetSboxStatus(SBOX_ST_BTCONNECT)==1)
	{
//		UihFrameCreate("AT+CFUN=1\r\n", sizeof("AT+CFUN=1\r\n"));vTaskDelay(500UL);
	}
	xTimerStart(atTimer, 0);//重启后恢复定时器
	UihFrameCreate("AT^USIMTYPE=1\r\n", sizeof("AT^USIMTYPE=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DSCI=1\r\n", sizeof("AT^DSCI=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CNMI=1,2,2,1,1\r\n", sizeof("AT+CNMI=1,2,2,1,1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CREG=1\r\n", sizeof("AT+CREG=1\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT^CSQ=1\r\n", sizeof("AT^CSQ=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DRXENABLE=0\r\n", sizeof("AT^DRXENABLE=0\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DETACH=0\r\n", sizeof("AT^DETACH=0\r\n"));vTaskDelay(500UL);
	vTaskDelay(500UL);
//	UihFrameCreate("AT+CCID\r\n", sizeof("AT+CCID\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CGMR\r\n", sizeof("AT+CGMR\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CIMI\r\n", sizeof("AT+CIMI\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CGSN\r\n", sizeof("AT+CGSN\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT^HVER\r\n", sizeof("AT^HVER\r\n"));vTaskDelay(500UL);
	Debug_Printf(PRINT_LEVEL_LOG,"\n*****tt rst end!\r\n");
	ttMoudleState = TT_MOUDLE_ST_OK;
	SCM_START_FLAGE=1;
	if(1 == cfun_ste_flag)
	{
		cfun_ste_flag = 0;
		UihFrameCreate("AT+CFUN=1\r\n", sizeof("AT+CFUN=1\r\n"));vTaskDelay(500UL);
	}
	
#endif
}

void scm_databuffer_rst()
{
	scm_initQueue(&scmdataqueuq);  //初始化巨大的接收缓存 buff
}
uint8_t isscmdataover()
{
	if(scmdataqueuq.count==0)
	{
		return 0;
	}
	else
	{
		return 1;
	}
}


TimerHandle_t  sbox_cmgs_timer = NULL;
void cmgs_overtime()
{
	sbox_cmgs_state = 0;//超时算本次结束
	m_printf("cmgs_overtime,clear sbox_cmgs_state %d.\r\n", sbox_cmgs_state);
}

void start_cmgs_timer()
{
	if( (sbox_cmgs_timer != NULL) && (xTimerIsTimerActive(sbox_cmgs_timer) == pdFALSE) )
	{
		xTimerStart(sbox_cmgs_timer, 0);
	}
	else if( (sbox_cmgs_timer != NULL) && (xTimerIsTimerActive(sbox_cmgs_timer) == pdTRUE) )
	{
		xTimerReset(sbox_cmgs_timer, 0);
	}
}

void sbox_cmgs_timer_init()
{
	sbox_cmgs_timer = xTimerCreate("cmgs_timer", pdMS_TO_TICKS(2*60*1000), pdFAIL, NULL, cmgs_overtime);
}

uint8_t uds_get_ota_satues()
{
	return ((!scm_ota_start) || (update_flag));
}

uint8_t xtimer_flag = 1;
uint8_t tt_moudle_ota = 0;
uint8_t bt_moudle_ota = 0;
extern uint8_t clear_tt_flag;
extern bool cmux_debug_is_enabled(const char *vcom_name);
void send_at_and_bt_test(TimerHandle_t pxTimer)
{

	SCM_UART_SEND("AT+CSQ\r\n", sizeof("AT+CSQ\r\n"));
	SCM_UART_SEND("AT+CFUN?\r\n", sizeof("AT+CFUN?\r\n"));
	SCM_UART_SEND("AT^SIMST?\r\n", sizeof("AT^SIMST?\r\n"));
	SCM_UART_SEND("AT+CREG?\r\n", sizeof("AT+CREG?\r\n"));
	SCM_UART_SEND("AT+CGMR?\r\n", sizeof("AT+CGMR?\r\n"));
	SCM_UART_SEND("AT^HVER\r\n", sizeof("AT^HVER\r\n"));


	BT_UART_SEND("AT#MM\r\n", strlen("AT#MM\r\n"));

}

extern xSemaphoreHandle cmux_channel_rx_sem[3];
extern void at_parse(unsigned char *buf, unsigned int len);
uint8_t at_data[256] = {0};
void at_Task(void* pvParameters)//uart5
{
	Debug_Printf(PRINT_LEVEL_LOG, "cmux_at task start.\r\n");
	cmux_vcom_device_t *dev_at = cmux_vcom_find("cmux_at");
	cmux_vcom_device_t *dev_tel = cmux_vcom_find("cmux_tel");
	cmux_vcom_device_t *dev_msg = cmux_vcom_find("cmux_msg");
    int size = 0;

	while (1)
	{
		xSemaphoreTake(cmux_channel_rx_sem[0], portMAX_DELAY);
		do {
			if(dev_at != NULL)
			{
				size = dev_at->read(dev_at, at_data, sizeof(at_data));//通道1
				if(size != 0)
				{
					at_data[253] = '\r';
					at_data[254] = '\n';
					at_data[255] = '\0';

					if(cmux_debug_is_enabled("cmux_at"))
					{
						Debug_Printf(PRINT_LEVEL_LOG, "cmux_at[%d]:%s", size, at_data);
					}
					at_parse(at_data, size);
					scm_rcv_time = xTaskGetTickCount();
					module_id_rcvtime_update(MODULE_LOST_ID_TT, xTaskGetTickCount());

					memset(at_data,0,sizeof(at_data));
				}
			}
		}while(size);

		do {
			if(dev_tel != NULL)
			{
				size = dev_tel->read(dev_tel, at_data, sizeof(at_data));//通道2
				if(size != 0)
				{
					at_data[253] = '\r';
					at_data[254] = '\n';
					at_data[255] = '\0';

					if(cmux_debug_is_enabled("cmux_at"))
					{
						Debug_Printf(PRINT_LEVEL_LOG, "cmux_tel[%d]:%s", size, at_data);
					}
					memset(at_data,0,sizeof(at_data));
				}
			}
		}while(size);

		do {
			if(dev_msg != NULL)
			{
				size = dev_msg->read(dev_msg, at_data, sizeof(at_data));//通道3
				if(size != 0)
				{
					at_data[253] = '\r';
					at_data[254] = '\n';
					at_data[255] = '\0';

					if(cmux_debug_is_enabled("cmux_at"))
					{
						Debug_Printf(PRINT_LEVEL_LOG, "cmux_msg[%d]:%s", size, at_data);
					}
//					memset(read_data,0,sizeof(read_data));
				}
			}
		}while(size);

		vTaskDelay(1);
	}
}

__attribute__ ((section(".my_data")))uint8_t voice_data[1024] = {0};
//extern __attribute__ ((section(".my_data1")))uint8_t tmpdata3[1024];
void voice_Task(void* pvParameters)//uart5
{
	cmux_vcom_device_t *dev_voice = cmux_vcom_find("cmux_voice");
    int size = 0;
//    uint8_t voice_data[1024] = {0};

	while (1)
	{
		xSemaphoreTake(cmux_channel_rx_sem[2], portMAX_DELAY);
		do {
			if(dev_voice != NULL)
			{
				size = dev_voice->read(dev_voice, voice_data, sizeof(voice_data));
				if(size != 0)
				{
					voice_data[1023] = '\0';
					if(cmux_debug_is_enabled("cmux_voice"))
					{
						Debug_Printf(PRINT_LEVEL_LOG, "cmux_voice[%d]:%s", size, voice_data);
					}
					MyDLCUihFrameCreate(voice_data, size, 9, 1);
//					memset(voice_data,0,sizeof(voice_data));
				}
			}

		}while(size);

		vTaskDelay(1);
	}
}

extern TaskHandle_t ScmTask_Handle;
void SCM300B_Task(void* pvParameters)//uart5
{
//    scm_cmd_queue_init();
	cmux_module_init();
	xTaskCreate(at_Task, "at_Task", configMINIMAL_STACK_SIZE * 2, NULL, (tskIDLE_PRIORITY + 2), NULL);
//	xTaskCreate(voice_Task, "voice_Task", configMINIMAL_STACK_SIZE * 2, NULL, (tskIDLE_PRIORITY + 2), NULL);

    scm_uart_init();
    scm_initQueue(&scmdataqueuq);  //初始化巨大的接收缓存 buff
    TT_init();

    scm_mux_init();

    if(clear_tt_flag == 1)
    {
    	PamBuffer.ScmValid = 0;
    	PamBuffer.ScmFileSize = 0;
    }

	atTimer = xTimerCreate("atTimer", pdMS_TO_TICKS(5000), pdTRUE, NULL, send_at_and_bt);
	sbox_cmgs_timer_init();
	if (PamBuffer.Btvalid == 0x01 || PamBuffer.Btvalid == 0x02
    		|| PamBuffer.ScmValid == 0x01 || PamBuffer.ScmValid == 0x02
			|| PamBuffer.ScmValid == 0x0B || PamBuffer.Btvalid == 0x0B)
	{
    	if(PamBuffer.ScmValid == 0x01 || PamBuffer.ScmValid == 0x02 || PamBuffer.ScmValid == 0x0B)
    	{
    		tt_moudle_ota = 1;
    	}
    	else if(PamBuffer.Btvalid == 0x01 || PamBuffer.Btvalid == 0x02 || PamBuffer.Btvalid == 0x0B)
    	{
    		bt_moudle_ota = 1;
    	}

	    Debug_Printf(PRINT_LEVEL_LOG,"atTimer wait bt & tt upgrade\r\n");
	}
    else
    {
    	tt_moudle_ota = 0;
    	bt_moudle_ota = 0;
    	xtimer_flag = 0;
    	xTimerStart(atTimer, 0);
    }

    Debug_Printf(PRINT_LEVEL_LOG,"SCM300B_Task running. task name:%s\r\n",pcTaskGetName(NULL));
    UpdateSboxStatus(SBOX_ST_TTNETWORK, 1);   //保持状态，不进行注网

    int error = 0;
    while (1)
    {
	    if (PamBuffer.Btvalid != 0x01 && PamBuffer.Btvalid != 0x02 && xtimer_flag
	    		&& PamBuffer.ScmValid != 0x01 && PamBuffer.ScmValid != 0x02
				&& PamBuffer.ScmValid != 0x0B && PamBuffer.Btvalid != 0x0B)
        {
          xtimer_flag = 0;
          tt_moudle_ota = 0;
          bt_moudle_ota = 0;
          xTimerStart(atTimer, 0);
          Debug_Printf(PRINT_LEVEL_LOG,"atTimer is running.\r\n");
        }

		if(scm_ota_start)
		{
//			scm_cmd_queue_asnsy();
		}
		else
		{
			scm_up(upgrade_status, &error);
		}

        vTaskDelay(20);
    }
}


