#ifndef CSR_ABCSP_INTF_HL_H__
#define CSR_ABCSP_INTF_HL_H__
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
#include "csr_abcsp.h"
#include "csr_abcsp_events.h"
#include "csr_abcsp_panics.h"
#include "csr_abcsp_config_le.h"
#include "csr_abcsp_config_event.h"
#include "csr_abcsp_config_rxmsg.h"
#include "csr_abcsp_config_timer.h"
#include "csr_abcsp_config_txmsg.h"
#include "csr_abcsp_config_panic.h"

#ifdef __cplusplus
extern "C" {
#endif

/* This instance of the program. */

CsrUint8 uart_tx_buffer_empty(void);
void CsrAbcspEvent(CsrUint8 e);
void CsrAbcspReqPumpTxMsgs(void);
void abcsp_panic(CsrUint32 e);
void temp_abcsp_rxmsg_destroy(ABCSP_RXMSG *m);
void CsrAbcspCancelBcspTimer(abcsp *_this);
void CsrAbcspCancelTshyTimer(abcsp *_this);
void CsrAbcspCancelTconfTimer(abcsp *_this);
void CsrAbcspStartTshyTimer(abcsp *_this);
void CsrAbcspStartTconfTimer(abcsp *_this);
void CsrAbcspTxMsgInitRead(ABCSP_TXMSG *msg);
CsrUint32 CsrAbcspTxMsgLength(ABCSP_TXMSG *msg);
CsrUint8 *CsrAbcspTxMsgBufGet(ABCSP_TXMSG *msg, CsrUint32 *buflen);
void CsrAbcspTxMsgTaken(ABCSP_TXMSG *msg, CsrUint32 ntaken);
void CsrAbcspTxMsgDone(ABCSP_TXMSG *msg, abcsp *_this);
void CsrAbcspUartBytesSend(CsrUint8 *buf, CsrUint32 n, abcsp *_this);
void CsrAbcspPumpTxMsgsOut(abcsp *_this);            /*Called by bg_int to do pump*/

#ifdef __cplusplus
}
#endif

#endif
