#ifndef __AT_XXX__
#define __AT_XXX__
#include "global.h"


#define test
#ifdef test
//#define log(format,...) printf(""format"\n",##__VA_ARGS__) 
#define DEBUG(format,...) printf(""format"\n",  ##__VA_ARGS__)  
#define log_ex(format,...) printf("File: %s\r\nFun: %s\r\nLine: %05d\r\n"format"\n", __FILE__, __func__, __LINE__, ##__VA_ARGS__)  
#define log(message)   printf("******%s***** \n %s \n",__func__,message)
#else
#define log(message)
#endif




#define AT_CMD_SIZE_MAX 20
#define AT_TIMEOUT1                     3000 
#define log_error printf

//    


typedef enum
{
  CREAT_MSD_FROM_TCAM = 0,
  CREAT_SMSD_FROM_TCAM_GPS,
  CREAT_SMSD_FROM_SCAM_GPS,
  CREAT_SMSD_FROM_OLED_TCAM_GPS, 
  ECALL_STATUS_MAX,
} MSD_FROM;



//typedef struct
//{
//  MSD_FROM msd_from;  //msd????????????????4?????????
//  unsigned int status;    //??????????MSD????????  0-¦Ä???????MSD  1-???????MSD  2-???¦Ä????? 3-???¦ÄPDU??? 4-????
//  char   str[400];        //????????????
//} ECALL_INFO_T;



typedef enum
{
  ATE = 0,
  ATI,
  ATD,
  ATA,
  ATH,
  AT_CFUN,
  AT_CMGS,
  CMT,
  AT_CREG,
  AT_DSCI,
  AT_DCPI,
  AT_CPMODE,
  AT_ARFCN,
  AT_TTLOG,   //???????LOG
  AT_CSQ,   //????????
  AT_COPS,
  AT_DCID,   //???¦·?UUDI?
  AT_CMGF, //???¡Â???SMS??
  AT_DUSIMR,//???sim????
  AT_CIMI,
  AT_CPST,
  AT_POS,
  AT_HVER,
  AT_CGSN,
  AT_CGMR,
  AT_CMD_ID_MAX,
} AT_CMD_ID;
typedef void (*RSP_FN)(const char *str, AT_CMD_ID cmd_id);
typedef void (*RST_FN)(const char *str, AT_CMD_ID cmd_id);

//typedef void (*RSP_FN)(const uint8_t *str, AT_CMD_ID cmd_id);

//#define NULL 0
typedef enum
{
  AT_NOR_PRI = 0,
  AT_HIGH_PRI,
} AT_PRIORITY;

typedef enum
{
  RST_OK = 0,
  RST_CMS_ERR,
  RST_CME_ERR,
  RST_ERR,
  RST_CALL_ERR,
  RST_MAX,
} AT_CMD_RET;
typedef struct
{
  unsigned int op_rat;
  unsigned int op_mode;
  unsigned int op_num;      //oper number
  unsigned int sim_status;    // 0: sim inserted; 1: sim not inserted
  unsigned int cfun;
  unsigned int gnss_use;
  unsigned int at_lock;      // 1: locked, can't send at cmd; 0: unlocked, can send at cmd;
  unsigned int sig_level;  //ÐÅºÅÇ¿¶È
  unsigned char is_ready_sleep;
  unsigned char at_timeout;
  unsigned int lac;
  unsigned int  sms_len;
  unsigned int  send_sms_cnt;
  unsigned int cellid;
  char uicc_num[30];
  char imsi_num[30];
  char send_phone_num[20];
  char revice_phone_num[20];
  char  sms[300];
  char iccid_num[20];
  char op_name[64];
  char version[64];
  char imei[64];
  char imsi[64];
  char telno[64];
  char version_of_scm[50];
} AT_INFO_T;


typedef struct {
  uint8_t alarm_type;
  uint8_t vehicle_attribute;
  uint8_t vehicle_identification[17];
  uint32_t longitude;
  uint32_t latitude;
  uint16_t altitude;
  uint8_t optional;
  uint16_t vehicle_direction;
  uint16_t vehicle_speed;
  uint32_t speed_factor;
  uint8_t passenger_count;
  uint8_t vehicle_history[22];   //k1 + k2
} MSD;

typedef struct {
  uint8_t package_type;
  uint8_t remaining_length;
  // uint32_t message_id;
  uint32_t time;
  uint16_t longitude;
  uint16_t latitude;
  // uint8_t payload_format;
  // uint8_t target_id_field;
  uint8_t payload_type;
  uint8_t payload_content[500];
} short_msg;



typedef struct
{
  AT_CMD_ID id;
  unsigned int len;
  char str[AT_CMD_SIZE_MAX];
} AT_CMD_T;


typedef struct
{
  AT_CMD_ID id;
  char *name;
} AT_CMD_SEND;


typedef struct
{
  AT_CMD_ID id;
  uint8_t *name;
  uint8_t *rsp_str;
  uint32_t timeout;        //recv rsp timeout
  RSP_FN rsp_fn;
} AT_CMD_RSP;

typedef struct
{
  AT_CMD_RET id;
  char *rst_str;
  RST_FN rst_fn;
} AT_CMD_RST;

void at_ath(AT_CMD_T *at);
void at_ata(AT_CMD_T *at);
void at_cmgs(AT_CMD_T *at, uint8_t *op,uint32_t len);
void at_atd(AT_CMD_T *at, uint8_t *op);
void at_cfun(AT_CMD_T *at, uint32_t *op);

void  auto_at_check();
void at_date_handle();
void  printf_at_info();
void at_handler_from_port(unsigned char *buf, unsigned int len);
void at_send_enable(const AT_CMD_T *at, AT_PRIORITY prior);


#endif
















//extern void arrayToHexString(uint8_t *a,  uint8_t *b,int len);
//extern void at_set_cfun(uint32_t enable);
//extern void at_call_phone(uint8_t* enable);
//extern void at_close_phone();
//extern void at_ans_phone();
//extern void at_send_sms(uint8_t* enable,uint32_t len);
//extern void creat_sms_pdu(uint8_t* pdu,uint8_t* sms_msg,char *phone_number);
//extern void creat_msd(uint8_t* str,uint8_t* type);
//extern void creat_short_msg(uint8_t* msd_string,uint32_t msd_len ,uint8_t* shortmsg,uint8_t type);
//extern void scm_status_machine();
//extern void  ans_phone_test(char* number);
//extern void queue_init();
//extern  void creat_simple_msd(uint8_t* msd_string,uint8_t type);


