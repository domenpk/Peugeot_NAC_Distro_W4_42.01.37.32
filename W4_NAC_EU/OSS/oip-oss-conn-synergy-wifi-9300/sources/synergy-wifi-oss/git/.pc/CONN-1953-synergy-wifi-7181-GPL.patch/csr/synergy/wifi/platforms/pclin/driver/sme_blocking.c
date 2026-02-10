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

#include "os_linux_priv.h"

static const CsrUint8 supported_a_rates[20] = {0x8c, 0x12, 0x98, 0x24, 0xb0, 0x48, 0x60, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const CsrUint8 supported_b_rates[20] = {0x82, 0x84, 0x0B, 0x16, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const CsrUint8 supported_g_rates[20] = {0x82, 0x84, 0x8B, 0x8c, 0x12, 0x96, 0x98, 0x24, 0xb0, 0x48, 0x60, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const CsrUint8 supported_n_rates[20] = {0x02, 0x04, 0x0B, 0x0c, 0x12, 0x16, 0x18, 0x24, 0x30, 0x48, 0x60, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const CsrUint8 supported_bg_rates[20] = {0x82, 0x84, 0x8B, 0x0C, 0x12, 0x96, 0x18, 0x24, 0x30, 0x48, 0x60, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/*
 * This file also contains the implementation of the asyncronous
 * requests to the SME.
 *
 * Before calling an asyncronous SME function, we call sme_init_request()
 * which gets hold of the SME semaphore and updates the request status.
 * The semaphore makes sure that there is only one pending request to
 * the SME at a time.
 *
 * Now we are ready to call the SME function, but only if
 * sme_init_request() has returned 0.
 *
 * When the SME function returns, we need to wait
 * for the reply. This is done in sme_wait_for_reply().
 * If the request times-out, the request status is set to SME_REQUEST_TIMEDOUT
 * and the sme_wait_for_reply() returns.
 *
 * If the SME replies in time, we call sme_complete_request().
 * There we change the request status to SME_REQUEST_RECEIVED. This will
 * wake up the process waiting on sme_wait_for_reply().
 * It is important that we copy the reply data in priv->sme_reply
 * before calling sme_complete_request().
 *
 * Handling the wext requests, we need to block
 * until the SME sends the response to our request.
 * We use the sme_init_request() and sme_wait_for_reply()
 * to implement this behavior in the following functions:
 * sme_mgt_wifi_on()
 * sme_mgt_wifi_off()
 * sme_mgt_scan_full()
 * sme_mgt_scan_results_get_async()
 * sme_mgt_connect()
 * sme_mgt_disconnect()
 * sme_mgt_pmkid()
 * sme_mgt_key()
 * sme_mgt_versions_get()
 * sme_mgt_mib_set()
 * sme_mgt_mib_get()
 * sme_mgt_packet_filter_set()
 * sme_mgt_tspec()
 */


/*
 * Handling the suspend and resume system events, we need to block
 * until the SME sends the response to our indication.
 * We use the sme_init_request() and sme_wait_for_reply()
 * to implement this behavior in the following functions:
 * sme_sys_suspend()
 * sme_sys_resume()
 */

#define UNIFI_SME_MGT_SHORT_TIMEOUT    10000
#define UNIFI_SME_MGT_LONG_TIMEOUT     19000
#define UNIFI_SME_SYS_LONG_TIMEOUT     10000
#define UNIFI_SME_SYS_SCAN_RESULT_VALIDITY 120

#if defined(UNIFI_DEBUG) && defined(CSR_LOG_ENABLE)
#define sme_wait_for_reply(priv, t, req)     _sme_wait_for_reply(priv, t, req, __func__)
#define sme_init_request(priv)          _sme_init_request(priv, __func__)
#define sme_deinit_request(priv)        _sme_deinit_request(priv, __func__)
#else
#define sme_wait_for_reply(priv, t, req)     _sme_wait_for_reply(priv, t, req, NULL)
#define sme_init_request(priv)          _sme_init_request(priv, NULL)
#define sme_deinit_request(priv)        _sme_deinit_request(priv, NULL)
#endif
typedef CsrUint8 CsrWifiWextChanneloffset;
#define CSR_WIFI_WEXT_AP_CHANNEL_OFFSET_ABOVE ((CsrWifiWextChanneloffset) 0x0)
#define CSR_WIFI_WEXT_AP_CHANNEL_OFFSET_BELOW ((CsrWifiWextChanneloffset) 0x1)
#define CSR_WIFI_WEXT_AP_CHANNEL_OFFSET_NA ((CsrWifiWextChanneloffset) 0x2)

typedef CsrUint8 CsrWifiWextApChannelWidth;
#define CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_20     ((CsrWifiWextApChannelWidth) 0x00)
#define CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40     ((CsrWifiWextApChannelWidth) 0x01)
#define CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_AUTO   ((CsrWifiWextApChannelWidth) 0x02)

/* scan result list node structure and list head*/
typedef struct scan_results_list
{
    struct list_head  q;
    void             *buffer;
    CsrUint32         buffer_length;
    pid_t             pid;
    CsrUint64         timestamp;
}scan_results_list_t;
static LIST_HEAD(scan_results_list_head);

#ifdef CSR_SUPPORT_WEXT
CsrUint16 uf_del_expired_scan_results_from_list(void)
{
    CsrUint16 count = 0;
    scan_results_list_t *node = NULL;
    struct list_head *curr = NULL, *next = NULL;
    CsrUint64 current_time = get_seconds();
    CsrUint64 time_diff = 0;

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                        "unifi: uf_del_expired_scan_results_from_list: Expired scan results from scan list will be deleted."));
    if(list_empty(&scan_results_list_head))
    {
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                            "unifi0: uf_del_expired_scan_results_from_list: no results are found."));
        return count;
    }
    list_for_each_safe(curr, next, &scan_results_list_head)
    {
        node = list_entry(curr, scan_results_list_t, q);
        time_diff = (current_time - node->timestamp);
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                            "unifi: uf_del_expired_scan_results_from_list: node: %x current time: %lu timestamp: %lu time_diff: %lu\n",
                            node, current_time, node->timestamp, time_diff));
        if(time_diff >= UNIFI_SME_SYS_SCAN_RESULT_VALIDITY)
        {
            CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "unifi0: uf_del_expired_scan_results_from_list: deleting node->q: %x node->timestamp: %lu node->pid: %d\n",
                        node->q, node->timestamp, node->pid));
            list_del(&node->q);
            CsrPmemFree(node->buffer);
            CsrPmemFree(node);
            node=NULL;
            count++;
        }
    }
    return count;
}

