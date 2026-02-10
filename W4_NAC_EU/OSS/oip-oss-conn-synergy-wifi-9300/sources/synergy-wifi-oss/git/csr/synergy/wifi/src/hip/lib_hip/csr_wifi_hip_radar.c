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

/*
 * ---------------------------------------------------------------------------
 * FILE: csr_wifi_hip_radar.c
 *
 * PURPOSE: Implementation of Radar Detection in the Wifi HIP driver.
 *
 * NOTES:
 *      The RDM is written for different Wifi stacks on the host
 *
 * ---------------------------------------------------------------------------
 */

#include "csr_util.h"
    /* for CsrMemSet() */
#include "csr_framework_ext.h"
    /* for CsrMemAlloc(), CsrMemFree() */
#include "csr_wifi_hip_log_text.h"

#include "csr_wifi_hip_radar_priv.h"

/* Internal defintions for RDM */

#define RDM_STATE_STOPPED           0  
#define RDM_STATE_STARTED           1



void* CsrWifiHipRadarCreate(CsrWifiHipRadarModuleInit *radarModuleInit)
{
    CsrWifiHipRdmPriv * priv;

    if(radarModuleInit->rdm_priv_reserved == NULL)
    {
        priv = (CsrWifiHipRdmPriv * )CsrMemAlloc(sizeof(CsrWifiHipRdmPriv));
        if(priv == NULL)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                    "unifi: CsrWifiHipRadarCreate: fail to allocate\n"));
            return NULL;
        }
    }
    else
    {
        priv = (CsrWifiHipRdmPriv * )radarModuleInit->rdm_priv_reserved;
    }

    CsrMemSet((void *)priv, 0, sizeof(CsrWifiHipRdmPriv));

    priv->hip_handle = radarModuleInit->hip_handle;
    priv->drv_rdm_priv_reserved = (void *)radarModuleInit->rdm_priv_reserved;
        
    return ((void *)priv);
}


CsrResult CsrWifiHipRadarFree(void *rdmHandle)
{
    CsrWifiHipRdmPriv * priv;

    priv = (CsrWifiHipRdmPriv *)rdmHandle;
    
    priv->state = RDM_STATE_STOPPED;
    if(priv->drv_rdm_priv_reserved == NULL)
    {
        CsrMemFree((void *)priv);
    }
        
    return CSR_RESULT_SUCCESS;
}


CsrResult CsrWifiHipRadarStart(void *rdmHandle, CsrInt16 drvInstance)
{
    CsrWifiHipRdmPriv * priv;

    priv = (CsrWifiHipRdmPriv *)rdmHandle;
    priv->drv_instance = drvInstance;
    priv->state = RDM_STATE_STARTED;

    return CSR_RESULT_SUCCESS;
}


CsrResult CsrWifiHipRadarStop(void *rdmHandle)
{
    CsrWifiHipRdmPriv * priv;

    priv = (CsrWifiHipRdmPriv *)rdmHandle;
    priv->state = RDM_STATE_STOPPED;

    return CSR_RESULT_SUCCESS;
}

CsrResult CsrWifiHipRadarControl(void *rdmHandle, CsrWifiHipRadarOption *radarOption)
{
    return CSR_RESULT_SUCCESS;
}

CsrResult CsrWifiHipRadarProcessInd(void *rdmHandle, CsrWifiHipRadarInd *radarInd)
{
    CsrWifiHipRdmPriv * priv;
    CsrHipRadarStatus   radar_status;
    
    priv = (CsrWifiHipRdmPriv *)rdmHandle;
    if(priv->state != RDM_STATE_STARTED)
    {
        return CSR_RESULT_FAILURE;
    }

    radar_status = CSR_GET_RADAR_STATUS(radarInd->radar_signal);
    /* At the moment, use CSR_WIFI_HIP_LOG_DEF - always print */
    if(radar_status == CSR_HIP_RADAR_DETECTED)
    {
        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                "unifi%d: CsrWifiHipRadarProcessLog: Radar detected. s=%4x, f=%u\n",
                priv->drv_instance, radarInd->radar_signal, radarInd->frequency));
        
        return CSR_RESULT_SUCCESS;
    }
    else
    {
#if 0
        if(radar_status == CSR_HIP_RADAR_LOG_ENTRY_AVAIL)
        {
            if( rdm_radar_detect(priv, radarInd) == CSR_RESULT_SUCCESS)
            {
                *radar_ind.ptr_to_packed_radar_status = CSR_HIP_RADAR_DETECTED;
 
                return CSR_RESULT_SUCCESS;
            }
        }
#endif
        /* Other radar status are not handled at the moment, just print */
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                "unifi%d: CsrWifiHipRadarProcessLog: Unhandled: radar_signal=%4x, %d Log entries\n",
                priv->drv_instance, radarInd->radar_signal, radarInd->num_entries));
    }

    /* Free MLME_RADAR.indication and not report to the upper layer */
    return CSR_RESULT_FAILURE;
}
