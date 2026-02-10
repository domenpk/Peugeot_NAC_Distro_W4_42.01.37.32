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

#ifndef __LINUX_UNIFI_WEXT_H__
#define __LINUX_UNIFI_WEXT_H__ 1

#include "csr_synergy.h"

#include <linux/kernel.h>
#include <net/iw_handler.h>
#include "csr_wifi_sme_prim.h"

#ifdef CSR_WIFI_AP_ENABLE
#include "csr_wifi_sme_ap_prim.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 *      wext.c
 */
/* A few details needed for WEP (Wireless Equivalent Privacy) */
#define UNIFI_MAX_KEY_SIZE      16
#define NUM_WEPKEYS              4
#define SMALL_KEY_SIZE           5
#define LARGE_KEY_SIZE          13
typedef struct wep_key_t
{
    int           len;
    unsigned char key[UNIFI_MAX_KEY_SIZE];  /* 40-bit and 104-bit keys */
} wep_key_t;

#ifdef CSR_SUPPORT_WEXT_AP
typedef struct
{
    CsrUint8 rxStbc;
    CsrBool  rifsModeAllowed;
    CsrUint8 htcap[8];
} CsrWifiWextHtParams;

typedef struct
{
    CsrUint8               phySupportedBitmap;
    CsrUint16              beaconInterval;
    CsrUint8               dtimPeriod;
    CsrWifiSmePreambleType preamble;
    CsrBool                shortSlotTimeEnabled;
    CsrUint8               apMaxConnections;
    CsrUint16              maxListenInterval;
    CsrUint8               ctsProtectionType;
    CsrBool                wmmEnabled;
    CsrWifiSmeApAccessType accessType;
    CsrUint8               macAddressListCount;
    CsrWifiMacAddress     *macAddressList;
    CsrBool                wpsEnabled;
    CsrWifiWextHtParams    apHtParams;
    CsrUint8 channelWidth;
    CsrUint8 channelOffset[6];
    CsrUint8 basicCap[5];
} CsrWifiWextApMacConfig;

typedef struct
{
    CsrUint16 apGroupkeyTimeout;
    CsrBool   apStrictGtkRekey;
    CsrUint16 apGmkTimeout;
    CsrUint16 apResponseTimeout;
    CsrUint8  apRetransLimit;
} CsrWifiWextApConfig;


typedef CsrUint8 CsrWifiWextApAuthSupportMask;
typedef CsrUint16 CsrWifiWextApRsnCapabilitiesMask;
typedef CsrUint16 CsrWifiWextApWapiCapabilitiesMask;
typedef CsrUint8 CsrWifiWextApPersCredentialType;

typedef struct
{
    CsrUint16 encryptionMode;
    CsrUint8  psk[32];
} CsrWifiWextPsk;

typedef struct
{
    CsrUint16      encryptionMode;
    CsrCharString *passphrase;
} CsrWifiWextPassphrase;

typedef struct
{
    CsrWifiWextApAuthSupportMask    authSupport;
    CsrWifiWextApPersCredentialType pskOrPassphrase;
    union
    {
        CsrWifiWextPsk        psk;
        CsrWifiWextPassphrase passphrase;
    } authPers_credentials;
} CsrWifiWextApAuthPers;

/*******************************************************************************

  NAME
    CsrWifiSmeApPhySupport

  DESCRIPTION
    Define bits for CsrWifiSmeApPhySupportMask

 VALUES
    CSR_WIFI_SME_AP_PHY_SUPPORT_A - 802.11a. It is not supported in the current
                                    release.
    CSR_WIFI_SME_AP_PHY_SUPPORT_B - 802.11b
    CSR_WIFI_SME_AP_PHY_SUPPORT_G - 802.11g
    CSR_WIFI_SME_AP_PHY_SUPPORT_N - 802.11n

*******************************************************************************/

typedef CsrUint8 CsrWifiSmeApPhySupport;
#define CSR_WIFI_SME_AP_PHY_SUPPORT_A   ((CsrWifiSmeApPhySupport) 0x01)
#define CSR_WIFI_SME_AP_PHY_SUPPORT_B   ((CsrWifiSmeApPhySupport) 0x02)
#define CSR_WIFI_SME_AP_PHY_SUPPORT_G   ((CsrWifiSmeApPhySupport) 0x04)
#define CSR_WIFI_SME_AP_PHY_SUPPORT_N   ((CsrWifiSmeApPhySupport) 0x08)

