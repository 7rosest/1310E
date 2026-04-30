/*
 * Copyright (c) INTEST. All rights reserved
 * You should have received a copy of the License along with this program.
 * If not, see <http://www.intest.cn>.
 */
#include "./power.h"
#include <global.h>
#include "sbox_driver.h"
#include "../interface/gpio/gpio_interface.h"
//#include "../midware/flash/flash.h"
#include "../adc/adc.h"
//#include "../tt/scm.h"
#include "candbc_set.h"
#include "../midware/ble/ble.h"
#include "../interface/uart/uart_interface.h"

#define BAT_TEM bat_temperature
volatile uint8_t g_sleep_flag = 0;
static int Bat_temperature = 0;
extern uint8_t g_add_bt_flag;
uint8_t wakeup_source_mask = 0;
uint8_t wakeup_source_mask_cycle = 0;
/*****************************************************************************
 *Function   :       PowerCtrlX
 *Description:       操作GPIO输出高或低，MCU_DEVICE为可操作的GPIO列表
 *Notes      :
 * @param[in] device            GPIO设备号
 * @param[in] state             bool数值
 * @return      
 *****************************************************************************/
void PowerCtrlX(MCU_DEVICE device,POWER_STATE state)
{
    switch(device)
    {
    case BT_RST:
    	write_gpio_output(BT_RST_PORT,BT_RST_PIN,state);
        break;
    case BT_PWR_EN:
    	if(g_add_bt_flag)
    	{
    		write_gpio_output(BT_PWR_EN_PORT,BT_PWR_EN_PIN,!state);
    	}
    	else
    	{
        write_gpio_output(BT_PWR_EN_PORT,BT_PWR_EN_PIN,state);
    	}
        break;              
    case BT_PCM_TTL_EN:
        write_gpio_output(BT_PCM_TTL_EN_PORT,BT_PCM_TTL_EN_PIN,state);
        break;
    case CAN_STB_1042:
        write_gpio_output(CAN_STB_1042_PORT,CAN_STB_1042_PIN,state);
        break;
    case CAN_EN_1043:
        write_gpio_output(CAN_EN_1043_PORT,CAN_EN_1043_PIN,state);
        break;
    case CAN_WAKE_1043:
        write_gpio_output(CAN_WAKE_1043_PORT,CAN_WAKE_1043_PIN,state);
        break;
    case PWR_MODE:
        write_gpio_output(PWR_MODE_PORT,PWR_MODE_PIN,state);
        break;
    case V3V3_EN:
        write_gpio_output(V3V3_EN_PORT,V3V3_EN_PIN,state);
        break;                
    case V1V8_EN:
        write_gpio_output(V1V8_EN_PORT,V1V8_EN_PIN,state);
        break;
    case HM1310_UART_EN:
        write_gpio_output(HM1310_UART_EN_PORT,HM1310_UART_EN_PIN,state);
        break;
    case AP_WAKEUP_BB:
        write_gpio_output(AP_WAKEUP_BB_PORT,AP_WAKEUP_BB_PIN,state);
        break;
    case AP_SLEEP_BB:
        write_gpio_output(AP_SLEEP_BB_PORT,AP_SLEEP_BB_PIN,state);
        break;
    case SCM_ON:
        write_gpio_output(TT_PWR_KEY_PORT,TT_PWR_KEY_PIN,state);
        break;
    case RESET_SCM:
        write_gpio_output(TT_RESET_PORT,TT_RESET_PIN,state);
        break;
    case HL1310_USB_BOOT:
        write_gpio_output(HL1310_USB_BOOT_PORT,HL1310_USB_BOOT_PIN,state);
        break;
    case GPS_PWR_EN:
        write_gpio_output(GPS_PWR_EN_PORT,GPS_PWR_EN_PIN,state);
        break;
    case GPS_ANT_PWR_EN:
        write_gpio_output(GPS_ANT_PWR_EN_PORT,GPS_ANT_PWR_EN_PIN,state);
        break;
    case RESET_GPS:
        write_gpio_output(RESET_GPS_PORT,RESET_GPS_PIN,state);
        break;
    case VIN_ADC_EN:
//        write_gpio_output(VIN_ADC_EN_PORT,VIN_ADC_EN_PIN,state);
        break;
    case V4V_EN:
        write_gpio_output(V4V_EN_PORT,V4V_EN_PIN,state);
        break;
    case BAT_ADC_EN:
        write_gpio_output(BAT_ADC_EN_PORT,BAT_ADC_EN_PIN,state);
        break;
    case BAT_K:
        write_gpio_output(BAT_K_PORT,BAT_K_PIN,state);
        break;
    case VBAT_ON:
        write_gpio_output(VBAT_ON_PORT,VBAT_ON_PIN,state);
        break;
    case CHARGE_EN:
        write_gpio_output(CHARGE_EN_PORT,CHARGE_EN_PIN,state);
        break;
    case WDI_EN:
        write_gpio_output(WDI_EN_PORT,WDI_EN_PIN,state);
        break;
    case WDI:
        write_gpio_output(WDI_PORT,WDI_PIN,state);
        break;
    }
}


