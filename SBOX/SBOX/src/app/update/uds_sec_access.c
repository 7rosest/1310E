/*************************************************************************
 * Copyright (c) 2004 - 2022 by INTEST, All Rights Reserved.
 * FilePath   : app/extend/uds/server/uds_sec_access.c
 * Date       : 2024-07-02 16:59:00
 * Author     :
 * Description:
*************************************************************************/
#include "global.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
//#include "timer.h"
#include "uds_server.h"
//#include "cfg_api.h"
//#include "../midware/hse/HseTest.h"
#include "../midware/rtc/rtc.h"

#define RequestSeed_Secrity_Level1          0x01
#define RequestSeed_Secrity_Level2          0x03
#define RequestSeed_Secrity_Level3          0x11
#define SeedKey_Secrity_Level1              0x02
#define SeedKey_Secrity_Level2              0x04
#define SeedKey_Secrity_Level3              0x12

__attribute__((section(".dtcm_bss")))uint8_t tmep_seed[16] = {0};   //勿动

//security access parameter configuration
typedef enum   //SecrityAccess status : seed or key
{
    SECRITY_ACCESS_STATUS_IDLE= 0,
    SECRITY_ACCESS_STATUS_REQUEST_SEED,
    SECRITY_ACCESS_STATUS_SEND_KEY,
}eSECRITY_ACCESS_STATUS;

#define  SECRITY_ACESS_FIRST_ACSESS_TIME       900//from power on to first acess mintime
#define  SECRITY_ACCESS_FAIL_INTERVAL_TIME     10//serityAccess fail time interval:s
#define  MAX_SECRITY_ACCESS_FAIL_COUNTER1      3//max fail counter
#define  MAX_SECRITY_ACCESS_FAIL_COUNTER3      3//max fail counter

static uint32_t SecrityAccessFailCounter1;

static uint32_t SecrityAccessFailCounter3;
static eSECRITY_ACCESS_STATUS eSecrityAcessStatusLevel1 = SECRITY_ACCESS_STATUS_IDLE;
static eSECRITY_ACCESS_STATUS eSecrityAcessStatusLevel3 = SECRITY_ACCESS_STATUS_IDLE;

extern uint8_t HseInitFlag;

extern void uds_aes128_cmac(uint8_t *data);
extern uint8_t uds_cmac[16];
int uds_check_key(const uint8_t *seed, uint8_t *cmactag)
{
#if 1
    uds_aes128_cmac(seed);

	if(memcmp(&cmactag[2], uds_cmac, 16))
	{
		m_log("LEVEL 1 AES-CMAC verification failed\r\n");
		return 1;
	}

	return 0;

#else
	hseSrvResponse_t hseSrvResponse = 0xFFFFFFFF;

	hseAuthScheme_t authSch ;

    gAuthTagLen[0] = ARRAY_SIZE(gAuthTag[0]);
    MEMSET( gAuthTag[0] , 0, gAuthTagLen[0] );

	HseMid_Crypto_FillMacAuthScheme
	(
	   &authSch,
	   HSE_MAC_ALGO_CMAC,
	   0,
	   0, NULL
	);

    hseSrvResponse = HseMid_Crypto_Auth(
                                   AES_GEN_KEY,
									&authSch,
                                   HSE_AUTH_DIR_GENERATE,
								   gPlainText128Len_0, (const uint8_t*)seed,
                                   &(gAuthTagLen[0]), gAuthTag[0],
                                   NULL, NULL,
                                   NULL,
                                   NULL
                                 );

	hseSrvResponse = HseMid_Crypto_Auth(
								   AES_VER_KEY,
								   &authSch,
								   HSE_AUTH_DIR_VERIFY,
								   gPlainText128Len_0, (const uint8_t*)seed,
                                   &(gAuthTagLen[0]), gAuthTag[0],
								   NULL, NULL,
								   NULL,
								   NULL
								 );

	if(HSE_SRV_RSP_OK == hseSrvResponse && !memcmp(&cmactag[2], gAuthTag[0], 16))
	{
		return 0;
	}

	return 1;
#endif
}

