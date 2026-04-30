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

//#include "../tt/scm.h"

#define BAT_TEM bat_temperature



static int Bat_temperature = 0;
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
        write_gpio_output(BT_PWR_EN_PORT,BT_PWR_EN_PIN,state);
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
//    case VIN_ADC_EN:
//        write_gpio_output(VIN_ADC_EN_PORT,VIN_ADC_EN_PIN,state);
//        break;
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


void PowerUp(void)
{
    PowerCtrlX(CAN_EN_1043,ON);
    PowerCtrlX(CAN_STB_1042,ON);
    PowerCtrlX(V3V3_EN,ON);

}
void TT_init()
{
	sys_msleep(100UL);
//	PowerCtrlX(V4V_EN,1);
//
//	PowerCtrlX(V3V3_EN,1);
//	PowerCtrlX(V1V8_EN,1);

    sys_msleep(600UL);
    PowerCtrlX(SCM_ON,0);

    sys_msleep(1200UL);
    PowerCtrlX(RESET_SCM,0);
    sys_msleep(1000UL);

 //  PowerCtrlX(BT_PWR_EN,1);

    PowerCtrlX(AP_WAKEUP_BB,0);
}
extern void UihFrameCreate(char *pBuffer, unsigned short usBufferLen);
void HuaLi_power_off()
{
//
//    if(muxorcar_select)
//    {
//      UihFrameCreate("AT+CFUN=0\r\n", sizeof("AT+CFUN=0\r\n"));
//    }
//    else
//    {
//        char cmd[] = "AT+CFUN=0\r\n";
//        SCM_UART_SEND(cmd,sizeof(cmd));
//    }
//    sys_msleep(100UL);
//    PowerCtrlX(SCM_ON,1);
//    sys_msleep(1000UL);
//    PowerCtrlX(RESET_SCM,1);
//    sys_msleep(100UL);
//    PowerCtrlX(V4V_EN,0);
}


//extern void log_close();
void PowerDown(void)
{
//    log_close();
    HuaLi_power_off();
    PowerCtrlX(CHARGE_EN,OFF);
//    PowerCtrlX(CAN_STB,OFF);
    PowerCtrlX(BT_PWR_EN,OFF);
//    PowerCtrlX(CAN_EN,OFF);
    PowerCtrlX(VIN_ADC_EN,OFF);
    PowerCtrlX(BAT_ADC_EN,OFF);
    PowerCtrlX(GPS_PWR_EN,OFF);
    PowerCtrlX(V4V_EN,OFF);
    PowerCtrlX(SCM_ON,1);
    //PowerCtrlX(VBAT_ON,OFF);
    //PowerCtrlX(WTD_EN,OFF);
}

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

//extern bool NM_ON_FLAG;
//void on_line_check()
//{
//
//    if(read_gpio(ON_PORT,ON_PIN))
//    {
//         NM_ON_FLAG=0;
//       // return 1;
//    }
//    else
//    {
//        NM_ON_FLAG=1;
//    }
//    //Debug_Printf( PRINT_LEVEL_LOG, "on_line_check  = %d!\r\n", NM_ON_FLAG );
//
//    return ;
//}

/*****************************************************************************
 *Function   :       sys_reset
 *Description:       系统软重启
 *****************************************************************************/
void sys_reset(void)
{
	Power_Ip_MC_ME_SocTriggerResetEvent( POWER_IP_FUNC_RESET_MODE/*POWER_IP_DEST_RESET_MODE*/ );
}