//镍氢电池充电
void charge(bool state)
{
    switch(state)
    {
    case false:
        PowerCtrlX(CHARGE_EN,OFF);
        break;
    case true:
        PowerCtrlX(CHARGE_EN,ON);
        break;
    }
}

//电池-40到100阻值表
const unsigned int RtoT[141]=
{
    230400,216900,204200,192500,181400,171100,161400,152400,143900,136000,
    128500,121600,115000,108800,103100,97630 ,92510 ,87700 ,83170 ,78910 ,
    74890 ,71100 ,67530 ,64160 ,60980 ,57980 ,55150 ,52480 ,49950 ,47570 ,
    45310 ,43180 ,41160 ,39240 ,37430 ,35720 ,34090 ,32550 ,31090 ,29700 ,
    28380 ,27130 ,25940 ,24810 ,23740 ,22720 ,21750 ,20830 ,19950 ,19120 ,
    18320 ,17570 ,16840 ,16160 ,15500 ,14880 ,14280 ,13710 ,13170 ,12650 ,
    12160 ,11690 ,11240 ,10810 ,10390 ,10000 ,9623  ,9263  ,8918  ,8588  ,
    8272  ,7970  ,7680  ,7402  ,7136  ,6881  ,6636  ,6402  ,6177  ,5961  ,
    5754  ,5555  ,5365  ,5182  ,5006  ,4837  ,4674  ,4518  ,4368  ,4224  ,
    4085  ,3952  ,3823  ,3700  ,3581  ,3466  ,3356  ,3250  ,3148  ,3050  ,
    2955  ,2863  ,2775  ,2691  ,2609  ,2530  ,2454  ,2380  ,2309  ,2241  ,
    2174  ,2111  ,2049  ,1989  ,1931  ,1876  ,1822  ,1770  ,1720  ,1671  ,
    1624  ,1578  ,1534  ,1491  ,1450  ,1410  ,1372  ,1334  ,1298  ,1263  ,
    1229  ,1196  ,1165  ,1134  ,1104  ,1075  ,1047  ,1020  ,993   ,968   ,
    943
};
int getBATTemperature()
{
    return Bat_temperature;
}

int cal_BATTemperature()
{
    unsigned int Resistance = Get_BAT_Resistance();
    if(Resistance > 1000000)
    {
        return -100;
    }
	unsigned int i=0;
	if(Resistance < 943)
	{
		return 100;
	}
	if(Resistance >= 230400)
	{
		return -40;
	}
	for(i=0;i<141;i++)
	{
		if(Resistance >= RtoT[i])//数组从大到小排列，找第一个小于Resistance的值
		{
			return i-40;
		}
	}
        return -40;
}

//刷新电池温度
void BATTemperature_refresh()
{
    Bat_temperature = cal_BATTemperature();

    if(Bat_temperature == -40 || Bat_temperature == -100)
    {
    	Bat_temperature = 0xff;
    }
    UpdateSboxStatus(SBOX_ST_BATTEMP, Bat_temperature);
}

void ADC_EN()
{
    PowerCtrlX(VIN_ADC_EN,1);
    PowerCtrlX(BAT_ADC_EN,1);
}

