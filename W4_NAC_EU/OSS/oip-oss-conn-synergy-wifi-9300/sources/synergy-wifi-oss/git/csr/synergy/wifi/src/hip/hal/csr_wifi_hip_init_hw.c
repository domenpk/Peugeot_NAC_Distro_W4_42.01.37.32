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
#include "csr_wifi_hip_unifi.h"
#include "csr_wifi_hip_hal_priv.h"

#ifdef CSR_WIFI_DRIVER_HYDRA
#define CSR_WIFI_HIP_MAX_INIT_ATTEMPTS 1
#else
#define CSR_WIFI_HIP_MAX_INIT_ATTEMPTS 4
#endif

/*
 * ---------------------------------------------------------------------------
 *  uf_init_hw
 *
 *      Resets hardware, downloads and initialises f/w.
 *      This function will retry to initialise UniFi if unifi_init_card()
 *      returns an error.
 *
 *  Arguments:
 *      priv          Pointer to OS driver structure for the device.
 *
 *  Returns:
 *      CSR_RESULT_SUCCESS on success, a CSR error code on failure
 *
 * ---------------------------------------------------------------------------
 */
CsrResult uf_init_hw(CsrWifiHipHalPriv *priv)
{
    CsrInt32 attempts = 0;

    CsrResult r = CSR_RESULT_FAILURE;

    for ( ; ; )
    {
        if (attempts > CSR_WIFI_HIP_MAX_INIT_ATTEMPTS)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: uf_init_hw: Failed to initialise UniFi after %d attempts, " "giving up.\n",
                                   priv ? priv->instance : 0,  attempts));
            break;
        }
        attempts++;

        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,
                            CSR_WIFI_HIP_LOG_DEF, "unifi%d: uf_init_hw: Initialising UniFi, attempt %d\n",
                            priv ? priv->instance : 0,  attempts));

        if (priv->fw_init > 0)
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: uf_init_hw: f/w init prevented by module parameter\n", priv ? priv->instance : 0));
            break;
        }
        else if (priv->fw_init == 0)
        {
            priv->fw_init++;
        }

        /*
         * Initialise driver core. This will perform a reset of UniFi
         * internals, but not the SDIO CCCR.
         */
        CsrSdioClaim(priv->sdio);
        r = unifi_init_card(priv->card, &priv->cardParamsCache);
        CsrSdioRelease(priv->sdio);

        if (r == CSR_WIFI_HIP_RESULT_NO_DEVICE)
        {
            break;  /* Card removed. Fatal */
        }
        else if (r == CSR_WIFI_HIP_RESULT_INVALID_VALUE)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: uf_init_hw: Firmware file required, but not found or incorrect.\n", priv ? priv->instance : 0));
            break;  /* Fatal */
        }
        else if (r != CSR_RESULT_SUCCESS)
        {
            /* Retryable failure. Reset h/w and try again */
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: uf_init_hw: Failed to initialise UniFi chip.\n", priv ? priv->instance : 0));
            continue;
        }

        /* Get the version information from the core */
        unifi_card_info(priv->card, &priv->card_info);

        return r;
    }

    return r;
}
