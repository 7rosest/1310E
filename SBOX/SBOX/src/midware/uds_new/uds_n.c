#include <stdint.h>
#include <stddef.h>
//#include <mid/kernel/kernel.h>
//#include <mid/kernel/task.h>
#include "uds_e.h"
#include "uds_n.h"
#include <string.h>
//#include "timer.h"
#include "global.h"
#include "uds_s.h"
extern int htimer_stop(int handle);
extern int htimer_start_ex(int handle, uint32_t val, void *arg);
extern uds_s_t uds_ses;
/*
PCI type for PDU */
#define N_PCI_TYPE_SF   (0)
#define N_PCI_TYPE_FF   (1)
#define N_PCI_TYPE_CF   (2)
#define N_PCI_TYPE_FC   (3)
/*
Channel mode type */
#define N_MODE_TX       (0x10)
#define N_MODE_RX       (0x20)
/*
Channel status type */
#define N_STAT_IDLE     (0x00)
#define N_STAT_TX_FF    (N_MODE_TX + 0)
#define N_STAT_TX_SF    (N_MODE_TX + 1)
#define N_STAT_TX_CF    (N_MODE_TX + 2)
#define N_STAT_RX_FC    (N_MODE_TX + 3)
#define N_STAT_TX_FC    (N_MODE_RX + 0)
#define N_STAT_RX_CF    (N_MODE_RX + 1)
/*
FS type for flow-control PDU */
#define N_FS_CTS        (0)
#define N_FS_WT         (1)
#define N_FS_OVFLW      (2)

//extern int htimer_create_ex(timeout_handler2 timeout);
static void uds_n_tx_CF(nchn_t *chn);

static uint32_t uds_n_filter_ra(uds_n_t *uds_n, uint32_t ra)
{
    //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_filter_ra\r\n");
    nflt_t *flt;

    for (flt = uds_n->fltlst; flt < uds_n->fltlst + uds_n->fltcnt; flt++)
    {
        if (flt->ra == ra)
        {
            return flt->ta;
        }
    }

    return 0;
}

static uint32_t uds_n_filter_ta(uds_n_t *uds_n, uint32_t ta)
{
    //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_filter_ta\r\n");
    nflt_t *flt;

    for (flt = uds_n->fltlst; flt < uds_n->fltlst + uds_n->fltcnt; flt++)
    {
        if (flt->ta == ta)
        {
            return flt->ra;
        }
    }

    return 0;
}

//data recieve  
static nchn_t* uds_n_find_chn_ra(uds_n_t *uds_n, uint32_t ra)   //涓嬭浇锛燂紵
{
    //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_find_chn_ra\r\n");
    nchn_t *chn;

    for (chn = uds_n->chn; chn < uds_n->chn + UDS_N_MAX_CHN; chn++)
    {   
        if (chn->st != N_STAT_IDLE && chn->ra == ra)
        {
            //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_find_chn_ra -- chn = %x, chn->st = %d\r\n", chn - uds_n->chn, chn->st);
            return chn;
        }
    }

    return NULL;
}

