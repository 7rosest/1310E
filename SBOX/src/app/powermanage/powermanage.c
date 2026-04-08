#include "global.h"
#include "timers.h"
#include "semphr.h"
#include "Power_Ip.h"
#include "Clock_Ip.h"
//#include "Power_Ip_BOARD_InitPeripherals_PBcfg.h"
#include "Wkpu_Ip.h"
#include "../midware/pm/power.h"
#include "candbc_set.h"
#include "sbox_driver.h"

extern int WriteIntWorkFlash(uint8_t* buf, unsigned int addr, unsigned int WriteNum);
#include "../midware/flash/flash.h"
extern Param_Info PamBuffer;
extern uint32_t Get_VIN_VOL();
extern uint32_t Get_BAT_VOL();
extern xSemaphoreHandle NOT_VIN_SLEEP_SEM;
extern void BAT_POWER_CLOSE();
//
#define WKUP_USE_FAST (0U)
#define WKPU_INST      				0U   /*!< WKPU instance used - 0                */


void FastWkup_Config(void)
{
#if WKUP_USE_FAST
	IP_DCM_GPR->DCMRWF5 = (uint32_t )VectorTable |  /* Vector table address for Fast Standby Exit */
					   	   0x00000001UL;             /* Enable Fast Standby Exit */
	IP_DCM_GPR->DCMRWF2 |= 0x00000040UL |  /* Bypass SIRC trimming on standby exit */
	                    DCM_GPR_DCMRWF2_PMC_TRIM_RGM_DCF_BYP_STDBY_EXT_MASK |  /* bypass the PMC trimming and RGM DCF loading on standby exit */
						DCM_GPR_DCMRWF2_FIRC_TRIM_BYP_STDBY_EXT_MASK |  /* Bypass FIRC trimming on standby exit */
						DCM_GPR_DCMRWF2_DCM_SCAN_BYP_STDBY_EXT_MASK;  /* bypass the DCM scanning on standby exit */
#else
	IP_DCM_GPR->DCMRWF5 = 0x00000000UL;  /* Enable normal Standby Exit */
#endif


#if (1 == RTC_WAKEUP)
	/* RTC configuration */
	Rtc_Ip_Init(RTC_INST, &RTC_0_InitConfig_PB);
	Rtc_Ip_StartTimer(RTC_INST, RTC_TRIGGER_LPCMP_TIME*3);
#endif

#if (1 == RTI_WAKEUP)
	/* RTI configuration */
	Pit_Ip_Init(0, &PIT_0_InitConfig_PB);
	Pit_Ip_InitChannel(0, &PIT_0_ChannelConfig_PB[0]);
	Pit_Ip_EnableChannelInterrupt(0, 4);
	Pit_Ip_StartChannel(0, 4, RTC_TRIGGER_LPCMP_TIME*5);
#endif

#if (1 == SWT_WAKEUP)

	/*初始化SWT */
	Swt_Ip_Init(0, &Swt_Ip_1_Cfg0);
//	Swt_Ip_StartTimer(0);
#endif

//	/* WKPU configuration */
//	Wkpu_Ip_Init(WKPU_INST, &Wkpu_Ip_Config_PB_BOARD_InitPeripherals);
//
//	for(int i = 0; i < 7; i++)
//	{
//		Wkpu_Ip_EnableInterrupt(WKPU_INST, Wkpu_Ip_ChannelConfig_PB_BOARD_InitPeripherals[i].hwChannel);
//	}
}