static void add_scan_result(char *scan_results, CsrUint16 result_length)
{
    scan_results_list_t *node = CsrPmemAlloc(sizeof(scan_results_list_t));
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                        "unifi0: add_scan_result: scan_results_list_head %x\n",
                        scan_results_list_head));
    if(!scan_results || !result_length || !node)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                               "unifi0: add_scan_result: Error!!! scan_results: %x result_length: %x node: %x\n",
                               scan_results, result_length, node));
        return;
    }
    node->buffer        = CsrMemDup((const void *)scan_results, (CsrSize)result_length);
    node->buffer_length = result_length;
    node->timestamp     = get_seconds();    /* update with current time in seconds*/
    node->pid           = current->pid;
    /*Add into the list */
    INIT_LIST_HEAD(&node->q);
    list_add_tail(&node->q, &scan_results_list_head);
}

static void del_scan_result(void)
{
    scan_results_list_t *node = NULL;
    struct list_head *curr = NULL, *next = NULL;
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                        "unifi0: del_scan_result: deleting scan result from scan list."));
    if(list_empty(&scan_results_list_head))
    {
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                            "unifi0: del_scan_result: scan result list is empty."));
        return;
    }
    list_for_each_safe(curr, next, &scan_results_list_head)
    {
        node = list_entry(curr, scan_results_list_t, q);
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "unifi0: del_scan_result: node: %x node->pid: %x current->pid: %x\n",
                        node, node->pid, current->pid));
        if(node->pid == current->pid)
        {
            CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                                "unifi0: del_scan_result: deleting node->timestamp: %lu node->pid: %d\n",
                                node->timestamp, node->pid));
            list_del(&node->q);
            CsrPmemFree(node->buffer);
            CsrPmemFree(node);
            node=NULL;
            break;
        }
    }
}

static CsrBool get_scan_result(char *scan_results, CsrUint32 *result_length, long scan_results_length)
{
    CsrBool result = FALSE;
    scan_results_list_t *node = NULL;
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                        "unifi0: get_scan_result: getting scan result from scan list.\n",
                        node));
    if(!list_empty(&scan_results_list_head))
    {
        list_for_each_entry(node, &scan_results_list_head, q)
        {
            if(node->pid == current->pid)
            {
                result = TRUE;
                *result_length = node->buffer_length;
                if(*result_length > scan_results_length)
                {
                    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                                       "unifi0: get_scan_result: buffer %d is too low, expected %d\n",
                                        scan_results_length, *result_length));
                }
                else
                {
                    CsrMemCpy(scan_results, node->buffer, *result_length);
                    break;
                }
            }
        }
    }
    return result;
}
#endif

static int _sme_init_request(os_linux_priv_t *priv, const char *func)
{
    if (priv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi : sme_init_request: Invalid priv"));
        return -EIO;
    }
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG5, "unifi%d: sme_init_request: wait sem", priv->instance));

    /* Grab the SME semaphore until the reply comes, or timeout */
    if (down_interruptible(&priv->sme_sem))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_init_request: Failed to get SME semaphore", priv->instance));
        return -EIO;
    }
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG5, "unifi%d: sme_init_request: got sem: pending", priv->instance));

    priv->sme_reply.request_status = SME_REQUEST_PENDING;
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "unifi%d: sme_init_request: pending %s (s:%d)\n",
                        priv ? priv->instance : 0,
                        (func ? func : ""), priv->sme_reply.request_status));

    return 0;
} /* _sme_init_request() */

#ifdef CSR_SUPPORT_WEXT
/*
 * Prepares for caller to make another request, without releasing the SME semaphore
*/
static int sme_reinit_request(os_linux_priv_t *priv)
{
    if (priv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi : sme_reinit_request: Invalid priv"));
        return -EIO;
    }
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6, "unifi%d: sme_reinit_request", priv->instance));

    priv->sme_reply.request_status = SME_REQUEST_PENDING;
    return 0;
}

#endif

int uf_sme_complete_request(os_linux_priv_t *priv, CsrResult reply_status, const char *func)
{
    if (priv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_complete_request: Invalid priv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    if (priv->sme_reply.request_status != SME_REQUEST_PENDING)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: sme_complete_request: request not pending %s (s:%d)\n",
                               priv ? priv->instance : 0,
                               (func ? func : ""), priv->sme_reply.request_status));
        return -EINVAL;
    }
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG5,
                        "sme_complete_request: completed %s (s:%d)\n",
                        (func ? func : ""), priv->sme_reply.request_status));

    priv->sme_reply.reply_status = reply_status;
    priv->sme_reply.request_status = SME_REQUEST_RECEIVED;

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "unifi%d: uf_sme_complete_request: wakeup %s\n",
                        priv ? priv->instance : 0, (func ? func : "")));

    RESET_REQ_TYPE(priv->sme_reply.request_type);
    wake_up_interruptible(&priv->sme_request_wq);

    return 0;
} /* uf_sme_complete_request() */

