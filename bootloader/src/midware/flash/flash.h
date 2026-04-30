#ifndef FLASH_MW_H_
#define FLASH_MW_H_

#include <stdlib.h>
#include "global.h"

#define WHITELISTNUM 5 //白名单数量
#define BLACKLISTNUM 2 //黑名单数量
#define IMAGE_CODE 0x00500000

#define SPIFLASH_SECTOR_SIZE 4096
#define SPIFLASH_SECTOR_NUM  8192
//***********************************fat区设置 8M**************************************************************//
#define FAT_FLASH_BASE        (0*SPIFLASH_SECTOR_SIZE)
#define FAT_FLASH_LEN         (2048*SPIFLASH_SECTOR_SIZE)
//***********************************reserve区 4k**************************************************************//
#define RESERVE_FLASH_BASE        (2048*SPIFLASH_SECTOR_SIZE)
#define RESERVE_FLASH_LEN         (1*SPIFLASH_SECTOR_SIZE)
//***********************************参数区设置 4K**************************************************************//
#define PARAM_FLASH_BASE        0x10010000//0x1001E000        //(2049*SPIFLASH_SECTOR_SIZE) 改为内部flash区域
#define PARAM_FLASH_LEN         2048              //(1*SPIFLASH_SECTOR_SIZE)
//***********************************codedata区设置 1M**************************************************************//
#define CODE_FLASH_BASE        (2050*SPIFLASH_SECTOR_SIZE)
#define CODE_FLASH_LEN         (256*SPIFLASH_SECTOR_SIZE)
//***********************************BTdata区设置 3M**************************************************************//
#define BT_FLASH_BASE        (2306*SPIFLASH_SECTOR_SIZE)
#define BT_FLASH_LEN         (766*SPIFLASH_SECTOR_SIZE)
//***********************************SCMdata区设置  20M**************************************************************//

/*暂时用给 UDS*/

/*add by kcy,20240628 uds dtc and uds did r/w*/
#define UDS_DTC_FLASH_BASE          0x10012000    //0x1001C000    //(3072*SPIFLASH_SECTOR_SIZE) 改为内部flash区域
#define UDS_DTC_FLASH_LEN           1024          //(1024)

#define UDS_CFG_FLASH_BASE          0x10014000    //0x1001A000    //(3073*SPIFLASH_SECTOR_SIZE) 改为内部flash区域
#define UDS_CFG_FLASH_LEN           1024          //(1024)

#define BOOT_FLASH_BASE        (3076*SPIFLASH_SECTOR_SIZE)
#define BOOT_FLASH_LEN         (256*SPIFLASH_SECTOR_SIZE)

#define BACKUP_FLASH_BASE        (3332*SPIFLASH_SECTOR_SIZE)
#define BACKUP_FLASH_LEN         (256*SPIFLASH_SECTOR_SIZE)

//#define SCM_FLASH_BASE        (3072*SPIFLASH_SECTOR_SIZE)
//#define SCM_FLASH_LEN         (5120*SPIFLASH_SECTOR_SIZE)

//uint32_t BootMode = PamBuffer[0] :0xAA55AA XX  升级标识   XX： 00不升级；01升级


typedef struct {
    uint32_t bootparam;
    uint32_t rebootcount; 
    uint32_t systick_s;
    uint32_t uds_update_add;
    uint32_t uds_update_size;
    uint16_t uds_update_crc;
    uint8_t  g_TxFlag;
    uint32_t ble_update_size;
} Sys_Info;

typedef struct {
    char vin[17];
    uint32_t num_message; 
    uint32_t val_message; 
} Con_Info;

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
    bool     posCanBeTrusted;
    bool     carLocatorStatUploadEn;
    bool     marsCoordinates;
}Postion_Info;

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
}VehMod_State;

typedef struct
{
    uint8_t  PlatformRegist;//
    uint8_t  BTBinding;
    uint8_t  BleBinding;
}Module_State;

typedef struct
{
    uint32_t year;
    uint32_t mon;
    uint32_t day;//上次检测电池健康度的时间
    uint8_t ri[10];
    uint8_t cnt;
}BAT_HEALTH_RI;
typedef struct
{
  uint8_t sms_date[3][350];
  unsigned long sms_cnt;
}SMS_State;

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
}MSG_STATE;

typedef struct
{
  uint32_t longitude;
  uint32_t latitude;
  uint16_t altitude;
  uint8_t optional;
}MSD_CODE;
typedef struct {
  uint32_t reflash; /*workflash check*/
  Sys_Info sys_param;
  Con_Info config_param; 
  Postion_Info postion_param;
  VehMod_State vehmod_param;
  Module_State module_param;
  BAT_HEALTH_RI bat_param;
  SMS_State    sms_state;
  MSD_CODE     msd_n1;
  MSD_CODE     msd_n2;
  MSG_STATE    msg_state;
  uint8_t SinReg;
  uint8_t TspReg;
  uint8_t BootValid;
  uint8_t Appvalid;
  uint8_t BackUpValid;
  int MsdCnt;
  int MessageCnt;
  int BootFileSize;
  int AppFileSize;
  int BtFileSize;
  uint8_t BootLastHash256[32];
  uint8_t BootHash256[32];
  uint8_t AppLastHash256[32];
  uint8_t AppHash256[32];
  uint8_t Carappaddr[12]; //车机地址，1个
  uint8_t Whitelist[WHITELISTNUM][13]; //手机APP设备白名单，暂定5个
  uint8_t Blacklist[BLACKLISTNUM][13]; //手机APP设备黑名单，暂定2个
  uint32_t endflash; /*workflash check*/
} Param_Info;

extern void InitParamBuf(void);
extern int isFlashBlockStartAddr(unsigned int SectorAddr);
extern int Flash_WriteBufferDirect(unsigned char *pBuffer, unsigned int WriteAddr, unsigned int WriteNum);
extern int Flash_SE(unsigned int SectorAddr);
extern int Flash_Write(unsigned char *pBuffer, unsigned int WriteAddr, unsigned int WriteNum);
int FLASH_READ(unsigned int addr, unsigned int len, unsigned char* rx_buf);
extern Param_Info PamBuffer;
int write_updateflash(uint8_t *pBuffer, unsigned int addr, unsigned int size);
int read_updateflash(uint8_t* pBuffer, unsigned int addr, unsigned int size);

#endif /* FLASH_MW_H_ */
