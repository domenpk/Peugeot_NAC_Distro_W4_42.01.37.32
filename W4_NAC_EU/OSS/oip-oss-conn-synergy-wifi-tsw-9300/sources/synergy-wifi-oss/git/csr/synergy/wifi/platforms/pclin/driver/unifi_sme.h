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

#ifndef __LINUX_UNIFI_SME_H__
#define __LINUX_UNIFI_SME_H__ 1

#include "csr_synergy.h"

#include <linux/kernel.h>

#ifdef CSR_SME_USERSPACE
#include "sme_csr/sme_userspace.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum sme_reply_type
{
    SME_REPLY_NONE,
    SME_REPLY_SUSPEND,
    SME_REPLY_RESUME
};

enum sme_request_status
{
    SME_REQUEST_EMPTY,
    SME_REQUEST_PENDING,
    SME_REQUEST_RECEIVED,
    SME_REQUEST_TIMEDOUT,
    SME_REQUEST_CANCELLED,
};

#define MAX_NUM_PSID           32

/* Structure to hold a UDI logged signal */
typedef struct
{
    /* The current status of the request */
    enum sme_request_status request_status;

    /* The status the SME has passed to us */
    CsrResult reply_status;

    /* SME's reply to a get request */
    CsrWifiDataBlock mibData;

    /* SME's reply to a scan request */
    CsrUint16             reply_scan_results_count;
    CsrWifiSmeScanResult *reply_scan_results;
    CsrUint16             mibid[MAX_NUM_PSID];
    CsrUint32             request_type;
} sme_reply_t;

#define SET_REQ_TYPE(x,p)    (x = p)
#define RESET_REQ_TYPE(x)    (x = 0)
#define CHECK_REQ_TYPE(x,p)  (x == p)

enum sme_mgt_req
{
    SME_MGT_WIFI_ON_REQ = 1,
    SME_MGT_WIFI_OFF_REQ,
    SME_MGT_KEY_REQ,
    SME_MGT_SCAN_FULL_REQ,
    SME_MGT_SCAN_RESULTS_GET_ASYNC_REQ,
    SME_MGT_CONNECT_REQ,
    SME_MGT_DISCONNECT_REQ,
    SME_MGT_PMKID_REQ,
    SME_MGT_MIB_SET_REQ,
    SME_MGT_MIB_GET_REQ,
    SME_MGT_TSPEC_REQ,
    SME_SYS_SUSPEND_REQ,
    SME_SYS_RESUME_REQ,
    SME_AP_STOP_REQ,
    SME_AP_START_REQ,
    SME_MCAST_ADDR_REQ,
    SME_FLIGHT_MODE_REQ,
    SME_CLOAKED_SSID_SET_REQ,
    SME_AP_CONFIG_SET_REQ,
    SME_DEFAULT_REQ
};

typedef struct
{
    CsrUint16                  appHandle;
    CsrWifiRouterEncapsulation encapsulation;
    CsrUint16                  protocol;
    CsrUint8                   oui[3];
    CsrUint8                   in_use;
} sme_ma_packet_ind_filter_t;


CsrWifiRouterCtrlPortAction uf_sme_port_state(os_linux_priv_t *priv,
                                              unsigned char   *address,
                                              int              queue,
                                              CsrUint16        interfaceTag);

/* The workqueue task to the set the multicast addresses list */
void uf_multicast_list_wq(struct work_struct *work);

/* The workqueue task to execute the TA module */
void uf_ta_wq(struct work_struct *work);


/*
 * SME blocking helper functions
 */
#if defined(UNIFI_DEBUG) && defined(CSR_LOG_ENABLE)
# define sme_complete_request(priv, status)   uf_sme_complete_request(priv, status, __func__)
#else
# define sme_complete_request(priv, status)   uf_sme_complete_request(priv, status, NULL)
#endif

void uf_sme_cancel_request(os_linux_priv_t *priv, CsrResult reply_status);
int uf_sme_complete_request(os_linux_priv_t *priv, CsrResult reply_status, const char *func);