void uf_sme_cancel_request(os_linux_priv_t *priv, CsrResult reply_status)
{
    /* Check for a blocking SME request in progress, and cancel the wait.
     * This should be used when the character device is closed.
     */

    if (priv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: sme_deinit_request: Invalid priv\n",
                               priv ? priv->instance : 0));
        return;
    }

    /* If no request is pending, nothing to wake up */
    if (priv->sme_reply.request_status != SME_REQUEST_PENDING)
    {
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                            "sme_cancel_request: no request was pending (s:%d)\n",
                            priv->sme_reply.request_status));
        /* Nothing to do */
        return;
    }
    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "sme_cancel_request: request cancelled (s:%d)\n",
                        priv->sme_reply.request_status));

    /* Wake up the wait with an error status */
    priv->sme_reply.reply_status = reply_status; /* unimportant since the CANCELLED state will fail the ioctl */
    priv->sme_reply.request_status = SME_REQUEST_CANCELLED;

    RESET_REQ_TYPE(priv->sme_reply.request_type);
    wake_up_interruptible(&priv->sme_request_wq);
}

static int _sme_wait_for_reply(os_linux_priv_t *priv,
                               unsigned long timeout, CsrUint32 req_type, const char *func)
{
    long r;

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "unifi%d: sme_wait_for_reply: sleep %s\n",
                        priv ? priv->instance : 0, (func ? func : "")));

    r = wait_event_interruptible_timeout(priv->sme_request_wq,
                                         (priv->sme_reply.request_status != SME_REQUEST_PENDING),
                                         msecs_to_jiffies(timeout));
    RESET_REQ_TYPE(priv->sme_reply.request_type);

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "unifi%d: sme_wait_for_reply: awake %s\n",
                        priv ? priv->instance : 0, (func ? func : "")));

    if (r == -ERESTARTSYS)
    {
        /* The thread was killed */
        return r;
    }
    if (priv->sme_reply.request_status == SME_REQUEST_CANCELLED)
    {
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                            "Cancelled waiting for SME to reply (%s s:%d, t:%d, r:%d)\n",
                            (func ? func : ""), priv->sme_reply.request_status, timeout, r));
        return -EIO; /* fail the ioctl */
    }
    if ((r == 0) && (priv->sme_reply.request_status != SME_REQUEST_RECEIVED))
    {
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,
                           CSR_WIFI_HIP_LOG_DEF, "unifi%d: Timeout waiting for SME to reply (%s s:%d, t:%d)\n",
                           priv ? priv->instance : 0,
                           (func ? func : ""), priv->sme_reply.request_status, timeout));
        priv->sme_reply.request_status = SME_REQUEST_TIMEDOUT;
        return -ETIMEDOUT;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                        "sme_wait_for_reply: %s received (%d)\n",
                        func ? func : "", r));

    return r < 0 ? r : 0;
} /* _sme_wait_for_reply() */

static void _sme_deinit_request(os_linux_priv_t *priv, const char *func)
{
    if (priv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: sme_deinit_request: Invalid priv\n",
                               priv ? priv->instance : 0));
        return;
    }

    priv->sme_reply.request_status = SME_REQUEST_EMPTY;
    /* Release the SME semaphore that was downed in sme_init_request() */
    up(&priv->sme_sem);
} /* _sme_deinit_request() */

#ifdef CSR_SUPPORT_WEXT
int sme_mgt_wifi_on(os_linux_priv_t *priv, CsrBool set_netdevice_ma)
{
    CsrWifiMacAddress sta_mac_address = {{0, 0, 0, 0, 0, 0}};
#ifdef CSR_SUPPORT_WEXT_AP
    int r;
    CsrResult res;
#endif

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_wifi_on: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }
    if(set_netdevice_ma && priv->netdev[0])
    {
        memcpy(sta_mac_address.a, priv->netdev[0]->dev_addr, ETH_ALEN);
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                            "unifi%d: sme_mgt_wifi_on: Setting mac address: %x:%x:%x:%x:%x:%x\n",
                            priv ? priv->instance : 0, sta_mac_address.a[0], sta_mac_address.a[1], sta_mac_address.a[2],
                            sta_mac_address.a[3], sta_mac_address.a[4], sta_mac_address.a[5]));
    }

    /* Start the SME */
#ifdef CSR_SUPPORT_WEXT_AP
    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type,SME_MGT_WIFI_ON_REQ);
#endif
    CsrWifiSmeWifiOnReqSend(0, sta_mac_address, 0, NULL);
#ifdef CSR_SUPPORT_WEXT_AP
    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_LONG_TIMEOUT, SME_MGT_WIFI_ON_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_wifi_on: unifi_mgt_wifi_on_req <-- (r=%d, status=%d)\n",
                        priv ? priv->instance : 0, r, res));
    return convert_sme_error(res);
#else
    return 0;
#endif
} /* sme_mgt_wifi_on() */

int sme_mgt_wifi_off(os_linux_priv_t *priv)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_wifi_off: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type,SME_MGT_WIFI_OFF_REQ);
    /* Stop the SME */
    CsrWifiSmeWifiOffReqSend(0);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_LONG_TIMEOUT, SME_MGT_WIFI_OFF_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_wifi_off: unifi_mgt_wifi_off_req <-- (r=%d, status=%d)\n",
                        priv ? priv->instance : 0, r, res));
    return convert_sme_error(res);
} /* sme_mgt_wifi_off */

int sme_mgt_key(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiSmeKey *sme_key,
                CsrWifiSmeListAction action)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_key: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type,SME_MGT_KEY_REQ);
    CsrWifiSmeKeyReqSend(0, InterfaceTag, action, *sme_key);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_KEY_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    return convert_sme_error(res);
}