void PowerUp(void)
{
#if 1
	PowerCtrlX(CHARGE_EN,ON);
    PowerCtrlX(VBAT_ON,ON); // 上电和休眠都拉高，掉主电运行完成后拉低
//    PowerCtrlX(BAT_K,ON); // 拉高做电池检测，之后拉低, 休眠拉低
    PowerCtrlX(BAT_ADC_EN,ON);
    PowerCtrlX(PWR_MODE,OFF); // 上电拉低 ，休眠时候拉高
    PowerCtrlX(V4V_EN,ON);
    PowerCtrlX(V3V3_EN,ON);
    PowerCtrlX(V1V8_EN,ON);

    PowerCtrlX(HM1310_UART_EN,ON);
    PowerCtrlX(GPS_PWR_EN,ON);
    PowerCtrlX(GPS_ANT_PWR_EN,ON);
    PowerCtrlX(BT_PCM_TTL_EN,ON);
//    PowerCtrlX(BT_PWR_EN,OFF);
//    PowerCtrlX(CAN_EN_1043,ON);
//    PowerCtrlX(CAN_STB_1042,ON);
//      BT_UART_SEND ("AT#PT0\r\n", strlen("AT#PT0\r\n"));
//     vTaskDelay(1000UL);
//      BT_UART_SEND ("AT#PT1\r\n", strlen("AT#PT1\r\n"));
//      vTaskDelay(500UL);
//    PowerCtrlX(WDI_EN,ON);
#else
    //PowerCtrlX(CHARGE_EN,ON);
   // PowerCtrlX(CAN_STB,ON);
//	PowerCtrlX(BT_PWR_EN,ON);
//	PowerCtrlX(V4V_EN,1);
	//PowerCtrlX(V3V3_EN,ON);


    PowerCtrlX(CAN_EN_1043,ON);
    PowerCtrlX(CAN_STB_1042,ON);
    PowerCtrlX(V3V3_EN,ON);
    PowerCtrlX(V1V8_EN,1);
    PowerCtrlX(VIN_ADC_EN,ON);
    PowerCtrlX(BAT_ADC_EN,ON);

    PowerCtrlX(GPS_ANT_PWR_EN,ON);
    //PowerCtrlX(V4V_EN,ON);

//    PowerCtrlX(WTD_IN,ON);//周期性给下降沿，0.5S变化一次
    //PowerCtrlX(WTD_EN,ON);



#endif
}
void TT_init()
{
	PowerCtrlX(HL1310_USB_BOOT,ON);
	PowerCtrlX(RESET_SCM,ON);
	sys_msleep(100UL);
	PowerCtrlX(V4V_EN,1);
//
//	PowerCtrlX(V3V3_EN,1);
//	PowerCtrlX(V1V8_EN,1);
	sys_msleep(10);
	PowerCtrlX(HL1310_USB_BOOT,OFF);
	sys_msleep(20);
	PowerCtrlX(RESET_SCM,OFF);
	sys_msleep(20);
	PowerCtrlX(HL1310_USB_BOOT,ON);

//    sys_msleep(600UL);
//    PowerCtrlX(SCM_ON,0);
//
//    sys_msleep(1200UL);
//    PowerCtrlX(RESET_SCM,0);
//    sys_msleep(1000UL);

 //  PowerCtrlX(BT_PWR_EN,1);

    PowerCtrlX(AP_WAKEUP_BB,1);
    PowerCtrlX(AP_SLEEP_BB,1);
}