//data transmition
static nchn_t* uds_n_find_chn_ta(uds_n_t *uds_n, uint32_t ta)
{
    //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_find_chn_ta\r\n");
    nchn_t *chn;

    for (chn = uds_n->chn; chn < uds_n->chn + UDS_N_MAX_CHN; chn++)
    {   
        if (chn->st != N_STAT_IDLE && chn->ta == ta)
        {
            //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_find_chn_ta -- chn = %x, chn->st = %d\r\n", chn - uds_n->chn, chn->st);
            return chn;
        }
    }

    return NULL;
}
//open chn
static nchn_t* uds_n_open_chn(uds_n_t *uds_n, uint32_t ta, uint32_t ra, int stat)
{
    //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_open_chn\r\n");
    nchn_t *chn;
    
    if (uds_n_find_chn_ra(uds_n, ra) || uds_n_find_chn_ta(uds_n, ta))
    {
        //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_open_chn -- not find ta or ra\r\n");
        return NULL;
    }

    for (chn = uds_n->chn; chn < uds_n->chn + UDS_N_MAX_CHN; chn++)
    {
        if (chn->st == N_STAT_IDLE)
        {
            //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_open_chn -- not chn = N_STAT_IDLE\r\n");
            chn->uds_n = uds_n;
            chn->ta = ta;
            chn->ra = ra;    
            chn->st = stat;

            return chn;
        }
    }

    return NULL;
}
//shut chn
static void uds_n_shut_chn(nchn_t *chn)
{
    //Debug_Printf(PRINT_LEVEL_LOG, "uds_n_shut_chn\r\n");
    /*
    Channel is transmitting multi-frame */
    if (chn->st == N_STAT_TX_FF || chn->st == N_STAT_TX_CF || chn->st == N_STAT_RX_FC)
    {
        htimer_stop(chn->uds_n->timer);
        chn->uds_n->tx_mf = 0;
    }
    chn->st = N_STAT_IDLE;
}


static int uds_n_put_pdu(uds_n_t *uds_n, uint32_t ra, uint32_t dl, uint8_t *dat, uint32_t tm)
{   
    //Debug_Printf(PRINT_LEVEL_LOG,"uds_n_put_pdu\r\n");
    npdu_t *pdu = uds_n->rpdu + (uds_n->rput & UDS_N_MSK_RPDU);    

    if (UDS_N_MAX_RPDU - uds_n->rput + uds_n->rget <= 2)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"the uds_n rpdu is full\r\n");
        return -1;
    }
    
    pdu->ai = ra;
    pdu->tm = tm;
    pdu->dl = dl;
    memcpy(pdu->dat, dat, dl);
    uds_n->rput++;

    return 0;
}
 
static npdu_t* uds_n_get_pdu(uds_n_t *uds_n)   //鑾峰彇can鎶ユ枃
{
    npdu_t *pdu = NULL;
    
    if (uds_n->rget != uds_n->rput)    //绫讳技寰幆闃熷垪锛屽垽鏂槸鍚︿负绌�
    {
        pdu = uds_n->rpdu + (uds_n->rget & UDS_N_MSK_RPDU);   //姝ゅ鐨剅pdu灏辨槸鏁版嵁锛宯pdu_t绫诲瀷
        uds_n->rget++;
    }
    
    return pdu;
}


void uds_n_tx_timeout(TimerHandle_t xTimer)
{
    Debug_Printf(PRINT_LEVEL_LOG,"uds_n_tx_timeout\r\n");
    nchn_t *chn = (nchn_t *)pvTimerGetTimerID(xTimer);
    if(xTimer != chn->uds_n->timer)
      return;
  
    htimer_stop(chn->uds_n->timer);
    
    if (chn->st == N_STAT_TX_CF)
    {   
        uds_n_tx_CF(chn);
    }

}

static void uds_n_tx_delay(nchn_t *chn, uint32_t tm)
{
    Debug_Printf(PRINT_LEVEL_LOG,"uds_n_tx_delay\r\n");
    //htimer_start_ex(chn->uds_n->timer, tm * 100, chn);
    xTimerChangePeriod(chn->uds_n->timer, tm, portMAX_DELAY);
    if (chn->uds_n->timer != NULL) 
    {   
        xTimerStart(chn->uds_n->timer, 0);    // 鍚姩瀹氭椂鍣�
    }
}

