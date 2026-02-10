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
 *  FILE:    csr_wifi_hip_log.h
 *
 *  PURPOSE:
 *      logging definitions shared between HIP and kernel driver
 *
 * ---------------------------------------------------------------------------
 */

#ifndef CSR_WIFI_HIP_LOG_TEXT_H__
#define CSR_WIFI_HIP_LOG_TEXT_H__

#include "csr_synergy.h"
#include "csr_log_text_2.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CSR_LOG_ENABLE
extern CsrLogTextHandle *CSR_WIFI_HIP_LOG_ID;

/* Legacy suborigins.  These are deprecated and will be replaced.  New messages should not use these.
   Note the values defined for each must match its position in the CSR_WIFI_HIP_LOG_LEGACY_SUBORIGINS initialiser defined below.
   Beware the +1 offset.  So the first array element has index value 1.  This is defined by the synergy framework.
*/
#define CSR_WIFI_HIP_UDBG1      0x0001
#define CSR_WIFI_HIP_UDBG2      0x0002
#define CSR_WIFI_HIP_UDBG3      0x0003
#define CSR_WIFI_HIP_UDBG4      0x0004
#define CSR_WIFI_HIP_UDBG5      0x0005
#define CSR_WIFI_HIP_UDBG6      0x0006
#define CSR_WIFI_HIP_UDBG7      0x0007
#define CSR_WIFI_HIP_LOG_DEF    0x0008

/* Positions must match the index values defined above.  But beware +1 offset */
#define CSR_WIFI_HIP_LOG_LEGACY_SUBORIGINS {"UDBG1", "UDBG2", "UDBG3", "UDBG4", "UDBG5", "UDBG6", "UDBG7", "DEFAULT"}

#define func_enter()        do {} while (0)
#define func_exit()         do {} while (0)
#define func_exit_r(_rc)    do {} while (0)

#ifndef ASSERT
#define ASSERT(cond)                                            \
    do {                                                            \
        if (!(cond)) {                                              \
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi : Assertion failed at %s:%d: %s\n", __FILE__, __LINE__, #cond)); \
        }                                                           \
    } while (0)
#endif /* ASSERT*/

#else
#define ASSERT(cond)            /* as nothing */
#define func_enter()            /* as nothing */
#define func_exit()             /* as nothing */
#define func_exit_r(_rc)        /* as nothing */
#endif

#ifdef __cplusplus
}
#endif

#endif
