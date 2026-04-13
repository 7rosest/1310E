#include "global.h"
#include "ble_protocol.h"
#include <queue.h>

#include "../midware/ble/ble.h"
#include "../midware/cfg/cfg_api.h"
#include "../midware/cfg/cfg_para.h"
#include "../midware/flash/flash.h"
#include "candbc_set.h"

#include "../app/update/uds_did.h"
#include "../app/log/log.h"
#include "../midware/exflash/exflash.h"
#include "../midware/fatfs/ff.h"
#include "../stcm/cmux.h"

#define TT_OTA_SIZE_FLAG        (5*1024*1024) /*5MB,天通ota包大小标杆*/

uint8_t cnt_cs0 = 0;
uint8_t cnt_up0 = 0;
//uint8_t cnt_L1 = 0;

uint8_t up0_flag = 0;//默认未收到
uint8_t L1_flag = 0;//默认未收到

uint8_t OB_state = 0xff;//
uint8_t UP_state = 0xff;//
uint8_t rcv_cfun1 = 0xff;//
uint8_t rcv_cmgs = 0;//
uint8_t rcv_okcs = 0;//
uint8_t send_cmgs_error_cnt = 0;//

extern ScmQueue scmdataqueuq;
#include "../app/stcm/mux_public.h"

extern char defalut_sms_phone_number[20];
extern char defalut_call_phone_number[20];

#define BLE_LOGIN_PWD "K312HVS"
uint8_t ble_login = 0;//维护模式登录验证：0未登录；1已登录
uint8_t ble_sta = 0;//ble连接状态，0未连接，1已连接
uint64_t sos_time_last=0; 
uint64_t sos_time_now=0;
uint8_t APP_OTA_TYPE = 0;//手动OTA类型，0不限制（自动模式），1强制OTA BOOT，2强制OTA APP；默认自动；
uint8_t gReturnEcallToApp = 0;
bool    gEnginnerModeFlag = 0;
uint8_t app_test_mode_switch = 0;//默认测试模式关闭
uint8_t ATD_copy[23]={0};
uint8_t ATD_len = 0;
uint8_t app_ATDed = 0;//是否打过电话标志
TaskHandle_t LoginitTask_Handle = NULL;
//extern callback g_callback;
//extern void display(int progress);
extern void module_id_rcvtime_update(unsigned id, uint64_t time64);
extern void bt_power_init();
extern uint8_t gpsuploadnow[24] ;
extern void HTDM1310_CFUN(uint8_t val);
extern scm_databuffer_rst();
extern uint8_t call_end_flag;
extern xQueueHandle que_to_BT,SCM_SMSQueue,que_to_SCM;
extern int BT_status;
char  bt_version[20]={0};
char  bt_name[20]={0};
xQueueHandle BleCmdQueue,APP_to_BT,BT_UPQUE, test_que;
extern int ble_print_flage;
extern uint8_t update_flag;
extern uint32_t bt_update_id;
extern int do_exit;
extern int upgradeConnected;
extern uint8_t bt_moudle_curretn_error;
extern uint8_t bt_reset_lock;
//uint8_t irqbuf[USB_RESPONSE_MAX_SIZE + 2] = {0};
extern uint8_t mcu_recv;
extern uint8_t ble_uart_recv;
extern TT_MOUDLE_STATE_t ttMoudleState;
extern uint8_t callstate;  //0未通话，1通话
extern AUTO_ECALL_STATE_t ecallState;
//extern uint8_t msdState;
extern uint8_t StayInBattery;
extern uint8_t rcv_cfun;
extern uint8_t tt_moudle_ota;
extern uint8_t bt_moudle_ota;
uint8_t is_spp_con=0;
uint8_t login_bag_flag=0;//是否收到登录包
uint8_t bt_up1_flag=0;

//__attribute__ ((section(".my_data1"))) uint8_t app_log_data_buffer[2048];//暂存要发送的log帧
uint32_t log_bag_num = 0;//发送log帧的计数
uint32_t logfile_num = 0; //文件数量
uint32_t seq_num = 0; //文件序号

TimerHandle_t  bt_connect_timer = NULL;
TimerHandle_t  bt_state_timer = NULL;
TimerHandle_t  rcv_cmgs_timer = NULL;
//RQa4b61e4eff64,845083
//  a4b61e4eff64
//uint8_t Carappaddr[12] = {0}; //车机地址，1个  //已经加入系统参数
//uint8_t Whitelist[5][12] = {0};//手机APP设备白名单，暂定5个
//uint8_t Blacklist[2][12] = {0};//手机APP设备黑名单，暂定2个
extern Param_Info PamBuffer;

volatile uint8_t is_unknow_device = 0;//标记是否首次连接的设备
volatile uint8_t req_code_send = 0;//是否要发送一次请求绑定码的标志
volatile uint8_t bt_timer_running = 0;//认证定时器是否在运行
uint8_t btaddr[12] = {0};//当前要连入的设备地址
volatile uint8_t temp1 = 0;//temp
volatile uint8_t temp2 = 0;//temp
volatile uint8_t is_carbt_connected = 0;//当前是否车机在连
volatile uint8_t clear_this_mac = 0;//是否要清除当前连接的mac；0=不操作；1=要发送PL；2=已经发送PL
__attribute__ ((section(".my_data")))  uint8_t logining = 0;//是否正在进行连接认证
volatile uint8_t spp_connet_sta = 0;//当前蓝牙是否连接

volatile int8_t threshold_cfg[8] = {0};//配置阈值功能
uint8_t update_flag_last = 0;

void rcv_cmgs_timeout()
{
	m_printf("\n*rcv_cmgs = 0*\r\n");
	rcv_cmgs = 0;
}
void rcv_cmgs_reset()
{
	xTimerReset(rcv_cmgs_timer, 0);
}

//判断是否属于白名单
uint8_t  iswhite(uint8_t * rcvmac)
{

	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if(strncmp(rcvmac, &PamBuffer.Whitelist[i][1], 12) == 0)
		{
			return 1; // 1表示属于
		}


	}

	return 0; // 0表示不属于
}
//判断是否属于黑名单
uint8_t  isblack(uint8_t * rcvmac)
{
	uint8_t ret = 0;

	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if(strncmp(rcvmac, &PamBuffer.Blacklist[i][1], 12) != 0)
		{
			return 0;//0表示不属于
		}

	}

	return 1;//1表示属于
}
//加入白名单
void  addwhite(uint8_t * rcvmac)
{
	char addr_check = 0;
	if(rcvmac == NULL)return;
	for(char i=0;i<12;i++)
	{
		if (rcvmac[i] != 0)
		{
			addr_check = 1;
		}
	}
	if(addr_check == 0)
	{
		m_printf("bt mac empty;");
		return;
	}

	for (int i = 1; i < WHITELISTNUM; i++)
	{
		memcpy(&PamBuffer.Whitelist[i - 1][1],&PamBuffer.Whitelist[i][1] ,12);
	}
	memcpy(&PamBuffer.Whitelist[WHITELISTNUM - 1][1],rcvmac ,12);
#if 0
	printf("Saved string: %s\n", new_string);
	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if( PamBuffer.Whitelist[i][0]  == 0)
		{
			PamBuffer.Whitelist[i][0] = i+1;//标记序号
			memcpy(&PamBuffer.Whitelist[i][1],rcvmac ,12);
			m_printf("\naddwhite!!\r\n");
			return ;
		}
	}
	uint8_t mix_num = PamBuffer.Whitelist[0][0];
	uint8_t mix_index = 0;
	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if( PamBuffer.Whitelist[i][0] < mix_num)
		{
			mix_num = PamBuffer.Whitelist[i][0];
			mix_index = i;
		}
	}
	PamBuffer.Whitelist[mix_index][0] += 5; //标记序号更新
	memcpy(&PamBuffer.Whitelist[mix_index][1],rcvmac ,12);

	//循环
	mix_index = 0;
	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if(PamBuffer.Whitelist[i][0] == 0xff)
		{
			mix_index = 1;
		}
	}
	if(mix_index != 0)
	{
		for(uint8_t i = 0;i<WHITELISTNUM;i++)
		{
			PamBuffer.Whitelist[i][0] = (PamBuffer.Whitelist[i][0] %(0xff-WHITELISTNUM));
		}
	}
#endif
}
//加入黑名单
void  addblack(uint8_t * rcvmac)
{

	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if( PamBuffer.Blacklist[i][0]  == 0)
		{
			PamBuffer.Blacklist[i][0] = i+1;//标记序号
			memcpy(&PamBuffer.Blacklist[i][1],rcvmac ,12);
			m_printf("\naddBlacklist!!\r\n");
			return ;
		}
	}
	uint8_t mix_num = PamBuffer.Blacklist[0][0];
	uint8_t mix_index = 0;
	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if( PamBuffer.Blacklist[i][0] < mix_num)
		{
			mix_num = PamBuffer.Blacklist[i][0];
			mix_index = i;
		}
	}
	PamBuffer.Blacklist[mix_index][0] += BLACKLISTNUM; //标记序号更新
	memcpy(&PamBuffer.Blacklist[mix_index][1],rcvmac ,12);

	//循环
	mix_index = 0;
	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if(PamBuffer.Blacklist[i][0] == 0xff)
		{
			mix_index = 1;
		}
	}
	if(mix_index != 0)
	{
		for(uint8_t i = 0;i<BLACKLISTNUM;i++)
		{
			PamBuffer.Blacklist[i][0] = (PamBuffer.Blacklist[i][0] %(0xff-BLACKLISTNUM));
		}
	}
}

void  LoginitTask()
{
	log_init();
	m_printf("\n\n-->log_init done!!\r\n");
	vTaskDelete(LoginitTask_Handle);

}

void ble_cmd_queue_init(void)
{
  BleCmdQueue = xQueueCreate( 15, BT_BUFFER_LEN );
  test_que = xQueueCreate( 1, BT_BUFFER_LEN );

}

void ble_protocol_queue_init(void)
{
  APP_to_BT = xQueueCreate( 10, 256 );
}

void ble_update_queue_init(void)
{
//  BT_UPQUE = xQueueCreate( 10, 256 );
  BT_UPQUE = xQueueCreate( 10, (USB_RESPONSE_MAX_SIZE + 2) );
}

/*****************************************************************************
 *Function   :       bt_get_info
 *Description:       打印蓝牙名称和版本号
 * @param[in] version   存储版本号的字符串
 * @param[in] name    存储蓝牙名称的字符串
 * @return
 *****************************************************************************/
void bt_get_info(char* version,char* name)
{

  strcpy(version,bt_version);
  strcpy(name,bt_name);

}

/*****************************************************************************
 *Function   :       printf_bt_info
 *Description:       打印蓝牙名称和版本号
 *****************************************************************************/
void printf_bt_info()
{
  Debug_Printf(PRINT_LEVEL_LOG,"BT version :%s \r\n", bt_version);
  Debug_Printf(PRINT_LEVEL_LOG,"BT name :%s \r\n", bt_name);
}
/*****************************************************************************
 *Function   :       BT_SCM_CALL
 *Description:       蓝牙-车机通信，拨打电话
 **************************************************************************/
void BT_SCM_CALL(msg_heard SCM_STATUS)
{
  char cmd[256] = {0};
  sprintf(cmd,"AT#CI%s\r\n",SCM_STATUS.data);
  BT_UART_SEND(cmd, strlen(cmd));
}
/*****************************************************************************
 *Function   :       BT_mail
 *Description:       蓝牙-车机通信，发短信
 **************************************************************************/
//extern  char sms_msg[170], phone_num[12], send_sms_at[50];
//void BT_send_sms(uint8_t *cmd)
//{
//  char *p_SCM = NULL;
//  static uint8_t mail_pack_num = 0;
//  BT_MAIL mail;
//  memset(&mail,0,sizeof(BT_MAIL));
//
//  //sscanf(cmd, "MS%[^,],%[^,],%[^,],%[^,],%s",&mail.type, mail.phone, mail.time, &mail.pack_num, mail.data);
//  memcpy(mail.data, cmd, strlen(sms_msg));
//  memcpy(mail.phone, phone_num, strlen(phone_num));
////  memcpy(mail.phone, phone_num, strlen(phone_num));
////  memcpy(mail.phone, phone_num, strlen(phone_num));
////  memcpy(mail.phone, phone_num, strlen(phone_num));
//
//  xQueueSend(send_sms_que, &mail,1);
//  msg_heard  recvmsg;
//  recvmsg.type=SMS;
//  xQueueSend(que_to_SCM, &recvmsg,1);
//}
/*****************************************************************************
 *Function   :       bt_connect_device
 *Description:       根据传入的MAC地址连接蓝牙设备
 *Notes      :
 * @param[in] mac   连接设备的MAC地址
 * @return
 *************************************************************************/
void bt_connect_device(char* mac)
{
  char temp[20]={0};

    sprintf(temp,"AT#CC%s",mac);//取后11字符
    BT_UART_SEND(temp,strlen(temp));
}
/*****************************************************************************
 *Function   :       bt_version_update
 *Description:       进入蓝牙版本升级模式

 *************************************************************************/