#if 0
uint8_t hse_rand()
{
	hseSrvResponse_t hseSrvResponse = 0xFFFFFFFF;
	uint32_t rngSize = 16;
	hseSrvResponse = HseFrm_Random_GetRngNum(tmep_seed , rngSize, HSE_RNG_CLASS_DRG3 );

	if(hseSrvResponse != HSE_SRV_RSP_OK)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"hse_rand error!! reason = %x\r\n", hseSrvResponse);
		return 1;
	}

	return 0;
}
#endif

extern time_t convertToTimestamp(int year, int month, int day, int hour, int minutes, int seconds);
extern uint8_t seed[16];
uint8_t uds_27_seed_flag = 0;
uint8_t uds_rand()
{
//	hseSrvResponse_t hseSrvResponse = 0xFFFFFFFF;
//	uint32_t rngSize = 16;
//	hseSrvResponse = HseFrm_Random_GetRngNum(tmep_seed , rngSize, HSE_RNG_CLASS_DRG3 );
//
//	if(hseSrvResponse != HSE_SRV_RSP_OK)
//	{
//		Debug_Printf(PRINT_LEVEL_LOG,"hse_rand error!! reason = %x\r\n", hseSrvResponse);
//		return 1;
//	}
//
//	return 0;


	struct app_rtc_time tm;
	uint8_t ret = rtc_time_get(&tm);
	if (ret < 0) {
		Debug_Printf(PRINT_LEVEL_LOG, "%s uds get time fialed\r\n", __func__);
		m_log("%s uds get time fialed\r\n", __func__);

		tm.tm_year = 2025;
		tm.tm_mon  = 4;
		tm.tm_mday = 30;
		tm.tm_hour = 13;
		tm.tm_min  = 17;
		tm.tm_sec  = 30;
	}
	else
	{

	}

	time_t  timestack = convertToTimestamp(tm.tm_year,tm.tm_mon,tm.tm_mday,tm.tm_hour,tm.tm_min, tm.tm_sec);

	srand(timestack);

//	Debug_Printf(PRINT_LEVEL_LOG, "uds rand:");
//	m_log("uds rand:");
	for(uint8_t i = 0; i < 16; i++)
	{
		seed[i] = rand() % 256;
//		Debug_Printf(PRINT_LEVEL_LOG, "%02x ", seed[i]);
//		m_log("%02x ", seed[i]);
	}
//	Debug_Printf(PRINT_LEVEL_LOG, "\r\n");
//	m_log("\r\n");
	uds_27_seed_flag = 1;

	return 0;
}

uint64_t time_msec64()
{
    return xTaskGetTickCount() / 1 ;
}

void init_SecrityAccessFailCounter(void)
{
    unsigned int len = 0;

    //cfg_get_para(CFG_ITEM_ACCESS_FAIL_COUNT, (unsigned char *)&SecrityAccessFailCounter1, (unsigned int *)&len);

    if( SecrityAccessFailCounter1 >=  MAX_SECRITY_ACCESS_FAIL_COUNTER1 )
    {
        SecrityAccessFailCounter1 = MAX_SECRITY_ACCESS_FAIL_COUNTER1;
    }
    else
    {
        SecrityAccessFailCounter1 = 0;
    }
}

