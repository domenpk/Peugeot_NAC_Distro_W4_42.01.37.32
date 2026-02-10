#ifndef CSR_ABCSP_TXRX_H__
#define CSR_ABCSP_TXRX_H__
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

#include "csr_abcsp_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Database of info common to tx and rx paths. */
struct txrx_info {
	CsrBool  choke;                 /* Is the choke applied? */
	CsrBool  txsync_req;            /* bcsp-le sync requested. */
	CsrBool  txsyncresp_req;        /* bcsp-le syncresp requested. */
	CsrBool  txconf_req;            /* bcsp-le conf requested. */
	CsrBool  txconfresp_req;        /* bcsp-le confresp requested. */
	CsrUint8 rxseq_txack;           /* rxseq == txack. */
	CsrBool  txack_req;             /* Request tx rxseq_txack. */
	CsrUint8 rxack;                 /* Received acknowledgement. */
	CsrBool  bcsple_muzzled;        /* bcsple passive start. */
	CsrBool  rxdemux_bcsple_msg;    /* rxdemux switch. */
	CsrBool  txcrc;                 /* Update crc on tx byte. */
};

#ifdef __cplusplus
}
#endif

#endif
