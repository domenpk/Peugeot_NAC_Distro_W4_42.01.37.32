/*
 *  LVDS Driver LVDS Driver Wave1_5: Input Output. Handles LVDS driver input output with services/users & Segmented Message Scheduler.
 *  For more details look to LVDS_Network_Layer design object under LVDS_SegmentedMessageHandler.
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Changes History:
 *  Date             Author              Reason
 *  12.11.2014       Alexandru OANA      Timeouts appear when sending diag messages on LVDS
 *  29.10.2014       Alexandru OANA      Merge SOP1 on top of SOP2
 *  16.10.2014       Radu Ioan           PRBS_Test
 *  15.10.2014       Alexandru OANA      Merge on SOP1 from SOP2
 *  31.07.2014       Andrei Zanoaga      Added Priority Management
 *  28.07.2014       Alexandru OANA      Splitted logging ID ranges
 *  25.07.2014       Alexandru OANA      Fixed ICR A problems
 *  25.04.2014       Alexandru OANA      Solution for OvipRbt#11432; can be enabled via ioctl test app
 *  15.04.2013       Alexandru OANA      quit sending diag header frames if the display doesn't respond in time ( NCS timer )
 *  02.03.2014       Andrei Zanoaga      trace improvements
 *  13.12.2013       Andrei Zanoaga      diag LC fixes
 *  25.11.2013       Andrei Zanoaga      add code into new file
 *  13.03.2013       Andrei Zanoaga      First version
 */


/*                                              Segmented Message Scheduler.

            ***  The section below implements the segmentation of LVDS bi-dir messages ***

*/

#include <linux/errno.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <asm/param.h>
#include <linux/sched.h>
#include <linux/ioport.h>
#include <linux/init.h>
#include <linux/console.h>
#include <linux/sysrq.h>
#include <linux/platform_device.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/rational.h>
#include <linux/slab.h>
#include <asm/irq.h>
#include <lvds_timer.h>
#include <lvds_io.h>
#include <mx6_lvds_uart.h>
#include <lvds_msgsch.h>
#include <lvds_touchscreen.h>
#include <linux/kthread.h>
#include <lvds_serial_link.h>
#include "lvds_trace.h"
#include <lvds_gateway.h>

/* RESERVED: missing 0 used by lvds io */
/*LOG & TRACE */
#define LOG_ID_WELCOME_IO                                           ( LOG_START_SGM_MSG+0)
#define LOG_ID_WELCOME_TEXT                                         "WelcomeToLVDS_SM"

#define LOG_ID_MSG_SCH_RESET                                        ( LOG_START_SGM_MSG+1)
#define LOG_ID_MSG_SCH_RESET_TEXT                                   "SEGM_MSG_S_RESET"

#define LOG_ID_MSG_SCH_NCS_TIMER_START_ERR                          ( LOG_START_SGM_MSG+2)
#define LOG_ID_MSG_SCH_NCS_TIMER_START_ERR_TEXT                     "SG_NCS_START_ERR"

#define LOG_ID_MSG_SCH_NCS_TIMER_STOP_ERR                           ( LOG_START_SGM_MSG+3)
#define LOG_ID_MSG_SCH_NCS_TIMER_STOP_ERR_TEXT                      "SEG_NCS_STOP_ERR"

#define LOG_ID_MSG_SCH_SEND_TIMER_GET_ERR                           ( LOG_START_SGM_MSG+4)
#define LOG_ID_MSG_SCH_SEND_TIMER_GET_ERR_TEXT                      "SEGM_TMRGET1_ERR"

#define LOG_ID_MSG_SCH_ENDED_SEGMENTED                              ( LOG_START_SGM_MSG+5)
#define LOG_ID_MSG_SCH_ENDED_SEGMENTED_TEXT                         "SGM_MSG_START_SE"

#define LOG_ID_MSG_SCH_STARTED_NOTSEGMENTED                         ( LOG_START_SGM_MSG+6)
#define LOG_ID_MSG_SCH_STARTED_NOTSEGMENTED_TEXT                    "SGM_MSG_START_ON"

#define LOG_ID_MSG_SCH_RECV_LEN                                     ( LOG_START_SGM_MSG+7)
#define LOG_ID_MSG_SCH_RECV_LEN_TEXT                                "SGM_MSG_RECV %i "

#define LOG_ID_MSG_SCH_DISPLAY_IS_NEWER                             ( LOG_START_SGM_MSG+8)
#define LOG_ID_MSG_SCH_DISPLAY_IS_NEWER_TEXT                        "SGM_NEW_DISP %i "

#define LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK                             ( LOG_START_SGM_MSG+9)
#define LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK_TEXT                        "P2_LVDS_TIMER_OK"

#define LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK                            ( LOG_START_SGM_MSG+10)
#define LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK_TEXT                       "P2LVDS_TIMER_NOK"

#define LOG_ID_MSG_SCH_GNDA_P2_EXPIRED                              ( LOG_START_SGM_MSG+11)
#define LOG_ID_MSG_SCH_GNDA_P2_EXPIRED_TEXT                         "GNDA_P2_EXPIRED!"

#define LOG_ID_MSG_SCH_GNDA_P2_ERROR                                ( LOG_START_SGM_MSG+12)
#define LOG_ID_MSG_SCH_GNDA_P2_ERROR_TEXT                           "GNDA_P2_ERROR!!!"

#define LOG_ID_MSG_SCH_SEND_DOWN_START_SEGM                         ( LOG_START_SGM_MSG+13)
#define LOG_ID_MSG_SCH_SEND_DOWN_START_SEGM_TEXT                    "GATEDSTRTSEG %i "

#define LOG_ID_MSG_SCH_RESPONSE_RESET                               ( LOG_START_SGM_MSG+14)
#define LOG_ID_MSG_SCH_RESPONSE_RESET_TEXT                          "SEGM_MSG_R_RESET"

#define LOG_ID_MSG_SCH_N_CS_LVDS_FAIL                               ( LOG_START_SGM_MSG+15 )
#define LOG_ID_MSG_SCH_N_CS_LVDS_FAIL_TEXT                          "!N_CS_LVDS_FAIL!"

#define LOG_ID_MSG_SCH_REMAINING_N_CS                               ( LOG_START_SGM_MSG+16 )
#define LOG_ID_MSG_SCH_REMAINING_N_CS_TEXT                          "REMAIN_N_CS_FAIL"

#define LOG_ID_MSG_SCH_REMAINING_P2                                 ( LOG_START_SGM_MSG+17 )
#define LOG_ID_MSG_SCH_REMAINING_P2_TEXT                            "REMAININ_P2_FAIL"