static void uds_n_tx_CF(nchn_t *chn)
{
    npdu_t   pdu;
    uint32_t len;


    if(chn->uds_n->can_mod == 0)
    {
         len = chn->dl > 7 ? 7 : chn->dl;                       
    }
    else if(chn->uds_n->can_mod == 1)
    {
         len = chn->dl > 63?  63 : chn->dl;                       
    }
     
//    Debug_Printf(PRINT_LEVEL_LOG,"tx cf data[%d]:", len);
//    for(int i = 0; i < len; i++)
//    {
//        Debug_Printf(PRINT_LEVEL_LOG,"%02x ", chn->da[i]);
//    }
//    Debug_Printf(PRINT_LEVEL_LOG,"\r\n");
    
    memcpy(pdu.Cf.dat, chn->da, len);
    pdu.pci   = N_PCI_TYPE_CF;
    pdu.Cf.sn = chn->sn++;    
    chn->da  += len;
    chn->dl  -= len;

    if (uds_l_data_req(chn->uds_n->ch ,chn->ta, len + 1, pdu.dat) == 0)
    {        
        chn->st = N_STAT_TX_CF;
    }
    else
    {   
        uds_n_shut_chn(chn);
        chn->uds_n->ndata_con(chn->uds_n->arg, N_BUS_BUSY, chn->ta);
    }
}

static void uds_n_tx_FC(nchn_t *chn, uint32_t fs)
{
    npdu_t pdu;
    
    pdu.pci    = N_PCI_TYPE_FC;
    pdu.FC.fs  = fs;
    pdu.FC.bs  = chn->uds_n->to_stbs;
    pdu.FC.stm = chn->uds_n->to_stmin;

    if (uds_l_data_req(chn->uds_n->ch, chn->ta, 3, pdu.dat) == 0)
    {        
        chn->st = N_STAT_TX_FC;
    }
    else
    {
        uds_n_shut_chn(chn);
        chn->uds_n->ndata_ind(chn->uds_n->arg, N_BUS_BUSY, chn->ra, chn->da, chn->dn);  
    }
}

void uds_n_rx_timeout(nchn_t *chn)
{
    //INT_SYS_DisableIRQGlobal();
    if( chn->st == N_STAT_RX_CF && ( uds_l_get_time() >= chn->uds_n->to_cr + chn->tm ) )
    {
        Debug_Printf(PRINT_LEVEL_LOG,"uds_n_rx_timeout N_STAT_RX_CF %d\r\n", chn->uds_n->to_cr);
        uds_n_shut_chn(chn);
        //INT_SYS_EnableIRQGlobal();
        chn->uds_n->ndata_ind(chn->uds_n->arg, N_TIMEOUT_CR, chn->ra, chn->da, chn->dn);
    }
    else if (chn->st == N_STAT_RX_FC &&( (uds_l_get_time() - chn->tm) >= chn->uds_n->to_bs)&&(uds_l_get_time()>=chn->tm))
    {
        Debug_Printf(PRINT_LEVEL_LOG,"uds_n_rx_timeout N_STAT_RX_FC\r\n");
        uds_n_shut_chn(chn);
        //INT_SYS_EnableIRQGlobal();
        chn->uds_n->ndata_con(chn->uds_n->arg, N_TIMEOUT_BS, chn->ta);
    }
    else
    {
        //INT_SYS_EnableIRQGlobal();
    }
}

