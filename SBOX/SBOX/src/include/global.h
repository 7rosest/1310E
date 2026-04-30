#ifndef GLOBAL_H_
#define GLOBAL_H_

#include <FreeRTOS.h>
#include <stdio.h>
#include "stdbool.h"
#include <task.h>
#include <string.h>
#include "ringbuffer_ex.h"
#include "Lpuart_Uart_Ip_Types.h"
#include "queue.h"
#include "semphr.h"


#define MINOR_VER "V20260417_1"

// #define BOOT_MAJOR_VER "BOOT V0.00"
// #define BOOT_MINOR_VER "V20250430_4"

#define DEBUG_UART (5U)
#define SCM_UART (0U)
#define BLUETOOTH_UART (1U)
#define GPS_UART (3U)

#define GPS_BUFFER_LEN  50
#define SCM_BUFFER_LEN   50
#define BT_BUFFER_LEN   256
#define MSD_BUFFER_LEN   350
#define S_MSG_BUFFER_LEN   350
#define SMS_BUFFER_LEN   350
#define MCU_MID_CFG 0x0100
#define MCU_MID_UDS 0x0200

#define ECU_NODE_ID_ONEBOX      0x48A   /* 100ms*/  //与集成制动控制器总成失去通讯
#define ECU_NODE_ID_ACU         0x021   /*  10ms*/  //与气囊控制器失去通讯
#define ECU_NODE_ID_ICC         0x509   /* 500ms*/  //与信息计算中心失去通讯
#define ECU_NODE_ID_TBOX        0x508   /*1000ms*/  //GPS

#define UDSAPPBUFSIZ  4096

#define ECALL_CRASH     0x01
#define ECALL_SOS_KEY   0x02

typedef enum
{
    ECU_NODE_ID_ONEBOX1 = 0,
    ECU_NODE_ID_ACU1 = 1,
    ECU_NODE_ID_ICC1 = 2,
    ECU_NODE_ID_TBOX1 = 3,
} ECU_NODE_ID_INDEX;

#define ECU_NODE_ID_MAX 4

typedef enum
{
	MODULE_LOST_ID_BT = 0,
	MODULE_LOST_ID_TT,
//	MODULE_LOST_ID_GPS,
	MODULE_LOST_ID_MAX,
} MODULE_ID_INDEX;
typedef struct
{
    unsigned id;
    unsigned istmo; //0:init,1:normal,2:timeout
    unsigned tmotime;
    uint64_t rcvtime;
    int fltcnt;
} module_lose_t;

#define S_VER     "JIETU V0.00"
#define H_VER     "X23013 S1.2"
#define ECU_SVER  "00.00.07"
#define ECU_HVER  "0.0.2"
#define BOOT_VER  "00.00.07"
#define DBC_VER   "CANFD_V1.2.1_20240831.dbc"
#define CANCNTTEST

extern bool muxorcar_select;

extern void dbg_uart_printf(void *fmt, ...);
extern void ble_uart_printf(void *fmt, ...);
extern void m_log(void *fmt, ...);
extern void ShellPrintf (uint8_t cmdSource,uint32_t instance,const char *buf, int len);
extern void cm_backtrace_printf(void *fmt, ...);
extern void sys_msleep(uint32_t ms);
extern bool gEnginnerModeFlag;
extern uint8_t sbox_cmgs_state;
/* printf task level */
enum
{
    PRINT_LEVEL_NON = 0,
    PRINT_LEVEL_LOG,
    PRINT_LEVEL_DEBUG
};
#define CONFIG_PRINT_LEVEL PRINT_LEVEL_LOG
#define m_printf   dbg_uart_printf
#define ble_printf ble_uart_printf
//#define Debug_Printf(level, x...)    do { if ((level) <= CONFIG_PRINT_LEVEL) {m_printf(x);m_log(x);} } while (0)
#define Debug_Printf(level, x...)             \
	do {                                      \
		if ((level) <= CONFIG_PRINT_LEVEL) {  \
			if(gEnginnerModeFlag == 0) {      \
				m_printf(x);}                 \
			else {ble_printf(x);}             \
		}                                     \
	} while (0)


typedef struct uds_pack
{
    int uds_recv_len;
    uint32_t docan_msgId;
    uint8_t* docan_data;//指针
}__attribute__((packed, aligned(1)))uds_pack_t;


extern int spiflash_disk_read(unsigned char*buff, uint32_t sector, unsigned int count);
extern int spiflash_disk_write(const unsigned char*buff, uint32_t sector, unsigned int count);

extern int InitQueue(void);
void InitSemaphore(void);
extern void set_XTAL_32k(void);
extern void InitHSM(void);
extern void board_basic_init(void);