int sme_mgt_scan_full(os_linux_priv_t *priv,
                      CsrWifiSsid     *specific_ssid,
                      int              num_channels,
                      unsigned char   *channel_list)
{
    CsrWifiMacAddress bcastAddress = {{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}};
    CsrBool is_active = (num_channels > 0) ? TRUE : FALSE;
    CsrUint16 *channelInfoList;
    CsrUint16 i;
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_scan_full: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,  "unifi%d: sme_mgt_scan_full: -->\n"
                           , priv ? priv->instance : 0));

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }

    /* If a channel list is provided, do an active scan */
    if (is_active)
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                              "unifi%d: channel list - num_channels: %d, active scan\n",
                              priv ? priv->instance : 0,
                              num_channels));
    }

    channelInfoList = (CsrUint16 *) CsrPmemAlloc(num_channels * sizeof(CsrUint16));
    for (i = 0; i < num_channels; i++)
    {
        /* Convert Channel Number to ChannelInfo */
        channelInfoList[i] = channel_list[i];
    }
    CsrPmemFree(channel_list);
    SET_REQ_TYPE(priv->sme_reply.request_type,SME_MGT_SCAN_FULL_REQ);
    CsrWifiSmeScanFullReqSend(0,
                              specific_ssid->length ? 1 : 0, /* 0 or 1 SSIDS */
                              specific_ssid,
                              bcastAddress,
                              TRUE,
                              CSR_WIFI_SME_BSS_TYPE_ANY_BSS,
                              (CsrUint16) num_channels, channelInfoList,
                              priv->scanInformationElementsLength, priv->scanInformationElements);

    /* check if any of saved scan result in scan list is expired */
    r = uf_del_expired_scan_results_from_list();
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                       "unifi%d: %d scan results are deleted from the scan results list\n",
                       priv ? priv->instance : 0, r));

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_LONG_TIMEOUT, SME_MGT_SCAN_FULL_REQ );

    res = priv->sme_reply.reply_status;
    if((CSR_RESULT_SUCCESS != res) || (r < 0))
    {
        sme_deinit_request(priv);
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_scan_full: <-- (status=%d)\n",
                        priv ? priv->instance : 0, res));
    if (res == CSR_WIFI_RESULT_UNAVAILABLE)
    {
        return 0; /* initial scan already underway */
    }
    else
    {
        return convert_sme_error(res);
    }
}

int sme_mgt_scan_results_get_async(os_linux_priv_t        *priv,
                                   struct iw_request_info *info,
                                   char                   *scan_results,
                                   long                    scan_results_len,
                                   CsrBool                 is_scan_done)
{
    CsrUint16 scan_result_list_count = 0;
    CsrUint32 length = 0;
    CsrWifiSmeScanResult *scan_result_list = NULL;
    CsrWifiSmeScanResult *scan_result = NULL;
    int r = 0, i = 0;
    char *current_ev = scan_results;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_scan_results_get_async: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    /* Get scan results will be invoked as part of scan full request. hence we don't want to lock semaphore,
       since it is already locked by scan_full_request */
    if(FALSE == is_scan_done)
    {
        r = sme_init_request(priv);
        if (r)
        {
            return -EIO;
        }
        /* check if any of saved scan result in scan list is expired */
        r = uf_del_expired_scan_results_from_list();
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG6,
                           "unifi%d: %d scan results are deleted from the scan results list\n",
                           priv ? priv->instance : 0, r));
        /* check if scan results are already buffered for the same process */
        if(TRUE == get_scan_result(scan_results, &length, scan_results_len))
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2,
                               "unifi%d: scan_results: Scan translated to %d bytes\n",
                               priv ? priv->instance : 0,
                               scan_results_len));
            if(length > scan_results_len)
            {
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                                   "unifi%d: scan_results: Buffer size is less, expected %d bytes, received %d bytes\n",
                                   priv ? priv->instance : 0,
                                   length, scan_results_len));
                sme_deinit_request(priv);
                return -E2BIG;
            }
            else
            {
                del_scan_result();
            }
            sme_deinit_request(priv);
            return length;
        }
    }
    else
    {
        sme_reinit_request(priv);
    }
    SET_REQ_TYPE(priv->sme_reply.request_type,SME_MGT_SCAN_RESULTS_GET_ASYNC_REQ);
    CsrWifiSmeScanResultsGetReqSend(0);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_LONG_TIMEOUT, SME_MGT_SCAN_RESULTS_GET_ASYNC_REQ);

    if (r)
    {
        sme_deinit_request(priv);
        return r;
    }

    scan_result_list_count = priv->sme_reply.reply_scan_results_count;
    scan_result_list = priv->sme_reply.reply_scan_results;
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2,
                       "unifi%d: scan_results: Scan returned %d, numElements=%d\n",
                       priv ? priv->instance : 0,
                       r, scan_result_list_count));

    /* OK, now we have the scan results */
    for (i = 0; i < scan_result_list_count; ++i)
    {
        scan_result = &scan_result_list[i];
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2,
                       "unifi%d: scan_results: %.*s\n",
                       priv ? priv->instance : 0,
                       scan_result->ssid.length, scan_result->ssid.ssid));
        r = unifi_translate_scan(priv->netdev[0], info,
                                 current_ev,
                                 scan_results + scan_results_len,
                                 scan_result, i + 1);
        if (r < 0)
        {
            if(is_scan_done && (r == -E2BIG))
            {
                /* If supplied buffer is less then scan data, double the buffer size and restart parsing */
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2,
                                   "unifi%d: scan_results: buffer size %d is too small i %d\n",
                                   priv ? priv->instance : 0,
                                   scan_results_len, i));
                scan_results_len *= 2;
                i = -1;
                CsrPmemFree(scan_results);
                scan_results = CsrPmemAlloc(scan_results_len);
                current_ev = scan_results;
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2,
                                   "unifi%d: scan_results: new buffer size %d\n",
                                   priv ? priv->instance : 0,
                                   scan_results_len));
                continue;
            }
            else
            {
                if (priv->sme_reply.reply_scan_results != NULL)
                {
                CsrPmemFree(scan_result_list);
                priv->sme_reply.reply_scan_results_count = 0;
                priv->sme_reply.reply_scan_results = NULL;
                }
                sme_deinit_request(priv);
                return r;
            }
        }
        current_ev += r;
    }
    if(is_scan_done)
    {
        /* Add the scan result in scan list */
        add_scan_result(scan_results, (current_ev - scan_results));
        /* Free the memory which was allocated in siwscan function in sme_wext.c*/
        CsrPmemFree(scan_results);
    }
    /*
     * Free the scan results allocated in unifi_mgt_scan_results_get_cfm()
     * and invalidate the reply_scan_results to avoid re-using
     * the freed pointers.
     */
    if (priv->sme_reply.reply_scan_results != NULL)
    {
    CsrPmemFree(scan_result_list);
    priv->sme_reply.reply_scan_results_count = 0;
    priv->sme_reply.reply_scan_results = NULL;
    }
    sme_deinit_request(priv);

    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2,
                       "unifi%d: scan_results: Scan translated to %d bytes\n",
                       priv ? priv->instance : 0,
                       current_ev - scan_results));
    return current_ev - scan_results;
}