const Siul2_Port_Ip_PinSettingsConfig sleep_reset_pin[21] =
{
	{   // BT_UART_RX
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 18u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_ENABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // BT_UART_TX
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 19u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_ENABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // FLASH_WP
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 17u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_ENABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // FLASH_CS
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 49u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_ENABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // FLASH_CS
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 116u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_ENABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // FLASH_MISO
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 47u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // FLASH_CLK
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 46u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // TXD_GPS
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 99u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // RXD_GPS
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 98u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // TX_UART0_MCU
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 33u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // RX_UART0_MCU
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 32u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // RTS_UART0_MCU
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 73u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // CTS_UART0_MCU
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 72u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // DBG_TX
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 59u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // DBG_RX
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 60u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // BT_UART_CTS
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 144u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // BT_UART_RTS
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 143u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // RTC_SCL
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 110u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // RTC_SDA
		.base                        = IP_SIUL2,
		.pinPortIdx                  = 109u,
		.mux                         = PORT_MUX_AS_GPIO,
		.safeMode                    = PORT_SAFE_MODE_DISABLED,
		.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
		.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
		.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
		.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
		.pullKeep                    = PORT_PULL_KEEP_DISABLED,
		.invert                      = PORT_INVERT_DISABLED,
		.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
		.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
		.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
		.initValue                   = 0u
	},
	{   // VCC_ADC
			.base                        = IP_SIUL2,
			.pinPortIdx                  = 11u,
			.mux                         = PORT_MUX_AS_GPIO,
			.safeMode                    = PORT_SAFE_MODE_DISABLED,
			.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
			.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
			.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
			.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
			.pullKeep                    = PORT_PULL_KEEP_DISABLED,
			.invert                      = PORT_INVERT_DISABLED,
			.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
			.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
			.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
			.initValue                   = 0u
		},
		{   // VIN_ADC
			.base                        = IP_SIUL2,
			.pinPortIdx                  = 13u,
			.mux                         = PORT_MUX_AS_GPIO,
			.safeMode                    = PORT_SAFE_MODE_DISABLED,
			.inputFilter                 = PORT_INPUT_FILTER_NOT_AVAILABLE,
			.driveStrength               = PORT_DRIVE_STRENTGTH_NOT_AVAILABLE,
			.pullConfig                  = PORT_INTERNAL_PULL_NOT_ENABLED,
			.slewRateCtrlSel             = PORT_SLEW_RATE_NOT_AVAILABLE,
			.pullKeep                    = PORT_PULL_KEEP_DISABLED,
			.invert                      = PORT_INVERT_DISABLED,
			.inputBuffer                 = PORT_INPUT_BUFFER_DISABLED,
			.outputBuffer                = PORT_OUTPUT_BUFFER_DISABLED,
			.adcInterleaves              = { MUX_MODE_NOT_AVAILABLE, MUX_MODE_NOT_AVAILABLE },
			.initValue                   = 0u
		},
};

extern void UihFrameCreate(char *pBuffer, unsigned short usBufferLen);
extern void MyDLCUihFrameCreate(unsigned char *pBuffer, unsigned short usBufferLen, uint8_t dlc, uint8_t uart_id);
void HuaLi_power_off()
{
//
    if(muxorcar_select)
    {
    	MyDLCUihFrameCreate("AT+CFUN=0\r\n", sizeof("AT+CFUN=0\r\n"),1,0);
    }
    else
    {
//        char cmd[] = "AT+CFUN=0\r\n";
//        SCM_UART_SEND(cmd,sizeof(cmd));
    }
    sys_msleep(100UL);
    PowerCtrlX(SCM_ON,1);
    sys_msleep(1000UL);
    PowerCtrlX(RESET_SCM,1);
    sys_msleep(100UL);
    PowerCtrlX(V4V_EN,0);
}


