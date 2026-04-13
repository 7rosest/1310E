/*************************************************************************
 * Copyright (c) 2004 - 2022 by INTEST, All Rights Reserved. 
 * FilePath   : app/extend/uds/server/uds_routine_control.c
 * Date       : 2024-07-02 16:59:00  
 * Author     : 
 * Description: 
*************************************************************************/
#include "uds_server.h"
#include "uds_file.h"
#include "uds_define.h"
#include "global.h"
#include "uds_eflash.h"
#include "../../midware/cfg/cfg_api.h"
#include "../../midware/cfg/cfg_para.h"
#include "../../midware/flash/flash.h"
#include "../../midware/exflash/exflash.h"
#include "sbox_driver.h"

Boot_Info BootBuffer;
extern uint8_t AllIsOk_GoToUpdateBoot;
extern void copytoboot(int update_retry);

/* RoutineControl Type */
#define StartRoutine      0x01
#define Requestrunresult  0x03

/* RoutineIdentifier */
#define   CheckRoutine                     0x0202

#define   CheckProgrammingPreconditions    0x0203  //缂栫▼鏉′欢妫�鏌�
#define   EraseMemory                      0xFF00  //鎿﹂櫎瀛樺偍鍣�
#define   CheckProgrammingDependencies     0xFF01  //缂栫▼渚濊禆鍏崇郴妫�鏌�
#define   SecuritySignatureverification    0xDD02  //瀹夊叏绛惧悕鏍￠獙
#define   VersionInstallation              0xDD03  //鐗堟湰瀹夎
#define   VersionSwitchover                0xDD04  //鐗堟湰鍒囨崲
#define   SwitchOverPrevention             0xDD0F  //闃绘鍒囧尯


extern uint8_t uds_ecu_get_Voltage(void);
extern uint8_t uds_ecu_get_PRNDGearAct(void);
extern uint32_t Get_VIN_VOL();
extern uint8_t uds_get_ota_satues();