int sme_mgt_connect(os_linux_priv_t *priv, CsrUint16 InterfaceTag)
{
    int disconnect_r;
    int connect_r = 0; /* initialisation is unnecessary, but avoids incorrect gcc complaints */
    CsrResult disconnect_res;
    CsrResult connect_res = 0;  /* initialisation is unnecessary, but avoids incorrect gcc complaints */

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_connect: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: sme_mgt_connect: %.*s\n",
                          priv ? priv->instance : 0,
                          priv->connection_config.ssid.length,
                          priv->connection_config.ssid.ssid));

    if (sme_init_request(priv))
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type, SME_MGT_DISCONNECT_REQ);
    CsrWifiSmeDisconnectReqSend(0, InterfaceTag);

    disconnect_r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_DISCONNECT_REQ);

    disconnect_res = priv->sme_reply.reply_status; /* If it subsequently connects ok, we do not care about this status */
    if (CSR_RESULT_SUCCESS == disconnect_r)
    {
        sme_reinit_request(priv);
        SET_REQ_TYPE(priv->sme_reply.request_type, SME_MGT_CONNECT_REQ);
        CsrWifiSmeConnectReqSend(0, InterfaceTag, priv->connection_config);
        
        connect_r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_CONNECT_REQ);

        connect_res = priv->sme_reply.reply_status;
    }
    sme_deinit_request(priv);

    if (CSR_RESULT_SUCCESS != disconnect_r)
    {
        CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_connect: timeout with CsrWifiSmeDisconnectReq", priv->instance));
        return disconnect_r;
    }

    if (CSR_RESULT_SUCCESS != connect_r)
    {
        CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_connect: timeout with CsrWifiSmeConnectReq", priv->instance));
        return connect_r;
    }

    /* Don't report disconnect status unless connect has failed */
    if (CSR_RESULT_SUCCESS != connect_res)
    {
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG1, "unifi%d: sme_mgt_connect: CsrWifiSmeDisconnectCfm had status %d", priv->instance, disconnect_res));
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG1, "unifi%d: sme_mgt_connect: CsrWifiSmeConnectCfm had SME status %d", priv->instance, connect_res));
    }
    return CSR_RESULT_SUCCESS;
}

int sme_mgt_disconnect(os_linux_priv_t *priv, CsrUint16 InterfaceTag)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_disconnect: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type, SME_MGT_DISCONNECT_REQ);
    CsrWifiSmeDisconnectReqSend(0, InterfaceTag);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_DISCONNECT_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_disconnect: <-- (status=%d)\n",
                        priv ? priv->instance : 0, res));
    return convert_sme_error(res);
}

int sme_mgt_pmkid(os_linux_priv_t     *priv,
                  CsrUint16            InterfaceTag,
                  CsrWifiSmeListAction action,
                  CsrWifiSmePmkidList *pmkid_list)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_pmkid: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type, SME_MGT_PMKID_REQ);
    CsrWifiSmePmkidReqSend(0, InterfaceTag, action,
                           pmkid_list->pmkidsCount, pmkid_list->pmkids);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_PMKID_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_pmkid: <-- (status=%d)\n",
                        priv ? priv->instance : 0,  res));
    return convert_sme_error(res);
}

#endif /* CSR_SUPPORT_WEXT */

int sme_mgt_mib_set(os_linux_priv_t *priv, CsrUint16 interface_tag, CsrWifiDataBlock *mibData)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_set: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type, SME_MGT_MIB_SET_REQ);
    CsrWifiSmeSetReqSend(0, interface_tag, FALSE, mibData->dataLength, mibData->data);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_MIB_SET_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_mib_set: CsrWifiSmeSetReq <-- (r=%d status=%d)\n",
                        priv ? priv->instance : 0, r, res));
    return convert_sme_error(res);
}

int sme_mgt_mib_get(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiDataBlock *mibData)
{
    int r;
    CsrResult res;
    int j,ret;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_sme_config_set: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }

    memset ((CsrUint16 *)&priv->sme_reply.mibid[0], 0, MAX_NUM_PSID);
    ret = CsrWifiPsidFind(mibData->data, mibData->dataLength, &priv->sme_reply.mibid[0]);
    if( ret <= 0){
        CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi: %s: No Mib found..or More No of Mib(s) Present\n", __func__));
        sme_deinit_request(priv);
        return -EIO;
    }
    else{
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG5, "unifi: %s: No of Mibs = %d, PSID(s) =\n", __func__, ret));
        for( j = 0 ; j < ret; j++){
            CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG5, " %x ", priv->sme_reply.mibid[j] ));
        }
    }

    SET_REQ_TYPE(priv->sme_reply.request_type, SME_MGT_MIB_GET_REQ);
    CsrWifiSmeGetReqSend(0, InterfaceTag, mibData->dataLength, mibData->data);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_MIB_GET_REQ);

    if (r)
    {
        memset ((CsrUint16 *)&priv->sme_reply.mibid[0], 0, MAX_NUM_PSID);
        sme_deinit_request(priv);
        return r;
    }

    res = priv->sme_reply.reply_status;
    *mibData = priv->sme_reply.mibData;
    priv->sme_reply.mibData.dataLength = 0;
    priv->sme_reply.mibData.data = NULL;
    memset ((CsrUint16 *)&priv->sme_reply.mibid[0], 0, MAX_NUM_PSID);
    sme_deinit_request(priv);

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_mib_get: CsrWifiSmeSmeStaConfigSetReq <-- (r=%d status=%d)\n",
                        priv ? priv->instance : 0, r, res));

    return convert_sme_error(res);
}