extern void log_close();
extern void BAT_POWER_CLOSE();
#if 1
IRQn_Type irq[] =
{
                ADC1_IRQn,ADC0_IRQn,LPUART0_IRQn,LPUART1_IRQn,LPUART3_IRQn,LPUART5_IRQn,
                SWT0_IRQn,LPSPI1_IRQn,DMATCD0_IRQn,DMATCD1_IRQn,DMATCD2_IRQn,DMATCD3_IRQn,LPUART2_IRQn,
                FlexCAN4_0_IRQn,FlexCAN4_1_IRQn
};
void disable_irq()
{
        for(int i = 0; i < sizeof(irq)/sizeof(IRQn_Type);i++)
        {
                IntCtrl_Ip_DisableIrq(irq[i]);
        }
}
#include "../interface/canfd/canfd_interface.h"
#include "../midware/rtc/rtc.h"
extern uint8_t rtc_test_flag;
extern void cfg_save_exflash();
extern xSemaphoreHandle LOG_MUTEX, LOG_WRITE_MUTEX, FLASH_WRITE_MUTEX;
void PowerDown(void)
{
//	if((wakeup_source_mask & RTC_WAKEUP_EVENT)  ? 1 : 0)
//	{
//		Debug_Printf(PRINT_LEVEL_LOG, "rtc wake, MCU_hold_PORT = 0\r\n");
//		PowerCtrlX(BT_PWR_EN,ON);
//		write_gpio_output(MCU_hold_PORT,MCU_hold_PIN,0);
//	}
//	else
//	{
//		if(0 == rtc_test_flag)
//		{
//			Debug_Printf(PRINT_LEVEL_LOG, "sleep wait 8 hour wake\r\n");
//			struct app_rtc_time time;
//			rtc_time_get(&time);
//			uint8_t temp = (time.tm_hour + 8)%24;
//			PCF85163_set_rtc_wake_flag();
//			PCF85163_set_rtc_wake_hour(temp,1);
//			PCF85163_set_rtc_wake_min(time.tm_min,1);
//		}
//		else
//		{
//			Debug_Printf(PRINT_LEVEL_LOG, "sleep wait 3 min wake\r\n");
//			PCF85163_clear_rtc_wake_flag();
//			struct app_rtc_time time;
//			rtc_time_get(&time);
//			uint8_t temp = (time.tm_min + 3)%60;
//			PCF85163_set_rtc_wake_flag();
//			PCF85163_set_rtc_wake_min(temp,1);
//		}
//	}
	cfg_save_exflash();
	PowerCtrlX(VBAT_ON,OFF);
	disable_irq();
//	PowerCtrlX(BT_PWR_EN,ON);
	m_log("system_sleep\n");
    log_close();
    vTaskDelay(100);
//    PowerCtrlX(BT_PWR_EN,OFF);
    HuaLi_power_off();
	xSemaphoreTakeRecursive(FLASH_WRITE_MUTEX, 1000);
	xSemaphoreTakeRecursive(LOG_MUTEX, 1000);
	xSemaphoreTakeRecursive(LOG_WRITE_MUTEX, 1000);

	g_sleep_flag = 1;

    Dma_Ip_Deinit();

    uart_abortrcv_interface(SCM_UART);
    Lpuart_Uart_Ip_Deinit(SCM_UART);

    uart_abortrcv_interface(BLUETOOTH_UART);
    Lpuart_Uart_Ip_Deinit(BLUETOOTH_UART);

//    uart_abortrcv_interface(GPS_UART);
//    Lpuart_Uart_Ip_Deinit(GPS_UART);

    uart_abortrcv_interface(DEBUG_UART);
    Lpuart_Uart_Ip_Deinit(DEBUG_UART);


    can_deinit_interface();
    Siul2_Port_Ip_Init(21,sleep_reset_pin);
    // 休眠前设置高阻
    // gps串口
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,TXD_GPS_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,RXD_GPS_PIN,SIUL2_PORT_HI_Z);
    // 蓝牙通讯串口

    Siul2_Port_Ip_SetPinDirection(PORTA_H_HALF,BT_UART_TX_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTA_H_HALF,BT_UART_RX_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTE_L_HALF,BT_UART_RTS_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTE_H_HALF,BT_UART_CTS_PIN,SIUL2_PORT_HI_Z);
    // 天通串口

    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,TX_UART0_MCU_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,RX_UART0_MCU_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTC_L_HALF,CTS_UART0_MCU_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTC_L_HALF,RTS_UART0_MCU_PIN,SIUL2_PORT_HI_Z);

    // flash
    Siul2_Port_Ip_SetPinDirection(PORTA_H_HALF,FLASH_RST_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,FLASH_WP_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTD_H_HALF,FLASH_CS_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,FLASH_MOSI_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,FLASH_MISO_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,FLASH_CLK_PIN,SIUL2_PORT_HI_Z);

    // DEBUG串口
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,UART_TX_DBG_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,UART_RX_DBG_PIN,SIUL2_PORT_HI_Z);

    // I2C RTC
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,I2C_SDA_PCF85_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,I2C_SCL_PCF85_PIN,SIUL2_PORT_HI_Z);

    Siul2_Port_Ip_SetPinDirection(PORTA_L_HALF,11,SIUL2_PORT_HI_Z);
	Siul2_Port_Ip_SetPinDirection(PORTA_L_HALF,13,SIUL2_PORT_HI_Z);


	PowerCtrlX(CHARGE_EN,OFF);
 //   PowerCtrlX(VBAT_ON,ON); // 上电和休眠都拉高，掉主电运行完成后拉低
    PowerCtrlX(BAT_K,OFF); // 拉高做电池检测，之后拉低, 休眠拉低
    PowerCtrlX(BAT_ADC_EN,OFF);
    PowerCtrlX(PWR_MODE,ON); // 上电拉低 ，休眠时候拉高
    PowerCtrlX(V4V_EN,OFF);

    PowerCtrlX(V1V8_EN,OFF);

    PowerCtrlX(HM1310_UART_EN,OFF);
    PowerCtrlX(GPS_PWR_EN,OFF);
    PowerCtrlX(GPS_ANT_PWR_EN,OFF);
    PowerCtrlX(BT_PCM_TTL_EN,OFF);