void bt_version_update()
{

  BT_UART_SEND("AT#UP1",strlen("AT#UP1"));
}
/*****************************************************************************
 *Function   :       set_BT_name
 *Description:       根据VIN码设置蓝牙名称
 *************************************************************************/
void set_BT_name()
{
    unsigned int tmp_len = 17;
    uint8_t vin[18] = {0};
    cfg_get_para(CFG_ITEM_VIN, vin, &tmp_len);
    uint8_t temp[50] = "AT#MMJTG700-";
    snprintf(temp,40,"AT#MMJTG700-%s\r\n", &vin[9]);
	BT_UART_SEND(temp, strlen(temp));

}

LOG_querry_response_t log_querry_response;
extern void sys_reset(void);
extern BLE_ota_request_t ota_data;
extern char filenamelist[205][18];//系统当前日志文件名列表
extern uint32_t flash_addr;//写flash
extern xQueueHandle que_to_ECALL;//sos用
extern void MyDLCUihFrameCreate(unsigned char *pBuffer, unsigned short usBufferLen, uint8_t dlc, uint8_t uart_id);
extern short sbox_status[SBOX_ST_MAX];//给0x34用
__attribute__ ((section(".my_data")))uint8_t recv_uds_data[4096]; //APP升级用，作为OTA数据包缓存区
uint32_t res_index = 0; //OTA数据包缓存区数组index
extern uint8_t mcu_recv;
uint8_t big_bag_rcv=0;//文件分包开始接收标志
uint8_t big_bag_get=0;//一个分包接收完成标志
uint32_t bagsize = 1043;//单包文件大小，debug用
extern uint8_t g_filecache[1024] ;
extern int write_updateflash(uint8_t *pBuffer, unsigned int addr, unsigned int size);
extern int read_updateflash(uint8_t* pBuffer, unsigned int addr, unsigned int size);
extern bool   EcuResetFlag ;
extern uint8_t gMsdEcallState;
//extern void update_bt_recv_time();