static void uds_n_rx_FF(uds_n_t *uds_n, npdu_t *pdu)
{
	if(pdu->FF.dl_l <= 62)
	{
		uds_n->ndata_ind(uds_n->arg, N_UNKNOWN, pdu->ai, pdu->FF.dat, pdu->FF.dl_l);
		return;
	}

    uint32_t ta;
    nchn_t *chn;
    uint32_t dl;

    ta = uds_n_filter_ra(uds_n, pdu->ai);

    if (ta == 0 || ta == 0xffffffff)
    {
        Debug_Printf(PRINT_LEVEL_LOG,
            "the request id is not in filter list, or recv unallowed address with multi-frame\r\n");
        return;
     }
     
    /*
    Reception or transmition is going with the address */
    if ((chn = uds_n_find_chn_ra(uds_n, pdu->ai)) != NULL)
    {
        /*
        The channel is in transmition segment */
        if (chn->st & N_MODE_TX)
        {
            Debug_Printf(PRINT_LEVEL_LOG, "[uds_n_rx_FF] transmition is going with this address\r\n chn->st = %d", chn->st);
            return;
        }
	
        /*
        Abandon current reception and indicate a UNEXP_PDU error */
        uds_n_shut_chn(chn);
        uds_n->ndata_ind(uds_n->arg, N_UNEXP_PDU, pdu->ai, chn->da, chn->dn);
    }
    
    dl = pdu->FF.dl_l | (pdu->FF.dl_h << 8);
#if UDS_L_CANFD_SUPPORT
    if (dl == 0)
    {
        dl |= pdu->FFX.dl[0] << 24;
        dl |= pdu->FFX.dl[1] << 16;
        dl |= pdu->FFX.dl[2] << 8;
        dl |= pdu->FFX.dl[3];
    }
#endif
    
    /*
    // Reopen a channel and indicate a first-frame */
     if ((chn = uds_n_open_chn(uds_n, ta, pdu->ai, N_STAT_TX_FC)) == NULL ||
         (chn->da = uds_n->ndata_ind_FF(uds_n->arg, pdu->ai, dl)) == NULL)
     {
         /*
         Channel can't be opened or no memory for buffer from session layer */
         pdu->pci   = N_PCI_TYPE_FC;
         pdu->FC.fs = N_FS_OVFLW;
         uds_l_data_req(uds_n->ch, ta, 3, pdu->dat);         
         Debug_Printf(PRINT_LEVEL_LOG, "reopen a channel, or no more buff to recvive\r\n");
         Debug_Printf(PRINT_LEVEL_LOG, "chn=%lx, chn->da=%lx, dl=%u\r\n", chn, chn ? chn->da : 0, dl);
         if (chn)
         {
             uds_n_shut_chn(chn);
         }
     }
     else
    {
#if UDS_L_CANFD_SUPPORT        
        if (dl < 4096)
        {
            memcpy(chn->da, pdu->FF.dat, pdu->dl - 2);
            chn->dn = pdu->dl - 2;
        }
        else
        {
            memcpy(chn->da, pdu->FF.dat, pdu->dl - 6);
            chn->dn = pdu->dl - 6;
        }
#else
        memcpy(chn->da, pdu->FF.dat, 6); 
        chn->dn = 6;
        
#endif  
        chn->dl = dl;
        chn->sn = 1; 
        uds_n_tx_FC(chn, N_FS_CTS);
    }
}

static void uds_n_rx_SF(uds_n_t *uds_n, npdu_t *pdu)
{
    nchn_t *chn = uds_n_find_chn_ra(uds_n, pdu->ai);
    
    if (chn != NULL)
    {
        if (chn->st & N_MODE_TX)
        {
            Debug_Printf(PRINT_LEVEL_LOG,"[uds_n_rx_SF] transmition is going with this address\r\n chn->st = %d\r\n", chn->st);
            return;
        }        
	
        uds_n_shut_chn(chn);
        uds_n->ndata_ind(uds_n->arg, N_UNEXP_PDU, chn->ra, chn->da, chn->dn);
    }
    
#if UDS_L_CANFD_SUPPORT
    if (pdu->dl > 8)
    {
//    	Debug_Printf(PRINT_LEVEL_LOG,"RX SF[64]:");
//    	Debug_Printf(PRINT_LEVEL_LOG,"pdu->dl = %d, pdu->SFX.dl = %d\r\n", pdu->dl, pdu->SFX.dl);
//    	Debug_Printf(PRINT_LEVEL_LOG,"pdu->SFX.na = %d, pdu->SFX.pci = %d\r\n", pdu->SFX.na, pdu->SFX.pci);
    	if(pdu->SFX.na != 0 || pdu->SFX.pci != 0)
		{
    		uds_n->ndata_ind(uds_n->arg, N_UNKNOWN, pdu->ai, pdu->SFX.dat, pdu->SFX.dl);
		}
    	else if(pdu->SFX.dl <= 8 || (pdu->dl - pdu->SFX.dl) <= 1)
    	{
    		uds_n->ndata_ind(uds_n->arg, N_UNKNOWN, pdu->ai, pdu->SFX.dat, pdu->SFX.dl);
    	}
    	else
    	{
    		uds_n->ndata_ind(uds_n->arg, N_OK, pdu->ai, pdu->SFX.dat, pdu->SFX.dl);
    	}
    }

    else
#endif
    {
//    	Debug_Printf(PRINT_LEVEL_LOG,"RX SF[8]:");
//    	Debug_Printf(PRINT_LEVEL_LOG,"pdu->dl = %d, pdu->SF.dl = %d\r\n", pdu->dl, pdu->SF.dl);
    	if(pdu->SF.dl >= 8)
    	{
    		uds_n->ndata_ind(uds_n->arg, N_UNKNOWN, pdu->ai, pdu->SF.dat, pdu->SF.dl);
    	}
    	else
    	{
    		uds_n->ndata_ind(uds_n->arg, N_OK, pdu->ai, pdu->SF.dat, pdu->SF.dl);
    	}
    }
    // uds_recv_is_ok = true;  //kcy add 20240424

}

