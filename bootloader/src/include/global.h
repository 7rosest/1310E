#ifndef GLOBAL_H_
#define GLOBAL_H_

#include <FreeRTOS.h>
#include <stdio.h>
#include "stdbool.h"
#include <task.h>
#include <string.h>
#include "ringbuffer_ex.h"


#define DEBUG_UART (5U)
#define SCM_UART (0U)
#define BLUETOOTH_UART (2U)
#define GPS_UART (3U)

#define GPS_BUFFER_LEN  50
#define SCM_BUFFER_LEN   50
#define BT_BUFFER_LEN   50
#define MSD_BUFFER_LEN   50
#define S_MSG_BUFFER_LEN   70
#define SMS_BUFFER_LEN   100
#define MCU_MID_CFG 0x0100
#define MCU_MID_UDS 0x0200

#define ECU_NODE_ID_ONEBOX      0x48A   /* 100ms*/  //与集成制动控制器总成失去通讯
#define ECU_NODE_ID_ACU         0x021   /*  10ms*/  //与气囊控制器失去通讯
#define ECU_NODE_ID_ICC         0x509   /* 500ms*/  //与信息计算中心失去通讯
#define ECU_NODE_ID_TBOX        0x508   /*1000ms*/  //GPS

#define ECU_NODE_ID_MAX 4

#define S_VER     "JIETU V0.00"
#define H_VER     "X23013 S0.5"
#define ECU_SVER  "00.00.01"
#define ECU_HVER  "0.0.1"
#define BOOT_VER  "00.00.01"
#define DBC_VER   "CANFD_V1.2.1_20240831.dbc"
#define CANCNTTEST

extern bool muxorcar_select;

extern void dbg_uart_printf(void *fmt, ...);
extern void m_log(void *fmt, ...);
extern void ShellPrintf (uint8_t cmdSource,uint32_t instance,const char *buf, int len);
extern void sys_msleep(uint32_t ms);
/* printf task level */
enum
{
    PRINT_LEVEL_NON = 0,
    PRINT_LEVEL_LOG,
    PRINT_LEVEL_DEBUG
};
#define CONFIG_PRINT_LEVEL PRINT_LEVEL_LOG
#define m_printf dbg_uart_printf
//#define Debug_Printf(level, x...)    do { if ((level) <= CONFIG_PRINT_LEVEL) {m_printf(x);m_log(x);} } while (0)
#define Debug_Printf(level, x...)    do { if ((level) <= CONFIG_PRINT_LEVEL) {m_printf(x);} } while (0)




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
extern void hse_init();
extern void hse_demo();
extern void HseRand();

typedef enum
{
    CALL = 0,
    ANSWER,
    HUNG, 
    SMS,
    ECALL,
	REVICE_SMS,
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
    SOS_1_PRESS = 0,
    SOS_2_PRESS,
    SOS_1_2_PRESS
}SOS_STATUS;

typedef enum
{
    BAK_NORMAL = 0,
    BAK_SHORT,//暂不支持
    BAK_OPEN
}BAT_STATUS;


typedef struct
{
    uint32_t latitude;
    uint32_t longitude;
    uint32_t altitude;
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
}Config_Query_t;

typedef struct
{
	uint32_t Speed;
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
	int      TimeStamp;
	int      PositionLatitude;
	int      PositionLongitude;
	uint8_t  VehicleDirection;
	uint8_t  ImpactPosition;
	uint8_t  GpsValid;
	uint32_t VehicleSpeed;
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

/* warning type */
/* use by msd  */
enum
{
    WARNING_DEFAULT = 0,     
    WARNING_CO2WARNFORTELM,   //二氧化碳浓度报警  1
    WARNING_HVBATTLIMNINDCN,  //高压电池热失控    2
    WARNING_TRAILING,         //拖车报警          3
    WARNING_BESTOLEN,         //防盗报警          4
    WARNING_AUTOCALL,         //自动CALL          5
    WARNING_MANUAL,           //手动CALL          6
    
    OK_MSDISRECV,            //八秒内收到MSD       7
    ERROR_MSDNOTRECV ,      //八秒内未收到MSD     8
      
    CLEAR_ARR,              //清空数组            9
};

typedef struct 
{
    uint8_t type;
    uint8_t phone[20];
    uint8_t time[16];
    uint8_t pack_num;
    uint8_t data[300];
}BT_MAIL;

typedef struct 
{
    STCM_MSD_Info_Reeq  msd;
    uint8_t             wraning_info_Req;
}MsdEvent_Warning;

typedef struct CONFIG_MANAGE
{
    uint8_t msd_total;       //全年短信总数
    uint8_t msd_leave;       //剩余短信数阈值
    uint8_t platform_state;  //平台注册状态
}CONFIG_MANAGE_t;
typedef struct
{
  unsigned int Co2WarnForTelm_CNT;
  unsigned int HvBattLimnIndcn_CNT;
  unsigned int Trailing_CNT;     
  unsigned int Stolen_CNT;    
  unsigned int AUTOCALL_CNT;
  unsigned int MANUAL_CNT;

  char uicc_num[20];
} ECALL_INFO_T;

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
	SBOX_ST_MAX,
}SBOX_ST;

typedef struct {
  uint32_t reflash; /*workflash check*/
  uint32_t StayInBoot;
  uint32_t invaliddata;
  uint32_t endflash; /*workflash check*/
} Boot_Info;
#endif /* GLOBAL_H_ */