uint8_t binding_code[6] = {0};//车机绑定码
uint8_t authentication_mode = 0;//是否在验证模式，0表示否；默认否；
static char filepath[18];
uint8_t match_failed_cnt = 0;//手机绑定码匹配失败次数
typedef struct APP_protocol
{
    //帧头
    uint8_t  cmd;
    //内容
    uint8_t  data[100 - 4 - 1 - 4];//最大接收长度
    //帧尾
    uint32_t crc32;
}APP_protocol_t;
//入参，去掉S P之外的
uint8_t dlc10_rcv(uint8_t *receive_data)
{
	uint8_t ret=0;
	uint8_t cmd=0;//存交互中接收数据的cmd
	uint32_t spplen;  //sp len字段
	char str[3] = {0};
	str[0] = receive_data[0];
	str[1] = receive_data[1];
	str[2] = receive_data[2];   //蓝牙sp包的len字段
	char *endptr = NULL;
	spplen = strtol(str,&endptr,16);

#if 01 //debug
	if(ble_print_flage==2){
	m_printf("\n***DLC10_rcv[len%d]:\n", spplen);
	for(int i=0;i<spplen;i++)
	{
		{
			m_printf("%02x ",receive_data[4+i]);
		}
	}
	m_printf("\n\n");
	}
#endif

	//APP升级数据
	if(big_bag_rcv==1)
	{
		memcpy(&recv_uds_data[res_index],&receive_data[4],spplen);
		res_index  += spplen;
		if(res_index < bagsize)
		{
			big_bag_get = 0;
		}
		else
		{
			big_bag_get = 1;
			big_bag_rcv = 0;
			
//			cmd = 0x14;
			cmd = recv_uds_data[4];

//			Debug_Printf(PRINT_LEVEL_LOG,"\n\n***bigbag_rcv[len%d]:\n", res_index);
//			for(int i=0;i<res_index;i++)
//			{
//				{
//					Debug_Printf(PRINT_LEVEL_LOG,"%02x ",recv_uds_data[i]);
//				}
//			}

			res_index = 0;
		}
	}
	else
	{
		cmd=receive_data[8];
	}
//	APP_protocol_t app_data;
	//判断是否自定义通道 -lsj
//	if((receive_data[4]==0xf9) && ((receive_data[5]>>2) == 10))
	if(((receive_data[4]==0xf9) && ((receive_data[5]>>2) == 10)) || (mcu_recv==1))
	{

		switch(cmd)
		{
			case 0x06:
			{
				if(0x01 == receive_data[9])//字段1// 0x01 请求导出
				{
					uint8_t seqend[41] = {0};
					seqend[0] = 0x07;
					seqend[1] = 0x01;

				    unsigned int tmp_len = 17;

					uint8_t tmpiccid[30] = {0};
					uint8_t tmpvin[30] = {0};
				    cfg_get_para(CFG_ITEM_VIN, tmpvin, &tmp_len);
				    memcpy(&seqend[2], tmpvin, 17);

				    tmp_len = 25;
				    cfg_get_para(CFG_ITEM_ICCID, tmpiccid, &tmp_len);
				    memcpy(&seqend[19], tmpiccid, 20);

				    MyDLCUihFrameCreate(seqend, 41,10,1);
				}
				else
				{
					uint8_t seqend[6]={0x07,0x02,0x02,0x02,0,0};//心跳响应
					MyDLCUihFrameCreate(seqend, 6,10,1);
				}
				break;
			}
			case 0x37: /*日志列表上传*/
			{
				uint8_t seq[2+40+4] = {0};//根据协议文档
				uint8_t file_num = 0;

				seq[0]=0x38;
				seq[1]=0x01;

				file_num = get_filenum();//当前文件数

				FILINFO info;
				for(int i = 0;i<file_num;i++)
				{
					f_stat(filenamelist[i+1], &info);

					uint32_t year,month,day;
					uint8_t hour,min,sec;
					year = ((info.fdate&0b1111111000000000) >> 9) + 1980;
					month = (info.fdate&0b111100000) >> 5;
					day = info.fdate&0b11111;

					hour = (info.ftime&0b1111100000000000) >> 11;
					min = (info.ftime&0b11111100000) >> 5;
					sec = (info.ftime&0b11111) << 1;

					snprintf(&seq[2], 40, "%s,%d-%d-%d %d:%d:%d\r\n", filenamelist[i+1],year,month,day,hour,min,sec);

	//					BT_UART_SEND(seq, sizeof(seq));//直接发给蓝牙

					MyDLCUihFrameCreate(seq, 46,10,1);
				}
				uint8_t seqend[6]={0x38,0x02,0,0,0,0};
	//				BT_UART_SEND(seqend, 4);
				m_printf("!!do 0x 37!! \n\n\n");
				MyDLCUihFrameCreate(seqend, 6,10,1);
				break;
			}
//#if 0
			case 0x01: //CMD 0x01：日志导出查询（从->主）

				if(0x01 == receive_data[9])//字段1// 0x01 请求导出
				{

					FRESULT res;
					UINT   br;

					uint32_t logfilesize = 0;//日志文件大小

					logfile_num = getIntBy4Bytes(&receive_data[10]);
					seq_num = getIntBy4Bytes(&receive_data[14]);
					m_printf("\n***logfile_num:%d seq_num:%d\r\n",logfile_num,seq_num);
					if(seq_num == 1)
					{
						res = f_sync(&fp);//同步当前缓存以专心上传文件
						if(res)
						{
							m_printf("f_sync    res = %d\r\n", res);
						}

						log_close();
					}
					else
					{
						res = f_close(&fp);
						if(res)
						{
							m_printf("f_close    res = %d\r\n", res);
						}
					}
					snprintf(filepath,18,"%s",(char const*)(&receive_data[19]));//字段2 文件名
					m_printf("\n***filepath:%s\r\n",filepath);


					res = f_open(&fp, filepath, FA_READ|FA_OPEN_EXISTING);
					if(res)
					{
						m_printf("f_open    res = %d\r\n", res);
						m_printf("false file path\r\n", res);
						return -1;
					}
					logfilesize = f_size(&fp);

//					memset(recv_uds_data,0,4096);//用之前清
//					res = f_read(&fp, recv_uds_data, logfilesize, &br);//先把文件读出来
//					if(res)
//					{
//						m_printf("f_read    res = %d\r\n", res);
//					}
//					m_printf("\n***file data:%s \r\n", recv_uds_data);

					uint8_t log[12] = {0};//发响应报文
					log_querry_response.log_size   = logfilesize;
					log_querry_response.bag_len    = 1024;
					uint8_t log_bagnum = 0;
					if(log_querry_response.log_size % log_querry_response.bag_len == 0)
					{
						log_bagnum = log_querry_response.log_size / log_querry_response.bag_len;
					}
					else
					{
						log_bagnum = log_querry_response.log_size / log_querry_response.bag_len +1; //0+1
					}
					log_querry_response.log_bagnum = log_bagnum;

					log[0] = (log_querry_response.log_size >> 24) & 0xff ;
					log[1] = (log_querry_response.log_size >> 16) & 0xff ;
					log[2] = (log_querry_response.log_size >> 8) & 0xff ;
					log[3] = log_querry_response.log_size & 0xff ;
					log[4] = (log_querry_response.log_bagnum >> 24) & 0xff ;
					log[5] = (log_querry_response.log_bagnum >> 16) & 0xff ;
					log[6] = (log_querry_response.log_bagnum >> 8) & 0xff ;
					log[7] = log_querry_response.log_bagnum & 0xff ;
					log[8] = (log_querry_response.bag_len >> 24) & 0xff ;
					log[9] = (log_querry_response.bag_len >> 16) & 0xff ;
					log[10] = (log_querry_response.bag_len >> 8) & 0xff ;
					log[11] = log_querry_response.bag_len & 0xff ;

					uint8_t responsefream[17] = {0};
					responsefream[0] = 0x02;
					memcpy(&responsefream[1] , log ,12);
					responsefream[13] = 0x00;
					responsefream[14] = 0x00;
					responsefream[15] = 0x00;
					responsefream[16] = 0x00;
					MyDLCUihFrameCreate(responsefream , 17,10,1);
					Debug_Printf(PRINT_LEVEL_LOG,"!!do 0x 01!! \n\n\n");



//					if(logfile_num == seq_num)
//					{
//						m_printf("\n***log file upload end!***\r\n");
//						log_init();//最后一个文件读完，结束读文件状态，恢复到之前
////						xTaskCreate(LoginitTask, "LoginitTask", configMINIMAL_STACK_SIZE * 2, NULL,(tskIDLE_PRIORITY + 2), &LoginitTask_Handle);
//						vTaskDelay(1000UL);
//					}
				}
//				else if(0x02 == ble_data.data[0]) //0x02清除
//				{
//					fatfs_reinit();
//					log_querry_response.log_size = 0; //清除ok
//					ble_protocol_send(log_querry_response.log, sizeof(log_querry_response), 0x02);
//				}

//				uint32_t logfile_num = 0; //文件数量
//				uint32_t seq_num = 0; //文件序号
//				logfile_num = getIntBy4Bytes(&receive_data[10]);
//				seq_num = getIntBy4Bytes(&receive_data[14]);
//				m_printf("\n***logfile_num:%d seq_num:%d\r\n",logfile_num,seq_num);
//				if(logfile_num == seq_num)
//				{
//					m_printf("\n***log file upload end!***\r\n");
//					log_init();//最后一个文件读完，结束读文件状态，恢复到之前
//					m_printf("\n-->log_init done!!\r\n");
//				}

				break;

			case 0x03://APP响应，APP准备接收日志文件
				if(0x01 == receive_data[9])
				{
					uint32_t logbagsize = 0;//本帧data len
					if(log_querry_response.log_bagnum>1)
					{
						logbagsize = log_querry_response.bag_len;
					}
					else
					{
						logbagsize = log_querry_response.log_size;
					}

//					FRESULT res;
//					char path[20] = {0};
//					uint8_t send_log_data[133];
//					memset(log_data,0,4096);//初始化发送文件缓存
//
//					log_querry_response.log_bagnum = 32;
//
//					memcpy(path,&ble_data.data[1],ble_data.len - 12);

//					app_log_data_buffer[0] = 0x04;
					memset(recv_uds_data,0,2048);
					recv_uds_data[0] = 0x04;

					log_bag_num++;
					recv_uds_data[1] = (log_bag_num >> 24) & 0xff ;
					recv_uds_data[2] = (log_bag_num >> 16) & 0xff ;
					recv_uds_data[3] = (log_bag_num >> 8) & 0xff ;
					recv_uds_data[4] = log_bag_num & 0xff ;

					recv_uds_data[5] = (logbagsize >> 24) & 0xff ;//本包长度
					recv_uds_data[6] = (logbagsize >> 16) & 0xff ;
					recv_uds_data[7] = (logbagsize >> 8) & 0xff ;
					recv_uds_data[8] = logbagsize & 0xff ;

					FRESULT res;
					UINT   br;
					res = f_read(&fp, &recv_uds_data[9], logbagsize, &br);//先把文件读出来
					m_printf("f_read %d    res = %d \r\n", logbagsize,res);
					if(res)
					{
						m_printf("f_read    res = %d\r\n", res);
					}
//					memcpy(&recv_uds_data[9], recv_uds_data, log_querry_response.bag_len);

					recv_uds_data[logbagsize+9] = 0;
					recv_uds_data[logbagsize+10] = 0;
					recv_uds_data[logbagsize+11] = 0;
					recv_uds_data[logbagsize+12] = 0;

					MyDLCUihFrameCreate(recv_uds_data, (logbagsize+13),10,1);
					Debug_Printf(PRINT_LEVEL_LOG,"!!do 0x 03!! \n\n\n");
					if(log_querry_response.log_bagnum <= 1)
					{
						if(logfile_num == seq_num)
						{
							m_printf("\n***log file upload end!***\r\n");
							log_init();//最后一个文件读完，结束读文件状态，恢复到之前
	//						xTaskCreate(LoginitTask, "LoginitTask", configMINIMAL_STACK_SIZE * 2, NULL,(tskIDLE_PRIORITY + 2), &LoginitTask_Handle);
							vTaskDelay(1000UL);
						}
					}
//					Debug_Printf(PRINT_LEVEL_LOG,"log_querry_response.log_bagnum :%d     %d\n\n\n",log_querry_response.log_bagnum, log_bag_num);
//					app_log_data_buffer[len+11] = (crc_temp >> 8) & 0xff;
//					app_log_data_buffer[len+12] = crc_temp & 0xff;

//					send_log_data[0] = (log_bag_num >> 24) & 0xff ;
//					send_log_data[1] = (log_bag_num >> 16) & 0xff ;
//					send_log_data[2] = (log_bag_num >> 8) & 0xff ;
//					send_log_data[3] = log_bag_num & 0xff ;
//
//					send_log_data[4] = LOGBAGSIZE;
//
//					memcpy(&send_log_data[5],log_data,LOGBAGSIZE);
//
//					ble_protocol_send(send_log_data, sizeof(send_log_data), 0x04);
				}
				else if(0x02 == receive_data[9])//APP收0x02帧失败
				{
					m_printf("-------------> ble protocol log message rcv error\r\n");
					memset(log_querry_response.log,0,sizeof(log_querry_response.log));
//					memset(log_data,0,sizeof(log_data));
					log_bag_num = 0;
				}
				break;

			case 0x05://日志包响应
				if(0x01 == receive_data[9])//字段1
				{

//					bt_act_time = xTaskGetTickCount();//刷新
//					uint8_t send_log_data[133];
//					send_log_data[4] = LOGBAGSIZE;
					uint32_t logbagsize = 0;//本帧data len
					if(log_querry_response.log_bagnum>1)
					{
						logbagsize = log_querry_response.bag_len;
					}
					else
					{
						logbagsize = log_querry_response.log_size;
					}


					log_bag_num = getIntBy4Bytes(&receive_data[10]);//字段2
					if(log_bag_num >=  log_querry_response.log_bagnum)//分包总数
					{
						memset(log_querry_response.log,0,sizeof(log_querry_response.log));
//						memset(log_data,0,sizeof(log_data));
						log_bag_num = 0;
						break;
					}
					else
					{
//						memcpy(&app_log_data_buffer[9],&recv_uds_data[log_bag_num * log_querry_response.bag_len],log_querry_response.bag_len);
					}

					memset(recv_uds_data,0,2048);
					recv_uds_data[0] = 0x04;
					FRESULT res;
					UINT   br;
					res = f_read(&fp, &recv_uds_data[9], logbagsize, &br);//先把文件读出来
					m_printf("f_read %d    res = %d \r\n", logbagsize,res);
					if(res)
					{
						m_printf("f_read    res = %d\r\n", res);
					}
					log_bag_num++;
//					Debug_Printf(PRINT_LEVEL_LOG,"-------------> ble protocol log bag num = %d\r\n",log_bag_num);
					recv_uds_data[1] = (log_bag_num >> 24) & 0xff ;
					recv_uds_data[2] = (log_bag_num >> 16) & 0xff ;
					recv_uds_data[3] = (log_bag_num >> 8) & 0xff ;
					recv_uds_data[4] = log_bag_num & 0xff ;

					if(log_bag_num >= log_querry_response.log_bagnum )
					{
						logbagsize = log_querry_response.log_size - log_querry_response.bag_len * (log_querry_response.log_bagnum - 1);
					}

					recv_uds_data[5] = (logbagsize >> 24) & 0xff ;//本包长度
					recv_uds_data[6] = (logbagsize >> 16) & 0xff ;
					recv_uds_data[7] = (logbagsize >> 8) & 0xff ;
					recv_uds_data[8] = logbagsize & 0xff ;

					recv_uds_data[logbagsize+9] = 0;
					recv_uds_data[logbagsize+10] = 0;
					recv_uds_data[logbagsize+11] = 0;
					recv_uds_data[logbagsize+12] = 0;
					MyDLCUihFrameCreate(recv_uds_data, (logbagsize+13),10,1);
					if(log_querry_response.log_bagnum == log_bag_num)
					{
						if(logfile_num == seq_num)
						{
							m_printf("\n***log file upload end!***\r\n");
							log_init();//最后一个文件读完，结束读文件状态，恢复到之前
	//						xTaskCreate(LoginitTask, "LoginitTask", configMINIMAL_STACK_SIZE * 2, NULL,(tskIDLE_PRIORITY + 2), &LoginitTask_Handle);
							vTaskDelay(1000UL);
						}
					}
//					send_log_data[0] = (log_bag_num >> 24) & 0xff ;
//					send_log_data[1] = (log_bag_num >> 16) & 0xff ;
//					send_log_data[2] = (log_bag_num >> 8) & 0xff ;
//					send_log_data[3] = log_bag_num & 0xff ;
//
//					ble_protocol_send(send_log_data, sizeof(send_log_data), 0x04);
				}
				else if(0x02 == receive_data[9])
				{
					//失败
					memset(log_querry_response.log,0,sizeof(log_querry_response.log));
//					memset(log_data,0,sizeof(log_data));
					log_bag_num = 0;
				}
				break;

			case 0x12://蓝牙OTA操作请求
			{

				mcu_recv = 1;//标志进入OTA模式
				//本次升级相关管理信息存到全局变量ota_data中；
				ota_data.type = receive_data[9]; //ota类型
				Debug_Printf(PRINT_LEVEL_LOG,"\nOTA field-1:%02x\n", ota_data.type);
				ota_data.ver[0] = receive_data[10];
				ota_data.ver[1] = receive_data[11];
				ota_data.ver[2] = receive_data[12];
				ota_data.ver[3] = receive_data[13];
				Debug_Printf(PRINT_LEVEL_LOG,"\nOTA field-2:%02x %02x %02x %02x\n", ota_data.ver[0],ota_data.ver[1],ota_data.ver[2],ota_data.ver[3]);

				ota_data.size = getIntBy4Bytes(&receive_data[14]); //字段3-升级文件总大小
				Debug_Printf(PRINT_LEVEL_LOG,"\nOTA field-3[%d]:%02x %02x %02x %02x\n",ota_data.size, receive_data[14],receive_data[15],receive_data[16],receive_data[17]);

				ota_data.len = getIntBy4Bytes(&receive_data[18]);  //字段4-分包每包大小
				Debug_Printf(PRINT_LEVEL_LOG,"\nOTA field-4:0x%02x\n", ota_data.len);

				ota_data.bagnum = getIntBy4Bytes(&receive_data[22]); //分包后总包数
				Debug_Printf(PRINT_LEVEL_LOG,"\nOTA field-5[%d]:%02x %02x %02x %02x\n", ota_data.bagnum,receive_data[22],receive_data[23],receive_data[24],receive_data[25]);

				uint8_t data[6] = {0};
//				getVersion(&(data[1]));
/*
				if((data[1] == ota_data.ver[0]) && (data[2] == ota_data.ver[1]) && (data[3] == ota_data.ver[2]) && data[4] == ota_data.ver[3])
				{
					data[0] = 0x02;
					ble_protocol_send(data, sizeof(data), 0x13);
					memset(&ota_data,0,sizeof(ota_data));
					break;
				}
*/
				data[1] = 0x01;//字段1
//				ble_protocol_send(data, sizeof(data), 0x13);//0x13 升级请求的响应
				data[0] = 0x13;//cmd
				MyDLCUihFrameCreate(data, sizeof(data),10,1);

				if(APP_OTA_TYPE == 1)
				{
					ota_data.type = 4;
				}
				else if(APP_OTA_TYPE == 2)
				{
					ota_data.type = 2;
				}
				else
				{
					uint32_t ota_bin_size = PamBuffer.Blacklist[0][0]*100*1024;
//					if(ota_bin_size == 0)//参数检查
					if(PamBuffer.Blacklist[0][0] !=5)//参数检查
					{
						Debug_Printf(PRINT_LEVEL_LOG,"\nOTA ERROR:size have not set!\r\n");
						mcu_recv = 0;//退出ota
						big_bag_rcv = 0;
						return;
					}
					Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size limit:%d-%d;\r\n",ota_data.size, ota_bin_size);
					if(ota_data.size > ota_bin_size)//大于认为是mcu-app
					{
						if(ota_data.size < TT_OTA_SIZE_FLAG)
						{
							Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size to app\r\n");
							ota_data.type = 2;
						}
						else/*大于天通size标杆*/
						{
							Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size to TT\r\n");
							ota_data.type = 3;
						}
					}
					else
					{
						Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size to boot\r\n");
						ota_data.type = 4;
					}
					Debug_Printf(PRINT_LEVEL_LOG,"\nOTA type%d\r\n",ota_data.type);
				}
				if(0x01 == ota_data.type)//蓝牙升级文件接收
				{
//					flash_addr = BT_FLASH_BASE;
//					PamBuffer.sys_param.ble_update_size = 0;
//					write_workflash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
//					mcu_recv = 1;
				}
				else if(0x02 == ota_data.type)//mcu升级文件接收
				{
					flash_addr = CODE_FLASH_BASE;
					mcu_recv = 1;

					big_bag_rcv = 1;
				}
				else if(0x03 == ota_data.type)//模组升级文件接收
				{
//					break;
					flash_addr = SCM_FLASH_BASE;
					mcu_recv = 1;

					big_bag_rcv = 1;
				}
				else if(0x04 == ota_data.type)//boot升级文件接收
				{
					flash_addr = BOOT_FLASH_BASE;
					mcu_recv = 1;
					big_bag_rcv = 1;
				}
				else
				{
					break;
				}
				break;

			}
			case 0x14://0x14 接收来自APP的包
			{

//				Debug_Printf(PRINT_LEVEL_LOG,"\n***do 0x14：\n");
				uint32_t bagnum = 0; //字段1-帧序号
				uint32_t len = 0; //字段2-本包长度
				uint8_t response[10] = {0};//响应帧数据
				uint8_t response_state=0;//1成功，2crc失败，3len错误，4mem不足；

				//crc处理
				uint16_t crc32_rcv,crc32_local;
				crc32_rcv = recv_uds_data[ota_data.len +19 -3] + (recv_uds_data[ota_data.len +19- 4] << 8);
				crc32_local = GetCRC16(&recv_uds_data[4],ota_data.len+9);
//				Debug_Printf(PRINT_LEVEL_LOG," crc32 seccuss = 0x%x 0x%x\r\n",crc32_rcv,crc32_local);
				if(crc32_rcv != crc32_local)
				{
					Debug_Printf(PRINT_LEVEL_LOG,"receive data packet crc32 error = 0x%x 0x%x\r\n",crc32_rcv,crc32_local);
								ble_uart_recv = 0;
								big_bag_rcv = 0;
								mcu_recv = 0;
					return;
				}

				bagnum = getIntBy4Bytes(&recv_uds_data[5]);//字段1-帧序号

				m_printf("\n*** OTA bagnum：%d\n",bagnum);

				len = getIntBy4Bytes(&recv_uds_data[9]);
//				m_printf("\n*** OTA len：   %d\n",len);

//				flash_addr=CODE_FLASH_BASE;
				if(SpiFlash_bankcheck(flash_addr) == 1) //擦flash
				{
					if(clear_uds_workflash(flash_addr) == 1)
					{
						Debug_Printf(PRINT_LEVEL_LOG, "OTA clear flash error, address = %x\r\n", flash_addr);
					}
				}
#if 0 //debug 打印要写flash的
				m_printf("\n\n**!!!!!!!!!!!!!!!*writedata!!:\n");
				for(int i=0;i<1024;i++)
				{
					{
						m_printf("%02x ",recv_uds_data[i+13]);
					}
				}
#endif
				if (write_updateflash(&recv_uds_data[13], flash_addr, 1024) == 1) //写flash
				{
//					uint32_t myaddr = flash_addr;
#if 0 //debug 读刚写的东西
					memset(g_filecache,0,1024);//清缓存
					read_updateflash(g_filecache, flash_addr, 1024);
					m_printf("\n\n***read_flash:\n");
					for(int i=0;i<1024;i++)
					{
						{
							m_printf("%02x ",g_filecache[i]);
						}
					}
#endif


					flash_addr += 1024;

					response[0] = 0x15;//cmd
					response[1] = 0x01;//state
					memcpy(&response[2],&recv_uds_data[5],4);
					MyDLCUihFrameCreate(response, sizeof(response), 10,1); //收包的应答 0x15 0x01
					m_printf("OTA response done!\r\n");

					big_bag_rcv = 1;//处理完毕，准备接收下一包
					memset(recv_uds_data,0,4096);//清缓存
				}//写flash完成

				if(bagnum == ota_data.bagnum )//接收完毕
				{
					m_log("bt ota down(type-%d)",ota_data.type);
					mcu_recv = 0;
					big_bag_rcv = 0;
					response[0] = 0x16;//cmd
					response[1] = 0x01;//state
					memcpy(&response[2],&recv_uds_data[5],4);
					MyDLCUihFrameCreate(response, sizeof(response), 10,1); //
					m_printf("*************OTA receive file ok!!*************\r\n");
#if 1
					uint8_t s_ver[8] = {0};
					read_updateflash(s_ver, BOOT_VERSION_S_VER_BASE, 5);//"JIETU V0.00"
					m_printf("bin_boot_ver read back:%s\r\n",s_ver);
					if(0x02 == ota_data.type)//升MCU_APP
					{
//						if(memcmp(s_ver, "JIETU", strlen("JIETU")) == 0)
//						{
//							m_printf("OTA(MCU APP) bin is inconsistent with ota_type!\r\n");
//							mcu_recv = 0;
//							big_bag_rcv = 0;
//							break;
//						}
//						else
//						{
//							m_printf("OTA(MCU APP) bin check success!\r\n");
//						}
						PamBuffer.sys_param.bootparam = 0xAA55AA01;
						PamBuffer.Appvalid = 0x01;   //APP升级后改为 03; 01是有效; 00是无效;02是升级中
						PamBuffer.AppFileSize = ((bagnum-1)*1024+len);

					 write_param();
					 sys_msleep(1000);
						 BackUp_Info BackUp = {0xA5};
					   BackUp_write(&BackUp);

					   STAY_IN_BOOT0_Info data = {0xA5};
					          StayInBoot_write(&data);

					          AUTO_PART_Info AutoPart = {0};

					          AutoPart.info = 0x5AA5;
					  		AutoPart_write(&AutoPart);

							ReadIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE, sizeof(Param_Info));
							Debug_Printf(PRINT_LEVEL_LOG,"****read back[%X] [%d]****\r\n ",PamBuffer.sys_param.bootparam,PamBuffer.AppFileSize);
	//
							Debug_Printf(PRINT_LEVEL_LOG,"****APP -->> BOOT:\r\n****");
						EcuResetFlag = true;
						m_printf("\r\ndo mcu_app update:\r\n");
						mcu_recv = 0;
						big_bag_rcv = 0;
						break;
					}
					if(0x04 == ota_data.type)//升BOOT
					{
						if(memcmp(s_ver, "JIETU", strlen("JIETU")) != 0)
						{
							m_printf("OTA(BOOT) bin is inconsistent with ota_type!\r\n");
							mcu_recv = 0;
							big_bag_rcv = 0;
							break;
						}
						else
						{
							m_printf("OTA(BOOT) bin check success!\r\n");
						}
						PamBuffer.BootValid = 0x01;   //APP升级后改为 03; 01是有效; 00是无效;02是升级中
						PamBuffer.BootFileSize = ((bagnum-1)*1024+len);
						write_param();
						sys_msleep(1000);
						m_printf("\r\ndo boot update:\r\n");
						mcu_recv = 0;
						big_bag_rcv = 0;
						break;
					}
					if(0x03 == ota_data.type)//升天通
					{
						PamBuffer.ScmFileSize = ((bagnum-1)*1024+len);
						m_printf("size:%d\r\n",PamBuffer.ScmFileSize);
						tt_ota_start();
						mcu_recv = 0;
						big_bag_rcv = 0;
						break;
					}
#else
					if(0x01 == ota_data.type)
					{
//						ble_ota_update(flash_addr);
						break;
					}
					else if(0x02 == ota_data.type)
					{
						PamBuffer.AppFileSize = ((bagnum-1)*1024+len);
						Debug_Printf(PRINT_LEVEL_LOG,"****save file size[%d]****\r\n ",PamBuffer.AppFileSize);
						PamBuffer.sys_param.bootparam = 0xAA55AA01;
						write_param();
						sys_msleep(1000);


						ReadIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE, sizeof(Param_Info));
						Debug_Printf(PRINT_LEVEL_LOG,"****read back[%x] [%d]****\r\n ",PamBuffer.sys_param.bootparam,PamBuffer.AppFileSize);
//
						Debug_Printf(PRINT_LEVEL_LOG,"****APP -->> BOOT:\r\n****");
//						sys_reset();//跳到boot
						EcuResetFlag = true;
						break;
					}
#endif
				}

				break;

			}
			case 0x30: /*定位信息上报*/
			{
				uint8_t dataupload[1+1+24+4] = {0};
				dataupload[0] = 0x31;  //cmd
				dataupload[1] = 0x01;  //字段1
				strncpy(&dataupload[2],gpsuploadnow,24);  //字段2
				dataupload[26] = 0x00;  //4字节crc
				dataupload[27] = 0x00;
				dataupload[28] = 0x00;
				dataupload[29] = 0x00;
				MyDLCUihFrameCreate(dataupload, 30,10,1);
				m_printf("\r\nGNSS[%s] report to app_BT!\r\n",&dataupload[2]);
				m_log("gnss[%s] report to app\r\n",&dataupload[2]);
				break;
			}
			case 0x32: /*SOS*/
			{
//				if( (PamBuffer.SinReg == 1) && (PamBuffer.TspReg==1) )
//				{
//				}
//				else
//				{
//						Debug_Printf(PRINT_LEVEL_LOG,"\n no SinReg&TspReg,can not Ecall !!\r\n");
//						return ;
//				}
//				strncpy(sosshortmsg,"SOStest",8);
//
//				creat_sms_pdu(sospdu,sosshortmsg,"15586196038");//产生pdu数据
//
//				uint32_t temp=(strlen(sospdu)/2)-1;
//				snprintf(sosdate, 256, "AT+CMGS=%d \r\n%s", temp,sospdu);
//				// SCM_UART_SEND(at->str,strlen((const uint8_t *)at->str));
//				uint8_t end_code[3]={0x1A,0x0D,0x0A};
//				strcat(sosdate,end_code);
////				SCM_UART_SEND(pdu,strlen(pdu));
//				DLC10UihFrameCreate(sosdate,strlen(sosdate),3,0);
				if(0x01 == receive_data[9])
				{
					uint8_t response[2+20+20+4]= {0};
					unsigned int len = 20;
					uint8_t default_num[20] = {0};
					memset(default_num, 0x20, 20);
					cfg_get_para(CFG_ITEM_ECALL_PHONE, defalut_call_phone_number,&len);
					cfg_get_para(CFG_ITEM_SMS_NUMBER, defalut_sms_phone_number,&len);
					response[0] = 0x33;

					if(memcmp(default_num, defalut_call_phone_number, 20) == 0)
					{
						/* ecall 无效 */
						response[1] = 0x03;
					}
					else
					{
						response[1] = 0x01;
					}

					memcpy(&response[2], defalut_call_phone_number, 20);
					memcpy(&response[22], defalut_sms_phone_number, 20);

					MyDLCUihFrameCreate(response, (2+20+20+4), 10, 1);

					//0927 修改为此处只触发，给将命令和号码传给ecall就完了；
					msg_heard ecall_test = {0};
					ecall_test.type=MANUALECACLL;
					ecall_test.len=0;
					sos_time_now = xTaskGetTickCount();//当前sos按钮时间
					if(sos_time_last == 0)
					{
						m_printf("\r\n  first sos;\r\n");
						sos_time_last = sos_time_now;//首次
					}
					else
					{
						if((sos_time_last+15*1000) > sos_time_now)
						{
							m_printf("\r\n  sos debounce[%d,%d]\r\n",(uint32_t)sos_time_last,(uint32_t)sos_time_now);
							break;
						}
						else
						{
							sos_time_last = sos_time_now;
						}
					}
					xQueueSend(que_to_ECALL, &ecall_test, 1);
					off_sleep_fwdg();//sos刷新
					m_log("trigger sos!!!\r\n");
					m_printf("\r\ndo sos(0x32)!!!\r\n");
					gReturnEcallToApp |= ECALL_SOS_KEY;
				}
				else if(0x02 == receive_data[9])
				{
					uint8_t response[2+20+20+4]= {0};
					unsigned int len = 20;
					cfg_get_para(CFG_ITEM_ECALL_PHONE, defalut_call_phone_number,&len);
					cfg_get_para(CFG_ITEM_SMS_NUMBER, defalut_sms_phone_number,&len);
					response[0] = 0x33;
					response[1] = 0x02;
					memcpy(&response[2], defalut_call_phone_number, 20);
					memcpy(&response[22], defalut_sms_phone_number, 20);

					MyDLCUihFrameCreate(response, (2+20+20+4), 10, 1);
				}

				break;
			}
			case 0x34: /*app-sbox接口-配置查询，上报*/
			{
				UpdateSboxStatus(SBOX_ST_SIMACTION, PamBuffer.SinReg);
				UpdateSboxStatus(SBOX_ST_TSPACTION, PamBuffer.TspReg);
				uint8_t dbgdata[SBOX_ST_MAX*2]={0};
				memcpy(dbgdata,sbox_status,SBOX_ST_MAX*2);
				for(int i=0;i<(SBOX_ST_MAX*2);i++)//debug
				{
//					Debug_Printf(PRINT_LEVEL_LOG,"%02x ",dbgdata[i]);
				}

				uint8_t dataupload[1+1+SBOX_ST_MAX*2+4] = {0};
				dataupload[0] = 0x35;  //cmd
				dataupload[1] = 0x01;  //字段1
				memcpy(&dataupload[2],sbox_status,SBOX_ST_MAX*2);  //字段2
				dataupload[SBOX_ST_MAX*2+2] = 0x00;  //4字节crc
				dataupload[SBOX_ST_MAX*2+3] = 0x00;
				dataupload[SBOX_ST_MAX*2+4] = 0x00;
				dataupload[SBOX_ST_MAX*2+5] = 0x00;
				MyDLCUihFrameCreate(dataupload, 1+1+SBOX_ST_MAX*2+4,10,1);
				break;
			}
			case 0x39: /*app连接认证*/
			{

//				uint8_t authentication_mode = 0;//是否在验证模式，0表示否；默认否；
				if(0x01 == receive_data[9])//车机绑定码  binding_code
				{

					authentication_mode = 1;//进入绑定验证模式
					m_printf("\n!!!into authentication_mode!!!\r\n");
					m_log("into authentication_mode\r\n");
//					xTimerStart(bt_connect_timer, 0);//取消进认证模式的超时，因为认证模式存在不影响其他功能；
//					bt_timer_running = 1;

					memcpy(binding_code,&receive_data[10],6);

					Debug_Printf(PRINT_LEVEL_LOG,"\n car binding_code rcv:");
					for(uint8_t i=0;i<6;i++)
					{
						Debug_Printf(PRINT_LEVEL_LOG,"%02x ",binding_code[i]);
					}
					m_printf("\r\n");
					uint8_t seqend[6]={0x40,0x02,0,0,0,0};//响应车机app绑定码下发
					MyDLCUihFrameCreate(seqend, 6,10,1);
				}

				if(0x02 == receive_data[9])//手机正在输入绑定码
				{
					m_printf("\nphone code conmming...\r\n");

				}

				if(0x03 == receive_data[9])//手机绑定码
				{
					m_printf("\nphone code come!\r\n");
					login_bag_flag =1;
					for(uint8_t i=0;i<6;i++)
					{
						if(binding_code[i] != receive_data[10 +i])//匹配失败Match failed
						{
							match_failed_cnt++;
							if(match_failed_cnt<=3)
							{
							req_code_send = 1;//匹配错误请求重发
							}
							m_printf("\nphone code error!re_req:\r\n");
							m_log("phone code error\r\n");
							uint8_t seqend[6]={0x40,0x04,0,0,0,0};//响应
							MyDLCUihFrameCreate(seqend, 6,10,1);//失败回调
							break;
						}
					}

					if(strncmp(binding_code,&receive_data[10],6)==0)  //0表示相同
					{
						m_printf("\nphone code matched successfully!\r\n");
						m_printf("\naddwhite[%s]!\r\n",btaddr);
						m_log("addwhite\r\n");
						addwhite(btaddr);//拉白，然后结束整个认证流程
						write_param();//更新到flash
						m_printf("\nauthentication_mode end!!!!\r\n");
						authentication_mode = 0;
						//记得清状态：
						match_failed_cnt =0;
						logining = 0;//拉白后认为认证结束
						if(bt_timer_running == 1)
						{
							xTimerStop(  bt_connect_timer , 0);
							m_log("stop bt timer;\r\n");
						}
					}
				}


				break;
			}
			case 0x41: /*车机登录，回0x42*/
			{
				if(0x01 == receive_data[9])
				{
					m_printf("\n*****car bt login*****\r\n");
					is_carbt_connected = 1;//车机连接标志
					if(authentication_mode == 1)
					{
						authentication_mode = 0;
					}
				}
				else if(0x02 == receive_data[9])
				{
					m_printf("\n*****phone bt login*****\r\n");
					m_log("\n**bt login**\r\n");
				}
				else if(0x03 == receive_data[9])
				{
					/* 工程机接入 */
					Debug_Printf(PRINT_LEVEL_LOG, "enter enginner mode!!!\r\n");
					m_log("enter enginner mode!!!\r\n");
					gEnginnerModeFlag = 1;
					Debug_Printf(PRINT_LEVEL_LOG, "enter enginner mode!!!\r\n");
					addwhite(btaddr);
					write_param();
				}
				else if(0x04 == receive_data[9])//维护app接入
				{
					//工程机接入时将其加入白名单
					addwhite(btaddr);
					write_param();
				}

				uint8_t seqend[6]={0x42,0,0,0,0,0};//响应
				seqend[1]=receive_data[9];
				MyDLCUihFrameCreate(seqend, 6,10,1);

				break;
			}
			case 0x43: /*心跳交互。回0x44*/
			{
				if(0x00 == receive_data[10])
				{
					uint8_t seqend[10]= {0};
					seqend[0] = 0x44;  //cmd
					seqend[1] = 0x01;  //接收状态
					seqend[2] = 0x00;  //cfun状态（未使用）
					seqend[3] = 0x00;  //以太网连接状态，未连接（未使用）
					seqend[4] = 0x02;  //焦点在蓝牙（未使用）
					seqend[5] = 0x00;  //当前通话状态（未使用）
					seqend[6] = 0x02;  //禁止焦点切换（未使用）
					seqend[7] = gReturnEcallToApp; //当前通话状态（未使用）
					seqend[8] = sbox_cmgs_state; //当前注册短信状态
					seqend[9] = (tt_moudle_ota | update_flag); //当前ota状态
					MyDLCUihFrameCreate(seqend, 10,10,1);
				}
				else
				{
					if(0x01 == receive_data[10])//请求入网
					{
						m_printf("\ninline!\r\n");
						m_log("\ninline!\r\n");
						HTDM1310_CFUN(1);
					}
					if(0x02 == receive_data[10])//请求退网
					{
						m_printf("\noutline!\r\n");
						m_log("\noutline!\r\n");
						HTDM1310_CFUN(0);
					}
					uint8_t seqend[10]={0x44,0x01,0,0,0,0,0,0,0,0};//心跳响应
		//				BT_UART_SEND(seqend, 4);
	//				Debug_Printf(PRINT_LEVEL_LOG,"!!do 0x 37!! \n\n\n");
					MyDLCUihFrameCreate(seqend, 10,10,1);
				}

				break;
			}
			case 0x45: /*阈值配置。回0x46*/
			{
				if(0x01 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-1:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(threshold_cfg,&receive_data[10],2);

				}
				if(0x02 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-2:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(&threshold_cfg[2],&receive_data[10],2);

				}
				if(0x03 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-3:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(&threshold_cfg[4],&receive_data[10],2);

				}
				if(0x04 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-4:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(&threshold_cfg[6],&receive_data[10],2);

				}
				if(0x05 == receive_data[9])  //阈值查询
				{
					uint8_t dataupload[1+1+8+4] = {0};
					dataupload[0] = 0x46;  //cmd
					dataupload[1] = 0x01;  //字段1
					memcpy(&dataupload[2],threshold_cfg,8);  //字段2
					dataupload[8+2] = 0x00;  //4字节crc
					dataupload[8+3] = 0x00;
					dataupload[8+4] = 0x00;
					dataupload[8+5] = 0x00;
					MyDLCUihFrameCreate(dataupload, 14,10,1);//阈值查询响应
					MyDLCUihFrameCreate(dataupload, 14,10,1);//阈值查询响应
					m_printf("\nthreshold_cfg Report:\r\n");
					for(int i=0;i<8;i++)
					{
						m_printf("%02x ",threshold_cfg[i]);
					}
					m_printf("\r\n");
				}
				break;
			}
			case 0x47: /*白名单管理。回0x48*/
			{
				if(0x01 == receive_data[9])
				{

				}

				uint8_t seqmac[6+12*5]={0};//mac响应
				seqmac[0] = 0x48;
				seqmac[1] = 0x01;
				for(uint8_t i = 0;i<WHITELISTNUM;i++)
				{
					memcpy(&seqmac[2+i*12],&PamBuffer.Whitelist[i][1],12);
				}

				MyDLCUihFrameCreate(seqmac, (6+12*5),10,1);
				break;
			}
			case 0x58:
			{
				extern CALL_STATE_t allCallState;
				extern ecallStateWork;

				if(0x00 == receive_data[9])
				{
					/* 通话中 */
//		            if(ecallStateWork == ECALL_ST_RING)
//		            {
//		            	Set_SBox_CANID_0x545(msdState, ECALL_ST_LINE);
//						ecallStateWork = ECALL_ST_LINE;
		            	callstate = 1;
//		            }
//		            update_bt_recv_time();
	            	allCallState = CALL_ST_CONN;
				}
				else if(0x02 == receive_data[9])
				{
					/* 拨号中 */
//		        	if(ecallStateWork == ECALL_ST_INIT)
//		        	{
//		            	Set_SBox_CANID_0x545(msdState, ECALL_ST_DIALING);
//						ecallStateWork = ECALL_ST_DIALING;
		            	callstate = 1;
//		        	}
//		            update_bt_recv_time();
	            	allCallState = CALL_ST_ORIG;
				}
				else if(0x03 == receive_data[9])
				{
					/* 振铃中 */
//		        	if(ecallStateWork == ECALL_ST_DIALING)
//					{
//						Set_SBox_CANID_0x545(msdState, ECALL_ST_RING);
//						ecallStateWork = ECALL_ST_RING;
						callstate = 1;
//					}
//				    update_bt_recv_time();
	            	allCallState = CALL_ST_VOICEFORMAT;
				}
				else if(0x06 == receive_data[9])
				{
					/* 呼叫结束 */
//		            if(ecallStateWork == ECALL_ST_LINE || ecallStateWork == ECALL_ST_DIALING
//		            		|| ecallStateWork == ECALL_ST_RING || ecallStateWork == ECALL_ST_INIT)
//		            {
//		            	Set_SBox_CANID_0x545(msdState, ECALL_ST_HANGUP);
//						ecallStateWork = ECALL_ST_HANGUP;
			            callstate = 0;
//		            }

	            	allCallState = CALL_ST_CEND;
				}

	            Debug_Printf(PRINT_LEVEL_LOG,"recv call state %d(real %d)\r\n", receive_data[9], allCallState);

//				uint8_t res[2] = {0x00};
//				res[0] = 0x59;
//				res[1] = receive_data[9];
//
//				MyDLCUihFrameCreate(res, 2,10,1);

				break;
			}
			case 0x60: /*VIN和版本号交互。回0x61*/
			{
				if(0x01 == receive_data[9])//查询
				{
	//				link_select = receive_data[9];
					m_printf("APP Search version!\r\n");
					uint8_t response[2+17+20+11+11+20 +30 +4]= {0};

					uint8_t vin[17] = {0};
					uint8_t iccid[25] = {0};
					unsigned int tmp_len = 17;
					cfg_get_para(CFG_ITEM_VIN, vin, &tmp_len);
					tmp_len = 25;
					cfg_get_para(CFG_ITEM_ICCID, iccid, &tmp_len);

					response[0] = 0x61;
					response[1] = 0x01;
					memcpy(&response[2], vin, 17);
					memcpy(&response[19], iccid, 20);

					BOOT_VERSION version = {0};
					ReadIntWorkFlash(&version,BOOT_VERSION_BASE,sizeof(BOOT_VERSION));//boot版本

					memcpy(&response[39], version.minor_ver, 11);//boot
					memcpy(&response[50], ECU_SVER, 11);

					uint8_t tmp_version[30] = {0x00};
					tmp_len = 20;
					cfg_get_para(CFG_ITEM_BT_VERSION, tmp_version, &tmp_len);//蓝牙版本
					memcpy(&response[61], tmp_version, 20);

					tmp_len = 30;
					cfg_get_para(CFG_ITEM_TT_SW_VERSION, tmp_version, &tmp_len);//天通版本
					memcpy(&response[81], tmp_version, 30);

					MyDLCUihFrameCreate(response, (2+17+20+11+11+20 +30 +4), 10, 1);
				}
				else if(0x03 == receive_data[9])//车机vin下发
				{
					uint8_t vin[17] = {0};
					unsigned int tmp_len = 17;
					cfg_get_para(CFG_ITEM_VIN, vin, &tmp_len);

					if(memcmp(vin, &receive_data[10], tmp_len) == 0)
					{
						m_printf("app vin:%s\r\n",&receive_data[10]);
					}
					else/*不相等*/
					{
						if(memcmp("LNN", &receive_data[10], 3) == 0)
						{
							m_printf("app vin:%s,set!\r\n",&receive_data[10]);
							cfg_set_para(CFG_ITEM_VIN, &receive_data[10], 17);
						}
						else
						{
							m_printf("app vin error!:%s\r\n",&receive_data[10]);
						}
					}
					uint8_t seqend[6]={0x61,0x03,0,0,0,0};//接收后响应
					MyDLCUihFrameCreate(seqend, 6,10,1);
				}
				break;
			}
			default:
				break;
		}
		ret = 1;
	}
	else
	{
		ret = 0;
	}
	return ret;
}

