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

#include <linux/kmod.h>
#include <linux/init.h>
#include "csr_wifi_hip_unifi.h"
#include "os_linux_priv.h"

#include "sdioemb/sdio_api.h"

#define WLAN_SDIO_TRY_REPEATS     6 
#define WLAN_SDIO_TRY_TIMEOUT_MS  10

/*
 * These glue functions are required because the os_linux layer doesn't
 * directly call CsrSdioInterrupt*(). It could.
 * (However this does allow us to print the SDIO driver that is installed!)
 */
int csr_sdio_linux_remove_irq(CsrSdioFunction *function)
{
    CsrResult csrResult = CsrSdioInterruptDisable(function);

    return csrResult != CSR_RESULT_SUCCESS;
}

int csr_sdio_linux_install_irq(CsrSdioFunction *function)
{
    CsrResult csrResult;

    printk("Unifi: Using CSR SDIO API on CSR embedded SDIO driver\n");

    csrResult = CsrSdioInterruptEnable(function);

    return csrResult != CSR_RESULT_SUCCESS;
}

static int retry_f0_read8(CsrSdioFunction *function, uint32_t addr, uint8_t *val)
{
    int     r;
    int     tries = 0;

    do 
    {       
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi: CsrSdioF0Read8(SDIO_INT_PENDING) retried %d\n", tries));

        os_sleep_ms(WLAN_SDIO_TRY_TIMEOUT_MS);
        r = CsrSdioF0Read8(function, addr, val);
        if (r == CSR_SDIO_RESULT_NO_DEVICE || r == 0)
        {
            return r;
        }
        tries ++;
    } while (tries < WLAN_SDIO_TRY_REPEATS);

    return -EIO;
}

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipCheckInterrupt
 *
 *      Check for an interrupt on the Wi-Fi SDIO function.
 *
 *      This implemented in the glue layer to allow optimisation for the
 *      platform - some implementations (e.g. Linux SDIO/MMC) will have already
 *      checked the source by the time the Wi-Fi function driver's
 *      interrupt handler function has been called.
 *
 *  Arguments:
 *      function            SDIO context pointer
 *      pending             Location into which 1 will be written if an interrupt
 *                          was pending, 0 if not.
 *
 *  Returns:
 *      Zero on success or a UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrWifiHipCheckInterrupt(CsrSdioFunction *function, CsrUint8 *pending)
{
    CsrUint8 v;
    CsrResult r;

    /* Note - It may be possible to eliminate the interrupt status r/w here.
     * This may vary depending upon the underlying driver being sdioemb or MMC,
     * in which case a build config option would be needed
     */

    r = CsrSdioF0Read8(function, SDIO_CCCR_INT_PENDING, &v);
    
    if (r == CSR_SDIO_RESULT_CRC_ERROR || r ==  CSR_SDIO_RESULT_TIMEOUT)
    {
        r = retry_f0_read8(function, SDIO_CCCR_INT_PENDING, &v);
    }
    if (r != CSR_RESULT_SUCCESS)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF,
                               "unifi : CsrWifiHipCheckInterrupt: CsrSdioF0Read8(..., SDIO_INT_PENDING,..) failed with %d\n", r));
        return r;
    }

    *pending = (v & (1 << function->sdioId.sdioFunction)) ? TRUE : FALSE;

    return CSR_RESULT_SUCCESS;
}

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipAddOsDevice
 *  CsrWifiHipRemoveOsDevice
 *
 *      Register this CSR SDIO function context as an "OS device".
 *      The CSR SDIO API provides no means of identifying an instance or
 *      bus ID, so we use the CsrSdioFunction pointer as a key.
 *
 *  Arguments:
 *      function            SDIO context pointer
 *
 *  Returns:
 *      None
 * ---------------------------------------------------------------------------
 */
static CsrSdioFunction *csr_sdio_emb_inst[MAX_UNIFI_DEVS];

void CsrWifiHipAddOsDevice(CsrSdioFunction *function)
{
    int i;

    for (i = 0; i < MAX_UNIFI_DEVS; i++)
    {
        if (csr_sdio_emb_inst[i] == NULL)
        {
            CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                                "unifi : add OS instance %d : %p\n", i, function->device));
            uf_add_os_device(i, NULL);
            csr_sdio_emb_inst[i] = function;
            return;
        }
    }

    CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                        "unifi: No more card instances free\n"));
}

void CsrWifiHipRemoveOsDevice(CsrSdioFunction *function)
{
    int i;

    for (i = 0; i < MAX_UNIFI_DEVS; i++)
    {
        if (csr_sdio_emb_inst[i] == function)
        {
            uf_remove_os_device(i);
            csr_sdio_emb_inst[i] = NULL;
            return;
        }
    }

    CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                        "unifi: Card instance not found\n"));
}
