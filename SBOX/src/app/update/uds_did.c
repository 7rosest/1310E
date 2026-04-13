/*************************************************************************
 * Copyright (c) 2004 - 2022 by INTEST, All Rights Reserved. 
 * FilePath   : app/extend/uds/server/uds_did.c
 * Date       : 2024-07-02 16:59:00  
 * Author     : 
 * Description: 
*************************************************************************/
#include <string.h>
#include "uds_did.h"
#include "uds_diag.h"
#include "../../midware/cfg/cfg_api.h"
#include "../../midware/cfg/cfg_para.h"
#include "../../app/update/uds_eflash.h"
#include "global.h"
#include "../../midware/adc/adc.h"
#include "../../midware/pm/power.h"
#include "../midware/flash/flash.h"
#include "../midware/exflash/exflash.h"
//#include "rtc_cfg.h"
//#include "sdrv_rtc.h"

char part_sn[11] = "703002735AA";

extern int sys_start_time;
//
/*************************************************************************
 * function:    StrToHex
 * description:  
 * param:       (unsigned char*) pbDest 
 * param:       (const unsigned char*) pbSrc 
 * param:       (int) nLen 
 * return:      (void)
*************************************************************************/
//void StrToHex(unsigned char *pbDest, const unsigned char *pbSrc, int nLen)
//{
//    char h1, h2;
//    char s1, s2;
//    int i;
//
//    for (i = 0; i < nLen; i++)
//    {
//        h1 = pbSrc[2 * i];
//        h2 = pbSrc[2 * i + 1];
//
//        s1 = toupper(h1) - 0x30;
//
//        if (s1 > 9)
//        {
//            s1 -= 7;
//        }
//
//        s2 = toupper(h2) - 0x30;
//
//        if (s2 > 9)
//        {
//            s2 -= 7;
//        }
//
//        pbDest[i] = s1 * 16 + s2;
//    }
//}
//
void ConverStrToHex(const char *src, unsigned char *dest)
{
    size_t len = strlen(src);

    for (size_t i = 0; i < len; i += 2)
    {
        unsigned char highNibble = src[i] - '0';
        unsigned char lowNibble = src[i + 1] - '0';
        if (src[i] >= 'a')
		{
        	highNibble = src[i] - 'a' + 10;
		}
        if (src[i + 1] >= 'a')
		{
        	lowNibble = src[i + 1] - 'a' + 10;
		}
        dest[i / 2] = (highNibble << 4) | lowNibble;
    }
}

/*************************************************************************
 * function:    intToCharArray
 * description:
 * param:       (int) num
 * param:       (char*) arr
 * return:      (void)
*************************************************************************/
void intToCharArray(int num, char arr[4])
{
    arr[0] = (num >> 24) & 0xFF; // 取最高有效字节
    arr[1] = (num >> 16) & 0xFF; // 取次高有效字节
    arr[2] = (num >> 8) & 0xFF;  // 取次低有效字节
    arr[3] = num & 0xFF;         // 取最低有效字节
}

/*************************************************************************
 * function:    HexToStr
 * description:  
 * param:       (unsigned char*) pbDest 
 * param:       (const unsigned char*) pbSrc 
 * param:       (int) nLen 
 * return:      (void)
*************************************************************************/
//void HexToStr(unsigned char *pbDest,const unsigned char *pbSrc, int nLen)
//{
//    char ddl, ddh;
//    int i;
//
//    for (i = 0; i < nLen; i++)
//    {
//        ddh = 48 + pbSrc[i] / 16;
//        ddl = 48 + pbSrc[i] % 16;
//
//        if (ddh > 57)
//        {
//            ddh = ddh + 7;
//        }
//
//        if (ddl > 57)
//        {
//            ddl = ddl + 7;
//        }
//
//        pbDest[i * 2] = ddh;
//        pbDest[i * 2 + 1] = ddl;
//    }
//
//    pbDest[nLen * 2] = '\0';
//}

/* char BIN to char BCD */
//unsigned char charBin2BCD(unsigned bin)
//{
//    unsigned char bcd = 0;
//
//    bin = bin % 100;
//    bcd = bin % 10;
//    bcd += (bin / 10) * 0x10;
//
//    return bcd;
//}