extern DBC_DATA  dbcdata;
void MyDLCUihFrameSendApp(void)
{
	uint8_t dataupload[1+1+20+20+4] = {0};
	dataupload[0] = 0x36;  //cmd

	/* CAN信号1--自动，0--手动 */
	if(dbcdata.MsdInfo.AutomaticActivation)
	{
		/* 蓝牙自定义协议 1--碰撞 */
		dataupload[1] = 0x01;  //字段1
	}
	else
	{
		/* 蓝牙自定义协议 2--按键 */
		dataupload[1] = 0x02;  //字段1
	}

	unsigned int len = 20;
	cfg_get_para(CFG_ITEM_SMS_NUMBER, defalut_sms_phone_number, &len);

	/*EcallnumValid == 0,valid*/
	if(dbcdata.MsdInfo.EcallnumValid == 0)
	{
		uint8_t phonenumber[12]={0};
		for(int i = 0; i < 11;i++)
		{
			phonenumber[i] = dbcdata.MsdInfo.EcallPhone[i] + 0x30;
		}
		memcpy(&dataupload[2], phonenumber, 11);
	}
	else
	{
		cfg_get_para(CFG_ITEM_ECALL_PHONE, defalut_call_phone_number, &len);
		memcpy(&dataupload[2], defalut_call_phone_number, 20);
	}
//	memcpy(&dataupload[2], defalut_call_phone_number, 20);
	memcpy(&dataupload[22], defalut_sms_phone_number, 20);

	uint8_t default_num[20] = {0};
	memset(default_num, 0x20, 20);
	/*EcallnumValid == 1,invalid*/
	if((dbcdata.MsdInfo.EcallnumValid == 1) &&
			memcmp(defalut_call_phone_number, default_num, 20) == 0)
	{
		dataupload[1] = 0x03;
	}

	MyDLCUihFrameCreate(dataupload, 1+1+20+20+4 ,10,1);

	//memcpy(&dataupload[2],sbox_status,32);  //字段2
//	dataupload[2] = 0x00;  //4字节crc
//	dataupload[3] = 0x00;
//	dataupload[4] = 0x00;
//	dataupload[5] = 0x00;
//	MyDLCUihFrameCreate(dataupload, 1+1+20+20+4,10,1);
}
/*****************************************************************************
 *Function   :       BT_status_handle
 *Description:       蓝牙状态机处理函数
 *****************************************************************************/
