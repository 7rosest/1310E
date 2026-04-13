#ifndef __PDULIB_H_
#define __PDULIB_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define LOG_D     // printf
#define LOG_E     // printf
#define LOG_HEX(name, width, buf, size)  
#define RT_NULL NULL
#define rt_calloc(x,y)  pvPortMalloc(x*y)
#define rt_malloc(x)  pvPortMalloc(x)
#define RT_EOK  1
#define RT_ENOMEM 1
#define rt_err_t unsigned long
#define  RT_EINVAL 1  //rt_free
#define  rt_free   vPortFree
/**
 * 鐭俊鎭腑蹇�
 */
typedef struct
{
    uint8_t len;                 //A锛氬湴鍧�闀垮害锛�2浣嶅崄鍏繘鍒舵暟(1瀛楄妭)銆�
    uint8_t type;                //B锛氬彿鐮佺被鍨嬶紝2浣嶅崄鍏繘鍒舵暟銆�
    char* number;                //C锛氬彿鐮侊紝B+C鐨勯暱搴﹀皢鐢盇涓殑鏁版嵁鍐冲畾銆�
} SCA_t;

/**
 * 鍗忚鏁版嵁鍗曞厓绫诲瀷
 */
typedef union
{
    struct submit_t
    {
        uint8_t MTI :2;         //淇℃伅绫诲瀷鎻愮ず鈥擳P-MTI锛圱P-Message-Type-Indicator锛夛細00鈥旇鍑猴紙Deliver锛�;01鈥旀彁浜わ紙Submit锛�
        uint8_t RD :1;          //鎷掔粷澶嶅埗鈥擳P-RD锛圱P-Reject-Duplicates锛夛細0鈥旀帴鍙楀鍒�;1鈥旀嫆缁濆鍒�
        uint8_t VPF :2;         //鏈夋晥鏈熸牸寮忊�擳P-VPF锛圱P-Validity-Period-Format锛夛細00鈥斾笉鎻愪緵锛圢ot present锛�;10鈥旀暣鍨嬶紙鏍囧噯锛夛紱01鈥旈鐣�;11鈥旀彁渚�8浣嶅瓧鑺傜殑涓�鍗婏紙Semi-Octet Represented锛�
        uint8_t SRR :1;         //鐘舵�佹姤鍛婅姹傗�擳P-SPR锛圱P-Status-Report-Request锛夛細0鈥旈渶瑕佹姤鍛�;1鈥斾笉闇�瑕佹姤鍛�
        uint8_t UDHI :1;        //鐢ㄦ埛鏁版嵁澶存爣璇嗏�擳P-UDHL锛圱P-User-Data-Header-Indicator锛夛細0鈥斾笉鍚换浣曞ご淇℃伅;1鈥斿惈澶翠俊鎭�
        uint8_t RP :1;          //搴旂瓟璺緞鈥擳P-RP锛圱P-Reply-Path锛夛細0鈥斾笉璁剧疆;1鈥旇缃�
    } submit;
    struct deliver_t
    {
        uint8_t MTI :2;         //淇℃伅绫诲瀷鎻愮ず鈥擳P-MTI锛圱P-Message-Type-Indicator锛夛細00鈥旇鍑猴紙Deliver锛�;01鈥旀彁浜わ紙Submit锛�
        uint8_t MMS :1;         //鏈夋洿澶氱殑淇℃伅闇�瑕佸彂閫侊紙More Messages to Send锛夛細0-鏈夛紱1-娌℃湁锛屾鍊间粎琚煭淇℃伅涓績璁剧疆
        uint8_t Reserve :2;     //淇濈暀
        uint8_t SRI :1;         //鐘舵�佹姤鍛婅姹傗�擳P-SPR锛圱P-Status-Report-Request锛夛細0鈥旈渶瑕佹姤鍛�;1鈥斾笉闇�瑕佹姤鍛婏紝涓�鑸负0
        uint8_t UDHI :1;        //鐢ㄦ埛鏁版嵁澶存爣璇嗏�擳P-UDHL锛圱P-User-Data-Header-Indicator锛夛細0鈥斾笉鍚换浣曞ご淇℃伅;1鈥斿惈澶翠俊鎭�
        uint8_t RP :1;          //搴旂瓟璺緞鈥擳P-RP锛圱P-Reply-Path锛夛細0鈥斾笉璁剧疆;1鈥旇缃�備竴鑸负0
    } deliver;
    uint8_t byte;               //byte褰㈠紡璁块棶鐨勬暟鎹�
} PDUType_t;

