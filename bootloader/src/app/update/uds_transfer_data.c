/*************************************************************************
 * Copyright (c) 2004 - 2022 by INTEST, All Rights Reserved. 
 * FilePath   : app/extend/uds/server/uds_transfer_data.c
 * Date       : 2024-07-02 16:59:00  
 * Author     : 
 * Description: 
*************************************************************************/
#include  "uds_define.h"
#include  "uds_file.h"
#include  "string.h"
#include  "uds_server.h"

#include  "uds_eflash.h"
#include  "global.h"
#include "../midware/exflash/exflash.h"
#include "../midware/flash/flash.h"
#include "../midware/uds_new/uds_queue.h"
#include "../midware/flash/flash.h"
#include "../midware/hse/HseTest.h"
#include "../midware/can/can.h"

unsigned char transfer_data_error_flag = 0;
__attribute__ ((section(".my_data1")))uint8_t UpdateFileHash256[32] = {0x00};
__attribute__ ((section(".my_data1")))uint8_t tmpdata2[1024] = {0x00};
__attribute__ ((section(".my_data1")))uint8_t tmpdata3[1024] = {0x00};

extern int WriteTheExflashAddr;
extern UdsQueue udsqueue;
extern uint8_t HseInitFlag;

int Nrc22Response()
{
	uint8_t data[8] = {0};

	data[0] = 0x03;
	data[1] = 0x7F;
	data[2] = 0x36;

    data[3] = 0x22;
    data[4] = 0xCC;
    data[5] = 0xCC;
    data[6] = 0xCC;
    data[7] = 0xCC;

    CAN_dbc_data_t can_buf = {0};
    can_buf.id      = 0x689;
    can_buf.len        = 8;
    can_buf.type       = 0;
    can_buf.format     = 0;
    can_buf.isCANFDFrame      = 1;
    can_buf.time = 0;
	memcpy(can_buf.data, data, 8);
    can_send(can_buf);

    return 3;
}

void BackupCopy()
{
	int AppAddr = 0x00500000;

	/* 每次升级将 code 拷贝至外部 BACKUP_FLASH_BASE */
	static int ExflashAppAddrTmp = BACKUP_FLASH_BASE;
	if(!FLASH_READ(AppAddr, 1024, tmpdata3))
	{

	}

	if(SpiFlash_bankcheck(ExflashAppAddrTmp) == 1)
	{
		if(clear_uds_workflash(ExflashAppAddrTmp) == 1)
		{
			Debug_Printf(PRINT_LEVEL_LOG, "clear flash error, address = %x\r\n", ExflashAppAddrTmp);
		}
	}

	if (write_updateflash(tmpdata3, ExflashAppAddrTmp, 1024) == 1)
	{
		ExflashAppAddrTmp += 1024;
	}
}

void CopyToIntFlash(uint8_t *tmpdata)
{
	if(isFlashBlockStartAddr(WriteTheExflashAddr))
	{
		if(Flash_SE(WriteTheExflashAddr))
		{

		}
	}
	Flash_WriteBufferDirect(tmpdata, WriteTheExflashAddr, 1024);
}

void save_recv_update_to_exflash(uint8_t *data, int len)
{
	if(EFLASH_APP_ADDR == TransferDataConfig.ProgrammemoryAddress
			|| EFLASH_APP_ADDR_B == TransferDataConfig.ProgrammemoryAddress)
	{
		if(TransferDataConfig.ProgrammemorySize == TransferDataConfig.datasize)
		{
//			Debug_Printf(PRINT_LEVEL_LOG,"byte ok, len = %d\r\n", len);
			if(HseHashFinish(data, len) != HSE_SRV_RSP_OK)
			{
				Debug_Printf(PRINT_LEVEL_LOG, "HseHashFinish Error!!!\r\n");
				return Nrc22Response();
			}
			memcpy(UpdateFileHash256, &HASH_OUT[0], 32);

			memcpy(PamBuffer.AppLastHash256, PamBuffer.AppHash256, 32);
			memcpy(PamBuffer.AppHash256, UpdateFileHash256, 32);
			WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));

			Debug_Printf(PRINT_LEVEL_LOG,"APP UpdateFileHash256 : \r\n");
			for(uint8_t i = 0; i< 32; i++)
			{
				Debug_Printf(PRINT_LEVEL_LOG,"%02x ", UpdateFileHash256[i]);
			}
			Debug_Printf(PRINT_LEVEL_LOG,"\r\n");

			uint8_t BagNum = len / 1024;
			int BagLeft = len - (BagNum * 1024);
			for(uint8_t i = 0; i < BagNum; i++)
			{
				// BackupCopy();
				CopyToIntFlash(&data[i * 1024]);

				WriteTheExflashAddr += 1024;
			}

			if(BagLeft > 0)
			{
				memset(tmpdata3, 0x00, 1024);
				memcpy(tmpdata3, &data[BagNum * 1024], BagLeft);

				// BackupCopy();
				CopyToIntFlash(tmpdata3);
			}

			// /* 备份完整 2024/10/29*/
			// int LastAppSize = PamBuffer.AppFileSize;
			// int CurrentLeft = LastAppSize - TransferDataConfig.ProgrammemorySize;

			// if(CurrentLeft > 0)
			// {
			// 	uint8_t CurrentLeftBag = CurrentLeft / 1024 + 1;
			// 	for(uint8_t i = 0; i < CurrentLeftBag; i++)
			// 	{
			// 		BackupCopy();
			// 	}
			// }

			return;
		}

