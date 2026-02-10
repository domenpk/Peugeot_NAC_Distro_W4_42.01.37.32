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

#include "csr_synergy.h"
#include "csr_wifi_router_ctrl_sef.h"

const CsrWifiRouterCtrlStateHandlerType CsrWifiRouterCtrlDownstreamStateHandlers[CSR_WIFI_ROUTER_CTRL_PRIM_DOWNSTREAM_COUNT] =
{
    CsrWifiRouterCtrlConfigurePowerModeReqHandler, /* 0x0000 */
    CsrWifiRouterCtrlHipReqHandler, /* 0x0001 */
    CsrWifiRouterCtrlMediaStatusReqHandler, /* 0x0002 */
    CsrWifiRouterCtrlMulticastAddressResHandler, /* 0x0003 */
    CsrWifiRouterCtrlPortConfigureReqHandler, /* 0x0004 */
    CsrWifiRouterCtrlQosControlReqHandler, /* 0x0005 */
    CsrWifiRouterCtrlSuspendResHandler, /* 0x0006 */
    CsrWifiRouterCtrlTclasAddReqHandler, /* 0x0007 */
    CsrWifiRouterCtrlResumeResHandler, /* 0x0008 */
    CsrWifiRouterCtrlRawSdioDeinitialiseReqHandler, /* 0x0009 */
    CsrWifiRouterCtrlRawSdioInitialiseReqHandler, /* 0x000A */
    CsrWifiRouterCtrlTclasDelReqHandler, /* 0x000B */
    CsrWifiRouterCtrlTrafficClassificationReqHandler, /* 0x000C */
    CsrWifiRouterCtrlTrafficConfigReqHandler, /* 0x000D */
    CsrWifiRouterCtrlWifiOffReqHandler, /* 0x000E */
    CsrWifiRouterCtrlWifiOffResHandler, /* 0x000F */
    CsrWifiRouterCtrlWifiOnReqHandler, /* 0x0010 */
    CsrWifiRouterCtrlWifiOnResHandler, /* 0x0011 */
    CsrWifiRouterCtrlM4TransmitReqHandler, /* 0x0012 */
    CsrWifiRouterCtrlModeSetReqHandler, /* 0x0013 */
    CsrWifiRouterCtrlPeerAddReqHandler, /* 0x0014 */
    CsrWifiRouterCtrlPeerDelReqHandler, /* 0x0015 */
    CsrWifiRouterCtrlPeerUpdateReqHandler, /* 0x0016 */
    CsrWifiRouterCtrlCapabilitiesReqHandler, /* 0x0017 */
    CsrWifiRouterCtrlBlockAckEnableReqHandler, /* 0x0018 */
    CsrWifiRouterCtrlBlockAckDisableReqHandler, /* 0x0019 */
    CsrWifiRouterCtrlWapiRxPktReqHandler, /* 0x001A */
    CsrWifiRouterCtrlWapiMicFilterReqHandler, /* 0x001B */
    CsrWifiRouterCtrlInterfaceAddReqHandler, /* 0x001C */
    CsrWifiRouterCtrlInterfaceDelReqHandler, /* 0x001D */
    CsrWifiRouterCtrlVifAddReqHandler, /* 0x001E */
    CsrWifiRouterCtrlVifDelReqHandler, /* 0x001F */
    CsrWifiRouterCtrlPauseResumeQueuesReqHandler, /* 0x0020 */
    CsrWifiRouterCtrlMibFileFetchReqHandler, /* 0x0021 */
};
