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

#include "csr_types.h"
#include "csr_wifi_hip_hal_priv.h"
#include "csr_framework_ext.h"

#include "csr_util.h"
#include "csr_pmem.h"

void unifi_net_data_free(void *priv, CsrWifiHipBulkDataDesc *bulk_data_slot)
{
    CsrWifiHipHalPriv *halPriv = priv;

    halPriv->freeFrame(halPriv->osLayerContext, bulk_data_slot);
}

CsrResult unifi_net_data_malloc(void *priv, CsrWifiHipBulkDataDesc *bulk_data_slot, CsrUint32 size)
{
    CsrWifiHipHalPriv *halPriv = priv;

    return halPriv->allocFrame(halPriv->osLayerContext, bulk_data_slot, size);
}

CsrResult unifi_net_data_align(void *priv, CsrWifiHipBulkDataDesc *bulk_data_slot, CsrUint32 header_len, CsrUint32 align_head, CsrUint32 align_tail)
{
    CsrWifiHipHalPriv *halPriv = priv;

    return halPriv->alignFrame(halPriv->osLayerContext, bulk_data_slot, header_len, align_head, align_tail);
}

CsrResult unifi_net_data_pull(void *priv, CsrWifiHipBulkDataDesc *bulk_data_slot, CsrUint32 len)
{
    CsrWifiHipHalPriv *halPriv = priv;

    return halPriv->pullFrame(halPriv->osLayerContext, bulk_data_slot, len);
}

CsrResult unifi_net_data_push(void *priv, CsrWifiHipBulkDataDesc *bulk_data_slot, CsrUint32 len)
{
    CsrWifiHipHalPriv *halPriv = priv;

    return halPriv->pushFrame(halPriv->osLayerContext, bulk_data_slot, len);
}