int sme_mgt_packet_filter_set(os_linux_priv_t *priv, CsrUint16 InterfaceTag)
{
#ifdef CSR_WIFI_DRIVER_PACKET_FILTERS_UNSAFE
    netInterface_priv_t *interfacePriv = priv->interfacePriv[InterfaceTag];
    CsrWifiIp4Address ipAddress = {{0xFF, 0xFF, 0xFF, 0xFF}};
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 ieLength;
    CsrUint8 *ie;
    CsrUint32 size = 0;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_packet_filter_set: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }
    if (interfacePriv->packet_filters.arp_filter)
    {
        memcpy(ipAddress.a, &interfacePriv->sta_ip_address, sizeof(ipAddress.a));
    }

    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG5,
                           "unifi%d: sme_mgt_packet_filter_set: IP address %d.%d.%d.%d\n",
                           priv ? priv->instance : 0,
                           ipAddress.a[0], ipAddress.a[1],
                           ipAddress.a[2], ipAddress.a[3]));

    /* Set the filter address */
    (void) CsrWifiMibEncodeOctet(&mibData, CSR_WIFI_SME_PSID_IPV4_ADDRESS, sizeof(ipAddress.a), ipAddress.a, 0);


    /* create the filter */
    ieLength = sizeof(CsrWifiSmePacketFilterMode) + interfacePriv->packet_filters.tclas_ies_length;
    ie = CsrPmemAlloc(ieLength);

    /* add the mode */
    ie[size++] = interfacePriv->packet_filters.filter_mode;

    /* add the filters */
    CsrMemCpy(&ie[size], interfacePriv->packet_filters.tclas_ies, interfacePriv->packet_filters.tclas_ies_length);
    if (interfacePriv->packet_filters.packet_filter_type == UNIFI_CFG_FILTER_TYPE_ACTIVE_HOST)
    {
        (void) CsrWifiMibEncodeOctet(&mibData, CSR_WIFI_SME_PSID_PACKET_FILTERS_ACTIVE_HOST, ieLength, ie, 0);
    }
    else
    {
        (void) CsrWifiMibEncodeOctet(&mibData, CSR_WIFI_SME_PSID_PACKET_FILTERS_SUSPENDED_HOST, ieLength, ie, 0);
    }

    CsrPmemFree(ie);

    CsrWifiSmeSetReqSend(0, InterfaceTag, FALSE, mibData.dataLength, mibData.data);

    /* The SME API is used here is a non-blocking fashion, so the mibData.data memory needs to be freed */
    if (mibData.data != NULL)
    {
        CsrPmemFree(mibData.data);
    }
#endif
    return 0;
}

int sme_mgt_tspec(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiSmeListAction action,
                  CsrUint32 tid, CsrWifiDataBlock *tspec, CsrWifiDataBlock *tclas)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_mgt_tspec: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    SET_REQ_TYPE(priv->sme_reply.request_type, SME_MGT_TSPEC_REQ);
    CsrWifiSmeTspecReqSend(0, InterfaceTag,
                           action, tid, TRUE, 0,
                           tspec->dataLength, tspec->data,
                           tclas->dataLength, tclas->data);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_MGT_TSPEC_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_mgt_tspec: <-- (status=%d)\n",
                        priv ? priv->instance : 0,  res));
    return convert_sme_error(res);
}

int sme_sys_suspend(os_linux_priv_t *priv)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_sys_suspend: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }

    /* Send fake cold suspend ind to SME, which will cause it to send a wifi off req */
    priv->init_progress_save = priv->init_progress; /* for restoring init_progress after fake resume */
    priv->expected_reply = SME_REPLY_SUSPEND;
    SET_REQ_TYPE(priv->sme_reply.request_type, SME_SYS_SUSPEND_REQ);
    CsrWifiRouterCtrlSuspendIndSend(priv->CSR_WIFI_SME_IFACEQUEUE, 0, FALSE, FALSE);
    r = sme_wait_for_reply(priv, UNIFI_SME_SYS_LONG_TIMEOUT, SME_SYS_SUSPEND_REQ);
    res = priv->sme_reply.reply_status;
    priv->expected_reply = SME_REPLY_NONE;
    sme_deinit_request(priv);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: sme_sys_suspend: SME did not reply\n",
                               priv->instance));
    }

    /* Consider UniFi to be uninitialised */
    priv->init_progress = UNIFI_INIT_NONE;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: sme_sys_suspend: <-- (r=%d status=%d)\n",
                          priv ? priv->instance : 0,  r, res));
    return convert_sme_error(res);
}