//    PowerCtrlX(BT_PWR_EN,ON);
    PowerCtrlX(V3V3_EN,OFF);
    PowerCtrlX(WDI_EN,OFF);
    PowerCtrlX(HL1310_USB_BOOT,OFF);
    PowerCtrlX(SCM_ON,OFF);
    PowerCtrlX(RESET_SCM,OFF);

//    PowerCtrlX(CAN_STB_1042,ON);
    PowerCtrlX(CAN_STB_1042,OFF);
//    PowerCtrlX(CAN_STB_1042,ON);
//    PowerCtrlX(CAN_STB_1042,OFF);

}
void MODULEPowerDown(void)
{
	PowerCtrlX(VBAT_ON,OFF);
	cfg_save_exflash();
	disable_irq();
	
//	PowerCtrlX(BT_PWR_EN,ON);
	m_log("system_close\n");
    log_close();
    vTaskDelay(100);
//    PowerCtrlX(BT_PWR_EN,OFF);
    HuaLi_power_off();
	xSemaphoreTakeRecursive(FLASH_WRITE_MUTEX, 1000);
	xSemaphoreTakeRecursive(LOG_MUTEX, 1000);
	xSemaphoreTakeRecursive(LOG_WRITE_MUTEX, 1000);

	g_sleep_flag = 1;
    Dma_Ip_Deinit();

    uart_abortrcv_interface(SCM_UART);
    Lpuart_Uart_Ip_Deinit(SCM_UART);

    uart_abortrcv_interface(BLUETOOTH_UART);
    Lpuart_Uart_Ip_Deinit(BLUETOOTH_UART);

    uart_abortrcv_interface(GPS_UART);
    Lpuart_Uart_Ip_Deinit(GPS_UART);

    uart_abortrcv_interface(DEBUG_UART);
    Lpuart_Uart_Ip_Deinit(DEBUG_UART);


    can_deinit_interface();
    Siul2_Port_Ip_Init(21,sleep_reset_pin);
    // 休眠前设置高阻
    // gps串口
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,TXD_GPS_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,RXD_GPS_PIN,SIUL2_PORT_HI_Z);
    // 蓝牙通讯串口

    Siul2_Port_Ip_SetPinDirection(PORTA_H_HALF,BT_UART_TX_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTA_H_HALF,BT_UART_RX_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTE_L_HALF,BT_UART_RTS_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTE_H_HALF,BT_UART_CTS_PIN,SIUL2_PORT_HI_Z);
    // 天通串口

    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,TX_UART0_MCU_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,RX_UART0_MCU_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTC_L_HALF,CTS_UART0_MCU_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTC_L_HALF,RTS_UART0_MCU_PIN,SIUL2_PORT_HI_Z);

    // flash
    Siul2_Port_Ip_SetPinDirection(PORTA_H_HALF,FLASH_RST_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,FLASH_WP_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTD_H_HALF,FLASH_CS_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,FLASH_MOSI_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,FLASH_MISO_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_L_HALF,FLASH_CLK_PIN,SIUL2_PORT_HI_Z);

    // DEBUG串口
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,UART_TX_DBG_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTB_H_HALF,UART_RX_DBG_PIN,SIUL2_PORT_HI_Z);

    // I2C RTC
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,I2C_SDA_PCF85_PIN,SIUL2_PORT_HI_Z);
    Siul2_Port_Ip_SetPinDirection(PORTD_L_HALF,I2C_SCL_PCF85_PIN,SIUL2_PORT_HI_Z);

    Siul2_Port_Ip_SetPinDirection(PORTA_L_HALF,11,SIUL2_PORT_HI_Z);
	Siul2_Port_Ip_SetPinDirection(PORTA_L_HALF,13,SIUL2_PORT_HI_Z);


