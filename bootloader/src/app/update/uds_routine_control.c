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
#include "../midware/hse/HseTest.h"
#include "../midware/exflash/exflash.h"

__attribute__ ((section(".my_data1")))uint8_t CheckUpdateFileHash256[32] = {0x00};
extern __attribute__ ((section(".my_data1")))uint8_t UpdateFileHash256[32];
extern int CurrentTransferAddr;

/* RoutineControl Type */
#define StartRoutine      0x01
#define Requestrunresult  0x03

/* RoutineIdentifier */
#define   CheckRoutine                     0x0202

#define   CheckProgrammingPreconditions    0x0203  //编程条件检查
#define   EraseMemory                      0xFF00  //擦除存储器
#define   CheckProgrammingDependencies     0xFF01  //编程依赖关系检查
#define   SecuritySignatureverification    0xDD02  //安全签名校验
#define   VersionInstallation              0xDD03  //版本安装
#define   VersionSwitchover                0xDD04  //版本切换
#define   SwitchOverPrevention             0xDD0F  //阻止切区

extern uint8_t uds_ecu_get_Voltage(void);
extern uint8_t uds_ecu_get_PRNDGearAct(void);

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

//                   if(uds_ecu_get_VehicleSpeed() > 1.0)
//                   {
//                	   res[m++] = 0x03;
//                   }
//                   else if(uds_ecu_get_Voltage() >= 9 && uds_ecu_get_Voltage() <= 16)
//                   {
//                	   res[m++] = 0x02;
//                   }
//                   else if(uds_ecu_get_PRNDGearAct() != 1)
//                   {
//                	   res[m++] = 0x05;
//                   }
//                   if(uds_ecu_get_Voltage() >= 9 && uds_ecu_get_Voltage() <= 16)
//                   {
//                	   res[m++] = 0x02;
//                   }
//                   else
                   {
                	   /* 编程检测通过 */
                	   res[m++] = 0x00;
                	   unsigned int length = 4;
                	   int cnt = 0;
                	   cfg_get_para(CFG_ITEM_DEPENDECY_CHECK, &cnt, &length);
                	   ++cnt;
                	   cfg_set_para(CFG_ITEM_DEPENDECY_CHECK, &cnt, length);
                   }

                   uds_eflash_set_opt_st(EFLASH_C_CHECKPRO, 1);
                   uds_eflash_set_opt_st(EFLASH_REQ_TRANSFER, 0);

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

                        TransferDataConfig.ErasememoryAddress = 0;
                        TransferDataConfig.ErasememorySize = 0;

                        for (i = 0; i < memoryAddressLength; i++)
                        {
//                           TransferDataConfig.ErasememoryAddress = (TransferDataConfig.ErasememoryAddress << (i * 8));
                           TransferDataConfig.ErasememoryAddress |= (pdu_data[5 + i] << ((memoryAddressLength -1 - i) * 8));
                        }
                        for (i = 0; i < memorySizeLength; i++)
                        {
//                           TransferDataConfig.ErasememorySize = (TransferDataConfig.ErasememorySize << (i * 8));
                           TransferDataConfig.ErasememorySize |= (pdu_data[5 + memorySizeLength + i] << ((memorySizeLength -1 - i) * 8));
                        }

//                        Debug_Printf(PRINT_LEVEL_LOG,"TransferDataConfig.ErasememoryAddress11 = %x\r\n", TransferDataConfig.ErasememoryAddress);

//                 	    unsigned int length = 1;
//                 	    uint8_t currentpart = 0;
//                 	    cfg_get_para(CFG_ITEM_CURRENT_PART, &currentpart, &length);

//                        if((currentpart == 'A' && TransferDataConfig.ErasememoryAddress == EFLASH_APP_ADDR)
//                        		|| (currentpart == 'B' && TransferDataConfig.ErasememoryAddress == EFLASH_APP_ADDR_B))
//                        {
//                        	/*
//                        	 * 2024/10/29锛孋lient sends new documents
//                        	 * part A ---> 0x00500000
//                        	 * part B ---> 0x00510000
//                        	 * Do not allow zone A to brush zone A
//                        	 * Or zone B to brush zone B
//                        	 */
//                        	return uds_negative_response(res, res_len, pdu_data[0], NRC_ConditionsNotCorrect);
//                        }

//                        if(TransferDataConfig.ErasememoryAddress != EFLASH_APP_ADDR
//                        		&& TransferDataConfig.ErasememoryAddress != EFLASH_APP_ADDR_B
//								&& TransferDataConfig.ErasememoryAddress != EFLASH_DRIVER_ADDR)
//                        {
//                        	/*
//                        	 * 2024/10/29锛孖nvalid address erasure
//                        	 */
////                        	Debug_Printf(PRINT_LEVEL_LOG,"TransferDataConfig.ErasememoryAddress22 = %x\r\n", TransferDataConfig.ErasememoryAddress);
//                        	return uds_negative_response(res, res_len, pdu_data[0], NRC_RequestOutOfRange);
//                        }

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
//                   if ((uds_eflash_get_opt_st(EFLASH_ERASEMEMORY) == 1) && (uds_eflash_get_opt_st(EFLASH_C_APP) == 1))
                   {
                       uds_eflash_set_opt_st(EFLASH_C_DEP, 1);
                       res[m++] = 0;

//                	   Flash_SE(0x10002000);
//
//                	   uint8_t data[8] = {0xA1};
//                	   Flash_WriteBufferDirect(data, 0x10002000, 8);     //涓嬭浇瀹屾垚鏍囧織
                   }