extern void Shell_Task(void* pvParameters);
extern void Ble_Task(void* pvParameters);
extern void GNSS_Task(void* pvParameters);
extern void SCM300B_Task(void* pvParameters);
extern void PM_Task(void* pvParameters);
extern void CANFD_Task(void* pvParameters);
extern void CAN_NM_task(void* pvParameters);
extern void ECALL_Task(void* pvParameters);
extern void UDS_Task(void* pvParameters);
extern void sms_reg_Task(void* pvParameters);

extern void can_busoff(void* pvParameters);
extern xSemaphoreHandle NOT_VIN_SLEEP_SEM;
extern xQueueHandle que_dbc_to_ecall, que_ecall_to_dbc, can_que_to_uds, que_to_SCM,can_que_to_dbc, can_que_to_bus, que_to_ECALL, uds_que_data;


typedef enum
{
    CALL = 0,     //HFP
    ANSWER,       //HFP
    HUNG,         //HFP
    SMS,          //HFP
    ECALL,        //HFP自动ECALL
	MANUALECACLL, //SPP手动ECALL，SOS按键触发
	AUTOECALL,    //SPP自动ECALL，TCAN触发
	REVICE_SMS,   //HFP
    AT_BT_MSG_MAX,
} AT_BT_MSG;
typedef enum
{
    NORAML_SMS = 0,
    BIG_SMS,
    BIG_SMS_MSG_MAX,
} SMS_TYPE;
typedef struct {
    
    uint8_t type;
    uint8_t len;
    uint8_t data[10];
} msg_heard;

typedef struct {
    
    SMS_TYPE type;
    uint8_t phnoe_number[20];
    uint8_t time[20];
    uint8_t data[100];
} SMS_HEARD;
typedef enum
{
    GNSS_ANT_STATUS_OK = 0,
    GNSS_ANT_STATUS_SHORT,
    GNSS_ANT_STATUS_OPEN,
    GNSS_ANT_STATUS_UNKNOW
}GNSS_ANT_STATUS;

typedef enum
{
    TT_ANT_STATUS_SHORT = 0,
    TT_ANT_STATUS_OPEN,
    TT_ANT_STATUS_OK,
    TT_ANT_STATUS_UNKNOW
}TT_ANT_STATUS;

typedef enum
{
    MIC_STATUS_ERROR = 0,
    MIC_STATUS_OK
}MIC_STATUS;

typedef enum
{
    VIN_STATUS_ERROR = 0,
    VIN_STATUS_OK
}VIN_STATUS;

typedef enum
{
    VIN_POWER_STATUS_NORMAL = 0,
	VIN_POWER_STATUS_HIGH_LV1,
	VIN_POWER_STATUS_HIGH_LV2,
	VIN_POWER_STATUS_LOW_LV1,
	VIN_POWER_STATUS_LV2
}VIN_POWER_STATUS;

typedef enum
{
    SOS_1_PRESS = 0,
    SOS_2_PRESS,
    SOS_1_2_PRESS
}SOS_STATUS;

typedef enum
{
    BAK_NORMAL = 0,
    BAK_SHORT,
    BAK_OPEN
}BAT_STATUS;


typedef struct
{
    uint32_t latitude;                        //纬度
    uint32_t longitude;
    float    altitude;
    uint32_t ldtTYear;
    uint32_t ldtTMonth;
    uint32_t ldtTDay;
    uint32_t ldtTHour;
    uint32_t ldtTMinute;
    uint32_t ldtTSencond;
    bool     posCanBeTrusted;                 //定位是否有效
//    bool     carLocatorStatUploadEn;
    bool     marsCoordinates;                 //坐标系（大地&火星）
}Postion_Info_t;

typedef struct
{
    uint32_t latitude;
    uint32_t longitude; 
    uint32_t altitude;
    uint32_t vehicleType;
    uint32_t fuelType;
    uint32_t direction;
    uint32_t numberOfPassengers;
    uint32_t Rec_latitude;
    uint32_t Rec_longitude;
    uint32_t Rec_altitude;
    uint32_t speed;
    char     vin[17];
    bool     Rec_posCanBeTrusted;
    bool     Rec_carLocatorStatUploadEn;
    bool     Rec_marsCoordinates;
    bool     speedValidity;
    bool     automaticActivation;
    bool     testCall;
    bool     posCanBeTrusted;
    bool     carLocatorStatUploadEn;
    bool     marsCoordinates;
}STCM_MSD_Info_Reeq;

typedef struct
{
    uint8_t  CarModSts1;
    uint8_t  CarModSubtypWdCarModSubtyp;
    uint8_t  EgyLvlElecMai;
    uint8_t  EgyLvlElecSubtyp;
    uint8_t  FltEgyCnsWdSts;
    uint8_t  PwrLvlElecMai;
    uint8_t  PwrLvlElecSubtyp;
    uint8_t  UsgModSts;
    uint8_t  DoorDrvrSts;
    bool     KeyScanActv;
}VehMod_State_t;