//		Debug_Printf(PRINT_LEVEL_LOG,"len = %d\r\n", len);
		if(HseHashUpdate(data, len) != HSE_SRV_RSP_OK)
		{
			Debug_Printf(PRINT_LEVEL_LOG, "HseHashUpdate Error!!!\r\n");
			return Nrc22Response();
		}
		else
		{
			uint8_t BagNum = len / 1024;
			for(uint8_t i = 0; i < BagNum; i++)
			{
				// BackupCopy();
				CopyToIntFlash(&data[i * 1024]);

				WriteTheExflashAddr += 1024;
			}
		}
	}
	else if(EFLASH_DRIVER_ADDR == TransferDataConfig.ProgrammemoryAddress)
	{
		if(TransferDataConfig.ProgrammemorySize == TransferDataConfig.datasize)
		{
//			Debug_Printf(PRINT_LEVEL_LOG,"byte ok, len = %d\r\n", len);
			if(HseHashFinish(data, len) != HSE_SRV_RSP_OK)
			{
				Debug_Printf(PRINT_LEVEL_LOG, "HseHashFinish Error!!!\r\n");
				return Nrc22Response();
			}
			memcpy(UpdateFileHash256, &HASH_OUT[0], 32);

			memcpy(PamBuffer.BootLastHash256, PamBuffer.BootHash256, 32);
			memcpy(PamBuffer.BootHash256, UpdateFileHash256, 32);
			WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));

			Debug_Printf(PRINT_LEVEL_LOG,"BOOT UpdateFileHash256 : \r\n");
			for(uint8_t i = 0; i< 32; i++)
			{
				Debug_Printf(PRINT_LEVEL_LOG,"%02x ", UpdateFileHash256[i]);
			}
			Debug_Printf(PRINT_LEVEL_LOG,"\r\n");

			uint8_t BagNum = len / 1024;
			int BagLeft = len - (BagNum * 1024);
//			Debug_Printf(PRINT_LEVEL_LOG,"boot BagLeft = %d ", BagLeft);

			for(uint8_t j = 0; j < BagNum; j++)
			{
				if(SpiFlash_bankcheck(WriteTheExflashAddr) == 1)
				{
					if(clear_uds_workflash(WriteTheExflashAddr) == 1)
					{
						Debug_Printf(PRINT_LEVEL_LOG, "clear flash error, address = %x\r\n", WriteTheExflashAddr);
					}
				}

				if (write_updateflash(&data[j * 1024], WriteTheExflashAddr, 1024) == 1)
				{
					WriteTheExflashAddr += 1024;
				}
				else
				{
					Debug_Printf(PRINT_LEVEL_LOG, "write flash error, address = %x\r\n", WriteTheExflashAddr);
				}
			}

			if(BagLeft > 0)
			{
				if(SpiFlash_bankcheck(WriteTheExflashAddr) == 1)
				{
					if(clear_uds_workflash(WriteTheExflashAddr) == 1)
					{
						Debug_Printf(PRINT_LEVEL_LOG, "clear flash error, address = %x\r\n", WriteTheExflashAddr);
					}
				}

				memset(tmpdata2, 0x00, 1024);
				memcpy(tmpdata2, &data[BagNum * 1024], BagLeft);

				if (write_updateflash(tmpdata2, WriteTheExflashAddr, 1024) == 1)
				{
//					WriteTheExflashAddr += 1024;
				}
				else
				{
					Debug_Printf(PRINT_LEVEL_LOG, "write flash error, address = %x\r\n", WriteTheExflashAddr);
				}
			}

			return;
		}