/* Standby ram end address */
static const uint32 Standby_Stack_StartAddr = 0x20408000;
extern uint32_t __RAM_ITCM_START[];
extern uint32_t __ROM_ITCM_START[];
extern uint32_t __ROM_ITCM_END[];
void FillItcmText()
{
	uint32_t i = 0U;
	uint32_t len = 0;
	uint32_t * ram_itcm_text_s = (uint32_t *)__RAM_ITCM_START;
	uint32_t * rom_itcm_text_s = (uint32_t *)__ROM_ITCM_START;
	uint32_t * rom_itcm_text_e = (uint32_t *)__ROM_ITCM_END;

	register uint32_t Cnt;
	register long long *pDest;

	//ITCM ECC初始化
	Cnt = (uint32)(0x00008000) / 8;
	pDest = ( long long *)(0);
	while (Cnt--)
	{
		*pDest = ( long long)0;
		pDest++;
	}

	len = (uint32_t)(rom_itcm_text_e-rom_itcm_text_s);
    for(i=0;i<len;i++)
    {
    	ram_itcm_text_s[i] = rom_itcm_text_s[i];
    }

}
//__attribute__ ((section(".standby_data"))) volatile uint32_t reset_reason;
__attribute__ ((section(".standby_data"))) volatile uint32_t wake_reason[2];
static void FastWkup_EntryAddress(void)
{

	uint16_t ADC_V;
	StatusType status;

//	/*启用唤醒引脚PTE16的IBE，不然唤醒引脚没有唤醒功能，以及上拉（因为硬件上没有加上拉）*/
	IP_SIUL2->MSCR[32*2+24] |= SIUL2_MSCR_PUE_MASK | SIUL2_MSCR_PUS_MASK | SIUL2_MSCR_IBE_MASK;
	IP_SIUL2->MSCR[32*2+23] |= SIUL2_MSCR_PUE_MASK | SIUL2_MSCR_PUS_MASK | SIUL2_MSCR_IBE_MASK;
	IP_SIUL2->MSCR[32*1+2] |= SIUL2_MSCR_PUE_MASK | SIUL2_MSCR_PUS_MASK | SIUL2_MSCR_IBE_MASK;
	IP_SIUL2->MSCR[32*1+21] |= SIUL2_MSCR_PUE_MASK | SIUL2_MSCR_PUS_MASK | SIUL2_MSCR_IBE_MASK;
	IP_SIUL2->MSCR[32*1+19] |= SIUL2_MSCR_PUE_MASK | SIUL2_MSCR_PUS_MASK | SIUL2_MSCR_IBE_MASK;

	/* Disable STANDBY IO configurations */
//	IP_DCM_GPR->DCMRWF1 |= DCM_GPR_DCMRWF1_STANDBY_IO_CONFIG_MASK;
	/*FIRC is 24M after wakeup. Change FIRC to 48M*/
	if(((IP_CONFIGURATION_GPR->CONFIG_REG_GPR & CONFIGURATION_GPR_CONFIG_REG_GPR_APP_CORE_ACC_MASK) >> CONFIGURATION_GPR_CONFIG_REG_GPR_APP_CORE_ACC_SHIFT) == 5u)
	{
		/* FIRC Divider to 1 */
		IP_CONFIGURATION_GPR->CONFIG_REG_GPR = CONFIGURATION_GPR_CONFIG_REG_GPR_APP_CORE_ACC(5) | CONFIGURATION_GPR_CONFIG_REG_GPR_FIRC_DIV_SEL(3);
	}

	FillItcmText();

	//这里用量GPIO模拟一下串口，来输出数据。
//	UartIoInit();
//	GpioUartWByte('W');
//	GpioUartWByte('A');
//	GpioUartWByte('K');
//	GpioUartWByte('E');
//	GpioUartWByte('\r');
//	GpioUartWByte('\n');

//	while(wake_reason[0] != 0x1234);
	wake_reason[0] = IP_SIUL2->GPDI34;//IP_WKPU->WISR_64;
	wake_reason[1]++;//IP_WKPU->WISR;
	/* Clear Wakeup flag */
	IP_WKPU->WISR_64 |= 0xFFFFFFFF;
	IP_WKPU->WISR |= 0xFFFFFFFF;

//	IP_SIUL2->PGPDI
//	__asm("bl Reset_Handler");
	if(IP_SIUL2->GPDI34)
	{
		Power_Ip_MC_ME_SocTriggerResetEvent(POWER_IP_FUNC_RESET_MODE);
	}
	else
	{
		__asm("bl Reset_Handler");
	}
//	extern uint8_t wakeup_source_mask ;
//	if(wakeup_source_mask & BT_WAKEUP_EVENT)
//	{
//		/*Jump to Reset_Handler to initialize the MCU.*/
//		__asm("bl Reset_Handler");//这里是直接跳转，没有经过复位。不复位的话，HSE相关服务用不了
//	}
//	else
//	{
//		Power_Ip_MC_ME_SocTriggerResetEvent(POWER_IP_FUNC_RESET_MODE);
//	}

//	if(standby_data % 10 == 0)//在10次唤醒后，执行一下复位。这里也可以通过判断wake_reason，来实现不同的唤醒源，走不同的分支
//	{
//		Power_Ip_MC_ME_SocTriggerResetEvent(POWER_IP_FUNC_RESET_MODE);
//	}
//
//	if(wake_reason[1] & (0x01<<23))//如果是WKPU19唤醒
//	{
//		Power_Ip_MC_ME_SocTriggerResetEvent(POWER_IP_FUNC_RESET_MODE);
//	}

//	if(wake_reason[1] & 0x01)//如果是RTC唤醒，则读一下ADC值，看看是否需要唤醒，也可以处理其它定时唤醒任务后，随后立即继续休眠
//	{
//		//这里用个引脚PTD2 3*32+2 = 98 来测量一下ADC采集需要耗费多少时间
//		//实测引脚拉高到拉低间隔是1.8ms
//		//如果不进行ADC校准(Adc_Sar_Ip_DoCalibration)，则间隔时间为556us
//		IP_SIUL2->MSCR[98] |= SIUL2_MSCR_OBE_MASK;
//
//		IP_SIUL2->GPDO98 = 1;
//		//部分ram ECC初始化,因为ADC驱动里有用到non cache的sram
//		CustEccInit();
//		//ADC相关的时钟使能
//		IP_MC_ME->PRTN0_COFB1_CLKEN |= 1<<9;//开启ADC1时钟
//		IP_MC_ME->PRTN0_PCONF |= MC_ME_PRTN0_PCONF_PCE_MASK;
//		IP_MC_ME->PRTN0_PUPD |= MC_ME_PRTN0_PUPD_PCUD_MASK;
//
//		IP_MC_ME->PRTN1_COFB0_CLKEN |= 1<<24;//开启MSCM时钟，ADC底层驱动有用，不然会跑飞
//		IP_MC_ME->PRTN1_PCONF |= MC_ME_PRTN1_PCONF_PCE_MASK;
//		IP_MC_ME->PRTN1_PUPD |= MC_ME_PRTN1_PUPD_PCUD_MASK;
//
//	    IP_MC_ME->CTL_KEY = 0x5AF0U;                                         /* Enter key */
//	    IP_MC_ME->CTL_KEY = 0xA50FU;
//	    //等待时钟就绪
//		while((IP_MC_ME->PRTN0_COFB1_STAT & 1<<9)==0);
//		while((IP_MC_ME->PRTN1_COFB0_STAT & 1<<24)==0);
//		//初始化ADC并且读取一下ADC值，判断是否要真正唤醒
//		Adc_Sar_Ip_Init(ADCHWUNIT_0_INSTANCE, &AdcHwUnit_0);
//	    /* Call Calibration function multiple times, to mitigate instability of board source */
////	    for(int Index = 0; Index <= 5; Index++)
////	    {
////	        status = (StatusType) Adc_Sar_Ip_DoCalibration(ADCHWUNIT_0_INSTANCE);
////	        if(status == E_OK)
////	        {
////	            break;
////	        }
////	    }
//	    /* Start a SW triggered normal conversion on ADC_SAR */
//	    Adc_Sar_Ip_StartConversion(ADCHWUNIT_0_INSTANCE, ADC_SAR_IP_CONV_CHAIN_NORMAL);
//	    while((IP_ADC_1->ISR & 0X01) == 0);//等待chain转换完成
//
//	    ADC_V = IP_ADC_1->ICDR[11] & 0xFFF;
//
//	    IP_SIUL2->GPDO98 = 0;
//
//	    if(ADC_V > 2048)//ADC值大于2048就唤醒
//		{
//	    	standby_data = 0x1234;
//			Power_Ip_MC_ME_SocTriggerResetEvent(POWER_IP_FUNC_RESET_MODE);//复位的方式唤醒
//		}else{//没有达到ADC唤醒阈值，就自己做一下自己的定时唤醒任务，随后继续休眠。这里可以自己调整RTC的唤醒时间来控制ADC采集周期
//			/*下面可以增加自己的任务,这里就是变量累加*/
//			standby_data ++;
//
//		    /* standby 期间维持引脚配置 ，在此之前，应该将哪些引脚要输出高还是低先提前配置好*/
//		    IP_DCM_GPR->DCMRWF1 &= ~DCM_GPR_DCMRWF1_STANDBY_IO_CONFIG_MASK;
//		    /* Enter Standby Mode 继续休眠 */
//		    IP_SIUL2->GPDO98 = 1;
//		    Power_Ip_MC_ME_SocStandbyEntry(&Power_Ip_aModeConfigPB[1]);
////		    Power_Ip_SetMode(&Power_Ip_aModeConfigPB[1]);
//		}
//	}

	while(1);
}
extern void undefined_handler(void);
__attribute__((aligned(128))) const uint32_t  VectorTable[] =
{
	(const uint32_t )Standby_Stack_StartAddr,
    (const uint32_t )((uint32_t *)&FastWkup_EntryAddress),
    (const uint32_t )((uint32_t *)&undefined_handler)
};