void at_chup()
{
	UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));
}
//extern bool NowIsCallMustCloseDebugPrintf;
bool atdflag = 1;//atd标识
uint32_t ble_que_ls = 0;
extern void SCM_UART_SEND(const char *buf, int len);
extern void UihFrameCreate(char *pBuffer, unsigned short usBufferLen);
extern void HTDM1310_CFUN(uint8_t val);
extern int SCM_START_FLAGE;
extern void scm_uart_rx_callback(uint8_t rx_data);
extern uint8_t cend_flag;
extern uint8_t atok_flag;
extern uint8_t callstate;
#include "../include/at.h"
extern AT_INFO_T at_info;
bool tt_reset_flag = false;
extern uint16_t recvPtr;
extern uint8_t recvPipe[256];
extern void kernelSetTaskEvent( unsigned int* mask,unsigned int event );
extern unsigned int mask;
extern uint8_t scm_ota_start;
uint8_t message_cnt = 9;
extern uint8_t bt_reset_cnt;
extern int gSmsSendTime;
extern uint8_t tt_moudle_ota;
static int bt_recv_time = 0;
extern uint8_t callstate;  //0未通话，1通话
//extern CALL_STATE_t allCallState;
//extern uint8_t call_orig;
//extern uint8_t bt_reset_flag;
//uint8_t call_reset_bt = 0;

//void update_bt_recv_time()
//{
//	bt_recv_time = xTaskGetTickCount();
//}

