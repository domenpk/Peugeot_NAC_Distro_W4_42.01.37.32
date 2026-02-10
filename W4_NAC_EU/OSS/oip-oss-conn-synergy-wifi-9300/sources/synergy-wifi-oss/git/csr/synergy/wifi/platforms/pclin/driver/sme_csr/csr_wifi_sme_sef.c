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
#include "csr_wifi_sme_sef.h"

const CsrWifiSmeStateHandlerType CsrWifiSmeUpstreamStateHandlers[CSR_WIFI_SME_PRIM_UPSTREAM_COUNT] =
{
    CsrWifiSmeActivateCfmHandler, /* 0x8000 */
    CsrWifiSmeAssociationCompleteIndHandler, /* 0x8001 */
    CsrWifiSmeAssociationStartIndHandler, /* 0x8002 */
    CsrWifiSmeBlacklistCfmHandler, /* 0x8003 */
    CsrWifiSmeCalibrationDataGetCfmHandler, /* 0x8004 */
    CsrWifiSmeConnectCfmHandler, /* 0x8005 */
    CsrWifiSmeConnectionQualityIndHandler, /* 0x8006 */
    CsrWifiSmeDeactivateCfmHandler, /* 0x8007 */
    CsrWifiSmeDisconnectCfmHandler, /* 0x8008 */
    CsrWifiSmeEventMaskSetCfmHandler, /* 0x8009 */
    CsrWifiSmeIbssStationIndHandler, /* 0x800A */
    CsrWifiSmeKeyCfmHandler, /* 0x800B */
    CsrWifiSmeMediaStatusIndHandler, /* 0x800C */
    CsrWifiSmeGetCfmHandler, /* 0x800D */
    CsrWifiSmeSetCfmHandler, /* 0x800E */
    CsrWifiSmeMicFailureIndHandler, /* 0x800F */
    CsrWifiSmeMulticastAddressCfmHandler, /* 0x8010 */
    CsrWifiSmePmkidCandidateListIndHandler, /* 0x8011 */
    CsrWifiSmePmkidCfmHandler, /* 0x8012 */
    CsrWifiSmeRoamCompleteIndHandler, /* 0x8013 */
    CsrWifiSmeRoamStartIndHandler, /* 0x8014 */
    CsrWifiSmeScanFullCfmHandler, /* 0x8015 */
    CsrWifiSmeScanResultIndHandler, /* 0x8016 */
    CsrWifiSmeScanResultsFlushCfmHandler, /* 0x8017 */
    CsrWifiSmeScanResultsGetCfmHandler, /* 0x8018 */
    CsrWifiSmeTspecIndHandler, /* 0x8019 */
    CsrWifiSmeTspecCfmHandler, /* 0x801A */
    CsrWifiSmeWifiFlightmodeCfmHandler, /* 0x801B */
    CsrWifiSmeWifiOffIndHandler, /* 0x801C */
    CsrWifiSmeWifiOffCfmHandler, /* 0x801D */
    CsrWifiSmeWifiOnCfmHandler, /* 0x801E */
    CsrWifiSmeCloakedSsidsSetCfmHandler, /* 0x801F */
    CsrWifiSmeCloakedSsidsGetCfmHandler, /* 0x8020 */
    CsrWifiSmeWifiOnIndHandler, /* 0x8021 */
    CsrWifiSmeCoreDumpIndHandler, /* 0x8022 */
    CsrWifiSmeAmpStatusChangeIndHandler, /* 0x8023 */
    CsrWifiSmeInterfaceAddIndHandler, /* 0x8024 */
    CsrWifiSmeInterfaceAddCfmHandler, /* 0x8025 */
    CsrWifiSmeInterfaceDelIndHandler, /* 0x8026 */
    CsrWifiSmeInterfaceDelCfmHandler, /* 0x8027 */
    CsrWifiSmeSuspendIndHandler, /* 0x8028 */
    CsrWifiSmeResumeIndHandler, /* 0x8029 */
    CsrWifiSmeRadarIndHandler, /* 0x802A */
    CsrWifiSmeDfsClearNolCfmHandler, /* 0x802B */
    CsrWifiSmeDfsStatusIndHandler, /* 0x802C */
    CsrWifiSmeGetChannelListCfmHandler, /* 0x802D */
};
