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
        Debug_Printf(PRINT_LEVEL_LOG, "set btl soft len error, len:%d", len);
        return UDS_INVALID_PARA;
    }

     did[0] = 'S';/*T*/
     did[1] = 'B';/*B*/
     did[2] = 'X';/*X*/
     did[3] = 0x20;
     did[4] = 0x23;
     did[5] = 0x09;
     did[6] = 0x21;
     did[7]= '0';
     did[8]= '0';
     did[9]= '1';

     for(uint8_t i = 10; i < length; i++)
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
        Debug_Printf(PRINT_LEVEL_LOG, "get app soft finger len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "set app soft finger len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get vehicle sn len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu soft ver len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    char tmp_ver[24] = "SW001";
    memcpy(did, tmp_ver, strlen(tmp_ver));
    
    for(uint8_t i = strlen(tmp_ver); i < length; i++)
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
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu hard ver len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    char tmp_ver[24] = "HW001";
    memcpy(did, tmp_ver, strlen(tmp_ver));
    
    for(uint8_t i = strlen(tmp_ver); i < length; i++)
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
        Debug_Printf(PRINT_LEVEL_LOG, "get vehicle soft sn len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get back soft ver len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    char tmp_ver[24] = "back soft ver";
    memcpy(did, tmp_ver, strlen(tmp_ver));
    
    for(uint8_t i = strlen(tmp_ver); i < length; i++)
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
        Debug_Printf(PRINT_LEVEL_LOG, "get supplier code len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get supplier code len error, len:%d", len);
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
    did[20] = 0x00;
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
    did[31] = 0x00;
    did[32] = 0x00;
    did[33] = 0x00;
    did[34] = 0x00;
    did[35] = 0x00;

    return 0;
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
//    if (17 != len)
//    {
//        Debug_Printf(PRINT_LEVEL_LOG, "get vin len error, len:%d", len);
//        return UDS_INVALID_PARA;
//    }
    
    cfg_get_para(CFG_ITEM_VIN, did, &tmp_len);
    
    return 0;
}

/*************************************************************************
 * function:    uds_did_set_vin
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_set_vin(unsigned char *did, unsigned int len)
{
    if (17 != len)
    {
        Debug_Printf(PRINT_LEVEL_LOG, "set vin len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    cfg_set_para(CFG_ITEM_VIN, did, 17);
    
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
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu  name len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get ecu name len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get update tried cnt len error, len:%d", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_UPDATE_TRIED, did, &length);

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
        Debug_Printf(PRINT_LEVEL_LOG, "get dependecy check cnt len error, len:%d", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_DEPENDECY_CHECK, did, &length);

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
        Debug_Printf(PRINT_LEVEL_LOG, "get publid key status len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    did[0] = 0x01;
    //0x00:无签名公钥
    //0x01:奇瑞正式签名公钥
    //0x02:非奇瑞正式签名公钥
    //0x03:奇瑞正式签名公钥和非奇瑞正式签名公钥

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
        return UDS_INVALID_PARA;
    }
    did[0] = 0x0C;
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
        return UDS_INVALID_PARA;
    }
    did[0] = 0x03;
    return 0;
}

/*************************************************************************
 * function:    uds_did_get_gps_ant
 * description:  
 * param:       (unsigned char*) did 
 * param:       (unsigned int) len 
 * return:      (int)
*************************************************************************/
int uds_did_get_gps_ant(unsigned char *did, unsigned int len)       
{
	did[0] = 0;
  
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
	did[0] = 0;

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
        Debug_Printf(PRINT_LEVEL_LOG, "get bt module status len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    did[0] = 0;
    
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
        Debug_Printf(PRINT_LEVEL_LOG, "get tt module status len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    did[0] = 0;
    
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
        Debug_Printf(PRINT_LEVEL_LOG, "get message cnt len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    int tmp_cnt = 300;
    did[0] = (tmp_cnt >> 8) & 0xFF;
    did[1] = tmp_cnt & 0xFF;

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
        Debug_Printf(PRINT_LEVEL_LOG, "get msd cnt len error, len:%d", len);
        return UDS_INVALID_PARA;
    }

    int tmp_cnt = 20;
    did[0] = (tmp_cnt >> 8) & 0xFF;
    did[1] = tmp_cnt & 0xFF;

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
        Debug_Printf(PRINT_LEVEL_LOG, "get tsp status len error, len:%d", len);
        return UDS_INVALID_PARA;
    }

    did[0] = 0;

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
        Debug_Printf(PRINT_LEVEL_LOG, "get sim status len error, len:%d", len);
        return UDS_INVALID_PARA;
    }

    did[0] = 0;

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
        Debug_Printf(PRINT_LEVEL_LOG, "get bt mac len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get tt sw len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get tt hw len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get bt sw len error, len:%d", len);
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
        Debug_Printf(PRINT_LEVEL_LOG, "get imsi len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    cfg_get_para(CFG_ITEM_IMSI, did, &length);
    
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
        Debug_Printf(PRINT_LEVEL_LOG, "get imei len error, len:%d", len);
        return UDS_INVALID_PARA;
    }

    cfg_get_para(CFG_ITEM_IMSI, did, &length);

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
        Debug_Printf(PRINT_LEVEL_LOG, "get ccid len error, len:%d", len);
        return UDS_INVALID_PARA;
    }
    
    cfg_get_para(CFG_ITEM_ICCID, did, &length);
    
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

