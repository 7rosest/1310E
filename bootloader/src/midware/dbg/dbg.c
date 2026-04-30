#include "./dbg.h"
#include <FreeRTOS.h>

#include "stdarg.h"
//#include <task.h>
//#include <queue.h>
#include "global.h"
#include "ringbuffer_ex.h"
#include "../flash/flash.h"
//#include "../gps/gps.h"
//#include "../midware/can/SBOX_0828_6.h"
#include "../pm/power.h"
//#include "semphr.h"
#include "../interface/uart/uart_interface.h"

#include "../cfg/cfg_api.h"
#include "../cfg/cfg_para.h"
#include "../midware/hse/HseTest.h"

#define MAJOR_VER "BOOT-DV"
#define MINOR_VER "V20250214_1"
#define DBC_VER   "DBC   CANFD_V1.2.1_20240831"
#define DisableAllInterrupts()  __asm(" cpsid i")

unsigned int mask;
#define TASK_SYS_EVENT_READ   (1<<17)
#define SHELL_EVENT_READ kernelSetTaskEvent(&mask,TASK_SYS_EVENT_READ)

volatile unsigned char g_xModemCommEnable;
uint8_t recvBuff[2048];
/*
 * recvPipe,recvPtr,dbg_uart_user_buffer,由.my_data 改为 .my_data1
 */
__attribute__ ((section(".my_data1")))uint8_t recvPipe[2048];
__attribute__ ((section(".my_data1")))uint16_t recvPtr = 0;
ringbuffer_t dbg_rx_ring;

__attribute__ ((section(".my_data1")))uint8_t dbg_uart_user_buffer[2048];


void ShellPrintf(uint8_t cmdSource,uint32_t instance,const char *buf, int len)
{
	while (uart_txfifo_empty_interface(DEBUG_UART) != true) {};
	uart_transmit_interface(DEBUG_UART, buf, len, 1000000);
}

void dbg_uart_printf(void *fmt, ...)
{
    if(g_xModemCommEnable)
    {
      return;
    }
    uint8_t uart_out_data[350];
    va_list arg;
    memset((void*)uart_out_data,0,350);
    /* UART Print */
    va_start(arg, fmt);
    vsprintf((char*)&uart_out_data[0], (char*)fmt, arg);
    if(uart_out_data[349] != 0)
    {
//        dubg_cnt ++;
//        Debug_Printf(PRINT_LEVEL_LOG, "dubg_cnt = %d\r\n", dubg_cnt);
        return;
    }
    while (uart_txfifo_empty_interface(DEBUG_UART) != true) {};
    uart_transmit_interface(DEBUG_UART, (uint8_t *)uart_out_data,strlen((char *)uart_out_data),1000000);
    va_end(arg);
}


/* command list */
typedef struct
{
    const char cmdName[100];
    const void * cmdHandler;
    char cmdHelp[20];
} commandStruct;

/* shell cmd */
typedef struct
{
    unsigned char used;
    unsigned char name[16];
    unsigned int  cmdNum;
    commandStruct *cmdList;
} ShellStruct;

/* shell list */
ShellStruct shellList[1];
unsigned int addShellList( ShellStruct *pShell )
{
    unsigned int i;

    for ( i = 0; i < sizeof( shellList ) / sizeof( shellList[0]); i++ )
    {
        if ( shellList[i].used == 0 )
        {
            shellList[i].used    = 1;
            shellList[i].cmdList = pShell->cmdList;
            shellList[i].cmdNum  = pShell->cmdNum;

            memcpy( shellList[i].name, pShell->name, sizeof( pShell->name ) - 1 );

            return 0;
        }
    }

    return 1;
}

void sys_msleep(uint32_t ms)
{
    vTaskDelay(ms);
}


/* show version */
extern void showVersion( uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
    Debug_Printf(PRINT_LEVEL_LOG,"Re:%s %s\r\n",MAJOR_VER,MINOR_VER);
//    Debug_Printf(PRINT_LEVEL_LOG,"Re:%s\r\n",DBC_VER);

    return;
}
void reset( uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
	sys_reset();
}







static void setio(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
	int device;
	int state;

	sscanf((char const*)argv[0], "%u", &device );
	sscanf((char const*)argv[1], "%u", &state );

	PowerCtrlX(device,state);
	return;
}

