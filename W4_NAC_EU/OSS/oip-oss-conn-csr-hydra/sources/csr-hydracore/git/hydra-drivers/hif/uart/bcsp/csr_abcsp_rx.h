#ifndef CSR_ABCSP_RX_H__
#define CSR_ABCSP_RX_H__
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
#include "csr_abcsp_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Slip decoder's state. */
enum rxslipstate_enum {
	rxslipstate_uninit,         /* Uninitialised. */
	rxslipstate_init_nosync,    /* First time unsynchronised. */
	rxslipstate_nosync,         /* No SLIP synchronisation. */
	rxslipstate_start,          /* Sending initial c0. */
	rxslipstate_body,           /* Sending message body. */
	rxslipstate_body_esc        /* Received escape character. */
};

struct rxslip_state {
	enum rxslipstate_enum state;
	CsrUint32   index;
	CsrUint8    buf[ABCSP_RXMSG_MAX_PAYLOAD_LEN]; /*Size could be double up (slip chars) */
};

/**
 * csrAbcspUartBytesDeliver  -  send bytes recvd from the uart to BCSP stack
 *
 * @param ibuf - buffer with bytes
 *
 * @param len - length of the buffer
 *
 * @param _this - abcsp instance data for this HIF
 *
 * @return - number of bytes consumed by the BCSP library
 */

CsrUint32 csrAbcspUartBytesDeliver(const CsrUint8 *ibuf, CsrUint32 len, void *_this);
#ifdef __cplusplus
}
#endif

#endif