#define LOG_ID_MSG_SCH_P2_STOP                                      ( LOG_START_SGM_MSG+18 )
#define LOG_ID_MSG_SCH_P2_STOP_TEXT                                 "STOPPING_P2_FAIL"

#define LOG_ID_MSG_SCH_N_CR_START_FAIL                              ( LOG_START_SGM_MSG+19 )
#define LOG_ID_MSG_SCH_N_CR_START_FAIL_TEXT                         "START_N_CR_FAIL!"

#define LOG_ID_MSG_SCH_N_CR_STOP_STATUS                             ( LOG_START_SGM_MSG+20 )
#define LOG_ID_MSG_SCH_N_CR_STOP_FAIL_TEXT                          "!STOP_N_CR_FAIL!"
#define LOG_ID_MSG_SCH_N_CR_STOP_OK_TEXT                            "!STOP_N_CR_DONE!"

#define LOG_ID_MSG_SCH_REMAINING_N_CR                               ( LOG_START_SGM_MSG+21 )
#define LOG_ID_MSG_SCH_REMAINING_N_CR_TEXT                          "REMAIN_N_CR_FAIL"

#define LOG_ID_MSG_SCH_START_N_CR_FAIL_1                            ( LOG_START_SGM_MSG+22 )
#define LOG_ID_MSG_SCH_START_N_CR_FAIL_1_TEXT                       "!START_N_CR_FAIL"

#define LOG_ID_MSG_SCH_P2_STOP_OK                                   ( LOG_START_SGM_MSG+23 )
#define LOG_ID_MSG_SCH_P2_STOP_OK_TEXT                               "STOPPING_P2_OK__"

#define LOG_ID_MSG_SCH_DEBUG_EXPECTED_FR                            ( LOG_START_SGM_MSG+24 )
#define LOG_ID_MSG_SCH_DEBUG_EXPECTED_FR_TEXT                       "DBG_EXP_  %i %i "

#define LOG_ID_MSG_SCH_N_CS_LVDS_STARTED                            ( LOG_START_SGM_MSG+25 )
#define LOG_ID_MSG_SCH_N_CS_LVDS_STARTED_TEXT                       "NCS_TIMER_STARED"

#define LOG_ID_MSG_SCH_MISC_LOGGING                                 ( LOG_START_SGM_MSG+26 )
#define LOG_ID_MSG_SCH_MISC_LOGGING_LVDS_DIAG_BROKEN_TEXT           "DIAG_BRK %i  %i "


extern LVDS_MESSAGES                                                lvdsMessageTable ;

#define DIAG_MSG_RECV_TIMEOUT                                       5   /* sec */
unsigned int  gSkipMessagesCount = 0;                                   /* can be changed with LVDS_FIO_DEBUG_SUPPRESS_RECV_FR */
bool is_NCS_TimerStarted = false;

/* Priority Manager */


static struct SMH_PRIO_MGR prio_mgr;

void SMH_Init(void)
{
    prio_mgr.PriorityPool[PRIO1_POS]    = MSG_DIAG_RECV;
    prio_mgr.PriorityPool[PRIO2_POS]    = MSG_DIAG_SEND;
    prio_mgr.PriorityPool[PRIO3_POS]    = MSG_ERL_READ;
    prio_mgr.PriorityPool[PRIO4_POS]    = MSG_ERL_SET;
    prio_mgr.PriorityPool[PRIO5_POS]    = MSG_TEST_MASTER_WRITE;
    prio_mgr.PriorityPool[PRIO6_POS]    = MSG_NULL;
    prio_mgr.MessagePoolSize            = CURRENT_SPORADIC_MESSAGES;
    prio_mgr.MessagePool                = MESSAGE_POOL_EMPTY;
}

void SMH_ActivatePriorityMessage( MSG_SPO msg)
{
    prio_mgr.MessagePool |= msg;
}

void SMH_DeactivatePriorityMessage( MSG_SPO msg)
{
    prio_mgr.MessagePool &= ~msg;
}

bool SMH_IsPriorityMessageActivated(MSG_SPO msg)
{
    return !(!(prio_mgr.MessagePool &  msg) );
}

MSG_SPO SMH_PRIO_GetNextSpoAction(void)
{
    int i;
    MSG_SPO msg = MSG_NULL;
    for (i = 0; i<prio_mgr.MessagePoolSize;i++ )
    {
        if (prio_mgr.MessagePool & prio_mgr.PriorityPool[i])
        {
            msg = prio_mgr.PriorityPool[i];
            break;
        }
    }
    return msg;
}

SPORADIC_ACTION SMH_GetNextSporadicAction(SPORADIC_ACTION lastActionStatus)
{
    /* check if diagnosys has something to do */
    SPORADIC_ACTION currentDiagnosysAction      = SMH_GetNextDiagnosisAction(lastActionStatus);
    static SPORADIC_ACTION lastDiagnosysAction  = SPORADIC_SLEEP;

    switch(currentDiagnosysAction)
    {
        case SPORADIC_SEND:
        {
            if (lastDiagnosysAction == SPORADIC_RECEIVE)
            {
                SMH_DeactivatePriorityMessage(MSG_DIAG_RECV);
            }
            SMH_ActivatePriorityMessage(MSG_DIAG_SEND);
            break;
        }
        case SPORADIC_RECEIVE:
        {
            if (lastDiagnosysAction == SPORADIC_SEND)
            {
                /* SEND->RECEIVE : deactivate send */
                SMH_DeactivatePriorityMessage(MSG_DIAG_SEND);
            }
            SMH_ActivatePriorityMessage(MSG_DIAG_RECV);
            break;
        }
        case SPORADIC_SLEEP:
        {
            if (lastDiagnosysAction == SPORADIC_SEND)
            {
                /* SEND->SLEEP : deactivate send */
                SMH_DeactivatePriorityMessage(MSG_DIAG_SEND);
            }
            else if (lastDiagnosysAction == SPORADIC_RECEIVE)
            {
                /* RECEIVE->SLEEP : deactivate receive */
                SMH_DeactivatePriorityMessage(MSG_DIAG_RECV);
            }
            break;
        }
        default:
            break;
    }

    lastDiagnosysAction = currentDiagnosysAction;

    /* assign slot according to priorities */
    switch(SMH_PRIO_GetNextSpoAction())
    {
        case MSG_DIAG_RECV:
            return SPORADIC_RECEIVE;

        case MSG_DIAG_SEND:
        {
            atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_SEND); /* in case we have a new message in prio cache from gateway */
            return SPORADIC_SEND;
        }

        case MSG_ERL_READ:
            return SPORADIC_READ_ERL;

        case MSG_ERL_SET:
        {
            return SPORADIC_SET_ERL;
        }

        case MSG_TEST_MASTER_WRITE:
            return SPORADIC_MSG_TEST_MASTER_WRITE;

        default:
        break;
    }

    return SPORADIC_SLEEP;
}