uint32_t func = 0;
void jump_to_app()
{
//	sys_msleep(100);

		//	func = *(uint32_t volatile *)(ADDR_APP + 0xC);
				//	            func = *(uint32_t volatile *)(((uint32_t)func) + 0x4);   //add this line of code.
				//	            func = ((((uint32_t)func) & 0xFFFFFFFEU) | 1u);
				//	            (* (void (*) (void)) func)();
				func = *(uint32_t volatile *)(IMAGE_CODE + 0xC);
									func = *(uint32_t volatile *)(((uint32_t)func) + 0x4);
									func = ((((uint32_t)func) & 0xFFFFFFFFU));    // Reset_Handler+1  --> required to avoid hard fault
									(* (void (*) (void)) func)();

}
static void jump( uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
    /* show help */
    if (argc == 2 && argv[0][0] == '!')
    {
        Debug_Printf(PRINT_LEVEL_LOG,"%10s - jump.\r\n", argv[1]);
        return 0;
    }

	Debug_Printf(PRINT_LEVEL_LOG, "jump to APP\r\n");
	sys_msleep(100);
	jump_to_app();


//		DisableAllInterrupts();


    return;
}
/* Exported constants : Xmodem协议的相关控制字符定义 ---------------------------*/
#define XMODEM_SOH                  0x01    /* 传输128字节启动标志  */
#define XMODEM_STX                  0x02    /* 传输1024字节启动标志 */
#define XMODEM_EOT                  0x04    /* 传输结束 */
#define XMODEM_ACK                  0x06    /* 应答     */
#define XMODEM_NAK                  0x15    /* 非应答   */
#define XMODEM_CAN                  0x18    /* 取消传输 */
#define XMODEM_CTRLZ                0x1A    /* 数据填充 */
#define XMODEM_C   (0x43)

/* Exported constants --------------------------------------------------------*/
#define XMODEM_TX_STATE_WAIT_SOH    0
#define XMODEM_TX_STATE_SEND_DAT    1
#define XMODEM_TX_STATE_WAIT_ACK    2
#define XMODEM_TX_STATE_WAIT_EOT    3

#define xmodeTimeout 100
void dbg_uart_init()
{
    clear_ringBuffer(&dbg_rx_ring);
}
uint32_t dbg_uart_send(const uint8_t *buffer, uint32_t size)
{
    while (uart_txfifo_empty_interface(DEBUG_UART) != true) {};
    uart_transmit_interface(DEBUG_UART, (uint8_t *)buffer,1, 1000000);
    return 0;
}
uint32_t dbg_uart_recv(uint8_t *buffer, uint32_t size)
{
    uint32_t len;
    len = read_ringBuffer(buffer, size, &dbg_rx_ring);
    return len;
}
/* update from bin : xmodem  */