/*================================================================
              UDS SYSTEM DID START
================================================================*/

/*************************************************************************
 * function:    uds_did_get_btl_soft
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_btl_soft(unsigned char *did, unsigned int len)
{
	unsigned int length = 32;
    if (32 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "set btl soft len error, len:%d\r\n", len);
//        m_log("set btl soft len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    memcpy(did, BOOT_VER, strlen(BOOT_VER));

     for(uint8_t i = strlen(BOOT_VER); i < length; i++)
     {
         did[i] = 0x20;
     }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_app_soft_finger
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_app_soft_finger(unsigned char *did, unsigned int len)
{
    unsigned int tmp_len = 19;
    if (19 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get app soft finger len error, len:%d\r\n", len);
//        m_log("get app soft finger len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    cfg_get_para(CFG_ITEM_FINGERPRINTF, did, &tmp_len);    
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_set_app_soft_finger
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_set_app_soft_finger(unsigned char *did, unsigned int len)
{
    if (19 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "set app soft finger len error, len:%d\r\n", len);
//        m_log("set app soft finger len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    uds_eflash_set_opt_st(EFLASH_C_FINGERPRINT, 1);

    unsigned int length = 4;
    int cnt = 0;
    cfg_get_para(CFG_ITEM_UPDATE_TRIED, &cnt, &length);
    ++cnt;
    cfg_set_para(CFG_ITEM_UPDATE_TRIED, &cnt, length);

    cfg_set_para(CFG_ITEM_FINGERPRINTF, did, 19);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_vehicle_sn
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_part_sn(unsigned char *did, unsigned int len)
{
    unsigned int length = 16;

    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get vehicle sn len error, len:%d\r\n", len);
//        m_log("get vehicle sn len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    char tmp_sn[16] = "703002735AA";
    memcpy(did, tmp_sn, strlen(tmp_sn));
    
    for(uint8_t i = strlen(tmp_sn); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_ecu_soft_ver
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_ecu_soft_ver(unsigned char *did, unsigned int len)
{
    unsigned int length = 24;

    if (24 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu soft ver len error, len:%d\r\n", len);
//        m_log("get ecu soft ver len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
//    uint8_t FirstResetFlag[8] = {0};
//	FLASH_READ(0x10004000, 8, FirstResetFlag);
//
//	Debug_Printf(PRINT_LEVEL_LOG, "FirstResetFlag[0] = %02x\r\n", FirstResetFlag[0]);
//
//	if(FirstResetFlag[0] == 0xA4)
//	{
//	    Flash_SE(0x10004000);
//
//	    uint8_t data[8] = {0};
//	    Flash_WriteBufferDirect(data, 0x10004000, 8);
//
//	    cfg_get_para(CFG_ITEM_BACKSOFT, did, &length);
//
//	    for(uint8_t i = strlen(did); i < length; i++)
//	    {
//	        did[i] = 0x20;
//	    }
//
//	    Debug_Printf(PRINT_LEVEL_LOG, "return last ecu soft version.\r\n");
//
//	    return 0;
//	}

    memcpy(did, ECU_SVER, strlen(ECU_SVER));
    
    for(uint8_t i = strlen(ECU_SVER); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_ecu_hard_ver
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_ecu_hard_ver(unsigned char *did, unsigned int len)
{
    unsigned int length = 24;

    if (24 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu hard ver len error, len:%d\r\n", len);
//        m_log("get ecu hard ver len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    memcpy(did, ECU_HVER, strlen(ECU_HVER));
    
    for(uint8_t i = strlen(ECU_HVER); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_vehicle_soft_sn
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_soft_part_sn(unsigned char *did, unsigned int len)
{
    unsigned int length = 16;

    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get vehicle soft sn len error, len:%d\r\n", len);
//        m_log("get vehicle soft sn len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    char tmp_sn[16] = "S0000025866";
    memcpy(did, tmp_sn, strlen(tmp_sn));
    
    for(uint8_t i = strlen(tmp_sn); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_back_soft_ver
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_back_soft_ver(unsigned char *did, unsigned int len)
{
    unsigned int length = 24;

    if (24 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get back soft ver len error, len:%d\r\n", len);
//        m_log("get back soft ver len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_BACKSOFT, did, &length);
    
    for(uint8_t i = strlen(did); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_supplier_code
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_supplier_code(unsigned char *did, unsigned int len)
{
    unsigned int length = 10;

    if (10 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get supplier code len error, len:%d\r\n", len);
//        m_log("get supplier code len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    char tmp_code[10] = "1000GN";
    memcpy(did, tmp_code, strlen(tmp_code));
    
    for(uint8_t i = strlen(tmp_code); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_ecu_sn
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_ecu_sn(unsigned char *did, unsigned int len)
{
    unsigned int length = 36;

    if (36 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get supplier code len error, len:%d\r\n", len);
//        m_log("get supplier code len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    did[0] = 0x31;
    did[1] = 0x30;
    did[2] = 0x5F;
    memcpy(&did[3], part_sn, 11);
    did[14] = 0x5F;
    did[15] = 0x31;
    did[16] = 0x31;
    did[17] = 0x5F;
    did[18] = 0x00;
    did[19] = 0x00;
    did[20] = 0x01;
    did[21] = 0x5F;
    did[22] = 0x31;
    did[23] = 0x32;
    did[24] = 0x5F;
    did[25] = 0x32;
    did[26] = 0x34;
    did[27] = 0x30;
    did[28] = 0x37;
    did[29] = 0x31;
    did[30] = 0x35;

    uint8_t snlen = 8;
    uint8_t sndata[10] = {0};
    cfg_get_para(CFG_ITEM_SN, sndata, &snlen);
    did[31] = sndata[3];
    did[32] = sndata[4];
    did[33] = sndata[5];
    did[34] = sndata[6];
    did[35] = sndata[7];

    return 0;
}

uint8_t uds_tmp_vin[17] = {0x00};
uint8_t uds_set_vin = 0;

/*
 * 0:vin 本次上电未写入VIN，默认FLASH VIN一致
 * 1:vin 本次上电写入VIN，且FLASH 和 tmp_vin 不一致
 */