static void uds_n_rx_CF(uds_n_t *uds_n, npdu_t *pdu)
{
    nchn_t *chn = uds_n_find_chn_ra(uds_n, pdu->ai);
    static int cf_num = 0;
    
    if (chn == NULL || chn->st != N_STAT_RX_CF)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"the chn isn't exit, or state of channel is not rx_CF\r\n");
        return;
    }
    
    if (pdu->Cf.sn != (chn->sn & 0xf))
    {
        uds_n_shut_chn(chn);
        uds_n->ndata_ind(uds_n->arg, N_WRONG_SN, chn->ra, chn->da, chn->dn);
    }
    else
    {
#if UDS_L_CANFD_SUPPORT        
        memcpy(chn->da + chn->dn, pdu->Cf.dat, pdu->dl - 1);
        /*
        It's last one CF PDU */
        if ((chn->dn += pdu->dl - 1) >= chn->dl)
#else   
        memcpy(chn->da + chn->dn, pdu->CF.dat, 7);
        /*
        It's last one CF PDU */
        if ((chn->dn += 7) >= chn->dl)
#endif
        {            
            uds_n_shut_chn(chn);
            uds_n->ndata_ind(uds_n->arg, N_OK, pdu->ai, chn->da, chn->dl);
            cf_num = 0;
            // uds_recv_is_ok = true;  //kcy add 20240424
        }
        else if(pdu->dl < 63)
        {
        	uds_n->ndata_ind(uds_n->arg, N_UNKNOWN, pdu->ai, chn->da, chn->dl);
        }
        else
        {
            chn->sn++;
            chn->tm = pdu->tm;
            chn->st = N_STAT_RX_CF;
            
             cf_num++;
            /* 锟斤拷锟秸碉拷锟斤拷锟斤拷帧锟斤拷锟斤拷为锟斤拷锟矫碉拷bs锟斤拷锟斤拷时锟斤拷锟斤拷ECU锟斤拷未锟斤拷锟疥，锟斤拷锟斤拷锟劫次凤拷锟斤拷锟斤拷锟斤拷帧 */
            if(cf_num == uds_n->to_stbs)
            {
                uds_n_tx_FC(chn, N_FS_CTS);
                cf_num = 0;
            }
        }
    }
}