unsigned short calCRC16(const unsigned char *data, signed int len)
{
    unsigned int i;
    unsigned short crc = 0;
    while (--len >= 0)
    {
        i = 8;
        crc = crc ^ (((unsigned short) * data++) << 8);

        do
        {
            if (crc & 0x8000)
            {
                crc = (crc << 1) ^ 0x1021;
            }
            else
            {
                crc = crc << 1;
            }
        }
        while (--i);
    }
    return crc;
}
uint32_t driverGetUptime( void )
{
    return xTaskGetTickCount() / 10;
}
static int xbin(uint8_t cmdSource,uint32_t instance ,unsigned int argc, unsigned char **argv)
{
    unsigned char buf[2048];
    unsigned char expectedSeq = 1;
    unsigned int handshake = 1;
    uint32_t recvTOup = 0;
    unsigned int num;
    unsigned int endSession = 0;
    unsigned int offset = 1;
    unsigned int lastLen = 0;
    unsigned int flash_app_addr = IMAGE_CODE;

    unsigned int busoffcnt=0;
    unsigned short crc16data=0;

    /* show help */
    if (argc == 2 && argv[0][0] == '!')
    {
        Debug_Printf(PRINT_LEVEL_LOG,"%10s - xbin.\r\n", argv[1]);
        return 0;
    }
    Debug_Printf(PRINT_LEVEL_LOG,"xbin flash ADDR: 0x%x!\r\n", flash_app_addr);

    g_xModemCommEnable = 1;

    dbg_uart_init();
    buf[0] = XMODEM_C;
    dbg_uart_send(buf, 1);
    handshake = 1;
    recvTOup = driverGetUptime();
    while (1)
    {

        if (dbg_uart_recv(&buf[0], 1))
        {
            switch (buf[0])
            {
                //busoffcnt=0;
                case XMODEM_SOH:
                    {
                        if (handshake)
                        {
                            handshake = 0;
                        }
                        offset = 1;
                        recvTOup = driverGetUptime();
                        while (1)
                        {
                            // continue recv data
                            num = dbg_uart_recv(buf + offset, 1);

                            if (num)
                            {
                                offset++;
                                // reset timeout
                                recvTOup = driverGetUptime();
                            }

                            if (offset == 133)
                            {
                                crc16data = calCRC16(&buf[3], 128);
                                if( (expectedSeq == (buf[1] + 1) % 0x100)&&
                                    (crc16data==(buf[131]*256+buf[132])) )
                                {
                                    busoffcnt=0;
                                    buf[0] = XMODEM_ACK;
                                    dbg_uart_send(buf, 1);
                                    recvTOup = driverGetUptime();
                                    break;
                                }
                                else if( (expectedSeq == buf[1])&&(0xFF-buf[1] == buf[2]) &&
                                    (crc16data==(buf[131]*256+buf[132])) )
                                {
                                    busoffcnt=0;
                                    expectedSeq++;
                                    lastLen = 128;
                                    if(isFlashBlockStartAddr(flash_app_addr) == 1)
                                    {
                                    	if(Flash_SE(flash_app_addr) == 1)
                                    	{

                                    	}
                                    	else
                                    	{
                                    		endSession = 3;
                                    		break;
                                    	}
                                    }

                                    if (Flash_WriteBufferDirect(&buf[3], flash_app_addr, lastLen) == 1)
                                    {
                                    	flash_app_addr += lastLen;
                                    	buf[0] = XMODEM_ACK;
                                    	dbg_uart_send(buf, 1);
                                    	recvTOup = driverGetUptime();
                                    	break;
                                    }
                                    else
                                    {
                                    	if(Flash_WriteBufferDirect(&buf[3], flash_app_addr, lastLen) == 1)
                                    	{
                                    		flash_app_addr += lastLen;
                                    		buf[0] = XMODEM_ACK;
                                    		dbg_uart_send(buf, 1);
                                    		recvTOup = driverGetUptime();
                                    		break;
                                    	}
                                    	else
                                    	{
                                    		endSession = 3;
                                    		break;
                                    	}
                                    }
                                }
                                else  //校验不通过
                                {
                                    endSession = 1;
                                    break;
                                }

                            }
                            if (driverGetUptime() > recvTOup + xmodeTimeout)  //超时
                            {
                                endSession = 1;
                                break;
                            }
                        }
                    }
                    break;

                case XMODEM_STX:
                    {
                        if (handshake)
                        {
                            handshake = 0;
                        }
                        offset = 1;
                        recvTOup = driverGetUptime();
                        while (1)
                        {
                            // continue recv data
                            num = dbg_uart_recv(buf + offset, 1);

                            if (num)
                            {
                                offset++;
                                // reset timeout
                                recvTOup = driverGetUptime();
                            }
                            if (offset == 1029)
                            {
                                crc16data = calCRC16(&buf[3], 1024);
                                if( (expectedSeq == (buf[1] + 1) % 0x100) &&
                                    (crc16data==(buf[1027]*256+buf[1028])))
                                {
                                    busoffcnt=0;
                                    buf[0] = XMODEM_ACK;
                                    dbg_uart_send(buf, 1);
                                    recvTOup = driverGetUptime();
                                    break;
                                }
                                else if( (expectedSeq == buf[1])&&(0xFF-buf[1] == buf[2]) &&
                                    (crc16data==(buf[1027]*256+buf[1028])) )
                                {
                                    busoffcnt=0;
                                    expectedSeq++;
                                    lastLen = 1024;
                                    if(isFlashBlockStartAddr(flash_app_addr) == 1)
                                    {
                                    	if(Flash_SE(flash_app_addr) == 1)
                                    	{

                                    	}
                                    	else
                                    	{
                                    		endSession = 3;
                                    		break;
                                    	}
                                    }

                                    if (Flash_WriteBufferDirect(&buf[3], flash_app_addr, lastLen) == 1)
                                    {
                                    	flash_app_addr += lastLen;
                                    	buf[0] = XMODEM_ACK;
                                    	dbg_uart_send(buf, 1);
                                    	recvTOup = driverGetUptime();
                                    	break;
                                    }
                                    else
                                    {
                                    	if(Flash_WriteBufferDirect(&buf[3], flash_app_addr, lastLen) == 1)
                                    	{
                                    		flash_app_addr += lastLen;
                                    		buf[0] = XMODEM_ACK;
                                    		dbg_uart_send(buf, 1);
                                    		recvTOup = driverGetUptime();
                                    		break;
                                    	}
                                    	else
                                    	{
                                    		endSession = 3;
                                    		break;
                                    	}
                                    }
                                }
                                else
                                {
                                    endSession = 1;
                                    break;
                                }
                            }
                            if (driverGetUptime() > recvTOup + xmodeTimeout)
                            {
                                endSession = 1;
                                break;
                            }
                        }
                    }
                    break;
                case XMODEM_EOT:
                    {
                        // send ACK
                        buf[0] = XMODEM_ACK;
                        dbg_uart_send(buf, 1);
                        endSession = 2;
                    }
                    break;
                default:
                    {
                        endSession = 1;
                    }
                    break;
            }
            if ( (endSession==3) ||(endSession==2) )
            {
                break;
            }
        }
        else
        {
            if (handshake)
            {
                if (driverGetUptime() > recvTOup + xmodeTimeout)
                {
                    handshake++ ;

                    if (handshake > 60)
                    {
                        endSession = 3;
                        break;
                    }
                    else
                    {

                        buf[0] = XMODEM_C;
                        dbg_uart_send(buf, 1);
                        recvTOup = driverGetUptime();

                    }
                }
            }
            else
            {
                if (driverGetUptime() > recvTOup + xmodeTimeout)
                {
                    endSession = 1;
                }
            }
        }
        if(endSession==1) //重传
        {
            while(driverGetUptime() < recvTOup + xmodeTimeout);
            endSession=0;

            busoffcnt++;
            if(busoffcnt>30)
            {
                endSession = 3;
                break;
            }
            else
            {
            	dbg_uart_init();
                buf[0] = XMODEM_NAK;
                dbg_uart_send(buf, 1);
                recvTOup = driverGetUptime();
            }
        }
    }

    if(endSession==3)
    {
        buf[0] = XMODEM_CAN;
        dbg_uart_send(buf, 1);
    }
    /* clear */
    g_xModemCommEnable = 0;
    sys_msleep(100);
    if (endSession == 2)
    {
        //boot_clear();
        Debug_Printf(PRINT_LEVEL_LOG,"recv file OK!\r\n");
        sys_msleep(3000);
        jump_to_app();
        return 1;
    }
    else
    {
        Debug_Printf(PRINT_LEVEL_LOG,"recv file ERROR!\r\n");
    }
    g_xModemCommEnable = 0;
    return 1;
}