uint8_t check_vin()
{
    unsigned int tmp_len = 17;
    uint8_t cfg_vin[17] = {0};

    if(uds_set_vin == 1)
    {
    	/*
    	 * 本次上电周期设置过VIN
    	 */

    	cfg_get_para(CFG_ITEM_VIN, cfg_vin, &tmp_len);

    	if(memcmp(cfg_vin, uds_tmp_vin, 17) == 0)
    	{
    		/*
    		 * flash 与 tmp_vin 一致
    		 */
    		return 0;
    	}
    	else
    	{
    		cfg_set_para(CFG_ITEM_VIN, uds_tmp_vin, 17);
    		Debug_Printf(PRINT_LEVEL_LOG, "cfg_vin (%s) != tmp_vin (%s).\r\n", cfg_vin, uds_tmp_vin);
    		m_log("cfg_vin (%s) != tmp_vin (%s).\r\n", cfg_vin, uds_tmp_vin);

        	return 1;
    	}
    }
    else
    {
    	return 0;
    }
}

extern uint8_t check_sn();
void check_vin_sn_valid()
{
	if(check_vin() == 1)
	{
		//写入flash
//		cfg_set_para(CFG_ITEM_VIN, uds_tmp_vin, 17);
	}

	if(check_sn() == 1)
	{
		//写入flash
//		cfg_set_para(CFG_ITEM_SN, tmp_sn, 8);
	}
}

