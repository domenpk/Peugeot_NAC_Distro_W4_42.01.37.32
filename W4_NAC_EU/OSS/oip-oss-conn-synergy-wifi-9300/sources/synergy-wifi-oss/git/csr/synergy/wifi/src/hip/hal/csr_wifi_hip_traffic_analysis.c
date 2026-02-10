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
#include "csr_wifi_hip_hal_priv.h"
#include "csr_wifi_common.h"
#include "csr_wifi_hip.h"


CsrResult CsrWifiHipTaClassificationReq(void *hipHandle, CsrWifiRouterCtrlTrafficType trafficType, CsrUint16 period)
{
    CsrWifiHipHalPriv *priv = (CsrWifiHipHalPriv *) hipHandle;

    if (hipHandle == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: CsrWifiHipTaClassificationReq: Invalid hipHandle \n", priv ? priv->instance : 0));
        return CSR_RESULT_FAILURE;
    }

    unifi_ta_classification(priv->card, trafficType, period);

    return CSR_RESULT_SUCCESS;
}

CsrResult CsrWifiHipTaConfigureReq(void *hipHandle, CsrWifiRouterCtrlTrafficConfigType trafficConfigType,
                                   CsrWifiRouterCtrlTrafficConfig config)
{
    CsrResult r;
    CsrWifiHipHalPriv *priv = (CsrWifiHipHalPriv *) hipHandle;

    if (hipHandle == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: CsrWifiHipTaConfigureReq: Invalid hipHandle \n", priv ? priv->instance : 0));
        return CSR_RESULT_FAILURE;
    }

    r = unifi_ta_configure(priv->card, trafficConfigType, &config);
    if (r != CSR_RESULT_SUCCESS)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: CsrWifiHipTaConfigureReq: Error during configuring the traffic analysis\n", priv ? priv->instance : 0));
        return CSR_RESULT_FAILURE;
    }

    return CSR_RESULT_SUCCESS;
}

/*
 * ---------------------------------------------------------------------------
 *  unifi_ta_indicate_protocol
 *
 *      Report that a packet of a particular type has been seen
 *
 *  Arguments:
 *      ospriv          The device context pointer passed to ta_init.
 *      protocol        The protocol type enum value.
 *      direction       Whether the packet was a tx or rx.
 *      src_addr        The source MAC address from the data packet.
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
void unifi_ta_indicate_protocol(void                              *ospriv,
                                CsrUint16                          interfaceTag,
                                CsrWifiRouterCtrlTrafficPacketType packet_type,
                                CsrWifiRouterCtrlProtocolDirection taDirection,
                                const CsrWifiMacAddress           *src_addr)
{
    CsrWifiHipHalPriv *priv = (CsrWifiHipHalPriv *) ospriv;
    CsrWifiMacAddress macSrcAddr;

    CsrMemCpy(&macSrcAddr, src_addr, sizeof(CsrWifiMacAddress));

    CsrWifiHipTaIndicateProtocolInd(priv->osLayerContext,
                                    interfaceTag,
                                    packet_type,
                                    taDirection,
                                    macSrcAddr);
} /* unifi_ta_indicate_protocol() */

/*
 * ---------------------------------------------------------------------------
 * unifi_ta_indicate_sampling
 *
 *      Send the TA sampling information to the SME.
 *
 *  Arguments:
 *      ospriv  The device context pointer.
 *      stats   The TA sampling data to send.
 *      interfaceTag
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
void unifi_ta_indicate_sampling(void *ospriv, CsrWifiRouterCtrlTrafficStats *stats, CsrUint16 interfaceTag)
{
    CsrWifiHipHalPriv *priv = (CsrWifiHipHalPriv *) ospriv;

    if (!priv)
    {
        return;
    }

    CsrWifiHipTaIndicateSamplingInd(priv->osLayerContext,
                                    interfaceTag,
                                    stats);
} /* unifi_ta_indicate_sampling() */