static void uds_n_rx_FC(uds_n_t *uds_n, npdu_t *pdu)
{   
    uint32_t tm;
    nchn_t *chn = uds_n_find_chn_ra(uds_n, pdu->ai);
    
    if (chn == NULL || chn->st != N_STAT_RX_FC)
    {        
        Debug_Printf(PRINT_LEVEL_LOG,"the channel isn't exit, or state of channel is not rx_FC\r\n");
        return;
    }
    
    switch (pdu->FC.fs)
    {
        case N_FS_WT:
            chn->tm = pdu->tm;
            break;
        
        case N_FS_OVFLW:
            uds_n_shut_chn(chn);
            uds_n->ndata_con(uds_n->arg, N_BUFFER_OVFLW, chn->ta);
            break;
            
        case N_FS_CTS:
            chn->bs = pdu->FC.bs;
            
//            if (pdu->FC.stm <= 0x7f)
//            {
//                uds_n->to_st = pdu->FC.stm * 10;
//            }
//            else if (pdu->FC.stm >= 0xf1 && pdu->FC.stm <= 0xf9)
//            {
//                uds_n->to_st = pdu->FC.stm - 0xf0;
//            }
//            else
//            {
//                uds_n->to_st = 1;//1270;
//            }
//
//            tm = uds_l_get_time() - pdu->tm;

//            if (tm < uds_n->to_st)
            {
                chn->st = N_STAT_TX_CF;
//                uds_n_tx_delay(chn, uds_n->to_st - tm);
            }
//            else
            {
                uds_n_tx_CF(chn);
            }
            break;
            
        default:
            uds_n_shut_chn(chn);
            uds_n->ndata_con(uds_n->arg, N_INVALID_FS, chn->ta);
    }
}


static void uds_n_con_FF(nchn_t *chn, int res)
{
    if (res != 0)
    {
        uds_n_shut_chn(chn);
        chn->uds_n->ndata_con(chn->uds_n->arg, res, chn->ta);
    }
    else
    {
        chn->st = N_STAT_RX_FC;
        chn->sn = 1;
        chn->tm = uds_l_get_time();
    }
}

static void uds_n_con_SF(nchn_t *chn, int res)
{
    uds_n_shut_chn(chn);    
    chn->uds_n->ndata_con(chn->uds_n->arg, res ? res: N_OK, chn->ta);
}

static void uds_n_con_CF(nchn_t *chn, int res)
{
    /* Transmition failed or finished */
    if (res != 0 || chn->dl == 0)
    {
        uds_n_shut_chn(chn);
        chn->uds_n->ndata_con(chn->uds_n->arg, res ? res : N_OK, chn->ta);
    }
    /* 
    It's the last one CF PDU of block */
    else if (chn->bs && chn->bs-- == 1)
    {
        chn->st = N_STAT_RX_FC;
        chn->tm = uds_l_get_time();
    }    
    else if (chn->uds_n->to_st > 0)
    {
        chn->st = N_STAT_TX_CF;
        uds_n_tx_delay(chn, chn->uds_n->to_st);
    }
    else
    {
        uds_n_tx_CF(chn);
    }
}

static void uds_n_con_FC(nchn_t *chn, int res)
{
    if (res != 0)
    {
        uds_n_shut_chn(chn);
        chn->uds_n->ndata_ind(chn->uds_n->arg, res, chn->ra, chn->da, chn->dn);
    }
    else
    {
        chn->st = N_STAT_RX_CF;
        chn->tm = uds_l_get_time();
    }
}

int uds_n_ldata_ind(uds_n_t *uds_n, int ch, uint32_t ra, uint32_t dl, uint8_t *dat, uint32_t tm)
{
    //Debug_Printf(PRINT_LEVEL_LOG,"uds_n_ldata_ind\r\n");
    if (ch == uds_n->ch && uds_n_filter_ra(uds_n, ra))
    {        
        uds_n_put_pdu(uds_n, ra, dl, dat, tm);
        //uds_n->npdu_ind(uds_n->arg);
        return 0;
    }

    return -1;
}
//uds con
int uds_n_ldata_con(uds_n_t *uds_n, int ch, uint32_t ta, int res)
{
    nchn_t *chn;
    
    if (ch == uds_n->ch && (chn = uds_n_find_chn_ta(uds_n, ta)) != NULL)
    {
        switch (chn->st)
        {
            case N_STAT_TX_FC:
                uds_n_con_FC(chn, res);
                break;
            case N_STAT_TX_SF:
                uds_n_con_SF(chn, res);
                break;
            case N_STAT_TX_FF:
                uds_n_con_FF(chn, res);
                break;
            case N_STAT_TX_CF:
                uds_n_con_CF(chn, res);
                break;
        }
    }

    return 0;
}