/*************************************************************************
 * function:    uds_did_get_vin
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_vin(unsigned char *did, unsigned int len)
{
    unsigned int tmp_len = 17;
    if (17 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get vin len error, len:%d\r\n", len);
//        m_log("get vin len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    if(uds_set_vin == 1)
    {
    	memcpy(did, uds_tmp_vin, 17);
    }
    else
    {
    	cfg_get_para(CFG_ITEM_VIN, did, &tmp_len);
    }
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_set_vin
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
extern void BT_UART_SEND(const char *buf, int len);
extern int vin_write(uint8_t* buf, unsigned int addr, unsigned int WriteNum);
uint8_t vin_change = 0;
int uds_did_set_vin(unsigned char *did, unsigned int len)
{
    if (17 != len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "set vin len error, len:%d\r\n", len);
//        m_log("set vin len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
#if 0
    uint8_t temp[50] = "";
    uint8_t tmp_vin[10] = "";
    memcpy(tmp_vin, &did[9], 8);
//    sprintf(temp,"AT#MMJTD01-%s\r\n", tmp_vin);
    sprintf(temp,"AT#MMJTG700-%s\r\n", tmp_vin);//???8???
    BT_UART_SEND(temp, strlen(temp));
#endif

    memcpy(uds_tmp_vin, did, 17);
    uds_set_vin = 1;
    cfg_set_para(CFG_ITEM_VIN, did, 17);
    vin_change = 1;
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_ecu_name
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_ecu_name(unsigned char *did, unsigned int len)
{
	unsigned int length = 10;
    if (10 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu  name len error, len:%d\r\n", len);
//        m_log("get ecu  name len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    char tmp_name[10] = "SBOX";

    memcpy(did, tmp_name, 4);

    for(uint8_t i = strlen(tmp_name); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_current_part
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_current_part(unsigned char *did, unsigned int len)
{
    unsigned int length = 1;
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu name len error, len:%d\r\n", len);
//        m_log("get ecu name len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_CURRENT_PART, did, &length);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_update_tried_cnt
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_update_tried_cnt(unsigned char *did, unsigned int len)
{
    unsigned int length = 4;
    if (4 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get update tried cnt len error, len:%d\r\n", len);
//        m_log("get update tried cnt len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    int cnt = 0;
    cfg_get_para(CFG_ITEM_UPDATE_TRIED, &cnt, &length);

    intToCharArray(cnt, did);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_dependecy_check_cnt
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_dependecy_check_cnt(unsigned char *did, unsigned int len)
{
    unsigned int length = 4;
    if (4 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get dependecy check cnt len error, len:%d\r\n", len);
//        m_log("get dependecy check cnt len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    int cnt = 0;
    cfg_get_para(CFG_ITEM_DEPENDECY_CHECK, &cnt, &length);

    intToCharArray(cnt, did);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_publid_key_status
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_publid_key_status(unsigned char *did, unsigned int len)
{
    unsigned int length = 1;
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get publid key status len error, len:%d\r\n", len);
//        m_log("get publid key status len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    did[0] = 0x01;
    //0x00:无签名公钥
    //0x01:奇瑞正式签名公钥
    //0x02:非奇瑞正式签名公钥
    //0x03:奇瑞正式签名公钥和非奇瑞正式签名公钥

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_app_hash256
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_app_hash256(unsigned char *did, unsigned int len)
{
    unsigned int length = 1;
    if (35 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get app hash256 len error, len:%d\r\n", len);
//        m_log("get app hash256 len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    did[0] = 0x01;
    did[1] = 0x01;
    did[2] = 0x20;
    memcpy(&did[3], PamBuffer.AppHash256, 32);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_ecu_make_date
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_ecu_make_date(unsigned char *did, unsigned int len)
{
    if (4 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu make date len error, len:%d\r\n", len);
//        m_log("get ecu make date len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    did[0] = 0x20;
    did[1] = 0x24;
    did[2] = 0x12;
    did[3] = 0x13;

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_cal_part
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_cal_part(unsigned char *did, unsigned int len)
{
	unsigned int length = 16;

    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "uds did get cal part len error, len:%d\r\n", len);
//        m_log("get ecu make date len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    char tmp_sn[16] = "S0000025867";
    memcpy(did, tmp_sn, strlen(tmp_sn));

    for(uint8_t i = strlen(tmp_sn); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_cal_ver
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_cal_ver(unsigned char *did, unsigned int len)
{
	unsigned int length = 24;

    if ( 24 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "uds did get cal ver len error, len:%d\r\n", len);
//        m_log("get ecu make date len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    memcpy(did, ECU_SVER, strlen(ECU_SVER));

    for(uint8_t i = strlen(ECU_SVER); i < length; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*================================================================
              UDS SYSTEM DID END
================================================================*/


/*================================================================
              UDS ECU DID START
================================================================*/