uint8_t  __attribute__((section(".dtcm_bss")))seed[16] = {0};
int UDS_SRV_SecrityAcess(uint8_t *pdu_data, int pdu_dlc, uint8_t *res, int res_len)
{
//	if(!HseInitFlag)
//	{
//		Debug_Printf(PRINT_LEVEL_LOG,"Hse is nok!!!\r\n");
//		return -1;
//	}

    uint8_t i = 0;
    static uint8_t flag1 = 0,flag3 = 0,counter = 0,SecrityAcessSuccessful1 = 0;
    static uint64_t time1 = 0;
//    static uint8_t seed[16] = {0};
    static uint64_t  current_time = 0;
    static uint32_t isinit = 0;

    if (pdu_dlc < 2)
    {
        return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
    }

    if( !isinit )
    {
        init_SecrityAccessFailCounter();
        isinit = 1;
    }

    current_time = time_msec64() / 1000;

    if( SecurityAccess_LEVEL0 == Get_SecurityAccess() )
    {
        SecrityAcessSuccessful1 = 0;
    }

    switch (pdu_data[1] & suppressPosRspMsgIndicationBitMask)
    {
        case RequestSeed_Secrity_Level1:
        case RequestSeed_Secrity_Level3:

            if (pdu_dlc != 2)
            {
                return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
            }

            if ((pdu_data[1] == RequestSeed_Secrity_Level3) && (Get_Session_Current() != SESSION_TYPE_PROGRAM))
            {
                return uds_negative_response(res, res_len, pdu_data[0], NRC_SubFunctionNotSupportedInActiveSession);
            }

            if((current_time < 10) && (SecrityAccessFailCounter1 > MAX_SECRITY_ACCESS_FAIL_COUNTER1))  //如果系统启动10s，并且错误计数为3，则返回37
            {
                return uds_negative_response(res, res_len, pdu_data[0],NRC_RequiredTimeDelayNotExpired);
            }

            /*只要进行种子请求，错误计数加1*/
            if(eSecrityAcessStatusLevel1 == SECRITY_ACCESS_STATUS_REQUEST_SEED)
            {
                if(SecrityAccessFailCounter1 < MAX_SECRITY_ACCESS_FAIL_COUNTER1)
                {
                    SecrityAccessFailCounter1++;
                }
            }
            eSecrityAcessStatusLevel1 = SECRITY_ACCESS_STATUS_REQUEST_SEED;

            if(SecrityAccessFailCounter1 == MAX_SECRITY_ACCESS_FAIL_COUNTER1)
            {
                if(current_time < (time1 + SECRITY_ACCESS_FAIL_INTERVAL_TIME))/*错误计数为3，在第4次访问时，并且距离上一次访问不到10s*/
                {
                    return uds_negative_response(res, res_len, pdu_data[0], NRC_RequiredTimeDelayNotExpired);
                }
                else
                {
                    SecrityAccessFailCounter1--;
                }
            }
            time1 = current_time;
            if(0 == flag1)
            {
                if(0 == SecrityAcessSuccessful1)/*如果未经过等级1安全访问*/
                {
                	if(!uds_rand())
                	{
//                		memcpy(seed, tmep_seed, 16);
                	}
//                	uint8_t t_send[16] = {0xF0, 0xB6, 0xE5, 0x3E, 0xA9, 0x01, 0xFD, 0x31, 0xE6, 0x64, 0x81, 0xD4, 0x23, 0x98, 0x7C, 0xC7};
//                	memcpy(seed, t_send, 16);
                	flag1 = 1;
                }
                else/*如果经过了等级1安全访问，回数据0*/
                {
//                    seed = 0;
                    memset(seed, 0 ,16);
                    SecrityAccessFailCounter1 = 0; //认证错误计数清零
                }
            }

            res[i++] =  pdu_data[0] + POS_RESPOND_SID_MASK ;
            res[i++] =  pdu_data[1];
            res[i++] = seed[0];
            res[i++] = seed[1];
            res[i++] = seed[2];
            res[i++] = seed[3];
            res[i++] = seed[4];
            res[i++] = seed[5];
            res[i++] = seed[6];
            res[i++] = seed[7];
            res[i++] = seed[8];
            res[i++] = seed[9];
            res[i++] = seed[10];
            res[i++] = seed[11];
            res[i++] = seed[12];
            res[i++] = seed[13];
            res[i++] = seed[14];
            res[i++] = seed[15];

//            Debug_Printf(PRINT_LEVEL_LOG,"send : %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\r\n",
//            		seed[0], seed[1], seed[2], seed[3], seed[4], seed[5], seed[6], seed[7], seed[8], seed[9],
//					 seed[10], seed[11], seed[12], seed[13], seed[14], seed[15]);

            break;

        case RequestSeed_Secrity_Level2:
            return uds_negative_response(res, res_len, pdu_data[0], NRC_SubFuncationNotSupported);

        case SeedKey_Secrity_Level1:
            if (pdu_dlc != 18)
            {
                return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
            }

            if(flag1 == 0)
            {
                if(SecrityAccessFailCounter1 < MAX_SECRITY_ACCESS_FAIL_COUNTER1)
                {
                    SecrityAccessFailCounter1++;
                }
                return uds_negative_response(res, res_len, pdu_data[0], NRC_RequstSequenceError);
            }
            else
            {
                flag1 = 0;/*防止未经过请求就下发key*/
            }

            eSecrityAcessStatusLevel1 = SECRITY_ACCESS_STATUS_SEND_KEY;

            if (uds_check_key(seed, pdu_data) == 0)
            {
                res[i++] =  pdu_data[0] + POS_RESPOND_SID_MASK ;
                res[i++] =  pdu_data[1];

                if ((pdu_data[1] & suppressPosRspMsgIndicationBitMask) == SeedKey_Secrity_Level1)
                {
                    Set_SecurityAccess_LEVEL1();
                }
                SecrityAccessFailCounter1 = 0;/*正确后错误计数清0*/
                SecrityAcessSuccessful1 = 1;    /*正确标志置1*/
                time1 = 0;/*防止此次通过访问后，下次再请求时，如果间隔时间小于10，不给错误计数减1*/
            }
            else
            {
                if(SecrityAccessFailCounter1 < MAX_SECRITY_ACCESS_FAIL_COUNTER1)
                {
                    SecrityAccessFailCounter1++;
                }
                if(SecrityAccessFailCounter1 == MAX_SECRITY_ACCESS_FAIL_COUNTER1)
                {
                    return uds_negative_response(res, res_len, pdu_data[0], NRC_ExceedNumberOfAttempts);
                }
                else
                {
                    return uds_negative_response(res, res_len, pdu_data[0], NRC_InvalidKey);
                }

            	time1 = current_time;
                return -1;
            }
            break;

        case SeedKey_Secrity_Level2:
            return uds_negative_response(res, res_len, pdu_data[0], NRC_SubFuncationNotSupported);

        case SeedKey_Secrity_Level3:
            if (pdu_dlc != 18)
            {
                return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
            }
            if (Get_Session_Current() != SESSION_TYPE_PROGRAM)
            {
                return uds_negative_response(res, res_len, pdu_data[0], NRC_SubFunctionNotSupportedInActiveSession);
            }
            if(flag1 == 0)
            {
                if(SecrityAccessFailCounter3 < MAX_SECRITY_ACCESS_FAIL_COUNTER3)
                {
                    SecrityAccessFailCounter3++;
                }
                return uds_negative_response(res, res_len, pdu_data[0], NRC_RequstSequenceError);
            }
            else
            {
                flag1 = 0;/*防止未经过请求就下发key*/
            }
            eSecrityAcessStatusLevel3 = SECRITY_ACCESS_STATUS_SEND_KEY;

            if (uds_check_key(seed, pdu_data) == 0)
            {
                res[i++] =  pdu_data[0] + POS_RESPOND_SID_MASK ;
                res[i++] =  pdu_data[1];

                if ((pdu_data[1] & suppressPosRspMsgIndicationBitMask)== SeedKey_Secrity_Level3)
                {
                    Set_SecurityAccess_LEVEL2();
                }
                 SecrityAccessFailCounter3 = 0;/*正确后错误计数清0*/
            }
            else
            {

                if(SecrityAccessFailCounter3 < MAX_SECRITY_ACCESS_FAIL_COUNTER3)
                {
                    SecrityAccessFailCounter3++;
                }

                if(SecrityAccessFailCounter3 == MAX_SECRITY_ACCESS_FAIL_COUNTER3)
                {
                    return uds_negative_response(res, res_len, pdu_data[0], NRC_ExceedNumberOfAttempts);
                }
                else
                {
                    return uds_negative_response(res, res_len, pdu_data[0], NRC_InvalidKey);
                }

                return -1;
            }

            break;

        default:
            return uds_negative_response(res, res_len, pdu_data[0], NRC_SubFuncationNotSupported);
    }

    if (pdu_data[1] & suppressPosRspMsgIndicationBit)
    {
        return -1;
    }

    return i;
}