void CPU_info(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
	uint8_t CPU_info[400] = {0};
	vTaskList(CPU_info);
	Debug_Printf(PRINT_LEVEL_LOG,"name		status	PRIORITY stack	number \r\n");
	Debug_Printf(PRINT_LEVEL_LOG,"%s \r\n",CPU_info);

	Debug_Printf(PRINT_LEVEL_LOG,"name		runtime		use\r\n");
	vTaskGetRunTimeStats(CPU_info);
	Debug_Printf(PRINT_LEVEL_LOG,"%s \r\n",CPU_info);
}

extern int cfg_dump_para();
static void dumpcfg(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
	cfg_dump_para();
}

static int dev_shell_setsn(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
    int ret;
    char sn[15] = {0};

    if (argc != 1)
    {
        Debug_Printf(PRINT_LEVEL_LOG," usage: setsn <sn>\r\n");
        return -1;
    }

    snprintf(sn, 15, "%s", (char const*)argv[0]);
    if(strlen(sn) > 8 )
    {
        Debug_Printf(PRINT_LEVEL_LOG,"error len, (0,8)\r\n");
        return 1;
    }

    ret = cfg_set_para(CFG_ITEM_SN, sn, 8);

    if (0 != ret)
    {
        Debug_Printf(PRINT_LEVEL_LOG," set sn number failed\r\n");
        return 2;
    }

    Debug_Printf(PRINT_LEVEL_LOG," set sn ok!\r\n");
    return 0;
}