static void EntryStandby(void)
{

//    /* Switch to FIRC clock */
//    Clock_Ip_Init(&Clock_Ip_aClockConfig[1]);
//    while(CLOCK_IP_SUCCESS == CLOCK_IP_ERROR);
//
//
//    /* 使能standby sirc */
//    Clock_Ip_EnableSircInStandby();
//
//    /* STANDBY IO configurations */
//    /* standby 期间维持引脚配置 */
//    IP_DCM_GPR->DCMRWF1 &= ~DCM_GPR_DCMRWF1_STANDBY_IO_CONFIG_MASK;
//
////    IP_SIUL2->MSCR[196] |=  (1<<21);        //保持lpuart15 tx 输出高电平
////    IP_SIUL2-> GPDO196 = 1;
//
//    FastWkup_Config();
//
//    /* Enter Standby Mode */
//    Power_Ip_SetMode(&Power_Ip_aModeConfigPB[1]);




	/* 切换系统时钟到低功耗时钟 FIRC/SIRC clock */
		Clock_Ip_Init(&Clock_Ip_aClockConfig[1]);

		/* 使能standby sirc */
//		    Clock_Ip_EnableSircInStandby();
//		    Clock_Ip_EnableFircInStandby();


	/* STANDBY IO configurations */
	/* standby 期间维持引脚配置 */
	IP_DCM_GPR->DCMRWF1 &= ~DCM_GPR_DCMRWF1_STANDBY_IO_CONFIG_MASK;

	IP_DCM_GPR->DCMRWF5 = (uint32_t )VectorTable |  /* Vector table address for Fast Standby Exit */
						   0x00000001UL;             /* Enable Fast Standby Exit */
	IP_DCM_GPR->DCMRWF2 |= 0x00000040UL |  /* Bypass SIRC trimming on standby exit */
	DCM_GPR_DCMRWF2_PMC_TRIM_RGM_DCF_BYP_STDBY_EXT_MASK |  /* bypass the PMC trimming and RGM DCF loading on standby exit */
	DCM_GPR_DCMRWF2_FIRC_TRIM_BYP_STDBY_EXT_MASK |  /* Bypass FIRC trimming on standby exit */
	DCM_GPR_DCMRWF2_DCM_SCAN_BYP_STDBY_EXT_MASK;  /* bypass the DCM scanning on standby exit */


		/* WKPU模块配置唤醒源，使能中断 */
		Wkpu_Ip_Init(WKPU_INST, &Wkpu_Ip_Config_PB);
		/* 使能唤醒中断 */
		Wkpu_Ip_EnableInterrupt(WKPU_INST, Wkpu_Ip_ChannelConfig_PB[0].hwChannel);
		Wkpu_Ip_EnableInterrupt(WKPU_INST, Wkpu_Ip_ChannelConfig_PB[1].hwChannel);
		Wkpu_Ip_EnableInterrupt(WKPU_INST, Wkpu_Ip_ChannelConfig_PB[2].hwChannel);
		Wkpu_Ip_EnableInterrupt(WKPU_INST, Wkpu_Ip_ChannelConfig_PB[3].hwChannel);
		Wkpu_Ip_EnableInterrupt(WKPU_INST, Wkpu_Ip_ChannelConfig_PB[4].hwChannel);
		/* MCU 切换到低功耗模式*/
		Power_Ip_SetMode(&Power_Ip_aModeConfigPB[2]);

}
 /*****************************************************************************
 *Function   :       POWER_sleep_mode
 *Description:       进入低功耗模式
 *****************************************************************************/
