#include <FreeRTOS.h>
#include <task.h>
#include "global.h"
#include "stdio.h"
#include "../midware/pm/power.h"
#include <string.h>
#include "../midware/gps/gps.h"
#include "../midware/flash/flash.h"
#include "semphr.h"
#include "../midware/rtc/rtc.h"
#include "../include/candbc_set.h"
#include "../../midware/exflash/exflash.h"
#include "../bluetooth/ble_protocol.h"
#include "../../include/at.h"
#include "../../midware/cfg/cfg_api.h"
#include "../../midware/dbg/dbg.h"
#include "../stcm/ecall.h"
#include "../stcm/cmux.h"
#include "../stcm/sreg.h"
#include "../tboxcan/can_nm_autosar.h"
#include "../tboxcan/can_mgr.h"
#include "../../include/candbc_set.h"
#include "../log/log.h"


uint8_t gpsuploadnow[24] = {0};
uint8_t tt_gps[50] = "AT^LOCAINFO=114266557,30250533\r\n";  // 预留足够空间存放结果字符串
uint8_t bt_upg_flag = 1;
uint8_t scm_upg_flag = 1;
uint64_t bt_act_time = 0;
uint8_t bt_cd_cnt = 0;

#define GPS_BUFF_LEN  100
#define gps_transfer(x) Debug_Printf(PRINT_LEVEL_DEBUG, #x)
#define GNSS_PRINTF 0

extern void scmup_start(void);
extern void set_scmup_filesize(unsigned int filesize);

extern void BackupCopy();
extern void scm_rst();

uint8_t run_flag = 1,boot_run_flag = 1;
int ecall_trigger_crash_time = 0;  //用于碰撞ECALL触发后，异常CFUN0，进行补发CFUN1时间戳
uint8_t bt_reset_cnt = 0;
uint8_t bt_moudle_curretn_error = 0;
uint8_t bt_reset_flag = 0;
int bt_reset_time = 0;
uint8_t tt_sim_reset_cnt = 0;
uint8_t bt_reset_lock = 0;

extern void resend_hangup();
extern CALL_STATE_t allCallState;

uint8_t cmgs_send_lock = 0;
void NotifyAppCloseEcall()
{
	uint8_t seqend[6]={0x40,0x01,0,0,0,0};   //通知车机APP退出当前ECALL界面
	MyDLCUihFrameCreate(seqend, 6,10,1);
}

void off_sleep_fwdg()//off后休眠倒计时喂狗操作
{
	bt_act_time = xTaskGetTickCount();//刷新
}

void sys_boot_update()
{
	Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate copy boot start. %d\r\n", xTaskGetTickCount());
//		if(memcmp(PamBuffer.BootHash256, PamBuffer.BootLastHash256, 32))
	{
		Debug_Printf(PRINT_LEVEL_LOG,"BootHash256 diff.\r\n");
		vTaskDelay(800UL);
		PamBuffer.BootValid = 0x02;
		// copytoboot();
		const int max_retry = 4;           // 最大重试次数
		int retry_count = 0;           // 重试次数
		extern void dcache_deinit();
		extern void dcache_init();
		dcache_deinit();
		while (copytoboot(retry_count) != 0 && retry_count++ < max_retry)//读
		{
			vTaskDelay(500UL);
			Debug_Printf(PRINT_LEVEL_LOG,"update fail retry %d\r\n", retry_count);
			m_log("update fail retry %d\r\n");
		}

		PamBuffer.BootValid = 0x03;   //APP升级后改为 03; 01是有效; 00是无效;02是升级中
		memcpy(PamBuffer.BootLastHash256, PamBuffer.BootHash256, 32);
		write_param();
		dcache_init();
	}

	Debug_Printf(PRINT_LEVEL_LOG,"update copy boot end. %d\r\n\r\n", xTaskGetTickCount());
	uds_diag_dtc_clear();//防止升级结束未响应dtc清除
}