static int dev_shell_setvin(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
    int ret;
    char vin[20] = {0};

    if (argc != 1)
    {
        Debug_Printf(PRINT_LEVEL_LOG," usage: setvin <vin>\r\n");
        return -1;
    }

    snprintf(vin, 20, "%s", (char const*)argv[0]);
    if(strlen(vin) != 17 )
    {
        Debug_Printf(PRINT_LEVEL_LOG,"error len, must 17\r\n");
        return 1;
    }

    ret = cfg_set_para(CFG_ITEM_VIN, vin, 17);

    if (0 != ret)
    {
        Debug_Printf(PRINT_LEVEL_LOG," set vin failed\r\n");
        return 2;
    }

    Debug_Printf(PRINT_LEVEL_LOG," set vin ok!\r\n");
    return 0;
}

extern uint8_t shellupdate;
static int update(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
	shellupdate = 0x01;
    Debug_Printf(PRINT_LEVEL_LOG,"Manual update!\r\n");
    return 0;
}

extern void hse_deinit();
static int hsedeinit(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
	hse_deinit();
    return 0;
}

static int hsedemo(uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
	if(HseUsecase_Crypto_Mac() == HSE_SRV_RSP_OK)
		Debug_Printf(PRINT_LEVEL_LOG,"AES128-CMAC TEST OK!!!\r\n");

	if(HseUsecase_Crypto_HashStreamExample() == HSE_SRV_RSP_OK)
		Debug_Printf(PRINT_LEVEL_LOG,"HASH256 TEST OK!!!\r\n");

	if(HseUsecase_Crypto_Sign() == HSE_SRV_RSP_OK)
		Debug_Printf(PRINT_LEVEL_LOG,"RSA2048 TEST OK!!!\r\n");

	HseRand();
}

static commandStruct commandList[] =
{
    {"version",  (void *)showVersion,      "version."},
	{"reset",  (void *)reset,      "reset."},
	{"setio",  (void *)setio,      "setio ."},
	{"cpu_info",  (void *)CPU_info,      "CPU_info ."},
	{"dumpcfg",  (void *)dumpcfg,      "dumpcfg ."},
    {"setdefault",  (void *)cfg_set_default,      "set default cfg."}, 
	{"setvin",  (void *)dev_shell_setvin,      "set vin."}, 
	{"setsn",  (void *)dev_shell_setsn,      "set sn."}, 
	{"jump",  (void *)jump,      "jump to app."},
	{"xbin",  (void *)xbin,      "xbin."},
	{"update",  (void *)update,      "update."},
	{"hsedeinit",  (void *)hsedeinit,      "hsedeinit."},
	{"hsedemo",  (void *)hsedemo,      "hsedemo."},
};

static void showHelp( uint8_t cmdSource,uint32_t instance )
{
    unsigned int i,j;
    commandStruct *pCmdList;
    Debug_Printf(PRINT_LEVEL_LOG,"Shell command List:num = %d\r\n",shellList[0].cmdNum);
    char buf[200];
    
    for ( i = 0; i < sizeof(shellList)/sizeof(shellList[0]); i++ )
    {
        if ( shellList[i].used )
        {
            pCmdList = shellList[i].cmdList;

            for( j = 0 ; j < shellList[0].cmdNum; j ++ )
            {
                //Debug_Printf(PRINT_LEVEL_LOG,"%.30s - %s\r\n", pCmdList[j].cmdName, pCmdList[j].cmdHelp);
                sprintf(buf,"%.30s - %s\r\n", commandList[j].cmdName, commandList[j].cmdHelp);//.11
            	ShellPrintf(cmdSource,instance,buf,strlen(buf));
            }
        }
    }
}

