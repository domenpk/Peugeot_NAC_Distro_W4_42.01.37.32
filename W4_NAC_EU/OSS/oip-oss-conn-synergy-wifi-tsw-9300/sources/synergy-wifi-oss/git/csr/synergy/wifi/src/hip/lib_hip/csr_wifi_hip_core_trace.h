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

#ifndef CSR_WIFI_HIP_CORE_TRACE_H__
#define CSR_WIFI_HIP_CORE_TRACE_H__


#include "csr_synergy.h"
#include "csr_log_text_2.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CSR_LOG_ENABLE
CSR_LOG_TEXT_HANDLE_DECLARE(CsrWifiHipLto);

#define CSR_WIFI_HIP_LTSO_BA 1
#define CSR_WIFI_HIP_LTSO_PS 2
#define CSR_WIFI_HIP_LTSO_TA 3
#define CSR_WIFI_HIP_LTSO_SDIO 4
#define CSR_WIFI_HIP_LTSO_PORT 5
#define CSR_WIFI_HIP_LTSO_RAWSDIO 6
#define CSR_WIFI_HIP_LTSO_TRANS 7
#define CSR_WIFI_HIP_LTSO_FH 8
#define CSR_WIFI_HIP_LTSO_TH 9
#define CSR_WIFI_HIP_LTSO_TX 10
#define CSR_WIFI_HIP_LTSO_RX 11
#define CSR_WIFI_HIP_LTSO_DEF 12
#define CSR_WIFI_HIP_LTSO_INIT 13

/* Positions must match the index values defined above.  But beware +1 offset */
#define CSR_WIFI_HIP_CORE_SUBORIGINS {"BA", "PS", "TA", "SDIO", "PORT", "RAWSDIO", "TRANS", "FH", "TH", "TX", "RX", "DEF", "INIT"}

#endif

#ifdef __cplusplus
}
#endif
#endif