int sme_sys_resume(os_linux_priv_t *priv)
{
    int r;
    CsrResult status;
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG1, "unifi%d: sme_sys_resume", priv->instance));

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_sys_resume: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }
    priv->expected_reply = SME_REPLY_RESUME;
    SET_REQ_TYPE(priv->sme_reply.request_type, SME_SYS_RESUME_REQ);
    CsrWifiRouterCtrlResumeIndSend(priv->CSR_WIFI_SME_IFACEQUEUE, 0, FALSE);
    r = sme_wait_for_reply(priv, UNIFI_SME_SYS_LONG_TIMEOUT, SME_SYS_RESUME_REQ);

    priv->expected_reply = SME_REPLY_NONE;
    status = priv->sme_reply.reply_status; /* need to read this before releasing sema */
    sme_deinit_request(priv);

    if (r)
    {
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                           "unifi%d: resume: SME did not reply, return success anyway\n",
                           priv ? priv->instance : 0));
    }
    else if (status == CSR_RESULT_SUCCESS)
    {
        priv->init_progress = priv->init_progress_save;
    }
    return 0;
}

#ifdef CSR_SUPPORT_WEXT_AP
int sme_ap_stop(os_linux_priv_t *priv, CsrUint16 interface_tag)
{
    int r;
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_ap_stop: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }

    SET_REQ_TYPE(priv->sme_reply.request_type, SME_AP_STOP_REQ);
    CsrWifiNmeApStopReqSend(0, interface_tag);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_AP_STOP_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_ap_stop <-- (r=%d status=%d)\n",
                        priv ? priv->instance : 0, r, res));
    return convert_sme_error(res);
}

int sme_ap_start(os_linux_priv_t *priv, CsrUint16 interface_tag,
                 CsrWifiSmeApConfig_t *ap_config)
{
    int r;
    CsrWifiDataBlock buffer = {0, NULL};
    CsrResult res;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_ap_start: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }

    r = sme_init_request(priv);
    if (r)
    {
        return -EIO;
    }

    SET_REQ_TYPE(priv->sme_reply.request_type, SME_AP_START_REQ);
    CsrWifiNmeApStartReqSend(0, interface_tag, CSR_WIFI_AP_TYPE_LEGACY, FALSE,
                             ap_config->ssid, ap_config->credentials,
                             CSR_WIFI_AP_ACCESS_TYPE_NONE, 0, NULL,
                             buffer.dataLength, buffer.data);

    r = sme_wait_for_reply(priv, UNIFI_SME_MGT_SHORT_TIMEOUT, SME_AP_START_REQ);

    res = priv->sme_reply.reply_status;
    sme_deinit_request(priv);
    if (r)
    {
        return r;
    }

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                        "unifi%d: sme_ap_start <-- (r=%d status=%d)\n",
                        priv ? priv->instance : 0, r, res));
    return convert_sme_error(res);
}
static CsrBool ProcessAndUpdateBeaconingChannelInfo(CsrUint16 channel, CsrUint8 width, CsrWifiDataBlock * buffer)
{
	CsrBool  is40MHZConfigInvalid = FALSE;
	CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4, "ProcessAndUpdateBeaconingChannelInfo: channel %d, width %d", channel,width));
	
	if (channel == 36 || channel == 40 || channel == 44 || channel == 48) 
	{
		if (width == CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_20 || 
				width == CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_AUTO )
		{
			is40MHZConfigInvalid = TRUE;
			(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7300, 0);
		}
		else if (width == CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40)
		{
			if (channel == 36 || channel == 44)
			{
				(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7400, 0);
			}
			else if (channel == 40 || channel == 48)
			{
				(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7500, 0);
			}
			else
			{
				/* Invalid configuration. Fallback to 20 Mhz */
				is40MHZConfigInvalid = TRUE;
				width = CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_20;
				(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7300, 0);
			}
		}
	}
	else if (channel == 149 || channel == 153 || channel == 157 || channel == 161 || channel == 165)
	{
		if (width == CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_20 || 
				width == CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_AUTO )
		{
			(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7D00, 0);
		}
		else if (width == CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40)
		{
			if (channel == 149  || channel == 157)
			{
				(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7E00, 0);
			}
			else if (channel == 153 || channel == 161)
			{
				(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7F00, 0);
			}
			else
			{
				/* Invalid configuration. Fallback to 20 Mhz */
				is40MHZConfigInvalid = TRUE;
				width = CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_20;
				(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x7D00, 0);
			}
		}
	}
	else
	{
		is40MHZConfigInvalid = TRUE;
		(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channel | 0x5100, 0);
	}

	return is40MHZConfigInvalid;

}
static void CsrWifiAddApSupportedRates(CsrUint8 apMode, CsrWifiDataBlock *buffer)
{
	if ((apMode == CSR_WIFI_SME_AP_PHY_SUPPORT_A) || 
			((apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_A) && (apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_N)))
	{
		(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES_COUNT, 8, 0);
		(void) CsrWifiMibEncodeOctet(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES, 20, supported_a_rates, 0);
	}
	else if ((apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_N) && !(apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_B) &&
                  !(apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_G))
	{
		(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES_COUNT, 8, 0);
		(void) CsrWifiMibEncodeOctet(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES, 20, supported_a_rates, 0);
	}
	else if ((apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_B) && (apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_G))
	{
		(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES_COUNT, 12, 0);
		(void) CsrWifiMibEncodeOctet(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES, 20, supported_bg_rates, 0);
	}
	else if (apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_B)
	{
		(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES_COUNT, 4, 0);
		(void) CsrWifiMibEncodeOctet(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES, 20, supported_b_rates, 0);
	}
	else if (apMode & CSR_WIFI_SME_AP_PHY_SUPPORT_G)
	{
		(void) CsrWifiMibEncodeUint(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES_COUNT, 12, 0);
		(void) CsrWifiMibEncodeOctet(buffer, CSR_WIFI_SME_PSID_AP_SUPPORTED_RATES, 20, supported_g_rates, 0);
	}
}