void sys_app_update()
{
	Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nBackUp Curretn APP start. %d\r\n", xTaskGetTickCount());

	if(memcmp(PamBuffer.BackUpAppHash256, PamBuffer.AppHash256, 32))
	{
		Debug_Printf(PRINT_LEVEL_LOG,"BackUpAppHash256 diff.\r\n");
		PamBuffer.BackUpValid = 0x01;
		BOOT_VERSION ex_version = {0};
		read_workflash(&ex_version,BOOT_VERSION_EX_BASE,sizeof(BOOT_VERSION));
		if(memcmp(ex_version.major_ver,"BOOT V0.00",6) != 0)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"exbootcode not valid\r\n");
			extern int copytoexboot();
			copytoexboot();
		}
		vTaskDelay(1000UL);

		extern void BackupCopy();

		BackupCopy();

		PamBuffer.BackUpValid = 0x02;
		memcpy(PamBuffer.BackUpAppHash256, PamBuffer.AppHash256, 32);
		write_param();

		char backsoft[24] = {0};
		memcpy(backsoft, ECU_SVER, strlen(ECU_SVER));
		for(uint8_t i = strlen(ECU_SVER); i < 24; i++)
		{
			backsoft[i] = 0x20;
		}
		cfg_set_para(CFG_ITEM_BACKSOFT, backsoft, 24);

	}
	else
	{
		Debug_Printf(PRINT_LEVEL_LOG,"BackUpAppHash256 same.\r\n");
		PamBuffer.BackUpValid = 0x02;   //app备份完成后改为 02; 00是有效; 01是备份中
		write_param();
	}
	Debug_Printf(PRINT_LEVEL_LOG,"BackUp Curretn APP end. %d\r\n\r\n", xTaskGetTickCount());
}

void sys_bt_update()
{
	bt_upg_flag = 0;//一次唤醒/启动周期仅执行一次蓝牙升级
	Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nupdate bt start. %d\r\n", xTaskGetTickCount());
	if(PamBuffer.Btvalid == 0x0B)
	{
	}
	else
	{
	PamBuffer.Btvalid = 0x02;
	}
	vTaskDelay(1000UL);

	bt_uart_ota(PamBuffer.BtFileSize);
}

void sys_scm_update()
{
	scm_upg_flag = 0;//一次唤醒/启动周期仅执行一次天通升级

	if(PamBuffer.ScmValid == 0x0B)
	{
	}
	else
	{
	PamBuffer.ScmValid = 0x02;
	}
	vTaskDelay(1000UL);

	set_scmup_filesize(PamBuffer.ScmFileSize);
	scmup_start();
	m_printf("scm update start\r\n");
}

void uds_dtc_moudle_check()
{
	if((uds_fatreinit == 1) && (xTaskGetTickCount() > (uds_flash_error_time + (120 * 1000))))
	{
		uds_fatreinit = 2;
		if(fatfs_reinit() !=  FR_OK)
		{
		   flash_error = 1;
		}
		log_init();
	}

	if((uds_diag_log_flag == 1) && (xTaskGetTickCount() > 5000))
	{
		dumpuds_log();
		uds_diag_log_flag = 0;
	}

	if((sim_tmp_status == 1) && (tt_sim_reset_cnt == 0))
	{
		++tt_sim_reset_cnt;
		Debug_Printf(PRINT_LEVEL_LOG, "tt sim is error, tt reset.\n" );
		m_log("tt sim is error, reset tt.\n");
		tt_reset_flag = true;
	}

	if((1 == bt_moudle_curretn_error) && (bt_reset_cnt < 2) && ((xTaskGetTickCount() - bt_reset_time) > 75000)
	   && (bt_reset_lock == 0))
	{
		bt_reset_time = xTaskGetTickCount();
		bt_reset_cnt++;
		bt_moudle_curretn_error = 0;
		Debug_Printf(PRINT_LEVEL_LOG, "bt moudle at timeout, bt reset.\n" );
		m_log("bt moudle at timeout, bt reset.\n");
		bt_reset_flag = 1;

		PowerCtrlX(BT_PWR_EN, 1);
		vTaskDelay(500UL);
		PowerCtrlX(BT_PWR_EN, 0);

		if(bt_reset_cnt == 2)
		{
			bt_reset_lock = 1;
		}
	}

	if((1 == bt_reset_flag) && (xTaskGetTickCount() - bt_reset_time) > 6000)
	{
		bt_reset_flag = 0;
	}
}