void BT_status_handle()
{
  uint8_t cmd[256]= {0};  //ble_uart_user_buffer  BT_BUFFER_LEN

//  uint32_t btCount = uxQueueMessagesWaiting(BleCmdQueue);
//  if((1 == callstate) && ((allCallState == CALL_ST_CONN) || (allCallState == CALL_ST_VOICEFORMAT) || (call_orig == 2))
//		  && (bt_recv_time != 0) && ((xTaskGetTickCount() - bt_recv_time) > 15000))
//  {
//	  /*
//	   * 1、通话中，且超过15s未收到蓝牙串口数据，则重启蓝牙；
//	   * 2、蓝牙升级时，走DTC检测，此处不关注；
//	   * 3、上电后蓝牙一段时间没响应（周期AT未起来），走DTC检测，此处不关注；
//	   * 4、一定确保蓝牙重启或断链时，callstate需要置零，防止模组恢复，而MCU状态不同步（在蓝牙模组重启后，dis connect执行）；
//	   * 5、ATD后就停止心跳，防止15s无法接通导致蓝牙重启，此处增加判断要求处于通话中或振铃(蓝牙才会有数据)
//	   * 6、SCM_START_FLAGE置0，防止蓝牙重启数据透传到天通；
//	   */
//	    call_reset_bt = 1;
//	  	update_bt_recv_time();
////		callstate = 0;
//	    Debug_Printf(PRINT_LEVEL_LOG,"\nbt reset, recv timeout 15s in calling.\r\n");
//		m_log("bt reset, recv timeout 15s in calling.\r\n");
//  }

  if(xQueueReceive(BleCmdQueue, cmd, 1))  //data is from bt to bt uart(mcu)
  {
	 ble_que_ls++;

//     BT_status=1;

//     /*
//      *蓝牙接收更新，及标志置位
//      */
//     bt_recv_time = xTaskGetTickCount();

    if(ble_print_flage==1)
    {
    	Debug_Printf(PRINT_LEVEL_LOG,"\n------>BLERECEIVE:%s\r\n", cmd);
    }

    if(message_cnt == 0)
    {
    	message_cnt = 9;
    }
    else if(message_cnt < 9)
    {
    	message_cnt --;
    	m_log("%s", cmd);
    }

    //MyDLCUihFrameCreate("#*INTEST20250508*#\r\n", sizeof("#*INTEST20250508*#\r\n"),10,1);
    //F9 29 EF 01 23 2A 49 4E 54 45 53 54 32 30 32 35 30 35 30 38 2A 23 0D 0A 00 00 F9
    if(strncmp(cmd, "SP", 2) == 0)  //spp收到数据
    {
    	module_id_rcvtime_update(MODULE_LOST_ID_BT, xTaskGetTickCount());
    	bt_reset_cnt = 0;
		/*
		 * 进入工程模式，蓝牙数据丢给debug串口
		 */
		if(gEnginnerModeFlag == 1)
		{
			uint32_t spplen;  //sp len字段
			char str[3] = {0};
			str[0] = cmd[2];
			str[1] = cmd[3];
			str[2] = cmd[4];   //蓝牙sp包的len字段
			char *endptr = NULL;
			spplen = strtol(str,&endptr,16);

			memcpy(recvPipe, &cmd[6], spplen);
			recvPtr = 0;
//			memset(recvPipe, 0, 256);
			kernelSetTaskEvent(&mask, (1<<17));
			return;
		}

//    	if(!memcmp(&cmd[6], Enter_EngineeringMode, 20))
//    	{
//    		Debug_Printf(PRINT_LEVEL_LOG, "enter enginner mode!!!\r\n");
//    		m_log("enter enginner mode!!!\r\n");
//    		gEnginnerModeFlag = 1;
//    		Debug_Printf(PRINT_LEVEL_LOG, "enter enginner mode!!!\r\n");
//    		return;
//    	}

		if(((cmd[6]==0xf9) && ((cmd[7]>>2) == 10)) || (mcu_recv==1))
		{
			dlc10_rcv(&cmd[2]);
		}
		else    //原始数据
		{
			if((scm_ota_start == 0) || (tt_moudle_ota == 1))
			{
				return;
			}

		uint32_t len;
		char str[3] = {0};
		str[0] = cmd[2];
		str[1] = cmd[3];
		str[2] = cmd[4];   //蓝牙sp包的len字段
		char *endptr = NULL;
		len = strtol(str,&endptr,16);
    	uint8_t check0[3] = {0x41, 0x54, 0x44};  //ATD
		if(memcmp(&cmd[10], check0, sizeof(check0)) == 0)  //打电话
		{
			off_sleep_fwdg();//atd刷新
			m_log("%s\n",&cmd[10]);
			callstate = 1;
			app_ATDed = 1;//表示收到app的atd
			m_printf("\n**APP ATD call!!**\r\n");
			m_log("\n**bt ATD call!!**\r\n");
			ATD_len = len;
			memcpy(ATD_copy,&cmd[6],ATD_len);
			
			atok_flag = 1;//开始进行ATD重发
			at_log=0;
			//if(atdflag)
			//{
//				atdflag = 0;
				char mux_cmd[17] = "AT^VOICEMODE=1\r\n";
				UihFrameCreate(mux_cmd, 16);
				UihFrameCreate("AT^VOICEMODE?\r\n", sizeof("AT^VOICEMODE?\r\n"));
			//}
		}

		else if(memcmp(&cmd[10], "AT+CMGS", strlen("AT+CMGS")) == 0)
		{
			off_sleep_fwdg();//发短信刷新
			message_cnt --;
//			m_log("%s\r\n", cmd);
			m_log("\n**bt send cmgs!!**\r\n");
			rcv_cmgs = 1;
			rcv_cmgs_reset();
			gSmsSendTime = xTaskGetTickCount();
		}

		else if(memcmp(&cmd[10], "AT+CHUP", strlen("AT+CHUP")) == 0)  //APP挂电话
		{
			m_log("APP AT+CHUP\r\n");
			cend_flag=1;
			m_printf("\n**APP call--down!!**\r\n");
		}
		else if(memcmp(&cmd[10], "AT+CFUN=1", strlen("AT+CFUN=1")) == 0)
		{
			off_sleep_fwdg();//发去注网刷新
			m_log("APP AT+CFUN=1\r\n");
			m_printf("\n**APP AT+CFUN=1!!**\r\n");
			rcv_cfun = 1;
			rcv_cfun0 = 0;
			rcv_cfun1 = 1;
		}
		else if(memcmp(&cmd[10], "AT+CFUN=0", strlen("AT+CFUN=0")) == 0)
		{
			m_log("APP AT+CFUN=0\r\n");
			m_printf("\n**APP AT+CFUN=0!!**\r\n");
			rcv_cfun = 1;
			rcv_cfun0 = 1;
		}
		else if(memcmp(&cmd[6], "send_bt AT_UP1", strlen("send_bt AT_UP1")) == 0)  //无shell升级蓝牙
		{
			m_log("APP AT_UP1\r\n");
			m_printf("APP manual AT_UP1\r\n");
			BT_UART_SEND ("AT#UP1\r\n", strlen("AT#UP1\r\n"));
		}
		else if(memcmp(&cmd[10], "AT+CMMS", strlen("AT+CMMS")) == 0)
		{
			m_log("APP AT+CMMS\r\n");
			m_printf("\n**APP AT+CMMS!**\r\n");
			APP_cmgs_flag = 1;
		}
//		if( (PamBuffer.SinReg == 1) && (PamBuffer.TspReg==1) )
//		{
//
//		}
//		else
//		{
//			if(((cmd[7]>>2) == 2)  ||  ((cmd[7]>>2) == 3))
//			{
//				Debug_Printf(PRINT_LEVEL_LOG,"\n no SinReg&TspReg,can not call& MSG !!\r\n");
//				return ;
//			}
//		}
		if(SCM_START_FLAGE){
			SCM_UART_SEND(&cmd[6], len);
		}
			extern volatile uint32_t bt_rcv2 ;
			bt_rcv2  += len;
		}
    }
    else if(strncmp(cmd, "LS", 2) == 0)  //BLE收到数据
    {
    	m_printf("rcv ble;\r\n");
    	if(ble_login == 0)
    	{
    		if(memcmp(&cmd[6], BLE_LOGIN_PWD, strlen(BLE_LOGIN_PWD)) == 0)
			{
    			ble_protocol_send1("ble login success!", strlen("ble login success!"));
    			ble_login = 1;
    		}
    		else
    		{
    			ble_protocol_send1("PWD:\r\n", strlen("PWD:\r\n"));
    		}

    	}
    	else if(ble_login == 1)
    	{

			if(memcmp(&cmd[6], "setdbg open", strlen("setdbg open")) == 0)
			{
				m_printf("setdbg open");
				app_test_mode_switch = 1;

				ble_protocol_send1("setdbg open success!", strlen("setdbg open success!"));

			}
			else if(memcmp(&cmd[6], "setdbg close", strlen("setdbg close")) == 0)
			{
				m_printf("setdbg close");
				app_test_mode_switch = 0;

				ble_protocol_send1("setdbg close success!", strlen("setdbg close success!"));
			}
			else if(memcmp(&cmd[6], "sbox ble reset", strlen("sbox ble reset")) == 0)
			{
				extern bool sys_reset_flag;
				m_printf("sbox ble reset\r\n");
				m_log("sbox ble reset\r\n");
				ble_protocol_send1("do sbox reset!", strlen("do sbox reset!"));
				sys_reset_flag = true;
			}
			else
			{
				ble_protocol_send1("error cmd! example:[setdbg open]or[setdbg close]\r\n", strlen("error cmd! example:[setdbg open]or[setdbg close]\r\n"));
			}
    	}
    }
    else if(strncmp(cmd, "spp connect", 11) == 0)
    {
    	m_log("spp connect\r\n");
    	BT_UART_SEND("AT#CS3\r\n",strlen("AT#CS3\r\n"));
		is_spp_con = 1;
//    	{
//    	uint8_t seqend[6]={0x42,0x02,0,0,0,0};
//		MyDLCUihFrameCreate(seqend, 6,10,1);
//		MyDLCUihFrameCreate(seqend, 6,10,1);
//    	}

    	spp_connet_sta =1;
    	Debug_Printf(PRINT_LEVEL_LOG,"\n***BT spp connect***\r\n");
    	UpdateSboxStatus(SBOX_ST_BTCONNECT, 1);
    	if(SCM_START_FLAGE)
		{
//			HTDM1310_CFUN(1);
//			Debug_Printf(PRINT_LEVEL_LOG,"BT spp connceted,do :CFUN=1\r\n");
		}
    }
    else if(strncmp(cmd, "spp dic", 7) == 0)
    {
    	m_log("spp dic\r\n");
//    	if((L1_flag != 1) && (OB_state == 0) && (UP_state == 0))
//		{
//			m_printf("open BLE:\r\n");
////			BT_UART_SEND("AT#L1\r\n", strlen("AT#L1\r\n"));//打开BLE
//			BT_UART_SEND("AT#L1\r\n", strlen("AT#L1\r\n"));
//		}
    	if(OB_state != 0)
		{
			BT_UART_SEND("AT#UP3\r\n", strlen("AT#UP3\r\n"));//同时查询
		}
    	Debug_Printf(PRINT_LEVEL_LOG,"\n***BT spp disconnect***\r\n");
    	BT_UART_SEND("AT#CS0\r\n",strlen("AT#CS0\r\n"));//恢复蓝牙可见
		is_spp_con = 0;
		rcv_okcs = 0;//断连重新处理cs
    	if(is_carbt_connected == 1)//车机连接标志
    	{
    		is_carbt_connected = 0;
    	}
    	m_printf("\n*logining[%d]!!\r\n",logining);
    	spp_connet_sta = 0;
    	UpdateSboxStatus(SBOX_ST_BTCONNECT, 0);
    	UpdateSboxStatus(SBOX_ST_WORK, 0);
    	UpdateSboxStatus(SBOX_ST_TTNETWORK, 1);
		//蓝牙断开时清状态
		if(1 == callstate)//重启之前，如果在通话就先挂
		{

			m_printf("\n**bt disconnect,do clear!**\r\n");
			m_log("\n**bt disconnect,do clear!**\r\n");
//			UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));
			at_chup();
			vTaskDelay(20UL);
			for(uint8_t i=0;i<255;i++)
			{
				if(1 == callstate)//未结束则发
				{
					at_chup();
					vTaskDelay(20UL);
				}
				else//结束就不再发了
				{
					m_printf("i=%d\r\n",i);
					m_log("i=%d\r\n",i);
					break;
				}
			}
			m_printf("\n**AT+CHUP down**\r\n");
			m_log("\n**bt AT+CHUP down**\r\n");
			vTaskDelay(500UL);
//			callstate = 0;


//			m_printf("\n**bt disconnect,do clear!**\r\n");
//			UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));
//			vTaskDelay(500UL);
//			callstate = 0;
    	}
    	/* 由软关机改为模组重新上下电 */
    	if(( (ttMoudleState == TT_MOUDLE_ST_OK) &&
    			(at_info.cfun !=  0 ) && (StayInBattery == 0) )
    			|| (rcv_cfun1 == 1)
				)
    	{
    		HTDM1310_CFUN(0);
    		rcv_cfun0 = 1;
    		callstate = 0;//此处认为通话状态结束
//    		UpdateSboxStatus(SBOX_ST_TTMODULE,1);
    		m_printf("BT spp diconnceted,do :CFUN=0\r\n");
    			m_log("BT dic,do CFUN=0\r\n");
//    		at_info.cfun =  0;
    	}


    	at_info.sig_level = 0;
//    	memset(btaddr, 0, sizeof(btaddr));

//    	if(SCM_START_FLAGE)
//    	{
//    		HTDM1310_CFUN(0);
////    		UpdateSboxStatus(SBOX_ST_TTMODULE,1);
//    		Debug_Printf(PRINT_LEVEL_LOG,"BT spp diconnceted,do :CFUN=0\r\n");
//    	}
    	if(app_test_mode_switch == 1)
    	{
    		app_test_mode_switch = 0;//断连时退出维测模式
    	}
    	if(mcu_recv == 1)
    	{
    		m_printf("spp dic,bt OTA clear!\r\n");
    		m_log("spp dic,bt OTA clear!\r\n");
			mcu_recv = 0;
			big_bag_rcv = 0;
			memset(recv_uds_data,0,4096);//清缓存
    	}
    }
    else if(strncmp(cmd, "UP0", 3) == 0)
    {
    	bt_up1_flag = 0;
    	UP_state = 0;
		m_printf("rcv up0;\r\n");
//    	if(gEnginnerModeFlag != 1)
//    	{
		m_log("%s\r\n", cmd);
//    	}
		up0_flag = 1;
    }
    else if(strncmp(cmd, "UP1", 3) == 0)
    {
    	UP_state = 1;
    	m_log("%s\r\n", cmd);
    	m_printf("%s\r\n", cmd);
    }
    else if(strncmp(cmd, "OB1", 3) == 0)//up2模式
	{
    	m_log("%s\r\n", cmd);
		m_printf("rcv OB1;\r\n");
		OB_state = 1;
		cnt_up0 = 0;
	}
	else if(strncmp(cmd, "OB0", 3) == 0)
	{
//    	if(gEnginnerModeFlag != 1)
//    	{
		m_log("%s\r\n", cmd);
//    	}
		m_printf("rcv OB0;\r\n");
		OB_state = 0;
    }
    else if(strncmp(cmd, "DP", 2) == 0)
    {
    	Debug_Printf(PRINT_LEVEL_LOG,"rcv DP, do start:\r\n");
    	m_log("rcv DP, do start:\r\n");
    	update_flag = 1;
        vTaskDelay(3000);
        smStart();
//        update_flag = 1;
        ble_clean_recvPtr();
    }
    else if(strncmp(cmd, "OKLE", 4) == 0)
    {
        if(mcu_recv == 1)
        {
            ble_uart_recv  = 1;
        }
    }

//    else if(strncmp(cmd, "UP1", 3) == 0)
//    {
//    	bt_up1_flag = 1;
      //BT_UART_SEND ("AT#UP0\r\n", strlen("AT#UP0\r\n"));
//    }
    else if(strncmp(cmd, "MW", 2) == 0)//??  //固件版本
    {
//    	L1_flag = 0;//每次up完之后也重新置一下
//    	cnt_L1 = 0;
    	m_log("%s\r\n", cmd);
      if(strlen(cmd)<=24)
      {
        memcpy(bt_version,cmd+2,strlen(cmd)-2);
      }
      
      unsigned int length = 20;
      uint8_t tmp_cfg_version[20] = {0x00};
      cfg_get_para(CFG_ITEM_BT_VERSION, tmp_cfg_version, &length);

      if(strncmp(bt_version, tmp_cfg_version, strlen(bt_version) - 2))
      {
    	  Debug_Printf(PRINT_LEVEL_LOG,"new bt_version %s\r\n", bt_version);
    	  Debug_Printf(PRINT_LEVEL_LOG,"old bt_version %s\r\n", tmp_cfg_version);
    	  Debug_Printf(PRINT_LEVEL_LOG,"save bt version info.\r\n");
    	  m_log("old bt_version %s\r\n", tmp_cfg_version);
    	  m_log("new bt_version %s\r\n", bt_version);
          del_enter(CFG_ITEM_BT_VERSION, 20, bt_version);
      }
    }
    else if(strncmp(cmd, "MM", 2) == 0)//??  //报告设备名
    {
    	if(OB_state != 0)
		{
			BT_UART_SEND("AT#UP3\r\n", strlen("AT#UP3\r\n"));//同时查询
		}
    	if(bt_moudle_curretn_error == 0)
    	{
    		bt_reset_lock = 0;
    	}
      if(strlen(cmd) <=20)
      {
         memcpy(bt_name, cmd+2, strlen(cmd)-2);

         uint8_t last_data = 0;
         uint8_t tmp_len = 0;

         for(uint8_t i = 0; i < 18; i++)
         {
             tmp_len = i;
             if(last_data == '\r' && bt_name[i] == '\n')
             {
                 break;
             }
             last_data = bt_name[i];
         }
         memset(&bt_name[tmp_len - 1], 0, 18 - tmp_len + 1);
      }
    	module_id_rcvtime_update(MODULE_LOST_ID_BT, xTaskGetTickCount());
    }
    else if(strncmp(cmd, "OKMM", 4) == 0)//??  //报告设备名
    {
    	if(bt_moudle_curretn_error == 0)
    	{
    		bt_reset_lock = 0;
    	}
//      if(strlen(cmd)<=20)
//      {
//         memcpy(bt_name,cmd+2,strlen(cmd)-2);
//      }
    	module_id_rcvtime_update(MODULE_LOST_ID_BT, xTaskGetTickCount());
    }
    else if(strncmp(cmd, "MX", 2) == 0)//12.17 查询的配对记录
    {
    	m_log("%s\r\n", cmd);
    	//找符合当前连接的记录
    	if(strncmp(btaddr, &cmd[3], 12) == 0)
    	{
    	//找到后如果要删，发送AT#CT[index]\r\n  ——Index:根据序号cmd[2]删除配对记录
    		if(clear_this_mac == 2)//限定仅在连接认证功能下进行对应的记录删除操作；
    		{
    			clear_this_mac = 0;//删除后重置状态

    			uint8_t at_ct[8] = {0};
    			memcpy(at_ct,"AT#CT0\r\n",8);
    			at_ct[5] = cmd[2];
    			BT_UART_SEND(at_ct, 8);
    			m_printf("\nAT#CT-clear btaddr! \r\n");
    		}
    	}
    }
    else if (strncmp(cmd, "RQ", 2) == 0)
    {
    	m_log("%s\r\n",cmd);
//    	BT_UART_SEND("AT#UC\r\n", strlen("AT#UC\r\n"));
//      int PINCODE=0;
////		sscanf(cmd, "RQ%d,%*[^,],%*[^,]", &PINCODE); //PINCODE?????!!
      if(app_test_mode_switch == 0)
      {
////		uint8_t btaddr[12] = {0};
////		sscanf(cmd, "RQ%s,%*[^,],%*[^,]", &btaddr); //取连入设备的mac
		memcpy(btaddr,&cmd[2],12);//取连入设备的mac
//
//		//过滤操作 （默认此时处于非连接状态）
		if(strncmp(btaddr, PamBuffer.Carappaddr, 12) == 0)//车机直接连接
		{
			is_carbt_connected = 1;//标记车机连入
			BT_UART_SEND("AT#UC\r\n", strlen("AT#UC\r\n"));
			BT_UART_SEND("AT#UC\r\n", strlen("AT#UC\r\n"));
			m_printf("\n!!!car app connect!!!\r\n");
			m_log("car connect!\n");
			return;
		}
//		//除了车机外的其他设备：//为了兼容rq连接和直接连接，此判断移动到其他地方
////		if(authentication_mode == 1)
////		{
////			logining = 0x01;//认证模式下首次连接判断为开始进行连接认证
////			m_printf("\n!!!into logining[%d]!!!\r\n",logining);
////		}
//		//开始验证黑白名单：
////		if(isblack(btaddr))//属于黑名单
////		{
////			Debug_Printf(PRINT_LEVEL_LOG,"\nBT connect device isblack-list!!\r\n");
////			BT_UART_SEND("AT#UR\r\n", strlen("AT#UR\r\n"));//黑名单设备直接拒绝
////			return;
////		}
////		else  //不属于黑名单
////		{
			if(iswhite(btaddr))//属于白名单
			{
				Debug_Printf(PRINT_LEVEL_LOG,"\nBT connect device iswhite-list!!\r\n");
				m_log("iswhite-list!\n");
				BT_UART_SEND("AT#UC\r\n", strlen("AT#UC\r\n"));//白名单设备直接连接
				return;
			}
			else  //不属于白名单
			{
//				//12.17 新增逻辑，先判断车机是否连接过; //暂免
//
				if(authentication_mode==0)//未处于认证模式
				{
					m_log("unknown device!\n");
					m_printf("\nno authentication_mode,refuse conect!!\r\n");
					BT_UART_SEND("AT#UR\r\n", strlen("AT#UR\r\n"));//直接拒绝
				}
				else
				{
					m_log("new device!\n");
					m_printf("\nnew device & authentication_mode, do AT#UC!!\r\n");
					BT_UART_SEND("AT#UC\r\n", strlen("AT#UC\r\n"));//直接连接，然后进行连接认证判断
					BT_UART_SEND("AT#UC\r\n", strlen("AT#UC\r\n"));
//					/*认证模式时开始认证：*/
					is_unknow_device =1;
					req_code_send = 1;//发送一次码请求
					vTaskDelay(1000UL);
//
				}
			}
//		}

		//既不属于黑名单且不属于白名单，且处于认证模式下时，请求绑定码+定时器：
      }
      else if(app_test_mode_switch == 1)
      {
    	  memcpy(btaddr,&cmd[2],12);//取连入设备的mac
    	  m_printf("test_mode,do AT#UC!\r\n");
		    	BT_UART_SEND("AT#UC\r\n", strlen("AT#UC\r\n"));
//		  xTimerReset(bt_connect_timer, 0);//开启倒计时
      }

    }
	else if (strncmp(cmd, "MG3", 3) == 0)
    {
    	BT_UART_SEND("AT#CS0\r\n", strlen("AT#CS0\r\n"));
    }
    else if (strncmp(cmd, "IB", 2) == 0)
    {
    	BT_UART_SEND("AT#CS0\r\n", strlen("AT#CS0\r\n"));
    }
    else if (strncmp(cmd, "JH", 2) == 0)
    {
    	BT_UART_SEND("AT#CS0\r\n", strlen("AT#CS0\r\n"));
    }
    else if (strncmp(cmd, "SA", 2) == 0)
    {
    	BT_UART_SEND("AT#CS0\r\n", strlen("AT#CS0\r\n"));
    }
    else if (strncmp(cmd, "BS", 2) == 0)
    {
    	m_log("%s\r\n", cmd);
    	ble_sta = 1;
    }
    else if (strncmp(cmd, "BF", 2) == 0)
    {
    	m_log("%s\r\n", cmd);
    	ble_sta = 0;
    	ble_login = 0;

    }
    else if(strncmp(cmd, "DB", 2) == 0)
    {
    	m_log("%s\r\n", cmd);
    	m_printf("\nBT_rcv:[DB]; \r\n");
        uint8_t tmp_mac[20] = {0};
        memcpy(tmp_mac, &cmd[2], 20);

        unsigned int length = 20;
        uint8_t tmp_cfg_mac[20] = {0x00};

        cfg_get_para(CFG_ITEM_MAC, tmp_cfg_mac, &length);
        if(strncmp(tmp_mac, tmp_cfg_mac, strlen(tmp_mac) - 2))
        {
        	Debug_Printf(PRINT_LEVEL_LOG,"save bt mac info.\r\n");
        	m_log("save bt mac info. %s\r\n", tmp_mac);
        	del_enter(CFG_ITEM_MAC, 20, tmp_mac);
        }
    }
    else if(strncmp(cmd, "OKCD", 4) == 0)
	{
    	m_printf("\nBT_rcv:[OKCD]; \r\n");
    	m_log("%s\r\n", cmd);
	}
    else if(strncmp(cmd, "OKCT", 4) == 0)
	{
    	m_printf("\nBT_rcv:[OKCT]; \r\n");
    	m_log("%s\r\n", cmd);
	}
    else if(strncmp(cmd, "MWITST", 6) == 0)
	{
    	m_printf("\nBT_rcv:[MWITST]; \r\n");
    	m_log("%s\r\n", cmd);
	}
    else if(strncmp(cmd, "OKL1", 4) == 0)
    {
    	m_printf("\nBT_rcv:[OKL1]; \r\n");
		m_log("%s\r\n", cmd);
//		L1_flag = 1;
    }
    else if(strncmp(cmd, "OKCS", 4) == 0)
    {
    	m_printf("\nBT_rcv:[OKCS]; \r\n");
    	m_log("\nBT_rcv:[OKCS]; \r\n");
    	rcv_okcs = 1;
    	module_id_rcvtime_update(MODULE_LOST_ID_BT, xTaskGetTickCount());
    	if(bt_moudle_curretn_error == 0)
    	{
    		bt_reset_lock = 0;
    	}
    }
  }
}

