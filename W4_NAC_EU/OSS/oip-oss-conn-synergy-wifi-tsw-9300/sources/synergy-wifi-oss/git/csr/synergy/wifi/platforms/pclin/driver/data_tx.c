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
#include "os_linux_priv.h"

int uf_verify_m4(os_linux_priv_t *priv, const unsigned char *packet, unsigned int length)
{
    const unsigned char *p = packet;
    CsrUint16 keyinfo;


    if (length < (4 + 5 + 8 + 32 + 16 + 8 + 8 + 16 + 1 + 8))
    {
        return 1;
    }

    p += 8;
    keyinfo = p[5] << 8 | p[6]; /* big-endian */
    if (
        ((p[0] == 1) || (p[0] == 2)) /* protocol version 802.1X-2001 (WPA) or -2004 (WPA2) */ &&
        (p[1] == 3) /* EAPOL-Key */ &&
        /* don't bother checking p[2] p[3] (hh ll, packet body length) */
        ((p[4] == 254) || (p[4] == 2)) /* descriptor type P802.1i-D3.0 (WPA) or 802.11i-2004 (WPA2) */ &&
#ifdef CSR_WIFI_80211_W_ENABLE
        (((keyinfo & 0x0007) == 1) || ((keyinfo & 0x0007) == 2) || ((keyinfo & 0x0007) == 3)) /* key descriptor version */ &&
#else
        (((keyinfo & 0x0007) == 1) || ((keyinfo & 0x0007) == 2)) /* key descriptor version */ &&
#endif
        ((keyinfo & ~0x0207U) == 0x0108) && /* key info for 4/4 or 4/2 -- ignore key desc version and sec bit (since varies in WPA 4/4) */
        ((p[4 + 5 + 8 + 32 + 16 + 8 + 8 + 16 + 0] == 0) && /* key data length (2 octets) 0 for 4/4 only */
         (p[4 + 5 + 8 + 32 + 16 + 8 + 8 + 16 + 1] == 0))
        )
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: uf_verify_m4: M4 detected \n"
                              , priv ? priv->instance : 0));
        return 0;
    }
    else
    {
        return 1;
    }
}

/*
 * ---------------------------------------------------------------------------
 *
 *      Data transport signals.
 *
 * ---------------------------------------------------------------------------
 */