void uds_n_poll(uds_n_t *uds_n)
{
    npdu_t *pdu;
    nchn_t *chn;

    if(uds_l_get_send_data() != 0)
    {
    	Debug_Printf(PRINT_LEVEL_DEBUG,"uds send data ing.\r\n");
        return;
    }
            
    while ((pdu = uds_n_get_pdu(uds_n)) != NULL)
    {   
        uds_ses.tmr_s = uds_l_get_time();   //kcy add 20240511
        switch (pdu->pci)
        {
            case N_PCI_TYPE_FF:
                uds_n_rx_FF(uds_n, pdu);
                break;
            case N_PCI_TYPE_SF:
                uds_n_rx_SF(uds_n, pdu);
                break;
            case N_PCI_TYPE_CF:
                uds_n_rx_CF(uds_n, pdu);
                break;
            case N_PCI_TYPE_FC:
                uds_n_rx_FC(uds_n, pdu);
                break;
            default:
                break;
        }
    }

    for (chn = uds_n->chn; chn < uds_n->chn + UDS_N_MAX_CHN; chn++)
    {
        uds_n_rx_timeout(chn);
    }
}

int uds_n_data_req(
    uds_n_t *uds_n, 
    uint32_t tx_ai, 
    uint8_t *tx_da, 
    int      tx_len)
{
    nchn_t  *chn;
    npdu_t   pdu;
    uint32_t ra = uds_n_filter_ta(uds_n, tx_ai);

    /*
    Invalid address */
    if (ra == 0)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"the request id is not in filter list\r\n");
        return N_INVALID_TA;
    }
    /*
    Unallowed address with multi-frame, such as functional address */
    if (ra == 0xffffffff && tx_len > 7)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"the functional id of request can't send multi-frame\r\n");
        return N_DENIED_TA;
    }    
    /*
    Only one multi-frame request can be accepted */
    if (uds_n->tx_mf > 0 && tx_len > 7)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"one multi-frame is requesting\r\n");
        return N_TX_BUSY;
    }
    /*
    Open a channel for transmitting */
    if ((chn = uds_n_open_chn(uds_n, tx_ai, ra, N_STAT_TX_FF)) == NULL)
    {
        Debug_Printf(PRINT_LEVEL_LOG,"the id of channel is exit\r\n");
        return N_NO_CHN;
    }
    
    /*
    Multi-frame request */                                    
    
     if(uds_n->can_mod == 0)
      {
          if (tx_len > 7)
          { 
              memcpy(pdu.FF.dat, tx_da, 6);
              pdu.pci     = N_PCI_TYPE_FF;
              pdu.FF.dl_l = tx_len;
              pdu.FF.dl_h = tx_len >> 8;
              
              chn->da = tx_da + 6;
              chn->dl = tx_len - 6;
              tx_len  = 8;
              uds_n->tx_mf = 1;
          }
          /*
          Single-frame request */
          else
          {
              memcpy(pdu.SF.dat, tx_da, tx_len);
              pdu.pci   = N_PCI_TYPE_SF;
              pdu.SF.dl = tx_len;
              chn->st   = N_STAT_TX_SF;
              tx_len   += 1;
          }
      }
      /*
      canfd set request */
      else if(uds_n->can_mod==1)
      {
          if (tx_len < 8)
          { 
              memcpy(pdu.SF.dat, tx_da, tx_len);
              pdu.pci   = N_PCI_TYPE_SF;
              pdu.SF.dl = tx_len;
              chn->st   = N_STAT_TX_SF;
              tx_len   += 1;
          }
          /*
          Single-frame request */
          else if(tx_len <= 62)
          {
              memcpy(pdu.FF.dat, tx_da, tx_len);
              pdu.pci   = N_PCI_TYPE_SF;
              pdu.FF.dl_l = tx_len;
              pdu.FF.dl_h = N_PCI_TYPE_SF;
              
              chn->st   = N_STAT_TX_SF;
              tx_len   += 2;
          }
          else
          {
              memcpy(pdu.FF.dat, tx_da, 62);
              pdu.pci     = N_PCI_TYPE_FF;
              pdu.FF.dl_l = tx_len;
              pdu.FF.dl_h = tx_len >> 8;
              
              chn->da = tx_da + 62;
              chn->dl = tx_len - 62;
              tx_len  = 64;
              uds_n->tx_mf = 1;
          }
     
      }
      else
      {
          printf("uds_n->can_mod:x %d \r\n",uds_n->can_mod);
      }

    if (uds_l_data_req(uds_n->ch ,tx_ai, tx_len, pdu.dat) != 0)
    {        
        uds_n_shut_chn(chn);
        return N_BUS_BUSY;
    }    

    return N_OK;
}