//                   else
//                   {
//                       res[m++] = 1;
//                   }

            	   Flash_SE(0x10002000);

            	   uint8_t data[8] = {0xA1};
            	   Flash_WriteBufferDirect(data, 0x10002000, 8);     //下载完成标志

//            	   /*验签的流程临时放在这里*/
//				   PamBuffer.Appvalid = 0x01;
//				   PamBuffer.BootValid = 0x01;
//				   WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));

                    return m;
                    break;
               case SwitchOverPrevention:
                   res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
                   res[m++] = pdu_data[1];
                   res[m++] = pdu_data[2];
                   res[m++] = pdu_data[3];

//                   uint8_t autopart = 0x30;   //0x30 阻止自动切区
//                   cfg_set_para(CFG_ITEM_AUTO_PART, &autopart, 1);

            	   Flash_SE(0x10006000);

            	   uint8_t data2[8] = {0x30};                         //0x30 阻止自动切区
            	   Flash_WriteBufferDirect(data2, 0x10006000, 8);

            	   Flash_SE(0x10002000);

            	   uint8_t data1[8] = {0xA1};
            	   Flash_WriteBufferDirect(data1, 0x10002000, 8);     //下载完成标志

                   return m;
                   break;
               case SecuritySignatureverification:
           		   memcpy(&HASH_OUT[0], &pdu_data[4], 32);

//           		   if(HseRsa4096pss(UpdateFileHash256, pdu_dlc - 4) != HSE_SRV_RSP_OK)
//           		   {
//           			   Debug_Printf(PRINT_LEVEL_LOG, "HseRsa4096pss Error!!!\r\n");
//
//                       res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
//                       res[m++] = pdu_data[1];
//                       res[m++] = pdu_data[2];
//                       res[m++] = pdu_data[3];
//
//    				   res[m++] = 0x01;
//
//    				   if(EFLASH_APP_ADDR == CurrentTransferAddr
//    						   || EFLASH_APP_ADDR_B == CurrentTransferAddr)
//    				   {
//        				   PamBuffer.Appvalid = 0x00;
////        				   WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
//        				   CurrentTransferAddr = 0;
//
////                           PamBuffer.BackUpValid = 0x00;
////		                   WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
//    				   }
//    				   else if(EFLASH_DRIVER_ADDR == CurrentTransferAddr)
//    				   {
//        				   PamBuffer.BootValid = 0x00;
////        				   WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
//        				   CurrentTransferAddr = 0;
//    				   }
//
//    				   //return m;   //鐩墠璺宠繃浜嗘牎楠岄敊璇繑鍥烇紝鏈�缁堣寰楁敼鍥�
//           		   }

                   res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
                   res[m++] = pdu_data[1];
                   res[m++] = pdu_data[2];
                   res[m++] = pdu_data[3];

				   res[m++] = 0x00;

				   if(EFLASH_APP_ADDR == CurrentTransferAddr)
				   {
    				   PamBuffer.Appvalid = 0x01;
//    				   WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
    				   CurrentTransferAddr = 0;
				   }
				   else if(EFLASH_DRIVER_ADDR == CurrentTransferAddr)
				   {
    				   PamBuffer.BootValid = 0x01;
//    				   WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
    				   CurrentTransferAddr = 0;
				   }

                   PamBuffer.BackUpValid = 0x00;
                   WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));

            	   return m;
            	   break;
				case VersionSwitchover:
					res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
					res[m++] = pdu_data[1];
					res[m++] = pdu_data[2];
					res[m++] = pdu_data[3];

					res[m++] = 0x00;

				   Flash_SE(0x10002000);

				   uint8_t tmpdata[8] = {0xA1};
				   Flash_WriteBufferDirect(tmpdata, 0x10002000, 8);  //更改分区标志

//				    uint8_t CurrentPart = 0;
//				    uint8_t CurrentPartLen = 1;
//				    cfg_get_para(CFG_ITEM_CURRENT_PART, &CurrentPart, &CurrentPartLen);
//
//				    if(CurrentPart == 0x41)
//				    {
//					    uint8_t TmpCurrentPart = 0x42;
//					    cfg_set_para(CFG_ITEM_CURRENT_PART, &TmpCurrentPart, 1);
//				    }
//				    else if(CurrentPart == 0x42)
//				    {
//					    uint8_t TmpCurrentPart = 0x41;
//				  	    cfg_set_para(CFG_ITEM_CURRENT_PART, &TmpCurrentPart, 1);
//				    }

				   return m;
				   break;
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
				case VersionSwitchover:
					res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
					res[m++] = pdu_data[1];
					res[m++] = pdu_data[2];
					res[m++] = pdu_data[3];

					res[m++] = 0x00;

				   return m;
				   break;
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