/*************************************************************************
 * function:    uds_did_get_pow_voltage
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_pow_voltage(unsigned char *did, unsigned int len)
{
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get pow voltage len error, len:%d\r\n", len);
//        m_log("get pow voltage len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    did[0] = (uint8_t *)(Get_VIN_VOL() / 1000);
    return 0;
}

/*************************************************************************
 * function:    uds_did_get_bat_voltage
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_bat_voltage(unsigned char *did, unsigned int len)
{
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get bat voltage len error, len:%d\r\n", len);
//        m_log("get bat voltage len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    did[0] = (uint8_t *)(Get_BAT_VOL() / 1000);
    return 0;
}

/*************************************************************************
 * function:    uds_did_get_gps_ant
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
extern short GetSboxStatus(SBOX_ST st);
int uds_did_get_gps_ant(unsigned char *did, unsigned int len)       
{
	did[0] = (uint8_t *)GetSboxStatus(SBOX_ST_GPSANT);
  
	return 0;
}

/*************************************************************************
 * function:    uds_did_get_tt_ant
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_tt_ant(unsigned char *did, unsigned int len)      
{
	did[0] = (uint8_t *)GetSboxStatus(SBOX_ST_TTANT);

	return 0;
}

/*************************************************************************
 * function:    uds_did_get_bt_module_status
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_bt_module_status(unsigned char *did, unsigned int len)
{
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get bt module status len error, len:%d\r\n", len);
//        m_log("get bt module status len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    did[0] = (uint8_t *)GetSboxStatus(SBOX_ST_BTMODULE);
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_get_tt_module_status
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_tt_module_status(unsigned char *did, unsigned int len)
{
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get tt module status len error, len:%d\r\n", len);
//        m_log("get tt module status len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    did[0] = (uint8_t *)GetSboxStatus(SBOX_ST_TTMODULE);
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_get_message_cnt
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_message_cnt(unsigned char *did, unsigned int len)
{
    if (2 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get message cnt len error, len:%d\r\n", len);
//        m_log("get message cnt len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    int tmp_cnt = PamBuffer.MessageCnt;
    did[0] = (tmp_cnt >> 8) & 0xFF;
    did[1] = tmp_cnt & 0xFF;

    return 0;
}

/*************************************************************************
 * function:    uds_did_set_message_cnt
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_set_message_cnt(unsigned char *did, unsigned int len)
{
    if (2 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "set message cnt len error, len:%d\r\n", len);
//        m_log("set message cnt len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

	int cnt = 0;
	cnt |= did[0] << 8;
	cnt |= did[1];

	PamBuffer.MessageCnt = cnt;
	write_param();

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_msd_cnt
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_msd_cnt(unsigned char *did, unsigned int len)
{
    if (2 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get msd cnt len error, len:%d\r\n", len);
//        m_log("get msd cnt len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    int tmp_cnt = PamBuffer.MsdCnt;
    did[0] = (tmp_cnt >> 8) & 0xFF;
    did[1] = tmp_cnt & 0xFF;

    return 0;
}

/*************************************************************************
 * function:    uds_did_set_msd_cnt
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_set_msd_cnt(unsigned char *did, unsigned int len)
{
    if (2 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "set msd cnt len error, len:%d\r\n", len);
//        m_log("set msd cnt len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

	int cnt = 0;
	cnt |= did[0] << 8;
	cnt |= did[1];

	PamBuffer.MsdCnt = cnt;
	write_param();

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_tsp_status
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_tsp_status(unsigned char *did, unsigned int len)
{
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get tsp status len error, len:%d\r\n", len);
//        m_log("get tsp status len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    did[0] = (uint8_t *)GetSboxStatus(SBOX_ST_TSPACTION);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_sim_status
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_sim_status(unsigned char *did, unsigned int len)
{
    if (1 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get sim status len error, len:%d\r\n", len);
//        m_log("get sim status len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    did[0] = (uint8_t *)GetSboxStatus(SBOX_ST_SIMACTION);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_bt_mac
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_bt_mac(unsigned char *did, unsigned int len)
{
    unsigned int length = 20;
    uint8_t tmp_mac[20] = {0x00};
    uint8_t real_mac[11] = {0x00};
    if (11 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get bt mac len error, len:%d\r\n", len);
//        m_log("get bt mac len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_MAC, tmp_mac, &length);

    ConverStrToHex(tmp_mac, real_mac);

    did[0]  = real_mac[0];
    did[1]  = 0x3A;
    did[2]  = real_mac[1];
    did[3]  = 0x3A;
    did[4]  = real_mac[2];
    did[5]  = 0x3A;
    did[6]  = real_mac[3];
    did[7]  = 0x3A;
    did[8]  = real_mac[4];
    did[9]  = 0x3A;
    did[10] = real_mac[5];

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_tt_sw
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_tt_sw(unsigned char *did, unsigned int len)
{
    unsigned int length = 30;
    uint8_t tmp_version[30] = {0x00};
    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get tt sw len error, len:%d\r\n", len);
//        m_log("get tt sw len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_TT_SW_VERSION, tmp_version, &length);

    memcpy(did, &tmp_version[10], 16);
    for(uint8_t i = strlen(did); i < 16; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_tt_sw
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_tt_hw(unsigned char *did, unsigned int len)
{
    unsigned int length = 30;
    uint8_t tmp_version[30] = {0x00};
    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get tt hw len error, len:%d\r\n", len);
//        m_log("get tt hw len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_TT_HW_VERSION, tmp_version, &length);

    memcpy(did, tmp_version, 16);
    for(uint8_t i = strlen(did); i < 16; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_tt_sw
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_bt_sw(unsigned char *did, unsigned int len)
{
    unsigned int length = 20;
    uint8_t tmp_version[20] = {0x00};
    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get bt sw len error, len:%d\r\n", len);
//        m_log("get bt sw len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_BT_VERSION, tmp_version, &length);

    memcpy(did, &tmp_version[7], 16);
    for(uint8_t i = strlen(did); i < 16; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_imsi
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_imsi(unsigned char *did, unsigned int len)
{
    unsigned int length = 20;
    if (20 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get imsi len error, len:%d\r\n", len);
//        m_log("get imsi len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_IMSI, did, &length);

    for(uint8_t i = strlen(did); i < 20; i++)
    {
        did[i] = 0x20;
    }
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_get_imei
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_imei(unsigned char *did, unsigned int len)
{
    unsigned int length = 20;
    if (20 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get imei len error, len:%d\r\n", len);
//        m_log("get imei len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

//    cfg_get_para(CFG_ITEM_IMSI, did, &length);
    memset(did, 0x20, 20);

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_iccid
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_iccid(unsigned char *did, unsigned int len)
{
    unsigned int length = 25;
    if (20 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get ccid len error, len:%d\r\n", len);
//        m_log("get ccid len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }
    
    cfg_get_para(CFG_ITEM_ICCID, did, &length);
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_get_sboxhw
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_sboxhw(unsigned char *did, unsigned int len)
{
    unsigned int length = 16;
    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get sboxhw len error, len:%d\r\n", len);
//        m_log("get sboxhw len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

//    cfg_get_para(CFG_ITEM_MCU_HW_VERSION, did, &length);
    memcpy(did, H_VER, 11);

    for(uint8_t i = 11; i < 16; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*************************************************************************
 * function:    uds_did_get_sboxsw
 * description:
 * param:       (unsigned char*) did
 * param:       (unsigned int) len
 * return:      (int)
*************************************************************************/
int uds_did_get_sboxsw(unsigned char *did, unsigned int len)
{
    unsigned int length = 16;
    if (16 > len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "get sboxsw len error, len:%d\r\n", len);
//        m_log("get sboxsw len error, len:%d\r\n", len);
        return UDS_INVALID_PARA;
    }

//    cfg_get_para(CFG_ITEM_MCU_SW_VERSION, did, &length);

    memcpy(did, MINOR_VER, 11);

    for(uint8_t i = 11; i < 16; i++)
    {
        did[i] = 0x20;
    }

    return 0;
}

/*================================================================
              UDS ECU DID END
================================================================*/

/*test*/
int uds_did_get_gps_mode(unsigned char *did, unsigned int len)
{
    did[0] = 2;
    return 0;
}

int uds_did_get_wakup_src(unsigned char *did, unsigned int len)
{
    did[0] = 1;
    return 0;
}