static unsigned int runCmd( uint8_t cmdSource,uint32_t instance,unsigned char *strLine )
{
    unsigned int argc, i,j;
    unsigned char argv[17][128];//256
    unsigned char *argvv[20];
    commandStruct *pCmdList;

    /* init argv */
    argv[0][0] = 0;
    /* get argv */
    argc = sscanf((char const *)strLine, "%s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s",
            &argv[0][0], &argv[1][0], &argv[2][0], &argv[3][0],
            &argv[4][0], &argv[5][0], &argv[6][0], &argv[7][0],
			&argv[8][0], &argv[9][0], &argv[10][0], &argv[11][0], &argv[12][0],
            &argv[13][0], &argv[14][0], &argv[15][0], &argv[16][0]);

    argvv[0] = argv[1];
    argvv[1] = argv[2];
    argvv[2] = argv[3];
    argvv[3] = argv[4];
    argvv[4] = argv[5];
    argvv[5] = argv[6];
    argvv[6] = argv[7];
    argvv[7] = argv[8];
    argvv[8] = argv[9];
    argvv[9] = argv[10];
    argvv[10] = argv[11];
    argvv[11] = argv[12];
    argvv[12] = argv[13];
    argvv[13] = argv[14];
    argvv[14] = argv[15];
    argvv[15] = argv[16];

    argvv[argc] = argv[0]; //command name

    for ( i = 0; i < sizeof(shellList)/sizeof(shellList[0]); i++ )
    {
        if ( shellList[i].used )
        {
            pCmdList = shellList[i].cmdList;

            for( j = 0 ; j < shellList[i].cmdNum; j ++ )
            {
                if( strcmp((char const *)argv[0], pCmdList[j].cmdName) == 0)
                {
                    ((void(*)(uint8_t,uint32_t,unsigned int, unsigned char**))(unsigned int)pCmdList[j].cmdHandler)
                        ( cmdSource,instance,argc - 1, (unsigned char**)argvv );

                    return 0;
                }
            }
        }
    }
    return 1;
}

unsigned int runShellCMD( uint8_t cmdSource,uint32_t instance,unsigned char *strLine )
{
    unsigned int i = 0, j = 0,len;
    len = strlen( (char const*)strLine );
    for( i = 0; i < len ; i++ )
    {
        if( (strLine[i] == '\r') && (strLine[i+1] == '\n') )
        {
            strLine[i] = '\0';
            if ( runCmd( cmdSource,instance,strLine + j ) )
            {
                Debug_Printf(PRINT_LEVEL_LOG,"Unkown1 shell cmd: %s\r\n", (strLine+j));
                showHelp(cmdSource,instance);
                return 1;
            }
            j = i + 2;
        }
    }
    if(( i == len) && ((j + 1) <= len))//string no \r\n
    {
        if ( runCmd( cmdSource,instance,strLine + j ) )
        {
            Debug_Printf(PRINT_LEVEL_LOG,"Unkown2 shell cmd: %s\r\n", (strLine+j));
            showHelp(cmdSource,instance);
            return 1;
        }
    }
    return 0;
}

void ShellInit( void )
{
    ShellStruct uShell ={   1,              /* used */
                                "user shell",   /* name */
                                0,              /* cmdNum */
                                0               /* cmdlist */
                            };
    uShell.used = 1;
    uShell.cmdNum = sizeof( commandList ) / sizeof( commandList[0] );
    uShell.cmdList = commandList;
    addShellList( &uShell );
    return;
}

void RingbufferInit( void )
{
  create_ringBuffer(&dbg_rx_ring,recvBuff,2048);
}
/* set task event (used in ISR) */
void kernelSetTaskEvent( unsigned int* mask,unsigned int event )
{
    *mask |= event;
    return;
}

void runcmd(void)
{
    runShellCMD(1,0,(unsigned char*)recvPipe);
    memset((void*)recvPipe,0,256);
}

void checkcmd(void)
{
    if(mask & TASK_SYS_EVENT_READ)
    {
        mask &= ( ~ TASK_SYS_EVENT_READ );
        runcmd();
    }
    
    
}
//
/* Asynchronously receive callback function. */
void dbg_uart_rx_callback(uint8_t rx_data)
{
    uint8_t tempchar;
    static uint8_t lastchar;
//    if (SDRV_UART_RxCompleted == status) 
//    {           

        if(g_xModemCommEnable)
        {
            write_ringBuffer( &rx_data, 1 , &dbg_rx_ring);
        }
        else
        {
            tempchar = rx_data;
        }

        if(g_xModemCommEnable)
        {
            //uart_receive_interface(DEBUG_UART, dbg_uart_user_buffer, 1);
            return;
        }
                

        if(recvPtr>=256) {recvPtr = 0;}
        recvPipe[recvPtr++] = tempchar;
        if(lastchar == '\r' && tempchar == '\n')
        {
            recvPipe[recvPtr++] = 0;
            recvPtr = 0;
            SHELL_EVENT_READ;
        }
        lastchar = tempchar;
        

//    }
    return;
}

void debuguart_init(void)
{
        /* Set port pin for UART */

    uart_init_interface(DEBUG_UART);

}