SPORADIC_ACTION SetLifecyclePhase(SPORADIC_ACTION action_id);
static void     SMH_SchedulerRequestSendReset(void);
static void     SMH_SchedulerResponseReset(void);

extern int ioctlSetLifecyclePhase(eLIFECYCLE_PHASE eLcPhaseByte);

/* code below */

/**
* @brief      Retrieve diagnosys response from Segmented Message Scheduler
* @param[in]  dMsg    diagnosys message
* @return     0 on success, error code in case of failure
*/
int gateRetriveDiagResponse(DiagMessage* dMsg)
{
    int iWa;

    if(NULL == dMsg)
    {
        return -EINVAL;
    }

    if ( dMsg->iLength < 1 )
    {
        return  -EINVAL;
    }

    /* wait for response */
    iWa = wait_event_interruptible_timeout(  lvdsMessageTable.lvdsmsg_diag_response.wq_recv, (true == (bool)atomic_read(&lvdsMessageTable.lvdsmsg_diag_response.bError ))  ||  (true == (bool)atomic_read(&lvdsMessageTable.lvdsmsg_diag_response.bValid)),DIAG_MSG_RECV_TIMEOUT*HZ );

    if (iWa ==  -ERESTARTSYS)
    {
        return iWa;
    }

    if (0 == iWa)
    {
        LVDS_TRACE(LOG_ID_MSG_SCH_MISC_LOGGING, LOG_ERROR(LOG_ID_MSG_SCH_MISC_LOGGING),( makeLog16_8_8(LOG_ID_MSG_SCH_MISC_LOGGING_LVDS_DIAG_BROKEN_TEXT,(bool)atomic_read(&lvdsMessageTable.lvdsmsg_diag_response.bError ),(bool)atomic_read(&lvdsMessageTable.lvdsmsg_diag_response.bValid)) ),LOG_MAX(sizeof(LOG_ID_MSG_SCH_MISC_LOGGING_LVDS_DIAG_BROKEN_TEXT)), (unsigned int)(LOG_SIZEOF_ASCII(8) | LOG_SIZEOF_BIGENDIAN(8)) );
        return -EPIPE;
    }

    if (true == (bool)atomic_read(&lvdsMessageTable.lvdsmsg_diag_response.bError))
    {
        atomic_set(&lvdsMessageTable.lvdsmsg_diag_response.bError, false);
        return -EAGAIN; /* transmission was due to an error intrerupted */
    }

    if(lvdsMessageTable.lvdsmsg_diag_response.uiLength < dMsg->iLength )
    {
        dMsg->iLength = lvdsMessageTable.lvdsmsg_diag_response.uiLength;
    }

    memcpy( (char*) dMsg->byteBuffer,  lvdsMessageTable.lvdsmsg_diag_response.data, dMsg->iLength );

    /* response message is not vaild after it was once received or after a new send session begins*/
    atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bValid , false);

    return 0;
}


