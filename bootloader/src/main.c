
#include "global.h"
#include "sbox_driver.h"

#include "./interface/uart/uart_interface.h"
#include "./midware/dbg/dbg.h"

#include "./midware/wdg/wdg.h"
#include "./midware/exflash/exflash.h"
#include "./midware/flash/flash.h"
#include "./midware/can/can.h"
#include "../midware/pm/power.h"
#include "./midware/hse/HseTest.h"
#include "../midware/cfg/cfg_api.h"
#include "../midware/cfg/cfg_para.h"


int app_updata_start_flag = 0;
//__attribute__ ((section(".my_heap"))) uint8_t ucHeap[configTOTAL_HEAP_SIZE];
C40_Ip_StatusType C40_Ip_Status ;
C40_Ip_VirtualSectorsType vSector ;
int sys_start_time;
Boot_Info BootBuffer;
uint8_t tmpdata[1024] = {0};
uint8_t shellupdate = 0x00;
uint8_t GoToBackSoftFlag = 0x00;
uint8_t tmpdata_app_updata[1024] = {0};//flash转存缓存区
int app_file_updata_size=0;//累计app升级文件大小

extern void jump_to_app();

TaskHandle_t HSETask_Handle = NULL;
void HSE_Task(void *pvParameters)
{
    hse_init();
    hse_demo();

    while(1)
    {
    	vTaskDelete(HSETask_Handle);
    }
}

void BackupRun()
{
	int ExflashAppAddr = BACKUP_FLASH_BASE;
	int AppAddr = IMAGE_CODE;

	for(short i = 0; i < 700; i++)
	{
		read_updateflash(tmpdata, ExflashAppAddr, 1024);

		if(isFlashBlockStartAddr(AppAddr))
		{
			if(Flash_SE(AppAddr))
			{
//				Debug_Printf(PRINT_LEVEL_LOG,"flash clear ok.\r\n");
			}
		}
		Flash_WriteBufferDirect(tmpdata, AppAddr, 1024);

		ExflashAppAddr += 1024;
		AppAddr += 1024;
	}
}

void UPDATE_Task(void *pvParameters)
{
	while(1)
	{
		if(GoToBackSoftFlag == 0x01)  //回滚
		{
			Debug_Printf(PRINT_LEVEL_LOG,"update error!!!\r\n");
			Debug_Printf(PRINT_LEVEL_LOG,"back up copy to intflash start. %d\r\n", xTaskGetTickCount());
			BackupRun();
			Debug_Printf(PRINT_LEVEL_LOG,"back up copy to intflash end. %d\r\n", xTaskGetTickCount());

			jump_to_app();
		}
		else if (app_updata_start_flag ==1)
		{
			app_updata_start_flag = 0;

			Debug_Printf(PRINT_LEVEL_LOG,"***start do app updata flash: \r\n");
			int app_file_size=PamBuffer.AppFileSize;//文件总大小
			int bagnum = app_file_size/1024;//一次转1kb，共多少次


			uint32_t ext_flash_addr =  CODE_FLASH_BASE;
			uint32_t int_flash_addr = 0x00500000;
			//将APP从外部flash存入内部flash
			for(int i=0;i<bagnum;i++)
			{
				read_updateflash(tmpdata_app_updata, ext_flash_addr, 1024);
				WriteIntWorkFlash((uint8_t*)&tmpdata_app_updata, int_flash_addr   , 1024) ;

				ext_flash_addr +=1024;
				int_flash_addr +=1024;
			}
			int len =0;
			if(app_file_size%1024 >0)
			{

				len= app_file_size%1024;//最后一次长度
				memset(tmpdata_app_updata,0,(1024-len));
				read_updateflash(tmpdata_app_updata, ext_flash_addr, 1024);

				WriteIntWorkFlash((uint8_t*)&tmpdata_app_updata, int_flash_addr , 1024) ;
			}
			Debug_Printf(PRINT_LEVEL_LOG,"***end do app updata flash! \r\n");
			//升级标志清零
			PamBuffer.sys_param.bootparam = 0xAA55AA00;
			WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));

			jump_to_app();
		}

		vTaskDelay(pdMS_TO_TICKS(2000));
	}
}