//		Debug_Printf(PRINT_LEVEL_LOG,"len = %d\r\n", len);
		if(HseHashUpdate(data, len) != HSE_SRV_RSP_OK)
		{
			Debug_Printf(PRINT_LEVEL_LOG, "HseHashUpdate Error!!!\r\n");
			return Nrc22Response();
		}
		else
		{
			uint8_t BagNum = len / 1024;
			for(uint8_t i = 0; i < BagNum; i++)
			{
				if(SpiFlash_bankcheck(WriteTheExflashAddr) == 1)
				{
					if(clear_uds_workflash(WriteTheExflashAddr) == 1)
					{
						Debug_Printf(PRINT_LEVEL_LOG, "clear flash error, address = %x\r\n", WriteTheExflashAddr);
					}
				}

				if (write_updateflash(&data[i * 1024], WriteTheExflashAddr, 1024) == 1)
				{
					WriteTheExflashAddr += 1024;
				}
				else
				{
					Debug_Printf(PRINT_LEVEL_LOG, "write flash error, address = %x\r\n", WriteTheExflashAddr);
				}

			}
		}
	}

#if 0
	short Len = udsqueue.count;
	short BagNum = Len / 1024;
	short LeftLen = Len % 1024;
	uint8_t update_tmp[1024] = {0x00};

	for(uint8_t i = 0; i < BagNum; i++)
	{
        for(int i = 0; i < 1024; i++)
        {
            update_tmp[i] = uds_dequeue(&udsqueue.data);
        }

        if(SpiFlash_bankcheck(WriteTheExflashAddr) == 1)
        {
            if(clear_uds_workflash(WriteTheExflashAddr) == 1)
            {
                Debug_Printf(PRINT_LEVEL_LOG, "clear flash error, address = %x\r\n", WriteTheExflashAddr);
            }
        }

        if (write_updateflash(update_tmp, WriteTheExflashAddr, 1024) == 1)
        {
        	WriteTheExflashAddr += 1024;
            if(HseHashUpdate(update_tmp, 1024) != HSE_SRV_RSP_OK)
            {
            	Debug_Printf(PRINT_LEVEL_LOG, "HseHashUpdate Error!!!\r\n");
            }
        }
	}

    if(TransferDataConfig.ProgrammemorySize ==  TransferDataConfig.datasize)
    {
    	Debug_Printf(PRINT_LEVEL_LOG, "LeftLen = %d\r\n", LeftLen);
        for(int i = 0; i < LeftLen; i++)
        {
            update_tmp[i] = uds_dequeue(&udsqueue.data);
        }

        if(SpiFlash_bankcheck(WriteTheExflashAddr) == 1)
        {
            if(clear_uds_workflash(WriteTheExflashAddr) == 1)
            {
                Debug_Printf(PRINT_LEVEL_LOG, "clear flash error, address = %x\r\n", WriteTheExflashAddr);
            }
        }

        if (write_updateflash(update_tmp, WriteTheExflashAddr, LeftLen) == 1)
        {
        	WriteTheExflashAddr = BOOT_FLASH_BASE;       //重置为BOOT刷写地址
        	if(HseHashFinish(update_tmp, LeftLen) != HSE_SRV_RSP_OK)
        	{
        		Debug_Printf(PRINT_LEVEL_LOG, "HseHashFinish Error!!!\r\n");
        	}
        	memcpy(UpdateFileHash256, &HASH_OUT[0], 32);

        	Debug_Printf(PRINT_LEVEL_LOG,"update file hash256 : \r\n");
        	for(uint8_t i = 0; i< 32; i++)
        	{
        		Debug_Printf(PRINT_LEVEL_LOG,"%02x ", UpdateFileHash256[i]);
        	}
        	Debug_Printf(PRINT_LEVEL_LOG,"\r\n");
        }
    }
#endif
}