//	PowerCtrlX(CHARGE_EN,OFF);
 //   PowerCtrlX(VBAT_ON,ON); // 上电和休眠都拉高，掉主电运行完成后拉低
//	PowerCtrlX(BAT_K,OFF); // 拉高做电池检测，之后拉低, 休眠拉低
    PowerCtrlX(BAT_ADC_EN,OFF);
    PowerCtrlX(PWR_MODE,ON); // 上电拉低 ，休眠时候拉高
    PowerCtrlX(V4V_EN,OFF);

    PowerCtrlX(V1V8_EN,OFF);

    PowerCtrlX(HM1310_UART_EN,OFF);
    PowerCtrlX(GPS_PWR_EN,OFF);
    PowerCtrlX(GPS_ANT_PWR_EN,OFF);
    PowerCtrlX(BT_PCM_TTL_EN,OFF);
//    PowerCtrlX(BT_PWR_EN,ON);
    PowerCtrlX(V3V3_EN,OFF);
    PowerCtrlX(WDI_EN,OFF);
    PowerCtrlX(HL1310_USB_BOOT,OFF);
    PowerCtrlX(SCM_ON,OFF);
    PowerCtrlX(RESET_SCM,OFF);

//    PowerCtrlX(CAN_STB_1042,ON);
    PowerCtrlX(CAN_STB_1042,OFF);
//    PowerCtrlX(CAN_STB_1042,ON);
//    PowerCtrlX(CAN_STB_1042,OFF);

}
#else
void PowerDown(void)
{
    log_close();
    vTaskDelay(100);
    HuaLi_power_off();
//    PowerCtrlX(CAN_EN_1043,OFF);
    PowerCtrlX(CHARGE_EN,OFF);
//    PowerCtrlX(CAN_STB_1042,OFF);
    PowerCtrlX(BT_PWR_EN,OFF);
    PowerCtrlX(VIN_ADC_EN,OFF);
    PowerCtrlX(BAT_ADC_EN,OFF);
    PowerCtrlX(GPS_PWR_EN,OFF);
    PowerCtrlX(GPS_ANT_PWR_EN,OFF);
    PowerCtrlX(V4V_EN,OFF);
    PowerCtrlX(SCM_ON,1);
    PowerCtrlX(V3V3_EN,OFF);
    PowerCtrlX(V1V8_EN,OFF);
    Siul2_Port_Ip_Init(3,sleep_reset_pin);

    BAT_POWER_CLOSE();
    //PowerCtrlX(WTD_EN,OFF);
    PowerCtrlX(CAN_STB_1042,OFF);
}
#endif
void PowerInit(void)
{
    PowerUp();
//     TT_init();
}



void bt_power_init()
{

	PowerCtrlX(BT_PCM_TTL_EN,1);
	  PowerCtrlX(BT_RST,0);
	  sys_msleep(500UL);
	  PowerCtrlX(BT_RST,1);
}

void bt_reset_1()
{
	  PowerCtrlX(BT_RST,0);
	  sys_msleep(1000UL);
	  PowerCtrlX(BT_RST,1);
	  sys_msleep(1000UL);
	  PowerCtrlX(BT_RST,0);
}

void bt_reset_2()
{
	PowerCtrlX(BT_RST,1);
		  sys_msleep(1000UL);
		  PowerCtrlX(BT_RST,0);
		  sys_msleep(1000UL);
		  PowerCtrlX(BT_RST,1);

}

void bt_reset_3()
{
		PowerCtrlX(BT_RST,0);
}

void bt_reset_4()
{
		PowerCtrlX(BT_RST,1);

}