/*
 * Blocking functions using the SME SYS API.
 */
int sme_sys_suspend(os_linux_priv_t *priv);
int sme_sys_resume(os_linux_priv_t *priv);


/*
 * Traffic Analysis workqueue jobs
 */
void uf_ta_ind_wq(struct work_struct *work);
void uf_ta_sample_ind_wq(struct work_struct *work);

/*
 * SME config workqueue job
 */
void uf_sme_config_wq(struct work_struct *work);

/*
 * To send M4 read to send IND
 */
void uf_send_m4_ready_wq(struct work_struct *work);

int sme_mgt_mib_set(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiDataBlock *mibData);
int sme_mgt_mib_get(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiDataBlock *mibData);
int sme_mgt_packet_filter_set(os_linux_priv_t *priv, CsrUint16 InterfaceTag);
int sme_mgt_tspec(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiSmeListAction action,
                  CsrUint32 tid, CsrWifiDataBlock *tspec, CsrWifiDataBlock *tclas);
CsrResult CsrWifiPsidFind(CsrUint8  *buff, CsrSize bufferLength, CsrUint16 *psid);

#ifdef CSR_SUPPORT_WEXT
/*
 * Blocking functions using the SME MGT API.
 */
int sme_mgt_wifi_on(os_linux_priv_t *priv, CsrBool set_netdevice_ma);
int sme_mgt_wifi_off(os_linux_priv_t *priv);

int sme_mgt_scan_full(os_linux_priv_t *priv, CsrWifiSsid *specific_ssid,
                      int num_channels, unsigned char *channel_list);
int sme_mgt_scan_results_get_async(os_linux_priv_t        *priv,
                                   struct iw_request_info *info,
                                   char                   *scan_results,
                                   long                    scan_results_len,
                                   CsrBool                 is_scan_done);
int sme_mgt_disconnect(os_linux_priv_t *priv, CsrUint16 InterfaceTag);
int sme_mgt_connect(os_linux_priv_t *priv, CsrUint16 InterfaceTag);
int sme_mgt_key(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiSmeKey *sme_key,
                CsrWifiSmeListAction action);
int sme_mgt_pmkid(os_linux_priv_t *priv, CsrUint16 InterfaceTag, CsrWifiSmeListAction action,
                  CsrWifiSmePmkidList *pmkid_list);
#ifdef CSR_SUPPORT_WEXT_AP
int sme_ap_start(os_linux_priv_t *priv, CsrUint16 interface_tag, CsrWifiSmeApConfig_t *ap_config);
int sme_ap_stop(os_linux_priv_t *priv, CsrUint16 interface_tag);
int sme_ap_config(os_linux_priv_t *priv, CsrUint16 interface_tag, CsrWifiWextApMacConfig *ap_mac_config, CsrWifiWextApConfig *group_security_config);
#endif
int unifi_translate_scan(struct net_device *dev,
                         struct iw_request_info *info,
                         char *current_ev, char *end_buf,
                         CsrWifiSmeScanResult *scan_data,
                         int scan_index);

#endif /* CSR_SUPPORT_WEXT */

int unifi_cfg_power(os_linux_priv_t *priv, unsigned char *arg);
int unifi_cfg_power_save(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);
int unifi_cfg_power_supply(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);
int unifi_cfg_packet_filters(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);
int unifi_cfg_wmm_qos_info(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);
int unifi_cfg_wmm_addts(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);
int unifi_cfg_wmm_delts(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);
int unifi_cfg_get_info(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);
int unifi_cfg_strict_draft_n(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *arg);

#ifdef CSR_SUPPORT_WEXT_AP
int unifi_cfg_set_ap_config(os_linux_priv_t *priv, unsigned char *arg);
#endif


int convert_sme_error(CsrResult error);


#ifdef __cplusplus
}
#endif
#endif /* __LINUX_UNIFI_SME_H__ */
