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

#ifndef CSR_WIFI_HIP_AP_UTIL_H__
#define CSR_WIFI_HIP_AP_UTIL_H__

#include "csr_synergy.h"
#include "csr_wifi_hip_hal_priv.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CSR_WIFI_AP_ENABLE

/* Defines used in beacon filtering in P2P device mode */
#define CSR_WIFI_HIP_IEEE80211_FRAME_SUBTYPE_BEACON             0x0080
#define CSR_WIFI_HIP_IEEE80211_BEACON_SSID_OFFSET               12
#define CSR_WIFI_HIP_IEEE80211_P2P_WILDCARD_SSID_LENGTH         0x7

CsrResult csrWifiHipApProcessDataPdu(CsrWifiHipHalPriv *priv, CsrWifiHipVifInstance *vif,
                                     CsrUint8 *daddr, CsrWifiHipStaPeerInfo *srcStaInfo,
                                     CSR_SIGNAL *signal, CsrWifiHipBulkDataParam *bulkdata,
                                     CsrUint8 macHeaderLengthInBytes);

CsrResult csrWifiHipProcessMaPacketConfirm(CsrWifiHipHalPriv *priv, CsrUint16 interfaceTag, CSR_SIGNAL *signal);

void csrWifiHipApFrameAndsendNullFrame(CsrWifiHipHalPriv     *priv,
                                       CsrWifiHipVifInstance *vif,
                                       CsrWifiHipStaPeerInfo *staInfo,
                                       CSR_PRIORITY           priority);
#endif
#ifdef __cplusplus
}
#endif

#endif /* CSR_WIFI_HIP_AP_UTIL_H__ */