int UDS_SRV_RoutineControl(uint8_t *pdu_data, int pdu_dlc, uint8_t *res, int res_len)
{
    uint8_t i;
    uint32_t funvalue = 0;
    int m = 0;

    uint8_t memoryAddressLength = 0, memorySizeLength = 0;

    if (pdu_dlc < 4)
    {
        return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
    }
    else
    {

        if (pdu_data[1] == StartRoutine)
        {
            funvalue = (pdu_data[2] << 8) + pdu_data[3];

            if ((funvalue != CheckProgrammingPreconditions) && (Get_SecurityAccess() == 0))
            {
                return uds_negative_response(res, res_len, pdu_data[0], NRC_SecurityAccessDenied);
            }
            
//            Debug_Printf(PRINT_LEVEL_LOG, "funvalue: 0x%x\r\n", funvalue);
            switch (funvalue)
            {
               case CheckProgrammingPreconditions:
                   if (pdu_dlc != 4)
                   {
                	   return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
                   }
                   res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
                   res[m++] = pdu_data[1];
                   res[m++] = pdu_data[2];
                   res[m++] = pdu_data[3];

                   Debug_Printf(PRINT_LEVEL_LOG,"speed : %f\r\n",uds_ecu_get_VehicleSpeed());
                   Debug_Printf(PRINT_LEVEL_LOG,"PRND  : %d\r\n",uds_ecu_get_PRNDGearAct());
                   Debug_Printf(PRINT_LEVEL_LOG,"vol   : %d(%d mv)\r\n",uds_ecu_get_Voltage(), Get_VIN_VOL());
                   Debug_Printf(PRINT_LEVEL_LOG,"ota   : %d\r\n",uds_get_ota_satues());
                   /* 鐢靛帇寮傚父銆佽溅閫熷ぇ浜�5km锛屼笉鍙埛鍐� */
                   if(uds_ecu_get_VehicleSpeed() > 5)
                   {
                	   res[m++] = 0x03;
                	   uds_eflash_set_opt_st(EFLASH_C_CHECKPRO, 0);
                	   m_log("uds_ecu_get_VehicleSpeed() > 5, CheckProgrammingPreconditions faild.\r\n");
                   }
                   else if(uds_ecu_get_PRNDGearAct() != 1)
                   {
                	   res[m++] = 0x05;
                	   uds_eflash_set_opt_st(EFLASH_C_CHECKPRO, 0);
                	   m_log("uds_ecu_get_PRNDGearAct() != 1(P)\r\n");
                   }
                   else if(uds_ecu_get_Voltage() != 0)
                   {
                	   res[m++] = 0x02;
                	   uds_eflash_set_opt_st(EFLASH_C_CHECKPRO, 0);
                	   m_log("uds_ecu_get_Voltage() != 0(9~16V)\r\n");
                   }
                   else if(uds_get_ota_satues() == 1)
                   {
                	   res[m++] = 0x01;
                	   uds_eflash_set_opt_st(EFLASH_C_CHECKPRO, 0);
                	   m_log("uds_get_ota_satues() = %d\r\n", uds_get_ota_satues());
                   }
                   else
                   {
                	   /* 缂栫▼妫�娴嬮�氳繃 */
                	   res[m++] = 0x00;
                	   unsigned int length = 4;
                	   int cnt = 0;
                	   cfg_get_para(CFG_ITEM_DEPENDECY_CHECK, &cnt, &length);
                	   ++cnt;
                	   cfg_set_para(CFG_ITEM_DEPENDECY_CHECK, &cnt, length);

//                	   uint8_t gotoboot = 0x31;
//                	   cfg_set_para(CFG_ITEM_GOTOBOOT, &gotoboot, 1);

//                	   Flash_SE(0x10000000);

                	   STAY_IN_BOOT0_Info data = {0xA5};
                	   StayInBoot_write(&data);

                       BackUp_Info BackUp = {0xA5};
                       BackUp_write(&BackUp);

                	   char backsoft[24] = {0};                                  //杩涜鍒峰啓鏃讹紝璁板綍褰撳墠鐨勭増鏈俊鎭�
                	   memcpy(backsoft, ECU_SVER, strlen(ECU_SVER));
                	   for(uint8_t i = strlen(ECU_SVER); i < 24; i++)
                	   {
                		   backsoft[i] = 0x20;
                	   }
                	   cfg_set_para(CFG_ITEM_BACKSOFT, backsoft, 24);

                       uds_eflash_set_opt_st(EFLASH_C_CHECKPRO, 1);
                       uds_eflash_set_opt_st(EFLASH_REQ_TRANSFER, 0);
                   }

                   return m;
                   break;
               case EraseMemory:
                   if (uds_eflash_get_opt_st(EFLASH_ERASEMEMORY) == 0)
                    {
                       return uds_negative_response(res, res_len, pdu_data[0], NRC_GeneralProgrammingFailure);
                    }
                     else
                    {
                        uds_eflash_set_opt_st(EFLASH_C_ERASERMEMORY, 1);
                        memoryAddressLength = pdu_data[4] & 0x0f;
                        memorySizeLength = (pdu_data[4] >> 4) & 0x0f;
                        for (i = 0; i < memoryAddressLength; i++)
                        {
                           TransferDataConfig.ErasememoryAddress = (TransferDataConfig.ErasememoryAddress << (i * 8));
                           TransferDataConfig.ErasememoryAddress |= pdu_data[5 + i];
                        }
                        for (i = 0; i < memorySizeLength; i++)
                        {
                           TransferDataConfig.ErasememorySize = (TransferDataConfig.ErasememorySize << (i * 8));
                           TransferDataConfig.ErasememorySize |= pdu_data[5 + memoryAddressLength + i];
                        }

                        res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
                        res[m++] = pdu_data[1];
                        res[m++] = pdu_data[2];
                        res[m++] = pdu_data[3];
                        res[m++] = 0;
                        return m;
                    }
                    break;
               case CheckProgrammingDependencies:
                   res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
                   res[m++] = pdu_data[1];
                   res[m++] = pdu_data[2];
                   res[m++] = pdu_data[3];
                   if ((uds_eflash_get_opt_st(EFLASH_ERASEMEMORY) == 1) && (uds_eflash_get_opt_st(EFLASH_C_APP) == 1))
                   {
                       uds_eflash_set_opt_st(EFLASH_C_DEP, 1);
                       res[m++] = 0;
                   }
                   else
                   {
                       res[m++] = 1;
                   }
                    return m;
                    break;
//               case SwitchOverPrevention:
//                   res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
//                   res[m++] = pdu_data[1];
//                   res[m++] = pdu_data[2];
//                   res[m++] = pdu_data[3];
//
////                   uint8_t autopart = 0x30;
////                   cfg_set_para(CFG_ITEM_AUTO_PART, &autopart, 1);
//                   return m;
//                   break;
               case SecuritySignatureverification:
                   res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
                   res[m++] = pdu_data[1];
                   res[m++] = pdu_data[2];
                   res[m++] = pdu_data[3];

                   res[m++] = 0x00;

            	   return m;
            	   break;
//				case VersionSwitchover:
//                   res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
//                   res[m++] = pdu_data[1];
//                   res[m++] = pdu_data[2];
//                   res[m++] = pdu_data[3];
//
//                   res[m++] = 0x00;
//
//				   Flash_SE(0x1000A000);
//
//				   uint8_t data[8] = {0xA2};
//				   Flash_WriteBufferDirect(data, 0x1000A000, 8);  //閺囧瓨鏁奸崚鍡楀隘閺嶅洤绻�

//
//            	   return m;
//            	   break;
                default:
                    return uds_negative_response(res, res_len, pdu_data[0], NRC_RequestOutOfRange);
            }

        }
        else if(pdu_data[1] == Requestrunresult)
        {
            funvalue = (pdu_data[2] << 8) + pdu_data[3];

            if ((funvalue != CheckProgrammingPreconditions) && (Get_SecurityAccess() == 0))
            {
                return uds_negative_response(res, res_len, pdu_data[0], NRC_SecurityAccessDenied);
            }

//            Debug_Printf(PRINT_LEVEL_LOG, "funvalue: 0x%x", funvalue);
            switch (funvalue)
            {
//				case VersionSwitchover:
//					res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
//					res[m++] = pdu_data[1];
//					res[m++] = pdu_data[2];
//					res[m++] = pdu_data[3];
//
//					if(AllIsOk_GoToUpdateBoot == 1)
//					{
//						res[m++] = 0x00;
//					}
//					else
//					{
//						res[m++] = 0x02;
//					}
//
////				  	if(PamBuffer.BootValid == 0x01 /*&& AllIsOk_GoToUpdateBoot*/)
////				  	{
////				  		Debug_Printf(PRINT_LEVEL_LOG,"update copy start. %d\r\n", xTaskGetTickCount());
////				  		if(memcpy(PamBuffer.BootHash256, PamBuffer.BootLastHash256, 32))
////				  		{
////				  			copytoboot();
////
////				  			memcpy(PamBuffer.BootLastHash256, PamBuffer.BootHash256, 32);
////				  			WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
////				  		}
////				  		else
////				  		{
////				  			PamBuffer.BootValid = 0x02;   //APP瀹稿弶娲块弬锟�
////				  			WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
////				  		}
////				  		Debug_Printf(PRINT_LEVEL_LOG,"update copy end. %d\r\n", xTaskGetTickCount());
////
////				  		AllIsOk_GoToUpdateBoot = 0;
////				  	}
//
//				   return m;
//				   break;
                default:
                    return uds_negative_response(res, res_len, pdu_data[0], NRC_RequestOutOfRange);
            }
        
		}
        else
        {
            return uds_negative_response(res, res_len, pdu_data[0], NRC_SubFuncationNotSupported);
        }
    }
    return m;
}
