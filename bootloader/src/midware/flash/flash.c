/*
 * Copyright (c) INTEST. All rights reserved
 * You should have received a copy of the License along with this program.
 * If not, see <http://www.intest.cn>.
 */
#include "./flash.h"
#include "sbox_driver.h"

/*定义PamBuffer存储用户信息*/
__attribute__ ((section(".my_data1")))Param_Info PamBuffer;
/*读写exflash函数*/
extern int write_workflash(uint8_t* buf, unsigned int addr, unsigned int WriteNum);
extern int read_workflash(uint8_t* buf, unsigned int addr, unsigned int WriteNum);

extern int WriteIntWorkFlash(uint8_t* buf, unsigned int addr, unsigned int WriteNum);
extern int ReadIntWorkFlash(uint8_t* buf, unsigned int addr, unsigned int ReadNum);
/*****************************************************************************
 *Function   :deafult_param_info
 *Description:初始化PamBuffer信息
 *****************************************************************************/
extern    int write_updateflash(uint8_t *pBuffer, unsigned int addr, unsigned int size);
extern int read_updateflash(uint8_t* pBuffer, unsigned int addr, unsigned int size);
void deafult_param_info(){
    PamBuffer.config_param.num_message=500;
    PamBuffer.config_param.val_message= PamBuffer.config_param.num_message;
    memcpy(PamBuffer.config_param.vin,"ABCDEFGH123456789",17);
}
/*****************************************************************************
 *Function   :       write_updateflash
 *Description:       写入升级包
 *Notes      :
 * @param[in] pBuffer    写入数据buffer
 * @param[in] addr       写入地址
 * @param[in] size       写入大小
 * @return      
 *****************************************************************************/
extern int write_uds_workflash(uint8_t* buf, unsigned int addr, unsigned int WriteNum);
int write_updateflash(uint8_t *pBuffer, unsigned int addr, unsigned int size)
{
    write_uds_workflash((uint8_t*)pBuffer,addr,size);
    return 1;
}
/*****************************************************************************
 *Function   :       read_updateflash
 *Description:       读取升级包
 *Notes      :
 * @param[out] pBuffer   读取数据buffer
 * @param[in] addr       读取地址
 * @param[in] size       读取大小
 * @return      
 *****************************************************************************/
extern int read_uds_workflash(uint8_t* buf, unsigned int addr, unsigned int WriteNum);
int read_updateflash(uint8_t* pBuffer, unsigned int addr, unsigned int size)
{
    read_uds_workflash((uint8_t*)pBuffer,addr, size);
    return 1;
}
/*****************************************************************************
 *Function   :       isFlashBlockStartAddr
 *Description:       判断是否是块的首地址
 *Notes      :
 * @param[in] SectorAddr       flash地址
 * @return      
 *****************************************************************************/
int isFlashBlockStartAddr(unsigned int SectorAddr)//0x2000 K3的挂的flash为8K一块
{
    if((SectorAddr)%(8*1024))
    {
      return 0;
    }
    else 
    {
      return 1;
    }
}

#define FLS_MASTER_ID                (0U)
#define FLS_W_MAX_LEN 	(128U)
extern C40_Ip_StatusType C40_Ip_Status ;
extern C40_Ip_VirtualSectorsType vSector ;
static unsigned char flash_buf_write[128 + 32];