//连接认证状态机
void bt_link_state()
{
//	m_printf("\nlogining:%d!\r\n",logining);
	//持续检查配对记录和白名单的同步。spp断开连接时执行。
//	if(GetSboxStatus(SBOX_ST_BTCONNECT) == 0)//断开时；
	if((spp_connet_sta ==0)&&( is_carbt_connected == 0  ))
	{
		if(clear_this_mac == 1)
		{
			m_log("clear mac!\n");
			BT_UART_SEND("AT#PL\r\n", strlen("AT#PL\r\n"));
			clear_this_mac=2;
			m_printf("\n do once AT#PL!\r\n");
		}
	}

//	if(GetSboxStatus(SBOX_ST_BTCONNECT) == 0)//检查是否认证模式意外中断
	if((spp_connet_sta ==0)&&( is_carbt_connected == 0  ))
	{
//		if((authentication_mode == 1) && (is_carbt_connected == 1))
		if(logining >0)//还在连接认证中时spp中断判断为意外中断，将状态清零
		{
			m_log("abnormal exit authentication!\n");
			m_printf("\n spp disconnect,out of authentication_mode!\r\n");
			match_failed_cnt = 0 ;
			authentication_mode = 0;

			logining = 0;//logining结束前蓝牙中断认为logining结束。
			clear_this_mac = 1;//且将配对记录清除

			if(bt_timer_running == 1)
			{
				xTimerStop(  bt_connect_timer , 0);
			}
		}

	}

	//仅在spp已连接时执行认证操作；

	if(match_failed_cnt>3)//失败3次
	{
		m_log("authentication error!\n");
		if(bt_timer_running == 1)
		{
			xTimerStop(  bt_connect_timer , 0);
		}
		m_printf("\nmatch_failed_cnt>3!!authentication_mode end!!!!\r\n");
		match_failed_cnt = 0 ;
		authentication_mode = 0;//失败3次退出认证模式，3次以内尝试纠错
		//认证失败时断连和拉黑，并结束整个认证
//		addblack(btaddr);//拉黑
//		write_param();//更新到flash
		logining = 0;//拉黑后认为logining结束。
//		uint8_t response[6];
//		spp_protocol_send("AT#CD",5);//断连
		BT_UART_SEND("AT#CD\r\n", strlen("AT#CD\r\n"));//断连

		//拉黑同时将记录删除： (确认有必要清除，使下次能走黑名单流程)
		clear_this_mac = 1;

	}

	uint8_t response[6] = {0};//请求绑定码
	if(authentication_mode==0)return;

	if((is_unknow_device == 1) || (match_failed_cnt != 0))
	{
		if((req_code_send == 1)&&(spp_connet_sta ==1)) //等已经连接上再发请求
		{
			//进入认证模式后，spp连接后，发认证请求时认为开始logining
			if(authentication_mode == 1)
			{
				logining = 0x01;
				m_printf("\n!!!into logining[%d]!!!\r\n",logining);
			}

			m_log("send app code;\r\n");
			req_code_send = 0;
			response[0] = 0x40;//cmd
			response[1] = 0x01;//请求码
			m_printf("\nsend code --> APP!\r\n");
			MyDLCUihFrameCreate(response, 6, 10,1); //请求绑定码
			MyDLCUihFrameCreate(response, 6, 10,1); //请求绑定码
			if(is_unknow_device == 1)
			{
				is_unknow_device = 0;//未知设备时发送1次就清除标志位；
			}

			//发请求后重置计时等待：

			xTimerReset(bt_connect_timer, 0);
			login_bag_flag = 0;//计时开始时置0，计时结束时检查
			bt_timer_running = 1;
//			m_printf("\ntimer agin!\r\n");
		}

	}

	if(bt_timer_running == 0)//超时器运行状态监测
	{

	}
	else
	{

	}
}