typedef struct
{
    uint32_t  MsgTotal;                 //当前短信总条数
    uint32_t  MSDTotal;                 //MSD短信阈值
    uint32_t  CallTimeThreshold;        //通话总时长阈值
    uint32_t  TodayCallTimeThreshold;   //当日通话时长阈值
    uint32_t  CurretnCallTime;          //当前通话总时长
    uint32_t  CurretnMsgThreshold;      //当前短信总条数
    uint32_t  MsgTotalThreshold;        //短信总条数阈值
    uint32_t  MsdThreshold;             //MSD短信阈值
    uint32_t  CurrenMsdCnt;             //当前MSD短条数
    uint32_t  CustomMsgThreshold;       //客户短信阈值
    uint32_t  CurrentCustomMsgCnt;      //当前客户短信条数
}Msg_Config_t;

typedef struct
{
	uint8_t ActiveType;
	uint8_t TspACtiveFlag;
	uint8_t SimACtiveFlag;
}Active_Type_t;

typedef struct
{
	uint8_t BtMacReq;
	uint8_t VinAndIccid;
	uint8_t PlatformNumValid;
	uint8_t PlatformNum[20];
	uint8_t MacFlag;
	uint8_t IccMac[6];
}Config_Query_t;

typedef struct
{
	float Speed;
	uint32_t SpeedValid;
}Vehicle_Speed_t;

typedef struct
{
	uint8_t  MsdValid;
	uint8_t  EcallnumValid;
	uint8_t  MsdVersion;
	uint8_t  MessageID;
	uint8_t  AutomaticActivation;
	uint8_t  TestCall;
	uint8_t  PositionCanBeTrustd;
	uint32_t TimeStamp;
	uint32_t PositionLatitude;
	uint32_t PositionLongitude;
	uint8_t  VehicleDirection;
	uint8_t  ImpactPosition;
	uint8_t  GpsValid;
	uint16_t VehicleSpeed;
	uint8_t  VehicleCrashed;
	uint8_t  EcallPhone[11];
}Msd_Info_t;

typedef struct
{
	uint8_t EcallDefaultNumValid;
	uint8_t EcallDefaultNum[11];
}Ecall_Default_t;

typedef struct
{
	uint8_t SimNumValid;
	uint8_t SimNum[11];
}Sim_Number_t;

typedef struct 
{
    Postion_Info_t        Postion;
    uint8_t               BtConnect;
    Msg_Config_t          MsgConfig;
    Active_Type_t         ActiveStatus;
    Config_Query_t        ConfigQuery;
    uint8_t               PRNDGearAct;
    Vehicle_Speed_t       VehicleSpeed;
    uint8_t               CrashOutputSts;
    Msd_Info_t            MsdInfo;
    Ecall_Default_t       EcallDefaultInfo;
    Sim_Number_t          SimInfo;

    VehMod_State_t        actv;
    char                 vin_info_Req[17];
    char                 bluetooth_key[16];
    int                  sms_margin_status;
    //uint32_t            wraning_info_Req;
}DBC_DATA;

typedef struct UDS_DATA_T
{
  uint8_t data[128];
  uint16_t len;
}UDS_DATA_T;

typedef enum
{
    uds_cansig_Off = 0,
    uds_cansig_Acc,
    uds_cansig_Run_on,
    uds_cansig_Crank_Pending,
    uds_cansig_Crank,
    uds_cansig_Crank_Off,
}BDC_CAPE_1;

typedef enum UDS_ERROR_CODE
{
    UDS_INVALID_PARA = (MCU_MID_UDS << 16) | 0x01,
    UDS_STATUS_INVALID,
    UDS_PARA_OVERFLOW,
    UDS_CHECK_TABLE_FAILED,
} UDS_ERROR_CODE;

typedef enum
{
	SBOX_ST_GPSANT = 0,        //ok
	SBOX_ST_SIM,               //SIM卡检测
	SBOX_ST_BTMODULE,
	SBOX_ST_TTMODULE,
	SBOX_ST_GPSMODULE,
	SBOX_ST_TTANT,             //ok
	SBOX_ST_BAT,               //电池状态  ok
	SBOX_ST_VIN,               //主电状态  ok
	SBOX_ST_SIMACTION,         //SIM卡激活
	SBOX_ST_TSPACTION,
	SBOX_ST_TTNETWORK,         //卫星网络状态  ok
	SBOX_ST_TTSIGNAL,          //卫星信号强度  ok
	SBOX_ST_BATTEMP,           //电池温度      ok
	SBOX_ST_BTCONNECT,         //蓝牙连接状态  ok
	SBOX_ST_TTREGTIME,         //天通本次注网时长  ok 2分钟未注册，则失败
	SBOX_ST_RUNTIME,           //ok
	SBOX_ST_WORK,              //SBOX工作状态 ok 2分钟未注册，则失败
	SBOX_ST_ECALL,             //ECALL状态
	SBOX_ST_MAX,
}SBOX_ST;