void getwakeup_once()
{
	if(!read_gpio(ON_PORT,ON_PIN))
	{
		wakeup_source_mask |= ON_WAKEUP_EVENT;
	}
	else
	{
		wakeup_source_mask &= ~ON_WAKEUP_EVENT;
	}

	if(!read_gpio(TJA1043_WKUP_PORT,TJA1043_WKUP_PIN))
	{
		wakeup_source_mask |= CAN_WAKEUP_EVENT;
	}
	else
	{
		wakeup_source_mask &= ~CAN_WAKEUP_EVENT;
	}

	if(!read_gpio(ACC_PORT,ACC_PIN))
	{
		wakeup_source_mask |= ACC_WAKEUP_EVENT;
	}
	else
	{
		wakeup_source_mask &= ~ACC_WAKEUP_EVENT;
	}

	if(!read_gpio(BT_WKUP_MCU_PORT,BT_WKUP_MCU_PIN))
	{
		wakeup_source_mask |= BT_WAKEUP_EVENT;
		wakeup_source_mask |= BT_RESET_EVENT;
	}
	else
	{
		wakeup_source_mask &= ~BT_WAKEUP_EVENT;
	}

	if(!read_gpio(RTC_WKUP_PORT,RTC_WKUP_PIN))
	{
		wakeup_source_mask |= RTC_WAKEUP_EVENT;
	}
	else
	{
		wakeup_source_mask &= ~RTC_WAKEUP_EVENT;
	}

//	if(0 == wakeup_source_mask )
//	{
//		wakeup_source_mask |= BT_WAKEUP_EVENT;
//	}
}

void getwakeup()
{
	if(!read_gpio(ON_PORT,ON_PIN))
	{
		wakeup_source_mask_cycle |= ON_WAKEUP_EVENT;
	}
	else
	{
		wakeup_source_mask_cycle &= ~ON_WAKEUP_EVENT;
	}

//	if(!read_gpio(TJA1043_WKUP_PORT,TJA1043_WKUP_PIN))
//	{
//		wakeup_source_mask |= CAN_WAKEUP_EVENT;
//	}
//	else
//	{
//		wakeup_source_mask &= ~CAN_WAKEUP_EVENT;
//	}

	if(!read_gpio(ACC_PORT,ACC_PIN))
	{
		wakeup_source_mask_cycle |= ACC_WAKEUP_EVENT;
	}
	else
	{
		wakeup_source_mask_cycle &= ~ACC_WAKEUP_EVENT;
	}

	if(!read_gpio(BT_WKUP_MCU_PORT,BT_WKUP_MCU_PIN))
	{
		wakeup_source_mask_cycle |= BT_WAKEUP_EVENT;
	}
	else
	{
		wakeup_source_mask_cycle &= ~BT_WAKEUP_EVENT;
	}
}
extern bool NM_ON_FLAG;
void on_line_check()
{

    if(read_gpio(ON_PORT,ON_PIN))
    {
         NM_ON_FLAG = IG_KL15_OFF;//0;
       // return 1;
    }
    else
    {
        NM_ON_FLAG = IG_KL15_ON;//1;
    }
    //Debug_Printf( PRINT_LEVEL_LOG, "on_line_check  = %d!\r\n", NM_ON_FLAG );

    return ;
}

/*****************************************************************************
 *Function   :       sys_reset
 *Description:       系统软重启
 *****************************************************************************/
#include "../app/log/log.h"
extern FIL         fp;
extern xSemaphoreHandle LOG_WRITE_MUTEX, FLASH_WRITE_MUTEX,LOG_MUTEX;
void sys_reset(void)
{
	if(log_get_init_status() == true)
	{
		m_log("reset\r\n");
		f_close(&fp);
	}
	xSemaphoreTakeRecursive(FLASH_WRITE_MUTEX, portMAX_DELAY);
//	xSemaphoreTakeRecursive(LOG_MUTEX, portMAX_DELAY);
//	xSemaphoreTakeRecursive(LOG_WRITE_MUTEX, portMAX_DELAY);
	Power_Ip_MC_ME_SocTriggerResetEvent( POWER_IP_FUNC_RESET_MODE );
}