void sys_ecall_check()
{
	if((StayInBattery == 1) && (at_info.cfun != 1))
	{
		/* 触发一次碰撞后，防止后续模组等异常CFUN0，进行补发CFUN1 */
		if((xTaskGetTickCount() - ecall_trigger_crash_time) > 30000)
		{
			HTDM1310_CFUN(1);

			ecall_trigger_crash_time = xTaskGetTickCount();
			Debug_Printf(PRINT_LEVEL_LOG, "trigger crash ecall, cfun is not 1, do cfun 1.\n" );
			m_log("trigger crash ecall, cfun is not 1, do cfun 1.\n");
		}
	}

	/*
	* 被动ECALL触发后，110s仍未注上网络，则判断本次失败，结束ECALL
	* 被动ECALL触发后，110s电话未拨通成功（不在响铃或通话中），则认为该通电话触发失败
	*/
	if((xTaskGetTickCount() > (110*1000 + gEcallTriggerTime)) && (ecallState != ECALL_ST_OK)
		&& (ecallState != ECALL_ST_INIT) && (gMsdEcallState == 1))
	{
		if(ecallState < ECALL_ST_CALLEND)
		{
			ecall_state_reset();                  //清空ecall触发队列，防止异常进入

			ecallState = ECALL_ST_END;            //状态机结束
			gMsdEcallState = G_ECALL_END;         //ecall结束

			req_ivi_bt_connect_stop();
			set_send_0x545_flag(STOP_SEND_0x545);
			Set_SBox_CANID_0x545(MSD_ST_NOSIGN, ECALL_ST_NOSIGN);

			gSmsSendState = MSD_ST_NOSIGN;        //置失败值
			ecallStateWork = ECALL_ST_NOSIGN;

			if(((callstate == 1) || (call_orig == 2)) && (allCallState != CALL_ST_VOICEFORMAT) && (allCallState != CALL_ST_CONN))
			{
				Debug_Printf(PRINT_LEVEL_LOG, "timeout 110s, hangup all.\n" );
				m_log("timeout 110s, hangup all.\n");
				resend_hangup();
			}

			NotifyAppCloseEcall();
			Debug_Printf(PRINT_LEVEL_LOG, "trigger ecall faild, timeout 110s. ecall end %d. %d\n", ecallState, ecall_state_get_num());
			m_log("trigger ecall faild, timeout 110s. ecall end %d. %d\n", ecallState, ecall_state_get_num());
		}
	}
}

void sys_pdu_check()
{
	/*
	* 短信发送超时判断，长时间未收到CMGS或CDS返回
	*/
	if((0 == cmgs_send_lock) && (0 != gSmsSendTime) && (xTaskGetTickCount() - gSmsSendTime > 60000))
	{
		if(MSD_ST_OK == gSmsSendState)
		{

		}
		else
		{
			Debug_Printf(PRINT_LEVEL_LOG, "send message error!!!. by timeout 60s\r\n");
			m_log("send message error!!!. by timeout 60s\r\n");
		}

		cmgs_send_lock = 1;
		gSmsSendState = MSD_ST_OK;//MSD_ST_NOSIGN;  //默认发送成功
	}
	else if((1 == cmgs_send_lock) && (0 != gSmsSendTime)) //65s后强制清除状态
	{
		cmgs_send_lock = 0;
		gSmsSendTime = 0;
		Debug_Printf(PRINT_LEVEL_LOG, "clear sms send time.\r\n");
	}
}

void sys_version_check()
{
    BOOT_VERSION version = {0};
    ReadIntWorkFlash(&version,BOOT_VERSION_BASE,sizeof(BOOT_VERSION));

    if (run_flag == 1 && xTaskGetTickCount() > 10 * 1000)
    {
        run_flag = 0;
        BackUp_Info data1 = {0x00};
        BackUp_write(&data1);
        Debug_Printf(PRINT_LEVEL_LOG,"\r\n\r\nbackup flag ok. %d\r\n", xTaskGetTickCount());
    }

    if (PamBuffer.Btvalid == 0x03)
	{
		PamBuffer.Btvalid = 0x04;   //APP升级后改为 04; 01是有效; 00是无效;02是已发送升级请求;03是升级流程已走完，待打印
		write_param();

		m_log("update bt successful.\r\n");
		Debug_Printf(PRINT_LEVEL_LOG,"update bt end. %d\r\n\r\n", xTaskGetTickCount());
	}

    if (boot_run_flag == 1 && xTaskGetTickCount() > 30 * 1000)
	{
		boot_run_flag = 0;
		if (memcmp(version.major_ver,"BOOT V0.00",6) == 0)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"boot version is normal\r\n");
			m_log("boot version is normal\r\n");
		}
		else
		{
			Debug_Printf(PRINT_LEVEL_LOG,"btl_version:%s %s\r\n",version.major_ver,version.minor_ver);
			Debug_Printf(PRINT_LEVEL_LOG,"boot version is abnormal\r\n");
			m_log("boot version is abnormal\r\n");
//			PamBuffer.BootValid = 0x01;   //APP升级后改为 03; 01是有效; 00是无效;02是升级中
//			write_param();
		}
	}
}