#include "Cache_Ip.h"
void POWER_sleep_mode()
{
//    Flash_SE(0x10012000);

//    uint8_t data[8] = {0x11};
//    Flash_WriteBufferDirect(data, 0x10012000, 8);   //置退出BOOT标志位
//	PowerCtrlX(CAN_STB_1042, 1);
//	PowerCtrlX(CAN_STB_1042, 0);
//    Debug_Printf(PRINT_LEVEL_LOG,"not recv 0x510 (8s), now sleep!!!\r\n",pcTaskGetName(NULL));
//    PowerDown();
//    BAT_POWER_CLOSE();
//	Cache_Ip_Clean(CACHE_IP_CORE,CACHE_IP_DATA,1);//cache数据同步到内存
//	    Cache_Ip_Disable(CACHE_IP_CORE,CACHE_IP_DATA);//cache关闭
	vTaskDelay(100);
    //进入StandyBy模式
	EntryStandby();
                
}

 /*****************************************************************************
 *Function   :       POWER_CLOSE_handler
 *Description:       关闭电池
 *****************************************************************************/
TimerHandle_t POWER_CLOSE_timer;
void POWER_CLOSE_handler(TimerHandle_t pxTimer)
{
    Debug_Printf(PRINT_LEVEL_LOG,"now all power close!!!\r\n");
    BAT_POWER_CLOSE();
    //xSemaphoreGive(NOT_VIN_SLEEP_SEM);
}
 /*****************************************************************************
 *Function   :       Modules_POWER_CLOSE_handler
 *Description:       再次检测主电，关闭模块供电
 *****************************************************************************/