int UDS_SRV_TransferData(uint8_t *pdu_data, int pdu_dlc, uint8_t *res, int res_len)
{
	if(!HseInitFlag)
	{
		Debug_Printf(PRINT_LEVEL_LOG,"Hse is nok!!!\r\n");
		return -1;
	}

    uint8_t  m = 0;
    uint8_t tmpdata[4096] = {0x00};  //6144 8192

    memcpy(tmpdata, &pdu_data[2], 4096);

    if (pdu_dlc - 2 > maxNumberOfBlockLength)
    {
        transfer_data_error_flag = 1;
        return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
    }
    else if ((1 == uds_eflash_get_opt_st(EFLASH_C_FINGERPRINT)) && (1 == uds_eflash_get_opt_st(EFLASH_C_CHECKPRO)))
    {
        //skip request downloads
        if (uds_eflash_get_opt_st(EFLASH_REQ_TRANSFER) == 0)
        {
            transfer_data_error_flag = 1;
            return uds_negative_response(res, res_len, pdu_data[0], NRC_RequstSequenceError);
        }
        
        if((TransferDataConfig.blockSequenceCounter == pdu_data[1] + 1) && (WriteTheExflashAddr != BOOT_FLASH_BASE
        		|| WriteTheExflashAddr != EFLASH_APP_ADDR || WriteTheExflashAddr != EFLASH_APP_ADDR_B))
        {
        	/* 适配重传 2024/10/29 */
        	/* 36 服务一包是N，此处减 1024 * N */
        	WriteTheExflashAddr -= 1024 * 2;   //1024 * 2
        }
        else if (TransferDataConfig.blockSequenceCounter != pdu_data[1])
        {
            {
                transfer_data_error_flag = 1;
                return uds_negative_response(res, res_len, pdu_data[0], NRC_wrongBlockSequenceCounter);
            }
        }

		TransferDataConfig.blockSequenceCounter++;

		TransferDataConfig.datasize += pdu_dlc - 2;

//		for(short i = 0; i < pdu_dlc - 2; i++)
//		{
//			uds_enqueue(&udsqueue.data, pdu_data[2 + i]);

//		}
//		memcpy(tmpdata, &pdu_data[2], pdu_dlc - 2);

//		int len36 = pdu_dlc - 2;
//		for(int i = 0; i < len36; i++)
//		{
//			Debug_Printf(PRINT_LEVEL_LOG,"%02x ", tmpdata[i]);
//			if(i % 64 == 0)
//				Debug_Printf(PRINT_LEVEL_LOG,"\r\n");
//		}
//		Debug_Printf(PRINT_LEVEL_LOG,"\r\n");
        
        /*判断下载地址，确定下载的文件类型*/
        if(EFLASH_APP_ADDR == TransferDataConfig.ProgrammemoryAddress
        		|| EFLASH_APP_ADDR_B == TransferDataConfig.ProgrammemoryAddress)/*如果为APP下载*/
        {
//            Debug_Printf(PRINT_LEVEL_LOG,"EFLASH_APP_ADDR %d", TransferDataConfig.blockSequenceCounter);
            uds_eflash_set_opt_st(EFLASH_C_APPDOWNLOAD, 1);

            save_recv_update_to_exflash(tmpdata, pdu_dlc - 2);
        }
        else if(EFLASH_DRIVER_ADDR == TransferDataConfig.ProgrammemoryAddress)/*如果为flashdriver下载*/
        {
//            Debug_Printf(PRINT_LEVEL_LOG,"EFLASH_DRIVER_ADDR %d", TransferDataConfig.blockSequenceCounter);
            uds_eflash_set_opt_st(EFLASH_C_FLASHDOWNLOAD, 1);

            save_recv_update_to_exflash(tmpdata, pdu_dlc - 2);
        }
        else
        {
            Debug_Printf(PRINT_LEVEL_LOG,"Don't know the type 0x%x", TransferDataConfig.ProgrammemoryAddress);
            return uds_negative_response(res, res_len, pdu_data[0],NRC_UploadDownloadNotAccepted);
        }

//        TransferDataConfig.blockSequenceCounter++;
//
//        TransferDataConfig.datasize += pdu_dlc - 2;
        
        if (TransferDataConfig.datasize > TransferDataConfig.ProgrammemorySize)
        {
            transfer_data_error_flag = 1;
            return uds_negative_response(res, res_len, pdu_data[0], NRC_RequestOutOfRange);
        }

        res[m++] = pdu_data[0] + POS_RESPOND_SID_MASK;
        res[m++] = pdu_data[1];
        //uds_positive_response(res, tUDS->can_id_res, 2, Ar_u8RePDU_DATA);
//        Debug_Printf(PRINT_LEVEL_LOG,"rec data->TransferDataConfig.datasize:%d,TransferDataConfig.blockSequenceCounter:%d\r\n",TransferDataConfig.datasize,TransferDataConfig.blockSequenceCounter);
        return m;
    }
    else
    {
        transfer_data_error_flag = 1;
        return uds_negative_response(res, res_len, pdu_data[0],NRC_UploadDownloadNotAccepted);
    }
}