int Flash_Write(unsigned char *pBuffer, unsigned int WriteAddr, unsigned int WriteNum)
{
	if(WriteNum > FLS_W_MAX_LEN)
	{
		return 0;
	}
	C40_Ip_Status = C40_Ip_MainInterfaceWrite(WriteAddr,WriteNum,(const uint8 *)pBuffer,FLS_MASTER_ID);
//	while(C40_IP_STATUS_SUCCESS != C40_Ip_Status);
	do
	{
		C40_Ip_Status = C40_Ip_MainInterfaceWriteStatus();
	}
	while (C40_IP_STATUS_BUSY == C40_Ip_Status);

	return 1;
}
int Flash_WriteBufferDirect(unsigned char *pBuffer, unsigned int WriteAddr, unsigned int WriteNum)
{
    unsigned int num;
    for(int i = 0;i*FLS_W_MAX_LEN < WriteNum;i++)
    {
    	num = (WriteNum-i*FLS_W_MAX_LEN) > FLS_W_MAX_LEN ? FLS_W_MAX_LEN : (WriteNum-i*FLS_W_MAX_LEN);
    	memcpy((void*)flash_buf_write,(void*)pBuffer + (i * FLS_W_MAX_LEN), num);

    	Flash_Write((const uint8 *)flash_buf_write, WriteAddr+i*128, num);
    }

    return 1;
}
int FLASH_READ(unsigned int addr, unsigned int len, unsigned char* rx_buf)
{
//读数据
	C40_Ip_Status = C40_Ip_Read(addr,len,rx_buf);
	while(C40_IP_STATUS_SUCCESS != C40_Ip_Status);

	return C40_Ip_Status;
}
int Flash_SE(unsigned int SectorAddr)
{

	//获取扇区地址
	vSector = C40_Ip_GetSectorNumberFromAddress(SectorAddr);
	/* Unlock sector */
	if (C40_IP_STATUS_SECTOR_PROTECTED == C40_Ip_GetLock(vSector))
	{
		C40_Ip_Status = C40_Ip_ClearLock(vSector, FLS_MASTER_ID);
		if(C40_IP_STATUS_SUCCESS != C40_Ip_Status)
		{
			return 0;
		}
	}

	C40_Ip_Status = C40_Ip_MainInterfaceSectorErase(vSector, FLS_MASTER_ID);
	do
	{
//		TestDelay(50000);
		C40_Ip_Status = C40_Ip_MainInterfaceSectorEraseStatus();
	}
	while(C40_IP_STATUS_BUSY == C40_Ip_Status);

	if(C40_IP_STATUS_SUCCESS == C40_Ip_Status)
    return 1;
	else
		return 0;
}

int WriteIntWorkFlash(uint8_t* buf, unsigned int addr, unsigned int WriteNum)
{
	if(isFlashBlockStartAddr(addr))
	{
		if(Flash_SE(addr))
		{

		}
		else
		{
			return 0;
		}
	}

	Flash_WriteBufferDirect(buf, addr, WriteNum);  //1 is ok
}

int ReadIntWorkFlash(uint8_t* buf, unsigned int addr, unsigned int ReadNum)
{
	return FLASH_READ(addr, ReadNum, buf);  //0 is ok
}


void boardreset_norflash_deinit(void){
}

void board_norflash_deinit(void){
    return;
}
/*****************************************************************************
 *Function   :       clearworkflash
 *Description:       清除workflash，初始化其参数   
 *****************************************************************************/
void clearworkflash(void)
{
    memset((void*)&PamBuffer,0,sizeof(Param_Info));
    PamBuffer.reflash = 0x12345678;
    PamBuffer.sys_param.bootparam = 0xAA55AA00;
    PamBuffer.endflash =0x87654321;
    Debug_Printf(PRINT_LEVEL_LOG," clearworkflash OK!\r\n");
    WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
}
/*****************************************************************************
 *Function   :       InitParamBuf
 *Description:       加载PamBuffer参数
 *****************************************************************************/
void InitParamBuf(void)
{ 
    ReadIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE, sizeof(Param_Info));
//    if((PamBuffer.reflash !=0x12345678)&&(PamBuffer.endflash !=0x87654321))
//    {
//        Debug_Printf(PRINT_LEVEL_LOG,"clearworkflash\n\r");
//        clearworkflash();
//        ReadIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE, sizeof(Param_Info));
//    }
//    Debug_Printf(PRINT_LEVEL_LOG,"rebootcount=%u\n\r",PamBuffer.sys_param.rebootcount);
//    PamBuffer.sys_param.rebootcount ++;
//    WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
}