typedef enum
{
    NOT_UPGRADE = 0,        //未升级
    Unknown_reason = 1,    //未知原因中断升级
    Pack_Appcheckerror,     //APP包校验失败
	Pack_Bootcheckerror,    //BOOT包校验失败
	Pack_Btcheckerror,      //BT包校验失败
	Pack_Scmcheckerror,      //TT包校验失败
    APPdownload_fail,       //app文件下载失败
    Driverdownload_fail,    //boot文件下载失败
    btdownload_fail,        //蓝牙文件下载失败
	scmdownload_fail,        //天通文件下载失败
	writeapp_destroy,        //写入app被破坏
	Pack_Appconsistent,      //APP包相同
	Pack_Bootconsistent,     //BOOT包相同
	Pack_Btconsistent,       //BT包相同
	Pack_Scmconsistent,      //SCM包相同
}Upgrade_Fail_Event;

typedef struct {
  uint32_t reflash; /*workflash check*/
  uint32_t StayInBoot;
  uint32_t invaliddata;
  uint32_t endflash; /*workflash check*/
} Boot_Info;

typedef enum
{
	ECALL_ST_INIT = 0,     //初始态

	ECALL_ST_BTDISCONNECT, //蓝牙未连接
	ECALL_ST_BTCONNECTING, //蓝牙连接中
    ECALL_ST_BTCONNECT,    //蓝牙连接

	ECALL_ST_NOTREGISTER,  //未注网
	ECALL_ST_CFUN1,        //开始注网
	ECALL_ST_REGISTERING,  //注网中
	ECALL_ST_REGISTER,     //已注网
	ECALL_ST_REGISTERFAIL, //注网失败

	ECALL_ST_MSD_SEND,     //发送MSD
	ECALL_ST_MSD_RECV,     //等待MSD状态返回
	ECALL_ST_CALL,         //拨打ECALL
	ECALL_ST_FAILD,        //ECALL 异常(未配置紧急救援电话号码)
	ECALL_ST_OK,           //ECALL OK

	/*20260112 新增*/
	ECALL_ST_CALLEND,         //CALL 正常结束(接听且挂断)

	ECALL_ST_CHECKMSD,        //检测MSD是否正常发送
	ECALL_ST_MSD_SEND_RETRY,  //重试MSD
	ECALL_ST_MSD_RECV_RETRY,  //重试MSD

	ECALL_ST_END,             //ECALL正常结束
} AUTO_ECALL_STATE_t;   //触发自动ecall流程状态跳转

typedef enum
{
	ECALL_ST_INTI0 = 0,     //初始态
	ECALL_ST_DIALING,       //拨号中
	ECALL_ST_RING,          //响铃
	ECALL_ST_LINE,          //通话中
	ECALL_ST_HANGUP,        //挂断
	ECALL_ST_NOSIGN,        //无信号
	ECALL_ST_NOREG,         //未注网
}ECALL_STATE_t;

typedef enum
{
	CALL_ST_INIT = 1,        //初始态
	CALL_ST_ORIG = 2,        //拨号中
	CALL_ST_VOICEFORMAT = 3, //振铃中
	CALL_ST_CONN = 0,        //通话中
	CALL_ST_CEND = 6,        //呼叫挂断
} CALL_STATE_t;

typedef enum
{
	MSD_ST_INIT = 0,
	MSD_ST_OK,             //发送成功
//	MSD_ST_ERROR,          //发送失败
	MSD_ST_NOSIGN,         //无信号
	MSD_ST_NOREG,          //未注网
	MSD_ST_NOMESSAGE,      //短信不足
}MSD_STATE_t;

typedef enum
{
	TT_MOUDLE_ST_INIT = 0,       //天通模组初始态
	TT_MOUDLE_ST_INITING,        //天通模组初始化中
	TT_MOUDLE_ST_OK,             //天通模组初始化完--包含建链成功
	TT_MOUDLE_ST_RESTING,        //天通模组复位中
	TT_MOUDLE_ST_OK_CFUN,        //天通模组初始化完，且已发送CFUN=1
}TT_MOUDLE_STATE_t;

/*
 * nm kl15
 */
enum
{
    INIT = 0,
    NOT_ON,
    ACTIVE_ON,
};

/*
 * ig kl15 check from adc
 */
enum
{
	IG_KL15_OFF = 0,
	IG_KL15_ON,
};

enum
{
	G_ECALL_END = 0,
	G_ECALL_START,
};

/*
 * ecall 判断车机连接状态
 */
enum
{
	ICC_ACTIVE = 0,
	ICC_LOST = 1
};

#endif /* GLOBAL_H_ */