/********************************************************************************/

typedef struct
{
    CsrWifiFsmEvent common;
    CsrResult       status;
} CsrWifiNmeApConfigSetCfm;

typedef struct
{
    CsrWifiSmeP2pGroupCapabilityMask groupCapability;
    CsrBool                          opPsEnabled;
    CsrUint8                         ctWindow;
    CsrWifiSmeP2pNoaConfigMethod     noaConfigMethod;
    CsrBool                          allowNoaWithNonP2pDevices;
} CsrWifiSmeApP2pGoConfig;

/* WMM Access categorys */
#define CSR_WIFI_TE_WFA_AC_BE 1
#define CSR_WIFI_TE_WFA_AC_BK 2
#define CSR_WIFI_TE_WFA_AC_VI 3
#define CSR_WIFI_TE_WFA_AC_VO 4

#endif

#define UNIFI_SCAN_ACTIVE       0
#define UNIFI_SCAN_PASSIVE      1
#define UNIFI_MAX_SSID_LEN      32

#define MAX_WPA_IE_LEN 64
#define MAX_RSN_IE_LEN 255

/*
 * Function to register in the netdev to report wireless stats.
 */
struct iw_statistics *unifi_get_wireless_stats(struct net_device *dev);

void uf_sme_wext_set_defaults(os_linux_priv_t *priv);

/*
 * uf_del_expired_scan_results_from_list function free the scan lists and will be invoked as part cleaning up.
 */
CsrUint16 uf_del_expired_scan_results_from_list(void);

/*
 *      wext_events.c
 */
/* Functions to generate Wireless Extension events */
void wext_send_scan_results_event(os_linux_priv_t *priv, CsrUint16 InterfaceTag);
void wext_send_assoc_event(os_linux_priv_t *priv, CsrUint16 InterfaceTag, unsigned char *bssid,
                           unsigned char *req_ie, int req_ie_len,
                           unsigned char *resp_ie, int resp_ie_len,
                           unsigned char *scan_ie, unsigned int scan_ie_len);
void wext_send_disassoc_event(os_linux_priv_t *priv, CsrUint16 InterfaceTag);
void wext_send_michaelmicfailure_event(os_linux_priv_t *priv,
                                       CsrUint16 count, CsrWifiMacAddress address,
                                       CsrWifiSmeKeyType keyType, CsrUint16 interfaceTag);
void wext_send_pmkid_candidate_event(os_linux_priv_t *priv, CsrWifiMacAddress bssid, CsrBool preauth_allowed, CsrUint16 interfaceTag);
void wext_send_started_event(os_linux_priv_t *priv, CsrUint16 interfaceTag);


static inline int uf_iwe_stream_add_point(struct iw_request_info *info, char *start, char *stop,
                                          struct iw_event *piwe, char *extra)
{
    char *new_start;

    new_start = iwe_stream_add_point(
#if defined(IW_REQUEST_FLAG_COMPAT)
        info,
#endif
        start, stop, piwe, extra);
    if (unlikely(new_start == start))
    {
        return -E2BIG;
    }

    return new_start - start;
}

static inline int uf_iwe_stream_add_event(struct iw_request_info *info, char *start, char *stop,
                                          struct iw_event *piwe, int len)
{
    char *new_start;

    new_start = iwe_stream_add_event(
#if defined(IW_REQUEST_FLAG_COMPAT)
        info,
#endif
        start, stop, piwe, len);
    if (unlikely(new_start == start))
    {
        return -E2BIG;
    }

    return new_start - start;
}

static inline int uf_iwe_stream_add_value(struct iw_request_info *info, char *stream, char *start,
                                          char *stop, struct iw_event *piwe, int len)
{
    char *new_start;

    new_start = iwe_stream_add_value(
#if defined(IW_REQUEST_FLAG_COMPAT)
        info,
#endif
        stream, start, stop, piwe, len);
    if (unlikely(new_start == start))
    {
        return -E2BIG;
    }

    return new_start - start;
}

#ifdef __cplusplus
}
#endif
#endif /* __LINUX_UNIFI_WEXT_H__ */