/**
 * 娑堟伅鍙傝��
 */
typedef union
{
    uint8_t byte;               //byte褰㈠紡璁块棶鐨勬暟鎹�
} MR_t;

/**
 * 鍙戦�佹柟鍦板潃
 */
typedef struct
{
    uint8_t len;                //F锛氳鍙彿鐮侀暱搴︼紝2浣嶅崄鍏繘鍒舵暟銆�
    uint8_t type;               //G锛氳鍙彿鐮佺被鍨嬶紝2浣嶅崄鍏繘鍒舵暟锛屽彇鍊煎悓B銆�
    char* number;               //H锛氳鍙彿鐮侊紝闀垮害鐢盕涓殑鏁版嵁鍐冲畾銆�
} OA_DA_t;

/**
 * PID鍗忚鏍囪瘑
 */
typedef union
{
    uint8_t byte;
} PID_t;

/**
 * 鏁版嵁缂栫爜瑙ｅ喅鏂规
 */
typedef union
{
    struct
    {
        uint8_t Class :2;       //鐭俊绫诲瀷锛�00-鐩存帴鏄剧ず鍦ㄥ睆骞曚笂锛�01-ME鐗瑰畾淇℃伅锛�10-SIM鍗＄壒瀹氫俊鎭紱11-TE鐗瑰畾淇℃伅
        uint8_t Encode :2;      //缂栫爜鏂规锛�00-榛樿瀛楁瘝琛�7bit锛�01-8bit锛�10-USC2鍙屽瓧鑺傚瓧绗﹂泦锛�11-淇濈暀
        uint8_t ClassEnable :1; //0-Class淇濈暀锛屼笉鍚俊鎭被鍨嬶紱1-Class鍚湁淇℃伅绫诲瀷銆�
        uint8_t Compress :1;    //0-鏂囨湰鏈帇缂╋紱1-鏂囨湰鐢℅SM鏍囧噯鍘嬬缉绠楁硶鍘嬬缉銆�
        uint8_t Reserve :1;     //涓�鑸缃负00
    } dcs_t;
    uint8_t byte;
} DCS_t;

/**
 * 淇℃伅鏈夋晥鏈�
 */
typedef struct
{
    uint8_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t timezone;
} SCTS_VP_t;

/**
 * 鍙戦�佹柟PDU鏍煎紡
 */
typedef struct
{
    SCA_t sca;
    PDUType_t pdu;
    MR_t mr;
    OA_DA_t da;
    PID_t pid;
    DCS_t dcs;
    union
    {
        SCTS_VP_t abs;
        uint32_t rel;
    } vp;
    uint8_t user_data_length;
    char *user_data;
} SMS_Submit_t;

/**
 * 鎺ユ敹鏂筆DU鏍煎紡
 */
typedef struct
{
    SCA_t sca;
    PDUType_t pdu;
    OA_DA_t oa;
    PID_t pid;
    DCS_t dcs;
    SCTS_VP_t scts;
    uint8_t user_data_length;
    char *user_data;
} SMS_Deliver_t;


SMS_Deliver_t* sms_deliver_parse(char *data);
//閲婃斁瀵硅薄
void sms_deliver_free(SMS_Deliver_t *sms);
//閲婃斁瀵硅薄
void sms_submit_free(SMS_Submit_t *sms);
SMS_Submit_t* sms_submit_create_english_object(const char *da_number, const char *user_data);
void sms_submit_create(SMS_Submit_t sms,unsigned char* date);

#endif


