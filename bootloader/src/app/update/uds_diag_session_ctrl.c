/*****************************************************************************
*   Include Files
*****************************************************************************/
#include "uds_diag.h"
#include "uds_server.h"

#include "uds_eflash.h"
#include "uds_file.h"
#include "../../midware/uds_new/uds_s.h"
#include "global.h"
#include "uds_define.h"

extern void UDS_SetDTCOn(void);
extern void UDS_RecoverCANTxRxDefaultStatus(void);
void udsSet_Seesion_Default(void)
{
    Set_Seesion_Default();
    Clear_SecurityAccess();
    UDS_SetDTCOn();
    UDS_RecoverCANTxRxDefaultStatus();

    uds_eflash_init();
    return;
}

/*****************************************************************************
*   Function   :    UDS_SRV_DiagSessionCtrl
*   Description:	Based on New UDS protocl stack,the response of SID=0x10 service
					is handled in the New UDS protocl of MCU code. Only change 
					sesision mode here.
*   Inputs     :    None
*   Outputs    :    NULL
*   Notes      :
*****************************************************************************/
int UDS_SRV_DiagSessionCtrl(uint8_t *pdu_data, int pdu_dlc, uint8_t *res, int res_len)
{
    uint8_t  m = 0;
    unsigned temp_data;

	if (pdu_dlc != 2)
    {
		return uds_negative_response(res, res_len, pdu_data[0], NRC_IncorrectMessageLengthOrInvailFormat);
		//return -1;
	}

     res[m++] =  pdu_data[0] + POS_RESPOND_SID_MASK ;
     res[m++] =  pdu_data[1];
     
    temp_data = UDS_P2_SERVER_T;    	/* unit ms */
    res[m++] = (uint8_t)(temp_data >> 8);
    res[m++] = (uint8_t)(temp_data);
    temp_data = UDS_P2E_SERVER_T/10;	/* unit 10ms */
    res[m++] = (uint8_t)(temp_data >> 8);
    res[m++] = (uint8_t)(temp_data);

    if (pdu_data[1] & suppressPosRspMsgIndicationBit)
    {
        g_u8suppressPosRspMsgIndicationFlag = 1;
    }

	/* Positive Reseponse, MPU need reuqest MCU control CAN Communication */
//	if(uds_data_request(MSG_ID_UDS_REQ, pdu_data, pdu_dlc))
//	{
//		Debug_Printf(PRINT_LEVEL_LOG,"***uds data request is not ok %d\r\n", pdu_dlc);	
//	}
    //Debug_Printf(PRINT_LEVEL_LOG,"pdu_data[0] : %x, pdu_data[1] : %x\r\n", pdu_data[0], pdu_data[1]);
    //Debug_Printf(PRINT_LEVEL_LOG,"last g_u8CurrentSessionType:%dn",g_u8CurrentSessionType);
    switch (pdu_data[1] & suppressPosRspMsgIndicationBitMask)
    {
        case SESSION_TYPE_DEFAULT :
        	if(Get_Session_Current() != SESSION_TYPE_PROGRAM)
			{
				Set_Seesion_Default();
				Clear_SecurityAccess();
				UDS_SetDTCOn();
				UDS_RecoverCANTxRxDefaultStatus();

				uds_eflash_init();
			}
		   else
		   {
			   return uds_negative_response(res, res_len, pdu_data[0], NRC_ConditionsNotCorrect);
		   }
            break;

        case SESSION_TYPE_PROGRAM :
//           if(/*(1 == uds_eflash_get_opt_st(EFLASH_C_CHECKPRO))
//               && */(Get_Session_Current() != SESSION_TYPE_DEFAULT))
//           {
//               //Debug_Printf(PRINT_LEVEL_LOG,"uds session 2");
//               Set_Seesion_Program();
//               Clear_SecurityAccess();
//           }
//           else
//           {
//                //Debug_Printf(PRINT_LEVEL_LOG,"uds session err");
//               return uds_negative_response(res, res_len, pdu_data[0], NRC_ConditionsNotCorrect);
//           }

            Set_Seesion_Program();
            Clear_SecurityAccess();
            /*memset(&TransferDataConfig,0x00,sizeof(TransferDataConfig));*/
            break;

        case SESSION_TYPE_EXTENDED :
	        Set_Seesion_Extend();
            Clear_SecurityAccess();

            uds_eflash_init();
            break;

        default:
            g_u8suppressPosRspMsgIndicationFlag = 0;
            return uds_negative_response(res, res_len, pdu_data[0], NRC_SubFuncationNotSupported);
			//return -1;
    }

	//Debug_Printf(PRINT_LEVEL_LOG,"g_u8CurrentSessionType:%dn",g_u8CurrentSessionType);

	if(g_u8suppressPosRspMsgIndicationFlag)
	{
		g_u8suppressPosRspMsgIndicationFlag = 0;
		return -1;
	}
	else
	{
		return m;
	}
}