void sys_ota_check()
{
    if((PamBuffer.BootValid == 0x01 || PamBuffer.BootValid == 0x02) && xTaskGetTickCount() > 12 * 1000)   //20s 后在开始升级
	{
//    	xEventGroupSetBits(xSysEvents, EVT_BOOT_UPGRADE);
    	sys_boot_update();
	}
    else if((PamBuffer.BackUpValid == 0x00 || PamBuffer.BackUpValid == 0x01) && xTaskGetTickCount() > 45 * 1000)  //45s 后在开始拷贝
	{
//    	xEventGroupSetBits(xSysEvents, EVT_APP_BACKUP);
    	sys_app_update();
	}
    else if((PamBuffer.Btvalid == 0x01 || PamBuffer.Btvalid == 0x02 || PamBuffer.Btvalid == 0x0B) && xTaskGetTickCount() > 75 * 1000 && bt_upg_flag)// 120s后升级蓝牙
	{
//    	xEventGroupSetBits(xSysEvents, EVT_BT_UPGRADE);
    	sys_bt_update();
	}
    else if((PamBuffer.ScmValid == 0x01 || PamBuffer.ScmValid == 0x02 || PamBuffer.ScmValid == 0x0B) && xTaskGetTickCount() > 90 * 1000 && scm_upg_flag)
    {
//    	xEventGroupSetBits(xSysEvents, EVT_SCM_UPGRADE);
    	sys_scm_update();
    }
}

void Sys_bt_status()
{
    get_IccMac();//持续更新车机mac
    sms_reg_handle();//检测注册短信

    //更新sbox状态
    if((GetSboxStatus(SBOX_ST_GPSANT) != 0)||
		   (GetSboxStatus(SBOX_ST_SIM) != 0)||
		   (GetSboxStatus(SBOX_ST_BTMODULE) != 0)||
		   (GetSboxStatus(SBOX_ST_TTMODULE) != 0)||
		   (GetSboxStatus(SBOX_ST_GPSMODULE) != 0)||
		   (GetSboxStatus(SBOX_ST_TTANT) != 0)
    )
    {
 	   UpdateSboxStatus(SBOX_ST_WORK, 1);//异常
    }
    else
    {
 	   if(at_info.op_mode == 1)
 	   {
 		   UpdateSboxStatus(SBOX_ST_WORK, 2);//注网
 	   }
 	   else
 	   {
 		   UpdateSboxStatus(SBOX_ST_WORK, 0);//待机
 	   }
    }
    bt_dic_handle();

	/*off后自动休眠策略：off后，若连续15分钟无操作则主动休眠*/
	if((false == can_KL15_state_check()) && (false == ACC_wakeup_state_check()))//off才操作
	{
		if (xTaskGetTickCount() > (bt_act_time + (1000*60*15)))//检测时长15分钟
		{
			m_printf("0ff 15min,do sleep!\r\n");
			m_log("0ff 15min,do sleep!\r\n");
			//关蓝牙
			PowerCtrlX(BT_PWR_EN, 1);
			vTaskDelay(500UL);
			PowerCtrlX(BT_PWR_EN, 0);
			//休眠
			all_pow_close();
		}
	}
	else
	{
		off_sleep_fwdg();//on时刷新
	}

    if(tt_reset_flag == true)
    {
    	Debug_Printf(PRINT_LEVEL_LOG,"(gnss)do tt reset!\r\n");
 	   m_log("(gnss)do tt reset!\r\n");
 	   tt_reset_flag = false;
 	   scm_rst();
    }
    if(sys_reset_flag == true)
    {
       Debug_Printf(PRINT_LEVEL_LOG,"(gnss)do sys reset!\r\n");
 	   m_log("(gnss)do sys reset!\r\n");
 	   sys_reset_flag = false;
       sys_reset();
    }
}

void SysCheck()
{
	uds_dtc_moudle_check();
	sys_ecall_check();
	sys_pdu_check();
	sys_version_check();
	Sys_bt_status();
	sys_ota_check();
}

void SysManage_Task()
{
    BOOT_VERSION version = {0};
    ReadIntWorkFlash(&version,BOOT_VERSION_BASE,sizeof(BOOT_VERSION));
    Debug_Printf(PRINT_LEVEL_LOG,"btl_version:%s %s\r\n",version.major_ver,version.minor_ver);

    while (1)
    {
    	SysCheck();

        vTaskDelay(100UL);
    }
}