int sme_ap_config(os_linux_priv_t        *priv,
                  CsrUint16               interface_tag,
                  CsrWifiWextApMacConfig *ap_mac_config,
                  CsrWifiWextApConfig    *group_security_config)
{
    int r;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data;
    CsrUint8 channelWidth;

    if (priv->smepriv == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: sme_ap_config: invalid smepriv\n", priv ? priv->instance : 0));
        return -EIO;
    }
   if(priv->ap_mac_config.channelWidth == 20)
   {
        channelWidth = CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_20;
   }
    else if (priv->ap_mac_config.channelWidth == 40)
        channelWidth = CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40;
    else
        channelWidth = CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_AUTO;

    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_AP_PHY_SUPPORTED_BITMAP, ap_mac_config->phySupportedBitmap, 0);
    (void) CsrWifiAddApSupportedRates(ap_mac_config->phySupportedBitmap, &mibData);
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_AP_BEACON_PERIOD_TU, ap_mac_config->beaconInterval, 0);
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_AP_DTIM_PERIOD, ap_mac_config->dtimPeriod, 0);

    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_AP_MAX_CONNECTIONS, priv->ap_config.max_connections, 0);

     if(ProcessAndUpdateBeaconingChannelInfo(priv->ap_config.channel, channelWidth, &mibData))
    {
        CsrUint8 htCapMask = 0;
        CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                           "unifi%d: sme_ap_config <--40mhz not set\n",priv?priv->instance:0));
        /*reset htcap supported channel width and shortGI for 20 Mhz*/
        htCapMask = (~(CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40 << 1) & ~(CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40 << 6));
        priv->ap_mac_config.apHtParams.htcap[0] &= htCapMask;
       CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                           "unifi%d: sme_ap_config <--40mhz not sethtcap:%d\n",priv?priv->instance:0, priv->ap_mac_config.apHtParams.htcap[0]));
        (void) CsrWifiMibEncodeOctet(&mibData, CSR_WIFI_SME_PSID_HT_CAPABILITIES, 7, priv->ap_mac_config.apHtParams.htcap, 0);
        
    }
    else
    {
        CsrUint8 htCapMask = 0;
        /*reset htcap supported channel width and shortGI for 40 Mhz*/
        htCapMask = ((CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40 << 1) | (CSR_WIFI_WEXT_AP_CHANNEL_WIDTH_40 << 6));
        priv->ap_mac_config.apHtParams.htcap[0] |= htCapMask;
       CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                           "unifi%d: sme_ap_config <--40mhz set htcap:%d\n",priv?priv->instance:0, priv->ap_mac_config.apHtParams.htcap[0]));
        (void) CsrWifiMibEncodeOctet(&mibData, CSR_WIFI_SME_PSID_HT_CAPABILITIES, 7, priv->ap_mac_config.apHtParams.htcap, 0);
    }
    if (ap_mac_config->ctsProtectionType <= CSR_WIFI_SME_CTS_PROTECTION_AUTOMATIC_NO_OLBC)
    {
        (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_AP_CTS_PROTECTION, ap_mac_config->ctsProtectionType, 0);
    }
    if (ap_mac_config->wmmEnabled < 2)
    {
        (void) CsrWifiMibEncodeBool(&mibData, CSR_WIFI_SME_PSID_WMM_ENABLED, ap_mac_config->wmmEnabled, 0);
    }
    if (priv->ap_mac_config.preamble < 2)
    {
        if (((priv->ap_mac_config.basicCap[0] >> 5) & 0x1) != priv->ap_mac_config.preamble)
        {
            priv->ap_mac_config.basicCap[0] ^= 1 << 5;
        }
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,
                           CSR_WIFI_HIP_LOG_DEF, "unifi%d: preamble(%d)basiccap:%x\n",
                           priv ? priv->instance : 0, priv->ap_mac_config.preamble, priv->ap_mac_config.basicCap[0]));
        (void) CsrWifiMibEncodeOctet(&mibData, CSR_WIFI_SME_PSID_BASIC_CAPABILITIES, 5, priv->ap_mac_config.basicCap, 0);
    }
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_NME_PSID_AP_GROUPKEY_TIMEOUT, group_security_config->apGroupkeyTimeout, 0);
    (void) CsrWifiMibEncodeBool(&mibData, CSR_WIFI_NME_PSID_AP_STRICT_GTK_REKEY, group_security_config->apStrictGtkRekey, 0);
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_NME_PSID_AP_GMK_TIMEOUT, group_security_config->apGmkTimeout, 0);
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_NME_PSID_RESPONSE_TIMEOUT, group_security_config->apResponseTimeout, 0);
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_NME_PSID_RETRANS_LIMIT, group_security_config->apRetransLimit, 0);

    if (ap_mac_config->wpsEnabled < 2)
    {
        (void) CsrWifiMibEncodeBool(&mibData, CSR_WIFI_SME_PSID_AP_WPS_ENABLE, ap_mac_config->wpsEnabled, 0);
    }

    data = mibData.data; /* need to free this later */
    r = sme_mgt_mib_set(priv, interface_tag, &mibData);
    CsrPmemFree(data);

    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                           "unifi%d: sme_ap_config <-- (r=%d status=%d)\n",
                           priv ? priv->instance : 0,
                           r, priv->sme_reply.reply_status));
    return r;
}
#endif

CsrResult CsrWifiPsidFind(CsrUint8  *buff, CsrSize bufferLength, CsrUint16 *psid)
{
    CsrSize length;
    int j = 0;
    if (bufferLength % 2 == 1)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4, "CsrWifiPsidFind(bufferLength:%d) bufferLength %% 2 != 0 (Invalid Psid data Detected)", (CsrUint32) bufferLength));
        return -1;
    }
    while (bufferLength >= 4){
        if( j == MAX_NUM_PSID ){
            return -1;
        }
        psid[j] = CSR_GET_UINT16_FROM_LITTLE_ENDIAN(buff);
        length = 4 + CSR_GET_UINT16_FROM_LITTLE_ENDIAN(&buff[2]);
        if (length % 2 == 1)
        {
            length++;
        }

        buff += length;
        bufferLength -= length;
        j++;
    }
    return j;
}