void InitSystem_Entry(void *pvParameters)
{
	debuguart_init();

//	PowerCtrlX(V3V3_EN,ON);//外置flash供电，需要稳定后才能读写
//	vTaskDelay(3000UL);

	InitQueue();
	/* initializes Semaphore */
	InitSemaphore();

	SpiFlash_Init();

	InitParamBuf();
	cfg_init_para();

	sys_start_time = xTaskGetTickCount();

	xTaskCreate(Shell_Task, "ShellTask", configMINIMAL_STACK_SIZE * 10, NULL, (tskIDLE_PRIORITY + 2), NULL);
//    xTaskCreate(PM_Task, "PowerManagerTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
//	xTaskCreate(CANFD_Task, "CANFDTask", configMINIMAL_STACK_SIZE*2, NULL, (tskIDLE_PRIORITY + 2), NULL);
//	xTaskCreate(UDS_Task, "UDSTask", configMINIMAL_STACK_SIZE*8, NULL, (tskIDLE_PRIORITY + 2), NULL);
//	xTaskCreate(HSE_Task, "HSETask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 1), &HSETask_Handle);
//	xTaskCreate(UPDATE_Task, "UPDATETask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);

	while(1)
	{
		vTaskDelay(pdMS_TO_TICKS(2000));
	}
}