/**
* @brief      Send diagnosys response to Segmented Message Scheduler
* @param[in]  dMsg   diagnosys message
* @return     0 on success, error code in case of failure
*/
int gateSendDiagRequest(const DiagMessage* dMsg)
{
    if(NULL == dMsg)
    {
        return -EINVAL;
    }

if ( (dMsg->iLength > GetGatewayMaxMsgSize()) || (dMsg->iLength <= 1 ))
    {
        return -EINVAL;
    }

    /* if another message is being transmitted it will be discarted */
    if(
    ( (SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) == SPORADIC_SEND) ||
        (  (SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) == SPORADIC_GO_TO_SLEEP) ||
        (  true == SMH_IsPriorityMessageActivated( MSG_DIAG_SEND)) /* another send already in the queue */
     )
    {
        return -EAGAIN;
    }

    /* no mutex required  since concurrent reading and writing from buffer are not permitted in current implementation */

    memcpy( lvdsMessageTable.lvdsmsg_diag_request.data, (char*) dMsg->byteBuffer, dMsg->iLength < LVDS_MSG_DIAG_SEND_NOPAD ? dMsg->iLength : LVDS_MSG_DIAG_SEND_NOPAD );


    /* response message is not vaild after it was once received or after a new send session begins*/
    atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bValid , false);
    lvdsMessageTable.lvdsmsg_diag_request.bValid   = true;
    lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength = 0;
    lvdsMessageTable.lvdsmsg_diag_request.uiLength = dMsg->iLength;

    if(dMsg->iLength > DIAGFRAME_SINGLE_LENGTH )
    {
        atomic_set(& lvdsMessageTable.bSegmentedSession, true);   /* start segmented session */
        LVDS_TRACE(LOG_ID_MSG_SCH_SEND_DOWN_START_SEGM, LOG_DEBUG(LOG_ID_MSG_SCH_SEND_DOWN_START_SEGM),( makeLog16_12_4(LOG_ID_MSG_SCH_SEND_DOWN_START_SEGM_TEXT,dMsg->iLength) ),LOG_MAX(sizeof(LOG_ID_MSG_SCH_SEND_DOWN_START_SEGM_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

     /* do not overwrite receive state. */
     if ( (SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) == SPORADIC_SLEEP )
     {
         atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_SEND);
     }
     /* message is ready to be transmitted. if we currenly receive a message it will be posponed until it gets a clear slot */
     SMH_ActivatePriorityMessage(MSG_DIAG_SEND);

    return 0;
}


/** SMH_GetNextDiagnosisAction
 * @param lastActionStatus  [IN]  expected status of the last diagnosis command
 */
/**
* @brief Returns the type of next Diagnosis message.
*       function to be called by Message Scheduler when a sporadic slot is available.
*       This function decides if there are any Diagnosis messages to be handled
* @param[in]  lastActionStatus   type of the last Diagnosis message
* @return     SPORADIC_ACTION
*/
SPORADIC_ACTION SMH_GetNextDiagnosisAction(SPORADIC_ACTION lastActionStatus) /* returns type of next Diagnosis message */
{
    RelativeTime rtRemainingTime = 0;
    static volatile SPORADIC_ACTION eLastSporadicAction = SPORADIC_SLEEP;

    /* on a receive session if the first frame was not answered in 50ms stop  session */
    if(((SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) == SPORADIC_RECEIVE) && (! lvdsMessageTable.bFirstFrameAnswered))
    {
        if(Timer_isRunning(lvdsMessageTable.time_out_p2_lvds_timer) == 1)  /* timer is running */
        {
            if( Timer_getRemaining( lvdsMessageTable.time_out_p2_lvds_timer, &rtRemainingTime ) == 0) /* diag response shall be in 50ms */
            {
                if(rtRemainingTime <= CF_NO_CHANCE_TO_RECEIVE_IN_TIME )
                {
                    SMH_SchedulerResponseReset(); /* this stops the timers */
                    SetLifecyclePhase(SPORADIC_SLEEP);
                    eLastSporadicAction = SPORADIC_SLEEP;

                    LVDS_TRACE(LOG_ID_MSG_SCH_GNDA_P2_EXPIRED, LOG_WARNING(LOG_ID_MSG_SCH_GNDA_P2_EXPIRED),((unsigned int*)LOG_ID_MSG_SCH_GNDA_P2_EXPIRED_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_GNDA_P2_EXPIRED_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    return SPORADIC_SLEEP;
                }
                /* if the frame is in time do not do anything  */
            }
            else
            {
                LVDS_TRACE(LOG_ID_MSG_SCH_GNDA_P2_ERROR, LOG_ERROR(LOG_ID_MSG_SCH_GNDA_P2_ERROR),((unsigned int*)LOG_ID_MSG_SCH_GNDA_P2_ERROR_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_GNDA_P2_ERROR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }
        }
    }
    /* if the display doesn't respond in time, we quit sending diag header frames */
    else if(((SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) == SPORADIC_RECEIVE) &&
            (lvdsMessageTable.bFirstFrameAnswered) &&
            (atomic_read(& lvdsMessageTable.bSegmentedSession) == true))
    {
        if(Timer_isRunning(lvdsMessageTable.n_cr_lvds_timer) == 1)  /* timer is running */
        {
            if(Timer_getRemaining(   lvdsMessageTable.n_cr_lvds_timer, &rtRemainingTime ) == 0)
            {
                if (rtRemainingTime <= CF_NO_CHANCE_TO_RECEIVE_IN_TIME )
                {
                    SMH_SchedulerResponseReset();
                    SetLifecyclePhase(SPORADIC_SLEEP);
                    eLastSporadicAction = SPORADIC_SLEEP;
                }
            }
        }
    }

    /* if a segment of a segmented message fails all rx is aborted. if the header sent fails this will not be an error
        since  actual sending  was not started on slave side. to be implemented in caller.
        a failure means that the frame is sent by display but it is corrupted */
    if(( lastActionStatus == SPORADIC_FAILED)  && ((SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) == SPORADIC_RECEIVE) )
    {
        SMH_SchedulerResponseReset();
        SetLifecyclePhase(SPORADIC_SLEEP);
        eLastSporadicAction = SPORADIC_SLEEP;
    }
    /* if a segment of a segmented message fails all tx is aborted  */

    if(( lastActionStatus == SPORADIC_FAILED)  && ((SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) == SPORADIC_SEND) )
    {
        SMH_SchedulerRequestSendReset();
        SetLifecyclePhase(SPORADIC_SLEEP);
        eLastSporadicAction = SPORADIC_SLEEP;
    }

    /* update LC status only taking into account diagnostic lifeclcyle */
    if(eLastSporadicAction != atomic_read(&lvdsMessageTable.eSporadicAction))
    {
        // TODO: this allows transition from GOTO_SLEEP to REQUEST. to be updated later on.
        SetLifecyclePhase((SPORADIC_ACTION) atomic_read(&lvdsMessageTable.eSporadicAction));
    }

    eLastSporadicAction = atomic_read(&lvdsMessageTable.eSporadicAction);

    return (SPORADIC_ACTION) atomic_read(&lvdsMessageTable.eSporadicAction);   /* here SPORADIC_RECEIVE or SPORADIC_SEND is set */
}


/**
* @brief   Reset segmented message handler state machine in case an error occured while sending.
* @params  none
* @return  none
*/
static void SMH_SchedulerRequestSendReset(void)
{
    LVDS_TRACE(LOG_ID_MSG_SCH_RESET, LOG_WARNING(LOG_ID_MSG_SCH_RESET), ((unsigned int*)LOG_ID_MSG_SCH_RESET_TEXT), LOG_MAX(sizeof(LOG_ID_MSG_SCH_RESET_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    /*action was not expected by segmented message scheduler. perform internal cleanup  */
    atomic_set(& lvdsMessageTable.bSegmentedSession, false); /* deactivate segmented session*/
    atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_SLEEP); /* no current diagnosis action needed. expected read */
    lvdsMessageTable.lvdsmsg_diag_request.bValid = false; /* current diagnosis response is invalid */
    lvdsMessageTable.bFirstFrameAnswered = false;

    /*Stop all timers */
    Timer_stop( lvdsMessageTable.n_cs_lvds_timer);
    Timer_stop( lvdsMessageTable.time_out_p2_lvds_timer); /*this is being stopped because it is being started by SendNextDiagnosisMessage */
}



/**
* @brief       Function will send the next 8 bytes to Message handler.
*              Could be either a segment of a larger frame or a simple single frame.
* @param[out]  cMsg   pointer to the buffer containing the message to be received by Message Scheduler
* @return      eSMH_ERROR states
*/
eSMH_ERROR SMH_SendNextDiagnosisMessage(unsigned char* cMsg)
{
    int i=0;
    static int diagFrameCounter = 0;
    RelativeTime rtRemainingTime = 0;

    #ifdef NCS_DEBUG
    if( is_NCS_TimerStarted == false )
    {
        is_NCS_TimerStarted = true;
    }
    else if ( gSkipMessagesCount > 0 )
    {
        gSkipMessagesCount--;
        return SMH_SEND_NEXT_DIAG_STATE_NO_SEND;
    }
    #endif

    if((SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) != SPORADIC_SEND) /* we can continue only if we are set to send mode */
    {
        SMH_SchedulerRequestSendReset();
        return SMH_SEND_NEXT_DIAG_STATE_NO_SEND;
    }

    /* check for segmentation or if single FRAME */
    if  ((bool) atomic_read(& lvdsMessageTable.bSegmentedSession) == false)
    {
        /*it is single frame */

        /*  transmit single frame */
        /* no mutex required. this cannot be written and read at the same time */
        memcpy( &cMsg[DIAG_SINGLE_SID], & lvdsMessageTable.lvdsmsg_diag_request.data[PRETX_SINGLE_SID], lvdsMessageTable.lvdsmsg_diag_request.uiLength);

        /* add padding: when transmitting a diagnostic request, the Master must fill the unused bytes of the last DIAG_REQ with 0xFF bytes */
        for (i =  lvdsMessageTable.lvdsmsg_diag_request.uiLength + DIAG_SINGLE_SID; i < DIAGFRAME_SINGLE_LENGTH + DIAG_SINGLE_SID; i++) /* add byte 1 + pci wich are not data bytes */
        {
            cMsg[i] = 0xFF;
        }

        /* set PCI */
        cMsg[DIAG_PCI] = (DIAGFRAME_SINGLE<<4) + ( lvdsMessageTable.lvdsmsg_diag_request.uiLength & 0x0F); /* 0x00 + 0xlength */

        atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_RECEIVE);  /* after one frame is being sent we expect some answer  */
        LVDS_TRACE(LOG_ID_MSG_SCH_STARTED_NOTSEGMENTED, LOG_DEBUG(LOG_ID_MSG_SCH_STARTED_NOTSEGMENTED),((unsigned int*)LOG_ID_MSG_SCH_STARTED_NOTSEGMENTED_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_STARTED_NOTSEGMENTED_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

        lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame = EXPECTED_FRAME_ANY_STARTING;
        lvdsMessageTable.lvdsmsg_diag_response.uiLength = 0;
        lvdsMessageTable.bFirstFrameAnswered = false;

        if(0 == Timer_start(  lvdsMessageTable.time_out_p2_lvds_timer , TIME_OUT_P2_LVDS ))
        {
            LVDS_TRACE(LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK, LOG_DEBUG(LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK),((unsigned int*)LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
        else /* handle error */
        {
            LVDS_TRACE(LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK, LOG_ERROR(LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK),((unsigned int*)LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
    }
    /* segmented session started */
    else  if((bool) atomic_read(& lvdsMessageTable.bSegmentedSession) == true)
    {
        /* no mutex required. this cannot be written and read at the same time */
        /* transmit FF */
        if( lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength == 0 ) /*we are at first frame of the message */
        {
            lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength += DIAGFRAME_FIRST_LENGTH;

            cMsg[DIAG_PCI] = (DIAGFRAME_FIRST<<4) + (( lvdsMessageTable.lvdsmsg_diag_request.uiLength / 256) & 0x0F);       /* first frame + length / 256*/
            cMsg[DIAG_FIRST_LEN] = ( lvdsMessageTable.lvdsmsg_diag_request.uiLength & 0xFF );

            memcpy(&cMsg[DIAG_FIRST_SID], & lvdsMessageTable.lvdsmsg_diag_request.data[PRETX_FIRST_SID], DIAGFRAME_FIRST_LENGTH);

            /* start timer for the first consecutive */
            if (0 == Timer_start(  lvdsMessageTable.n_cs_lvds_timer , N_Cs_LVDS_max ))
            {
                LVDS_TRACE(LOG_ID_MSG_SCH_N_CS_LVDS_STARTED, LOG_DEBUG(LOG_ID_MSG_SCH_N_CS_LVDS_STARTED),((unsigned int*)LOG_ID_MSG_SCH_N_CS_LVDS_STARTED_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_N_CS_LVDS_STARTED_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }
            else
            {
                LVDS_TRACE(LOG_ID_MSG_SCH_N_CS_LVDS_FAIL, LOG_ERROR(LOG_ID_MSG_SCH_N_CS_LVDS_FAIL),((unsigned int*)LOG_ID_MSG_SCH_N_CS_LVDS_FAIL_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_N_CS_LVDS_FAIL_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }
        }
        else /* transmit  CF */
        {
            /* check timeout for send consecutive frame */
            if( Timer_getRemaining( lvdsMessageTable.n_cs_lvds_timer, &rtRemainingTime ) == 0)
            {
                if(rtRemainingTime <= CF_NO_CHANCE_TO_RECEIVE_IN_TIME )
                {
                    /*Too much time between frames while sending. Abort this consecutive!*/
                    SMH_SchedulerRequestSendReset();
                    return  SMH_SEND_NEXT_DIAG_CONSECUTIVE_TIMEOUT;
                }
                else /* frame is in time */
                {
                    if( 0 == Timer_stop( lvdsMessageTable.n_cs_lvds_timer ))
                    {
                        if(0 != Timer_start( lvdsMessageTable.n_cs_lvds_timer , N_Cs_LVDS_max ))
                        {
                            LVDS_TRACE(LOG_ID_MSG_SCH_NCS_TIMER_START_ERR, LOG_ERROR(LOG_ID_MSG_SCH_NCS_TIMER_START_ERR),((unsigned int*)LOG_ID_MSG_SCH_NCS_TIMER_START_ERR_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_NCS_TIMER_START_ERR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                        }
                    }
                    else
                    {
                        LVDS_TRACE(LOG_ID_MSG_SCH_NCS_TIMER_STOP_ERR, LOG_ERROR(LOG_ID_MSG_SCH_NCS_TIMER_STOP_ERR),((unsigned int*)LOG_ID_MSG_SCH_NCS_TIMER_STOP_ERR_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_NCS_TIMER_STOP_ERR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    }
                }
            }
            else
            {
                LVDS_TRACE(LOG_ID_MSG_SCH_REMAINING_N_CS, LOG_ERROR(LOG_ID_MSG_SCH_REMAINING_N_CS),((unsigned int*)LOG_ID_MSG_SCH_REMAINING_N_CS_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_REMAINING_N_CS_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }

            diagFrameCounter = (diagFrameCounter+1) & 0x0F;

            /*  add PCI byte*/
            cMsg[DIAG_PCI] = (DIAGFRAME_CONSECUTIVE<<4) + diagFrameCounter; /* consecutive frame PCI  */

                /* check if last frame.  */
            if( lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength  + DIAGFRAME_CONSECUTIVE_LENGTH < lvdsMessageTable.lvdsmsg_diag_request.uiLength) /* not last continous frame */
            {
                memcpy(&cMsg[DIAG_CONSECUTIVE_DATA1], & lvdsMessageTable.lvdsmsg_diag_request.data[lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength ],DIAGFRAME_CONSECUTIVE_LENGTH);/* always start copy from the next byte of the transmitted length */
                lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength += DIAGFRAME_CONSECUTIVE_LENGTH;
            }
            else /* last CF frame */
            {
                signed int siLengthActiveBytesOnLastFrame = ( lvdsMessageTable.lvdsmsg_diag_request.uiLength - lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength);

                if((siLengthActiveBytesOnLastFrame < 0) || (siLengthActiveBytesOnLastFrame > DIAGFRAME_CONSECUTIVE_LENGTH))
                {
                    /* unexpected padding size */
                    SMH_SchedulerRequestSendReset();
                    diagFrameCounter = 0; /* reset static */
                    return  SMH_SEND_NEXT_DIAG_UNEXPECTED_LAST_CF_SIZE_FOUND;
                }
                else /* padding size is valid */
                {
                    memcpy(&cMsg[DIAG_CONSECUTIVE_DATA1], & lvdsMessageTable.lvdsmsg_diag_request.data[lvdsMessageTable.lvdsmsg_diag_request.uiPartialLength ], siLengthActiveBytesOnLastFrame);

                    /* add padding:  */
                    for(i = siLengthActiveBytesOnLastFrame + DIAG_CONSECUTIVE_DATA1 ;i < DIAGFRAME_CONSECUTIVE_LENGTH  + DIAG_CONSECUTIVE_DATA1 ;i++) /* added BYTE1 + PCI */
                    {
                        cMsg[i] = 0xFF;
                    }

                    LVDS_TRACE(LOG_ID_MSG_SCH_ENDED_SEGMENTED, LOG_DEBUG(LOG_ID_MSG_SCH_ENDED_SEGMENTED),((unsigned int*)LOG_ID_MSG_SCH_ENDED_SEGMENTED_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_ENDED_SEGMENTED_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_RECEIVE);  /* after last frame is being sent we expect some answer  */
                    atomic_set(& lvdsMessageTable.bSegmentedSession, false); /* stop segmented session */
                    lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame = EXPECTED_FRAME_ANY_STARTING;
                    lvdsMessageTable.lvdsmsg_diag_response.uiLength = 0;

                    /* start  TIME_OUT_P2_LVDS*/
                    if(0 == Timer_start( lvdsMessageTable.time_out_p2_lvds_timer , TIME_OUT_P2_LVDS ))
                    {
                        LVDS_TRACE(LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK, LOG_DEBUG(LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK),((unsigned int*)LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_P2_LVDS_TIMER_OK_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    }
                    else /* handle error */
                    {
                        LVDS_TRACE(LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK, LOG_ERROR(LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK),((unsigned int*)LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_P2_LVDS_TIMER_NOK_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    }

                    /* reset Receive timeout for first frame*/
                    lvdsMessageTable.bFirstFrameAnswered = false;
                    Timer_stop(  lvdsMessageTable.n_cs_lvds_timer );
                }
                diagFrameCounter = 0; /* reset static on last frame*/
            }
        }
        /* no mutex required. this cannot be written and read at the same time */
    }
    else /* unknown diagnosys status . reset */
    {
        SMH_SchedulerRequestSendReset();
        return SMH_SEND_NEXT_DIAG_UNEXPECTED_DIAGNOSYS_STATE;
    }
    /*  add BYTE1 0x00 this byte is common for all frames and has value 0*/
    cMsg[DIAG_BYTE1] = LDVD_NET_DIAG_BYTE1_VAL;
    return SMH_OK;
}


/**
* @brief   Reset segmented message handler state machine in case an error occured while receiving.
* @param   none
* @return  none
*/
static void SMH_SchedulerResponseReset(void)
{
    LVDS_TRACE(LOG_ID_MSG_SCH_RESPONSE_RESET, LOG_WARNING(LOG_ID_MSG_SCH_RESPONSE_RESET),((unsigned int*)LOG_ID_MSG_SCH_RESPONSE_RESET_TEXT), LOG_MAX(sizeof(LOG_ID_MSG_SCH_RESPONSE_RESET_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

    /*action was not expected by segmented message scheduler. perform internal cleanup  */
    atomic_set(& lvdsMessageTable.bSegmentedSession, false); /* deactivate segmented session*/
    atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_SLEEP); /* no current diagnosis action needed. expected read */
    atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bValid , false); /* current diagnosis response is invalid */
    atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bError, true);

    lvdsMessageTable.lvdsmsg_diag_response.uiLength  = 0;    /* in case of error on receive, the received len is 0 */
    wake_up_interruptible( & lvdsMessageTable.lvdsmsg_diag_response.wq_recv); /* release the semaphore for ioctl because single frame is correctly received */

    lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame = EXPECTED_FRAME_ANY_STARTING;
    lvdsMessageTable.bFirstFrameAnswered = false;
    /*Stop Timers */
    Timer_stop( lvdsMessageTable.time_out_p2_lvds_timer); /* it is being stopped as it is not necesary anymore on any Response Fail */
    Timer_stop( lvdsMessageTable.n_cr_lvds_timer);
}



/**
* @brief      Function called by message scheduler when an diagnosys message is expected.
*             Could be either a single segment or multiple segments.
* @param[in]  cMsg  received sporadic message from message scheduler
* @return     eSMH_ERROR states
*/
eSMH_ERROR SMH_HandleDiagnosisResponseMessage(const unsigned char * cMsg) /* reads next sporadic slot. runs in message handler thread context!! */
{
    int diagFrameType;
    unsigned int diagFrameLength = 0; /* must be unsigned */
    int diagFrameCounter = 0;
    RelativeTime rtRemainingTime = 0;
    static unsigned int diagExpectedCounter = 0;

    if((SPORADIC_ACTION)atomic_read(& lvdsMessageTable.eSporadicAction) != SPORADIC_RECEIVE) /* we can continue only if we are set to receive mode */
    {
        SMH_SchedulerResponseReset();
        return SMH_HANDLE_DIAG_RESPONSE_STATE_NO_RECEIVE;
    }

    if(cMsg[DIAG_BYTE1] != LDVD_NET_DIAG_BYTE1_VAL)
    {
        /*  if the master or the slave receives a byte 1 different from 0x00, it must consume the frame   */
        /* log warning (newer than expected display) */
        LVDS_TRACE(LOG_ID_MSG_SCH_DISPLAY_IS_NEWER, LOG_WARNING(LOG_ID_MSG_SCH_DISPLAY_IS_NEWER),( makeLog16_12_4(LOG_ID_MSG_SCH_DISPLAY_IS_NEWER_TEXT,cMsg[DIAG_BYTE1]) ),LOG_MAX(sizeof(LOG_ID_MSG_SCH_DISPLAY_IS_NEWER_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    /* check session timeout */

    diagFrameType = cMsg[DIAG_PCI] >> 4; /* most significant 4 bits */

    /*This time-out starts from the last frame 0x3C (Diag_REQ) belonging to the segmented request.
    At the end of this time, the master stops the emission of the response frames, DIAG_REP. */

    if(( diagFrameType < DIAGFRAME_CONSECUTIVE ) && ( lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame & EXPECTED_FRAME_ANY_STARTING ) )
    {
        if( Timer_getRemaining( lvdsMessageTable.time_out_p2_lvds_timer, &rtRemainingTime ) == 0)
        {
            if(rtRemainingTime <= CF_NO_CHANCE_TO_RECEIVE_IN_TIME )
            {
                SMH_SchedulerResponseReset();
                return SMH_HANDLE_DIAG_RESPONSE_TIMMED_OUT;
            }
            else /* frame is in time */
            {
                if( 0 != Timer_stop( lvdsMessageTable.time_out_p2_lvds_timer ))
                {
                    LVDS_TRACE(LOG_ID_MSG_SCH_P2_STOP, LOG_ERROR(LOG_ID_MSG_SCH_P2_STOP),((unsigned int*)LOG_ID_MSG_SCH_P2_STOP_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_P2_STOP_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                }
                else
                {
                    LVDS_TRACE(LOG_ID_MSG_SCH_P2_STOP_OK, LOG_DEBUG(LOG_ID_MSG_SCH_P2_STOP_OK),((unsigned int*)LOG_ID_MSG_SCH_P2_STOP_OK_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_P2_STOP_OK_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                }
            }
        }
        else
        {
            LVDS_TRACE(LOG_ID_MSG_SCH_REMAINING_P2, LOG_ERROR(LOG_ID_MSG_SCH_REMAINING_P2),((unsigned int*)LOG_ID_MSG_SCH_REMAINING_P2_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_REMAINING_P2_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
    }
    else
    {
        LVDS_TRACE(LOG_ID_MSG_SCH_DEBUG_EXPECTED_FR, LOG_DEBUG_OF(LOG_ID_MSG_SCH_DEBUG_EXPECTED_FR),( makeLog16_8_8(LOG_ID_MSG_SCH_DEBUG_EXPECTED_FR_TEXT,diagFrameType,lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame) ),LOG_MAX(sizeof(LOG_ID_MSG_SCH_DEBUG_EXPECTED_FR_TEXT)), (unsigned int)(LOG_SIZEOF_ASCII(8) | LOG_SIZEOF_BIGENDIAN(8)) );
    }

    switch (diagFrameType)
    {
    case DIAGFRAME_SINGLE:

        diagFrameLength = cMsg[DIAG_PCI] & 0x0F;

        if(diagFrameLength > DIAGFRAME_SINGLE_LENGTH )  /*  */
        {
            SMH_SchedulerResponseReset();
            return SMH_HANDLE_DIAG_RESPONSE_SINGLE_SIZE_OVERFLOW;
        }

        if (!( lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame & EXPECTED_FRAME_SINGLE )) /* only single frames were expected at this point  */
        {
            /*The frames with a not awaited PCI field are rejected and do not start a segmented session, except the SF and FF frames  */
            SMH_SchedulerResponseReset();
            return SMH_HANDLE_DIAG_RESPONSE_EXPECTED_SINGLE_FRAME;
        }

        /* no segmentation needed */

        /* message handler will signal the semaphore when data is received */

        memcpy(  lvdsMessageTable.lvdsmsg_diag_response.data , &cMsg[DIAG_SINGLE_SID], diagFrameLength);  /* it may contain padding. do not copy everything */

        lvdsMessageTable.lvdsmsg_diag_response.uiLength       = diagFrameLength;
        lvdsMessageTable.lvdsmsg_diag_response.uiPartialLength    = diagFrameLength;
        atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bError, false);                /* reset last error status when new message arrives */
        atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bValid , true);

        atomic_set(& lvdsMessageTable.bSegmentedSession, false); /* this is not a segmented session. no other messages expected */
        atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_SLEEP); /* expect write message, but until it arrives goto sleep */

        lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame = EXPECTED_FRAME_ANY_STARTING; /* i expect to receive any starting frame */
        lvdsMessageTable.bFirstFrameAnswered = true;              /* first frame was answered */
        wake_up_interruptible( & lvdsMessageTable.lvdsmsg_diag_response.wq_recv);  /* release the semaphore for ioctl because single frame is correctly received */
        break; /* DIAGFRAME_SINGLE */

    case DIAGFRAME_FIRST:

        if (!( lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame & EXPECTED_FRAME_FIRST )) /*only FIRST frames were expected at this point  */
        {
            /*The frames with a not awaited PCI field are rejected and do not start a segmented session, except the SF and FF frames  */
            SMH_SchedulerResponseReset();
            return SMH_HANDLE_DIAG_RESPONSE_EXPECTED_FIRST_FRAME;
        }

        diagFrameLength = ((unsigned char)(cMsg[DIAG_PCI] & 0x0F) << 8) | ((unsigned char)cMsg[DIAG_FIRST_LEN] );

        diagExpectedCounter = 0;
        /* first segment */
        if (diagFrameLength <= DIAGFRAME_SINGLE_LENGTH )  /* */
        {
            // TODO: add trace with length
            SMH_SchedulerResponseReset();
            return SMH_HANDLE_DIAG_RESPONSE_FIRST_SIZE_OVERFLOW; /* first frame must be bigger than single frame. data is invalid */
        }

        /* Start Segmented Message Session */
        atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bValid , false); /* message is not valid */
        atomic_set(& lvdsMessageTable.bSegmentedSession, true); /* segmented session started */
        atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_RECEIVE); /* expect other messages */

        /* no semaphore is needed because any incoming receive request will be rejected until the first one is served */
        memcpy(  lvdsMessageTable.lvdsmsg_diag_response.data , &cMsg[DIAG_FIRST_SID],  DIAGFRAME_FIRST_LENGTH); /* load only the current payload */

        lvdsMessageTable.lvdsmsg_diag_response.uiLength           = diagFrameLength;
        lvdsMessageTable.lvdsmsg_diag_response.uiPartialLength    = DIAGFRAME_FIRST_LENGTH;
        lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame    = EXPECTED_FRAME_CONSECUTIVE;   /* i expect only consecutive frames */
        lvdsMessageTable.bFirstFrameAnswered = true;                                              /* first frame was answered */
        atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bError, false);                           /* reset last error status when new message arrives */

        if (0 != Timer_start(  lvdsMessageTable.n_cr_lvds_timer , N_Cr_LVDS_max ))
        {
            LVDS_TRACE(LOG_ID_MSG_SCH_START_N_CR_FAIL_1, LOG_ERROR(LOG_ID_MSG_SCH_START_N_CR_FAIL_1),((unsigned int*)LOG_ID_MSG_SCH_START_N_CR_FAIL_1_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_START_N_CR_FAIL_1_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
    break; /* DIAGFRAME_FIRST */

    case DIAGFRAME_CONSECUTIVE:

        if (!( lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame & EXPECTED_FRAME_CONSECUTIVE)) /* only consecutive frames were  expected at this point */
        {
            SMH_SchedulerResponseReset();
            return SMH_HANDLE_DIAG_RESPONSE_EXPECTED_CONSECUTIVE;
        }

        /* The segmented session is stopped by the consumer (the consumer ignores the following CF frames) when the latency of a CF is higher than N_Cr_LVDS_max. */
        if( Timer_getRemaining( lvdsMessageTable.n_cr_lvds_timer, &rtRemainingTime ) == 0)
        {
            if(rtRemainingTime <= CF_NO_CHANCE_TO_RECEIVE_IN_TIME )
            {
                SMH_SchedulerResponseReset();
                return SMH_HANDLE_DIAG_RESPONSE_CONSECUTIVE_BAD_LATENCY;
            }
            else /* frame is in time */
            {
                if( 0 == Timer_stop( lvdsMessageTable.n_cr_lvds_timer ))
                {
                    if(0 != Timer_start( lvdsMessageTable.n_cr_lvds_timer , N_Cr_LVDS_max ))
                    {
                        LVDS_TRACE(LOG_ID_MSG_SCH_N_CR_START_FAIL, LOG_ERROR(LOG_ID_MSG_SCH_N_CR_START_FAIL),((unsigned int*)LOG_ID_MSG_SCH_N_CR_START_FAIL_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_N_CR_START_FAIL_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    }
                }
                else
                {
                    LVDS_TRACE(LOG_ID_MSG_SCH_N_CR_STOP_STATUS, LOG_ERROR(LOG_ID_MSG_SCH_N_CR_STOP_STATUS),((unsigned int*)LOG_ID_MSG_SCH_N_CR_STOP_FAIL_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_N_CR_STOP_FAIL_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                }
            }
        }
        else
        {
            LVDS_TRACE(LOG_ID_MSG_SCH_REMAINING_N_CR, LOG_ERROR(LOG_ID_MSG_SCH_REMAINING_N_CR),((unsigned int*)LOG_ID_MSG_SCH_REMAINING_N_CR_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_REMAINING_N_CR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }

        diagFrameCounter = (cMsg[DIAG_PCI] & 0x0F);

        diagExpectedCounter = (diagExpectedCounter + 1) & 0xF;

        if (diagExpectedCounter != diagFrameCounter)  /* */
        {
            /*If a node receives a CF with a not awaited frame counter, the node stops the reception of the segmented session (ignores the following CF). */

            SMH_SchedulerResponseReset();
            return SMH_HANDLE_DIAG_RESPONSE_UNEXPECTED_FRAME_COUNTER; /*  we lost one segment */
        }

        memcpy( & lvdsMessageTable.lvdsmsg_diag_response.data[ lvdsMessageTable.lvdsmsg_diag_response.uiPartialLength] , &cMsg[DIAG_CONSECUTIVE_DATA1],  DIAGFRAME_CONSECUTIVE_LENGTH);  /* consecutive frames are constant in data length */

        lvdsMessageTable.lvdsmsg_diag_response.uiPartialLength += DIAGFRAME_CONSECUTIVE_LENGTH;

        if( lvdsMessageTable.lvdsmsg_diag_response.uiPartialLength >= lvdsMessageTable.lvdsmsg_diag_response.uiLength )  /* if message is valid release the receive semaphore */
        {
            atomic_set(& lvdsMessageTable.lvdsmsg_diag_response.bValid , true);
            atomic_set(& lvdsMessageTable.bSegmentedSession, false);  /* End Segmented Message Session */
            atomic_set(& lvdsMessageTable.eSporadicAction, SPORADIC_SLEEP); /* no current diagnosis action needed. expected write message */
            LVDS_TRACE(LOG_ID_MSG_SCH_RECV_LEN, LOG_DEBUG(LOG_ID_MSG_SCH_RECV_LEN),( makeLog16_12_4(LOG_ID_MSG_SCH_RECV_LEN_TEXT,lvdsMessageTable.lvdsmsg_diag_response.uiLength) ),LOG_MAX(sizeof(LOG_ID_MSG_SCH_RECV_LEN_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            lvdsMessageTable.lvdsmsg_diag_response.uiExpectedFrame = EXPECTED_FRAME_ANY_STARTING; /* i expect to receive any starting frame */

            /* Stop timer on the last received frame*/
            if( 0 == Timer_stop( lvdsMessageTable.n_cr_lvds_timer ))
            {
                    LVDS_TRACE(LOG_ID_MSG_SCH_N_CR_STOP_STATUS, LOG_DEBUG(LOG_ID_MSG_SCH_N_CR_STOP_STATUS),((unsigned int*)LOG_ID_MSG_SCH_N_CR_STOP_OK_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_N_CR_STOP_OK_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }
            else
            {
                LVDS_TRACE(LOG_ID_MSG_SCH_N_CR_STOP_STATUS, LOG_ERROR(LOG_ID_MSG_SCH_N_CR_STOP_STATUS),((unsigned int*)LOG_ID_MSG_SCH_N_CR_STOP_FAIL_TEXT),LOG_MAX(sizeof(LOG_ID_MSG_SCH_N_CR_STOP_FAIL_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }

            wake_up_interruptible( & lvdsMessageTable.lvdsmsg_diag_response.wq_recv);   /* release the semaphore for ioctl because single frame is correctly received */
            SetLifecyclePhase((SPORADIC_ACTION) SPORADIC_GO_TO_SLEEP);
        }

        break;
        default:
        {
            SMH_SchedulerResponseReset();
            return SMH_HANDLE_DIAG_RESPONSE_UNKNOWN_FRAME_TYPE;
        }
    }

    return SMH_OK;
}