void Modules_POWER_CLOSE_handler(TimerHandle_t pxTimer)
{
//    uint32_t vol = Get_VIN_VOL()/1000;
    if(Get_VIN_VOL() <= 5000 && Get_BAT_VOL() > 10)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"not VIN, now Modules power close!!!\r\n");

        MODULEPowerDown();
//        PowerDown();

        POWER_CLOSE_timer = xTimerCreate("POWER_CLOSE", pdMS_TO_TICKS(12000), pdFALSE, (void*)5, POWER_CLOSE_handler);
        if (POWER_CLOSE_timer != NULL)
        {
            xTimerStart(POWER_CLOSE_timer, 0);    // 启动定时器
        }
    }
    else
    {
        xSemaphoreGive(NOT_VIN_SLEEP_SEM);
    }
}
 /*****************************************************************************
 *Function   :       POWER_close_mode
 *Description:       进入关机模式
 *****************************************************************************/
extern void check_vin_sn_valid();
void POWER_close_mode()
{
    Debug_Printf(PRINT_LEVEL_LOG, "now!Enter power down save\r\n");
    write_param();
    check_vin_sn_valid();

    POWER_CLOSE_timer = xTimerCreate("POWER_CLOSE", pdMS_TO_TICKS(3000), pdFALSE, (void*)5, Modules_POWER_CLOSE_handler);
    if (POWER_CLOSE_timer != NULL)
    {
        xTimerStart(POWER_CLOSE_timer, 0);    // 启动定时器
    }
}