int main(void)
{

//	while ( FALSE == HSE_CheckStatus(HSE_STATUS_INIT_OK) )
//	{
//		;
//	}
			
    //初始化fls
//	C40_Ip_Status = C40_Ip_Init(&C40_Ip_InitCfg);
//	while(C40_IP_STATUS_SUCCESS != C40_Ip_Status);


        C40_Ip_Status = C40_Ip_Init(&C40_Ip_InitCfg);
        	while(C40_IP_STATUS_SUCCESS != C40_Ip_Status);


//    uint8_t StayInBoot[8] = {0};
//	FLASH_READ(0x10000000, 8, StayInBoot);   //升级时，App跳到Boot，保持再Boot
//
//    uint8_t Download[8] = {0};
//	FLASH_READ(0x10002000, 8, Download);     //升级包传输完成标志，用于 jump start 0， 配合使用自动切区,使 jump 0 仅用于升级情况
//
//    uint8_t AutoPart[8] = {0};
//	FLASH_READ(0x10006000, 8, AutoPart);     //自动切区标志

	Power_Ip_ResetType ret;
	ret = Power_Ip_GetResetReason();


    /*  jump  start 0 -- auto part  */
//	if(AutoPart[0] == 0x31 && Download[0] == 0xA1)    //自动分区
//	{
//	   Flash_SE(0x10002000);
//
//	   uint8_t data[8] = {0x00};
//	   Flash_WriteBufferDirect(data, 0x10002000, 8);  //清除 Download 标志
//
//	   uint8_t CurrentPart = 0;
//	   uint8_t CurrentPartLen = 1;
//	   cfg_get_para(CFG_ITEM_CURRENT_PART, &CurrentPart, &CurrentPartLen);
//
//	   if(CurrentPart == 0x41)
//	   {
//		   uint8_t TmpCurrentPart = 0x42;
//		   cfg_set_para(CFG_ITEM_CURRENT_PART, &TmpCurrentPart, 1);
//	   }
//	   else if(CurrentPart == 0x42)
//	   {
//		   uint8_t TmpCurrentPart = 0x41;
//		   cfg_set_para(CFG_ITEM_CURRENT_PART, &TmpCurrentPart, 1);
//	   }
//
//	   Flash_SE(0x10008000);
//
//	   uint8_t data1[8] = {0xA5};
//	   Flash_WriteBufferDirect(data1, 0x10008000, 8);   //在boot完成包的接收后再次复位，此时给个标志说明本次是升级操作，APP未及时喂狗造成的复位，可回滚
//
//	   jump_to_app();  //自动切区
//	}
//	else if(AutoPart[0] == 0x30 && Download[0] == 0xA1) //阻止自动分区
//	{
//	   Flash_SE(0x10002000);
//
//	   uint8_t data[8] = {0x00};
//	   Flash_WriteBufferDirect(data, 0x10002000, 8);   //清除 Download 标志
//
//	   Flash_SE(0x10004000);
//
//	   uint8_t data1[8] = {0xA4};
//	   Flash_WriteBufferDirect(data1, 0x10004000, 8);   //第一次复位，通知APP读取版本信息时使用原来的版本
//
//	   Flash_SE(0x10008000);
//
//	   uint8_t data2[8] = {0xA5};
//	   Flash_WriteBufferDirect(data2, 0x10008000, 8);   //在boot完成包的接收后再次复位，此时给个标志说明本次是升级操作，APP未及时喂狗造成的复位，可回滚
//	}
	/*  jump  end 0*/


	/*  jump  start 1 -- update stay in boot*/
//	if(StayInBoot[0] != 0xA5)
//	{
//		/* 看门狗复位源是 MCU_MULTIPLE_RESET_REASON */
//		/* 与硬件复位同源，暂时放弃使用硬件复位源 */
//		uint8_t BackUp[8] = {0};
//		FLASH_READ(0x10008000, 8, BackUp);       //回滚标志

//		if(BackUp[0] == 0xA5)
//		{
////			uint8_t cnt[8] = {0};
//			uint8_t data1[8] = {0x00};
////			FLASH_READ(0x10016000, 8, cnt);       //计数标志
//
////			if(cnt[0] >= 3)
//			{
////				Flash_SE(0x10016000);
////				Flash_WriteBufferDirect(data1, 0x10016000, 8);
//
//				Flash_SE(0x10008000);
//				Flash_WriteBufferDirect(data1, 0x10008000, 8);
//
//				GoToBackSoftFlag = 0x01;
//			}
////			else
////			{
////				++cnt[0];
////				Flash_SE(0x10016000);
////				Flash_WriteBufferDirect(data1, 0x10016000, 8);
////
////				jump_to_app();
////			}
//		}
		if(ret != MCU_MULTIPLE_RESET_REASON &&
				ret != MCU_HSE_SWT_RST_RESET &&
				ret != MCU_F_EXR_RESET
//				ret != MCU_FCCU_FTR_RESET &&
//				ret != MCU_STCU_URF_RESET //&&
//				ret != MCU_MC_RGM_FRE_RESET &&
//				ret != MCU_FXOSC_FAIL_RESET &&
//				ret != MCU_PLL_LOL_RESET &&
//				ret != MCU_CORE_CLK_FAIL_RESET &&
//				ret != MCU_AIPS_PLAT_CLK_FAIL_RESET //&&
//				ret != MCU_POWER_ON_RESET &&
//				ret != MCU_HSE_CLK_FAIL_RESET &&
//				ret != MCU_SYS_DIV_FAIL_RESET &&
//				ret != MCU_CM7_CORE_CLK_FAIL_RESET &&
//				ret != MCU_HSE_TMPR_RST_RESET &&
//				ret != MCU_HSE_SNVS_RST_RESET &&
//				ret != MCU_SW_DEST_RESET &&
//				ret != MCU_DEBUG_DEST_RESET &&
//				ret != MCU_POWER_ON_RESET &&
//				ret != MCU_POWER_ON_RESET &&
//				ret != MCU_POWER_ON_RESET &&
//				ret != MCU_POWER_ON_RESET &&
//				ret != MCU_POWER_ON_RESET
		)
		{
//			if(AutoPart == 0x30)
//			{
//         	   Flash_SE(0x10006000);
//
//         	   uint8_t data[8] = {0x31};
//         	   Flash_WriteBufferDirect(data, 0x10006000, 8);

         	   jump_to_app();
//			}
//			else
//			{
//				InitParamBuf();
//				if(PamBuffer.sys_param.bootparam == 0xAA55AA01)
//				{
//					app_updata_start_flag = 1;
//				}
//				else
//				{
//					jump_to_app();
//				}
//			}
		}
//		else
//		{
//			/* 看门狗复位源是 MCU_MULTIPLE_RESET_REASON */
//			/* 与硬件复位同源，暂时放弃使用硬件复位源 */
//		    uint8_t BackUp[8] = {0};
//			FLASH_READ(0x10008000, 8, BackUp);       //回滚标志
//
//			if(BackUp[0] == 0xA5)
//			{
//			    Flash_SE(0x10008000);
//
//			    uint8_t data1[8] = {0x00};
//			    Flash_WriteBufferDirect(data1, 0x10008000, 8);
//
//				GoToBackSoftFlag = 0x01;
//			}
//		}
//	}
	/*  jump  end 1*/

   Flash_SE(0x10000000);

   uint8_t data[8] = {0x00};
   Flash_WriteBufferDirect(data, 0x10000000, 8);




   /* Initialize Clock */
  	    Clock_Ip_StatusType Status_Init_Clock = CLOCK_IP_ERROR;
  	    Status_Init_Clock = Clock_Ip_Init(Clock_Ip_aClockConfig);
  	    if (Status_Init_Clock != CLOCK_IP_SUCCESS)
  	    {
  	        while(1); /* Error during initialization. */
  	    }

  //    /* 失能和清除API中断，否则上电启动进入中断 */
  //    Rtc_Ip_DisableInterrupt(RTC_INST, RTC_IP_API_INTERRUPT);

      /* Initialize all pins using the Port driver */
      Siul2_Port_Ip_PortStatusType Status_Init_Port = SIUL2_PORT_ERROR;
      Status_Init_Port = Siul2_Port_Ip_Init(NUM_OF_CONFIGURED_PINS_PortContainer_0_BOARD_InitPeripherals, g_pin_mux_InitConfigArr_PortContainer_0_BOARD_InitPeripherals);
      if(Status_Init_Port != SIUL2_PORT_SUCCESS)
      {
          while(1); /* Error during initialization. */
      }
		PowerCtrlX(V3V3_EN,ON);
          /* 初始化中断路由 */
      	IntCtrl_Ip_Init(&IntCtrlConfig_0);

  //        IntCtrl_Ip_InstallHandler(HSE_MU0_RX_IRQn, &Mu_Ip_Mu0_OredRx_Isr, NULL_PTR);
  //        IntCtrl_Ip_InstallHandler(HSE_MU0_ORED_IRQn, &Mu_Ip_Mu0_OredGP_Isr, NULL_PTR);
          //Hse_Ip_RegisterGenericCallback(0, 0xFFFFFFFFF, Hse_Mu0_GP_Callback);

          IntCtrl_Ip_EnableIrq(HSE_MU0_RX_IRQn);
          IntCtrl_Ip_EnableIrq(HSE_MU0_ORED_IRQn);
  //    	IntCtrl_Ip_ConfigIrqRouting(&intRouteConfig);


          //    /*initializes WDG1*/
          //	driverWDGInit();
          //	/*disable WDG1*/
          //	driverWDGDisable();

    /* Create  task */
	xTaskCreate(InitSystem_Entry, "InitSystem_Entry", configMINIMAL_STACK_SIZE * 8, NULL,(tskIDLE_PRIORITY + 2), NULL);
    vTaskStartScheduler();

    for( ;; );

    return 0;
}



/** @} */
