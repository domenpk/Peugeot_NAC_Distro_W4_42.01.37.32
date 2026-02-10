#ifndef CSR_PANIC_H__
#define CSR_PANIC_H__

#include "csr_synergy.h"
/*****************************************************************************

            Copyright (c) 2015 The Linux Foundation.All rights reserved.


            Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

            NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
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

#ifdef __cplusplus
extern "C" {
#endif

/* Synergy techonology ID definitions */
#define CSR_TECH_FW     0
#define CSR_TECH_BT     1
#define CSR_TECH_WIFI   2
#define CSR_TECH_GPS    3
#define CSR_TECH_NFC    4

/* Panic type ID definitions for technology type CSR_TECH_FW */
#define CSR_PANIC_FW_UNEXPECTED_VALUE        0
#define CSR_PANIC_FW_HEAP_EXHAUSTION         1
#define CSR_PANIC_FW_INVALID_PFREE_POINTER   2
#define CSR_PANIC_FW_EXCEPTION               3
#define CSR_PANIC_FW_ASSERTION_FAIL          4
#define CSR_PANIC_FW_NULL_TASK_HANDLER       5
#define CSR_PANIC_FW_UNKNOWN_TASK            6
#define CSR_PANIC_FW_QUEUE_ACCESS_VIOLATION  7
#define CSR_PANIC_FW_TOO_MANY_MESSAGES       8
#define CSR_PANIC_FW_TOO_MANY_TIMED_EVENTS   9
#define CSR_PANIC_FW_ABCSP_SYNC_LOST        10
#define CSR_PANIC_FW_OVERSIZE_ABCSP_PRIM    11
#define CSR_PANIC_FW_H4_CORRUPTION          12
#define CSR_PANIC_FW_H4_SYNC_LOST           13
#define CSR_PANIC_FW_H4_RX_OVERRUN          14
#define CSR_PANIC_FW_H4_TX_OVERRUN          15
#define CSR_PANIC_FW_TM_BC_RESTART_FAIL     16
#define CSR_PANIC_FW_TM_BC_START_FAIL       17
#define CSR_PANIC_FW_TM_BC_BAD_STATE        18
#define CSR_PANIC_FW_TM_BC_TRANSPORT_LOST   19

/* Panic interface used by technologies */
/* DEPRECATED - replaced by csr_log_text.h */
CSR_FUNCATTR_NORETURN(void CsrPanic(CsrUint8 tech, CsrUint16 reason, const char *p));

#ifdef __cplusplus
}
#endif

#endif /* CSR_PANIC_H__ */
