/******************************************************************************

* Copyright (c) 2016, The Linux Foundation.
* All rights reserved.
* Redistribution and use in source and binary forms, with or without 
* modification, are permitted (subject to the limitations in the disclaimer 
* below) provided that the following conditions are met : 
*  	Redistributions of source code must retain the above copyright notice,
*	   this list of conditions and the following disclaimer. 
*  	Redistributions in binary form must reproduce the above copyright 
*	   notice, this list of conditions and the following disclaimer in the
*   	   documentation and/or other materials provided with the distribution.
* NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY 
* THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND 
* CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT 
* NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR  
* A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
* OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
* EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
* PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
* OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
* WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR 
* OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF 
* ADVISED OF THE POSSIBILITY OF SUCH DAMAGE

******************************************************************************/

#include "csr_synergy.h"
#include "csr_wifi_hip_log_text.h"
/*
 * ***************************************************************************
 *
 *  FILE:     csr_wifi_hip_send.c
 *
 *  PURPOSE:
 *      Code for adding a signal request to the from-host queue.
 *      When the driver bottom-half is run, it will take requests from the
 *      queue and pass them to the UniFi.
 *
 * ***************************************************************************
 */
#include "csr_wifi_hip_unifi.h"
#include "csr_wifi_hip_log_text.h"
#include "csr_wifi_hip_conversions.h"
#include "csr_wifi_hip_sigs.h"
#include "csr_wifi_hip_card.h"
#include "csr_wifi_hip.h"

#include "csr_wifi_ps_if.h"


unifi_TrafficQueue unifi_frame_priority_to_queue(CSR_PRIORITY priority)
{
    switch (priority)
    {
        case CSR_QOS_UP0:
        case CSR_QOS_UP3:
            return UNIFI_TRAFFIC_Q_BE;
        case CSR_QOS_UP1:
        case CSR_QOS_UP2:
            return UNIFI_TRAFFIC_Q_BK;
        case CSR_QOS_UP4:
        case CSR_QOS_UP5:
            return UNIFI_TRAFFIC_Q_VI;
        case CSR_QOS_UP6:
        case CSR_QOS_UP7:
        case CSR_MANAGEMENT:
            return UNIFI_TRAFFIC_Q_VO;
        default:
            return UNIFI_TRAFFIC_Q_BE;
    }
}

CsrResult unifi_ac_to_tids(unifi_TrafficQueue ac, CsrInt32 *tids)
{
    switch (ac) 
    {
        case UNIFI_TRAFFIC_Q_BE:
            tids[0] = CSR_QOS_UP0;
            tids[1] = CSR_QOS_UP3;
            break;
        case UNIFI_TRAFFIC_Q_BK:
            tids[0] = CSR_QOS_UP1;
            tids[1] = CSR_QOS_UP2;
            break;
        case UNIFI_TRAFFIC_Q_VI:
            tids[0] = CSR_QOS_UP4;
            tids[1] = CSR_QOS_UP5;
            break;
        case UNIFI_TRAFFIC_Q_VO:
            tids[0] = CSR_QOS_UP6;
            tids[1] = CSR_QOS_UP7;
            break;
        default:
            return CSR_RESULT_FAILURE;
    }

        return CSR_RESULT_SUCCESS;
}
static CSR_PRIORITY unifi_frame_priority_to_tid(CSR_PRIORITY priority)
{
    switch (priority) 
    {
        case CSR_QOS_UP0:
        case CSR_QOS_UP3:
        case CSR_QOS_UP1:
        case CSR_QOS_UP2:
        case CSR_QOS_UP4:
        case CSR_QOS_UP5:
        case CSR_QOS_UP6:
        case CSR_QOS_UP7:
            return priority;
        case CSR_MANAGEMENT:
            return CSR_QOS_UP7;
        default:
            return CSR_QOS_UP0;
    }
}

CSR_PRIORITY unifi_get_default_downgrade_priority(unifi_TrafficQueue queue)
{
    switch (queue)
    {
        case UNIFI_TRAFFIC_Q_BE:
            return CSR_QOS_UP0;
        case UNIFI_TRAFFIC_Q_BK:
            return CSR_QOS_UP1;
        case UNIFI_TRAFFIC_Q_VI:
            return CSR_QOS_UP5;
        case UNIFI_TRAFFIC_Q_VO:
            return CSR_QOS_UP6;
        default:
            return CSR_QOS_UP0;
    }
}

