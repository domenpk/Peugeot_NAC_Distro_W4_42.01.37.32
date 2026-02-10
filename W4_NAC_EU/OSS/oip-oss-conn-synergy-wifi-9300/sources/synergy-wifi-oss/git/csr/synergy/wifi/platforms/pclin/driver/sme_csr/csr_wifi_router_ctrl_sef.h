/******************************************************************************

* Copyright (c) 2016, The Linux Foundation.
* All rights reserved.
* Redistribution and use in source and binary forms, with or without
* modification, are permitted (subject to the limitations in the disclaimer
* below) provided that the following conditions are met :
*   Redistributions of source code must retain the above copyright notice,
*	   this list of conditions and the following disclaimer.
*   Redistributions in binary form must reproduce the above copyright
*	   notice, this list of conditions and the following disclaimer in the
*          documentation and/or other materials provided with the distribution.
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

/* Note: this is an auto-generated file. */

#ifndef CSR_WIFI_ROUTER_SEF_CSR_WIFI_ROUTER_CTRL_H__
#define CSR_WIFI_ROUTER_SEF_CSR_WIFI_ROUTER_CTRL_H__

#include "csr_synergy.h"

#include "csr_wifi_router_ctrl_prim.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*CsrWifiRouterCtrlStateHandlerType)(void *drvpriv, CsrWifiFsmEvent *msg);

extern const CsrWifiRouterCtrlStateHandlerType CsrWifiRouterCtrlDownstreamStateHandlers[CSR_WIFI_ROUTER_CTRL_PRIM_DOWNSTREAM_COUNT];

void CsrWifiRouterCtrlConfigurePowerModeReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlHipReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlMediaStatusReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlMulticastAddressResHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlPortConfigureReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlQosControlReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlSuspendResHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlTclasAddReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlResumeResHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlRawSdioDeinitialiseReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlRawSdioInitialiseReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlTclasDelReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlTrafficClassificationReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlTrafficConfigReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlWifiOffReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlWifiOffResHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlWifiOnReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlWifiOnResHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlM4TransmitReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlModeSetReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlPeerAddReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlPeerDelReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlPeerUpdateReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlCapabilitiesReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlBlockAckEnableReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlBlockAckDisableReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlWapiRxPktReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlWapiMicFilterReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlInterfaceAddReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlInterfaceDelReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlVifAddReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlVifDelReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlPauseResumeQueuesReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);
void CsrWifiRouterCtrlMibFileFetchReqHandler(void *drvpriv, CsrWifiFsmEvent *msg);


#ifdef __cplusplus
}
#endif

#endif /* CSR_WIFI_ROUTER_SEF_CSR_WIFI_ROUTER_H__ */
