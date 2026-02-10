#ifndef CSR_ABCSP_PRIVATE_H__
#define CSR_ABCSP_PRIVATE_H__
/*****************************************************************************
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *****************************************************************************/

#include "csr_types.h"
#include "csr_pmem.h"
#include "csr_abcsp.h"
#include "csr_abcsp_txrx.h"
#include "csr_abcsp_config_event.h"
#include "csr_abcsp_config_panic.h"
#include "csr_abcsp_config_timer.h"
#include "csr_abcsp_txmsg.h"
#include "csr_abcsp_txslip.h"
#include "csr_abcsp_le.h"
#include "csr_abcsp_crc.h"
#include "csr_abcsp_panics.h"
#include "csr_abcsp_events.h"

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
 * NAME
 *      FREE  -  carelessly liberate a block of memory
 *
 * SYNOPSIS
 *      void ABCSP_FREE(void *p);
 *
 * FUNCTION
 *      As the standard C library function, free().
 *
 *      The block of memory "p", previously obtained via one of the macros
 *      defined in this file, is returned to its source.
 *
 *      This macro wrapping of FREE() allows the caller to be careless
 *      of the type of the memory returned.
 */

#define ABCSP_FREE(n)            CsrPmemFree(n)


/****************************************************************************
 * NAME
 *      DELETE_BLOCK  -  carelessly liberate a block of memory
 *
 * SYNOPSIS
 *      void DELETE_BLOCK(void *p);
 *
 * FUNCTION
 *      As the standard C library function, free().
 *
 *      The block of memory "p", previously obtained via one of the macros
 *      defined in this file, is returned to its source.
 *
 *      This macro wrapping of FREE() allows the caller to be careless
 *      of the type of the memory returned.
 */
/*Changed the macro name from DELETE to DELETE_BLOCK as it is defined in WinDDK headers */
#define DELETE_BLOCK(p)       (ABCSP_FREE((void *)(p)))

#ifdef __cplusplus
}
#endif

#endif