/*
 * ---------------------------------------------------------------------------
 *  unifi_send_signal
 *
 *    Invokes send_signal() to queue a signal in the command or traffic queue
 *    If sigptr pointer is NULL, it pokes the bh to check if UniFi is responsive.
 *
 *  Arguments:
 *      card        Pointer to card context struct
 *      vifId       The virtual interface ID in packet scheduler
 *      aId         The association ID maps the queue set in packet scheduler
 *      portType    un-controlled or controlled port
 *      frameType   Management or data frame
 *      pktType     Unicast or group addressed frame
 *      sigptr      Pointer to signal from card.
 *      siglen      Size of the signal
 *      bulkdata    Pointer to the bulk data of the signal
 *
 *  Returns:
 *      CSR_RESULT_SUCCESS on success
 *      CSR_WIFI_HIP_RESULT_NO_SPACE if there were insufficient data slots or no free signal queue entry
 *
 *  Notes:
 *      unifi_send_signal() is used to queue signals, created by the driver,
 *      to the device. Signals are constructed using the UniFi packed structures.
 * ---------------------------------------------------------------------------
 */
CsrResult unifi_send_signal(card_t *card, CsrUint32 vifId, CsrUint32 aId,
                            CsrWifiHipPortType portType,
                            CsrWifiHipFrameType frameType,
                            CsrWifiHipPacketType pktType,
                            const CsrUint8 *sigptr, CsrUint32 siglen,
                            const CsrWifiHipBulkDataParam *bulkdata, CSR_PRIORITY priority)
{
    CsrUint16 signal_id;
    CsrResult result = CSR_RESULT_FAILURE;
    CsrUint32 run_bh;
    card_signal_t signal;

    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "unifi%d: unifi_send_signal (PS): sigptr=%p siglen=%d bulkdata=%p\n",
                           card->instance,  sigptr, siglen, bulkdata));

    /* A NULL signal pointer is a request to check if UniFi is responsive */
    if (sigptr == NULL)
    {
        card->bh_reason_host = 1;
        return unifi_run_bh(card->ospriv);
    }

    /* Make up the card_signal struct */
    CsrMemSet((void *) &signal, 0, sizeof(signal));
    signal.signal_length = (CsrUint16) siglen;
    CsrMemCpy((void *) signal.sigbuf, (void *) sigptr, siglen);
    signal.bulkdata[0].data_length = 0;
    signal.bulkdata[1].data_length = 0;
    if (bulkdata)
    {
        CsrInt32 instance = 0;
        if (bulkdata->d[0].data_length > 0)
        {
            signal.bulkdata[instance] = bulkdata->d[0];
            instance++;
        }
        if (bulkdata->d[1].data_length > 0)
        {
            signal.bulkdata[instance] = bulkdata->d[1];
        }
    }
    run_bh = 1;
    signal_id = GET_SIGNAL_ID(sigptr);


    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6, "unifi%d: unifi_send_signal: Sending signal 0x%02X \n",
                           card->instance, signal_id));

    /*
     * If the signal is a CSR_MA_PACKET_REQUEST ,
     * we send it using the traffic soft queue. Else we use the command soft queue.
     */
    if (signal_id == CSR_MA_PACKET_REQUEST_ID)
    {
        CsrUint16 frame_priority;
        CsrUint32 tid;
        if (card->periodic_wake_mode == UNIFI_PERIODIC_WAKE_HOST_ENABLED)
        {
            run_bh = 0;
        }

        /* Map the frame priority to a traffic queue index. */
        frame_priority = GET_PACKED_MA_PACKET_REQUEST_FRAME_PRIORITY(sigptr);
        tid = unifi_frame_priority_to_tid(frame_priority);
        CSR_LOG_TEXT_DEBUG((
                               CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6, "unifi%d: unifi_send_signal: tid = %d\n", card->instance, tid));

        if (CSR_WIFI_HIP_FRAMETYPE_IEEE80211_DATA == frameType)
        {
            if ((CSR_WIFI_HIP_UNICAST_PDU == pktType) || (CSR_WIFI_HIP_PKT_TYPE_RESERVED == pktType))
            {
                if (CSR_WIFI_HIP_PORT_TYPE_UNCONTROLLED == portType)
                {
                    result = CsrWifiHipPacketSchedulerSendQsAuthQueueFrame(card, vifId, aId, &signal);
                    if (result == CSR_RESULT_FAILURE)
                    {
                        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                                           "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendQsAuthQueueFrame() failed\n"
                                           , card->instance));
                    }
                    if (result == CSR_WIFI_PS_RESULT_FULL)
                    {
                        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                                            "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendQsAuthQueueFrame() success, queue full\n",
                                            card->instance));
                    }
                }
                else
                {
                    CSR_WIFI_HIP_SPINLOCK_LOCK(&card->fh_interrupt_lock);
                    result = CsrWifiHipPacketSchedulerSendUnicastFrame(card, vifId, aId, tid, &signal, priority);
                    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&card->fh_interrupt_lock);
                    if (result == CSR_RESULT_FAILURE)
                    {
                        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                                           "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendUnicastFrame() failed\n"
                                           , card->instance));
                    }
                    if (result == CSR_WIFI_PS_RESULT_FULL)
                    {
                        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                                            "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendUnicastFrame() success, queue %d full\n",
                                            card->instance,  tid));
                    }
                }
            }
            else if ((CSR_WIFI_HIP_MULTICAST_PDU == pktType) || (CSR_WIFI_HIP_BROADCAST_PDU == pktType))
            {
                result = CsrWifiHipPacketSchedulerSendMulticastFrame(card, vifId, &signal);
                if (result == CSR_RESULT_FAILURE)
                {
                    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                                       "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendMulticastFrame() failed\n"
                                       , card->instance));
                }
                if (result == CSR_WIFI_PS_RESULT_FULL)
                {
                    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                                        "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendMulticastFrame() success, queue full\n",
                                        card->instance));
                }
            }
        }
        else if (CSR_WIFI_HIP_FRAMETYPE_IEEE80211_MANAGEMENT == frameType)
        {
            if (aId)
            {
                result = CsrWifiHipPacketSchedulerSendQsMgmtFrame(card, vifId, aId, &signal);

                if (result == CSR_RESULT_FAILURE)
                {
                    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                                       "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendQsMgmtFrame() failed\n"
                                       , card->instance));
                }
                if (result == CSR_WIFI_PS_RESULT_FULL)
                {
                    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                                        "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendQsMgmtFrame() success, queue (aId = %d) full\n",
                                        card->instance,  aId));
                }
            }
            else
            {
                result = CsrWifiHipPacketSchedulerSendMgmtFrame(card, vifId, &signal);

                if (result == CSR_RESULT_FAILURE)
                {
                    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                                       "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendMgmtFrame() failed\n"
                                       , card->instance));
                }
                if (result == CSR_WIFI_PS_RESULT_FULL)
                {
                    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                                        "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendMgmtFrame() success, queue full\n",
                                        card->instance));
                }
            }
        }
        else
        {
            result = CsrWifiHipPacketSchedulerSendCtrlData(card, &signal);
            if (result == CSR_RESULT_FAILURE)
            {
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                                   "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendCtrlData() failed for reserved frame types\n"
                                   , card->instance));
            }
            if (result == CSR_WIFI_PS_RESULT_FULL)
            {
                CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                                    "unifi%d: unifi_send_signal: CsrWifiHipPacketSchedulerSendCtrlData() success, queue %d full\n",
                                    card->instance,  tid));
            }
        }
    }
    else
    {
        if (bulkdata)
        {
            CSR_LOG_TEXT_DEBUG((
                                   CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6, "unifi%d: unifi_send_signal: \tbulk[0].len=%d bulk[1].len=%d\n",
                                   card->instance,
                                   bulkdata->d[0].data_length, bulkdata->d[1].data_length));
        }
        result = CsrWifiHipPacketSchedulerSendCtrlData(card, &signal);
        if (result == CSR_RESULT_FAILURE)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_send_signal: unifiSendMgmtFrame(vifId=%d) failed for signal 0x%04x\n",
                                   card->instance,  vifId, signal_id));
        }
        if (result == CSR_WIFI_PS_RESULT_FULL)
        {
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: unifi_send_signal: unifiSendMgmtFrame() success, mgmt queue full\n"
                                  , card->instance));
        }
    }

    if (result != CSR_RESULT_FAILURE)
    {
        result = CSR_RESULT_SUCCESS;
        if (run_bh == 1)
        {
            CSR_LOG_TEXT_DEBUG((
                                   CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "unifi%d: unifi_send_signal: scheduling bh"
                                   , card->instance));
            card->bh_reason_host = 1;
            if (unifi_run_bh(card->ospriv) != CSR_RESULT_SUCCESS)
            {
                CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                       CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_send_signal: unifi_run_bh() failed\n",
                                       card->instance));
            }
        }
    }
    return result;
} /* unifi_send_signal() */