void uds_n_init(uds_n_t *uds_n, void *arg)
{
    nchn_t *chn;
    
    /*
    Disable reception and transmiton */
    uds_n->ch = -1;
    /*
    Initialize timeout parameter */
    uds_n->to_bs = 0;
    uds_n->to_cr = 0;
    /*
    Setup callback function & argument */
    uds_n->ndata_con = (void (*)(void *, int, uint32_t))uds_s_ndata_con;//(void (*)(void *, int, uint32_t))
    uds_n->ndata_ind = (void (*)(void *, int, uint32_t, uint8_t *,int))uds_s_ndata_ind;
    uds_n->ndata_ind_FF = (void *(*)(void *, uint32_t, int))uds_s_ndata_FF_ind;
    uds_n->npdu_ind  = (void (*)(void *))uds_s_npdu_ind;
    uds_n->arg = arg;
    /*
    Clear filter */
    uds_n->fltcnt = 0;
    /*
    Clear PDU receiving buffer */
    uds_n->rget = uds_n->rput;
    /*
    Initialize all channels */
    for (chn = uds_n->chn; chn < uds_n->chn + UDS_N_MAX_CHN; chn++)
    {
        chn->st = N_STAT_IDLE;
    }
    uds_n->tx_mf = 0;
    /*
    Create transmition delay timer */
    uds_n->timer = xTimerCreate("1", pdMS_TO_TICKS(50), pdTRUE, (void *)&chn,  uds_n_tx_timeout);    

    /*
    Initailize data link layer */    
    uds_l_init(100, NULL, NULL, uds_n);
}

void uds_n_shut(uds_n_t *uds_n)
{
    nchn_t *chn;
    /*
    Disable reception and transmition */
    uds_n->ch = -1;
    /*
    Clear PUD receiving buffer */
    uds_n->rget = uds_n->rput;
    /*
    Clear filter */
    uds_n->fltcnt = 0;
    /*
    Shut working channel */
    for (chn = uds_n->chn; chn < uds_n->chn + UDS_N_MAX_CHN; chn++)
    {
        if (chn->st & N_MODE_RX)
        {
            uds_n_shut_chn(chn);
            uds_n->ndata_ind(uds_n->arg, N_CHN_RESET, chn->ra, chn->da, chn->dn);
        }
        else if (chn->st & N_MODE_TX)
        {
            uds_n_shut_chn(chn);
            uds_n->ndata_con(uds_n->arg, N_CHN_RESET, chn->ta);
        }
    }
}


void uds_n_open(uds_n_t *uds_n, int ch, int bs, int cr, nflt_t *flt, int cnt,int st_min, int st_bs, int st_pad,int st_canmod)
{
    //nchn_t *chn;

    /*
    Shut network layer may be opened */
    uds_n_shut(uds_n);

    /*
    Setup filter */
    memcpy(uds_n->fltlst, flt, sizeof(nflt_t) * cnt);
    uds_n->fltcnt = cnt;
    /*
    Setup timeout parameter */
    uds_n->to_bs = bs * 1;
    uds_n->to_cr = cr * 1;
    /*
    Enable reception and transmition */
    uds_n->ch = ch;
    /*
    Set reception and transmition */
    uds_n->can_mod =st_canmod;           //can canfd
    uds_n->to_stmin =st_min;
    uds_n->to_stbs =st_bs;
    uds_n->to_pad =st_pad;
  
}