//连接超时处理
void connect_overtime()
{
	if(update_flag == 1)
	{
		return;
	}
	if(app_test_mode_switch == 0)
	{
	//超时时如果没收到登录和配对则直接踢出
	if(login_bag_flag == 0)
	{
	BT_UART_SEND("AT#CD\r\n", strlen("AT#CD\r\n"));//断连
	clear_this_mac = 1;
		m_printf("\nUnknown device login overtime !!\r\n");
	}
	else
		{
		}
	}
	else if(app_test_mode_switch == 1)
	{
		if(gEnginnerModeFlag == 0)//超时时如果没有工程机接入则踢出
		{
//			BT_UART_SEND("AT#CD\r\n", strlen("AT#CD\r\n"));//断连
//			clear_this_mac = 1;
		}
	}
//	m_printf("\nnew device login overtime !!\r\n");
//	m_printf("\nmatch_failed_cnt[%d]!!\r\n",match_failed_cnt);
//	match_failed_cnt ++;//超时算一次认证失败
//	if(match_failed_cnt<4)
//	{
//		req_code_send = 1;//超时错误发送一次请求码
//	}



	bt_timer_running = 0;//标志计时 停
}

void bt_state_handle()
{
	if((!callstate) && (mcu_recv == 0) && (update_flag != 1))
	{
		if((spp_connet_sta == 0) && (cnt_cs0<3))//无连接时
		{
			BT_UART_SEND("AT#CS0\r\n", strlen("AT#CS0\r\n"));
			cnt_cs0++;
		}

		if(cnt_up0<3)
		{
			if(OB_state != 0)
			{
				m_printf("clear up2;\r\n");
				BT_UART_SEND("AT#UP0\r\n", strlen("AT#UP0\r\n"));//矫正UP2
				BT_UART_SEND("AT#UP3\r\n", strlen("AT#UP3\r\n"));//同时查询
					cnt_up0++;
			}
			else
			{
				//处理up1，仅处理上电后初始化那次
				if(up0_flag != 1)
				{
					m_printf("clear up1;\r\n");
					BT_UART_SEND("AT#UP0\r\n", strlen("AT#UP0\r\n"));
						cnt_up0++;
				}
			}
		}

//		if((L1_flag != 1) && (OB_state == 0) && (UP_state == 0) && (!callstate) && (cnt_L1<3))
//		{
//			m_printf("open BLE:\r\n");
//			BT_UART_SEND("AT#L1\r\n", strlen("AT#L1\r\n"));//打开BLE
//			cnt_L1++;
//		}

		//工程模式操作：
		if(gEnginnerModeFlag == 1)
		{
//			BT_UART_SEND("AT#UP3\r\n", strlen("AT#UP0\r\n"));
			BT_UART_SEND("AT#MM\r\n", strlen("AT#MM\r\n"));
//			if(into_up1_flag == 1)
//			{
//				into_up1_flag = 0;
//				BT_UART_SEND("AT#UP1\r\n", strlen("AT#UP1\r\n"));
//			}
		}

	}
}
//void Ble_update(void)
//{
//      int ret = 0;
//      UBaseType_t uxPriority;
//      g_callback = display;
//      memset(irqbuf,0,USB_RESPONSE_MAX_SIZE);
//
//
//    while (1)
//    {
//
//          if(xQueueReceive(BT_UPQUE, irqbuf, 1))
//          {
//
//              hid_response_msg_t *rsp = (hid_response_msg_t *)irqbuf;
//              if(rsp->report_id != HID_REPORTID_UPGRADE_RESPONSE)
//              {
//                  Debug_Printf(PRINT_LEVEL_LOG,"!!!!report_id != HID_REPORTID_UPGRADE_RESPONSE!!!!\n");
//		  memset(irqbuf, 0, INTR_LENGTH);
//		  do_exit = 1;
//              }
//
//              handle_data_rsp(rsp);
//
//              ret = UpgradeSMHandleMsg(rsp);
//
//              if(smGetState() == UPGRADE_STATE_READY)
//              {
//
//                  vTaskDelay(30);
//                  smStart();
//              }
//              if(smGetState() ==  UPGRADE_STATE_ERRORWARN_IND)
//              {
//                ret = UPGRADE_ERROR_DEVICE_ERROR_IND;
//              }
//
//              if(smGetState() == UPGRADE_STATE_TRANSFER_COMPLETE_IND)
//              {
//
//                  vTaskDelay(12000 / portTICK_PERIOD_MS);
//                  upgradeConnected = 0;
//                  smStart();
//              }
//
//              if(ret >= 0)
//              {
//                  ret = UPGRADE_SUCCESS;
//              }
//              else
//              {
//
//                  do_exit = 1;
//              }
//              memset(irqbuf, 0, INTR_LENGTH);
//        }
//
//        if(do_exit)
//        {
//          m_printf("do_exit");
//          update_flag = 0;
//          smEnd();
//          break;
//        }
//        vTaskDelay(20UL);
//    }
//}

/*****************************************************************************
 *Function   :       Ble_Task
 *Description:       蓝牙任务调度函数
 *****************************************************************************/
uint8_t temp_call_end_flag_cunt=0;
extern uint8_t wakeup_source_mask;
extern uint8_t isscmdataover();
void Ble_Task(void *pvParameters)//正式版为A8，A9。uart12
{


  /*初始化AT指令收发队列*/
  ble_cmd_queue_init();//Rtos资源申请不用放入ble.c
  ble_protocol_queue_init();//专用于接收APP端发送过来的数据
  ble_update_queue_init();
  /*初始化蓝牙占用的uart12*/
  ble_uart_init();//ble.c
  vTaskDelay(1000UL);
  if((wakeup_source_mask & BT_WAKEUP_EVENT)  ? 1 : 0)
  {
	  Debug_Printf(PRINT_LEVEL_LOG,"BT wake\n");
	  PowerCtrlX(BT_PWR_EN,OFF);
  }
  else
  {
	  PowerCtrlX(BT_PWR_EN,ON);
	  vTaskDelay(500UL);
	  PowerCtrlX(BT_PWR_EN,OFF);
  }
//  bt_power_init();
  BT_UART_SEND("AT#UP0\r\n", strlen("AT#UP0\r\n"));
 vTaskDelay(1000UL);
//  BT_UART_SEND("AT#L1\r\n", strlen("AT#L1\r\n"));//默认开启ble
  vTaskDelay(500UL);
  set_BT_name();
  //ble_print_flage = 1;  //APP联调的时候打开了，记得关闭
  Debug_Printf(PRINT_LEVEL_LOG,"BT_Task running. task name:%s\r\n",pcTaskGetName(NULL));

//  UpdateSboxStatus(SBOX_ST_BTMODULE, 1);

//  if((PamBuffer.Whitelist[0][0] == 0xff) &&(PamBuffer.Whitelist[1][0] == 0xff))
//  {
//  memset(PamBuffer.Whitelist,0,5*13);
//  }
//  if((PamBuffer.Blacklist[0][0] == 0xff) &&(PamBuffer.Blacklist[1][0] == 0xff))
//  {
//    memset(PamBuffer.Blacklist,0,2*13);
//  }
  //memcpy(PamBuffer.Carappaddr,"0092a5d46cca",12);//手动存车机mac到SBOX本地

//    memcpy(PamBuffer.Carappaddr,"2222d441dc06",12);//手动存车机mac到SBOX本地

  		bt_connect_timer = xTimerCreate("btconctTimer", pdMS_TO_TICKS(1*60*1000), pdFAIL, NULL, connect_overtime);
//  		bt_state_timer = xTimerCreate("bt_state_timer", pdMS_TO_TICKS(10*1000), pdTRUE, NULL, bt_state_handle);//10s周期
  		rcv_cmgs_timer = xTimerCreate("rcv_cmgs_timer", pdMS_TO_TICKS(5*1000), pdFAIL, NULL, rcv_cmgs_timeout);//5秒
//  		xTimerStart(bt_state_timer, 0);
  //		xTimerStart(bt_connect_timer, 0);

  BT_UART_SEND("AT#CS0\r\n",strlen("AT#CS0\r\n"));
  while (1) {
    if(update_flag == 1)
    {
    	update_flag_last = 1;
        Ble_update();
    }
    else
    {
//        spp_mux_test();
    	BT_status_handle();
//        ble_protocol_receive();
    	bt_link_state();//蓝牙连接状态机
    	vTaskDelay(3UL);
    }

//    if(call_end_flag == 1) //通话结束事件
//    {
//    	call_end_flag = 0;
//    	scm_databuffer_rst();
//    }

	if (update_flag_last == 1 && update_flag == 0)
	{
		update_flag_last = 0;
		bt_moudle_ota = 0;
		PamBuffer.Btvalid = 0x03;   //待打印结果
//        write_workflash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
        write_param();
	}
  }
}


void resend_hangup()
{
	at_chup();
	vTaskDelay(20UL);
	for(uint8_t i=0;i<255;i++)
	{
		if(1 == callstate)//未结束则发
		{
			at_chup();
			vTaskDelay(20UL);
		}
		else//结束就不再发了
		{
			m_printf("i=%d\r\n",i);
			break;
		}
	}
	m_printf("\n**AT+CHUP down**\r\n");
	m_log("\n**bt AT+CHUP down**\r\n");
}

void bt_dic_handle()
{
	if((!callstate) && (mcu_recv == 0) && (update_flag != 1))
	{
		if((spp_connet_sta == 0) && (rcv_okcs != 1))//未连接且未收过cs
		{
			BT_UART_SEND("AT#CS0\r\n", strlen("AT#CS0\r\n"));
			vTaskDelay(1000UL);
		}
	}

}
