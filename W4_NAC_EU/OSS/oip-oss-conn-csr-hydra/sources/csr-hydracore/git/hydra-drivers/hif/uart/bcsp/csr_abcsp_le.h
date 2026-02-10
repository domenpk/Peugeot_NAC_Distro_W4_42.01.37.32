#ifndef CSR_ABCSP_LE_H__
#define CSR_ABCSP_LE_H__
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

#ifdef __cplusplus
extern "C" {
#endif

/* BCSP-LE state machine states. */
enum bcsp_le_state_enum {
	state_shy,
	state_curious,
	state_garrulous
};


/* LE message identifiers - signals sent to/from bcsp-le state machines. */
enum lemsgid_enum {
	lemsgid_none,           /* no message */
	lemsgid_sync,           /* sync message */
	lemsgid_sync_resp,      /* sync-resp message */
	lemsgid_conf,           /* conf message */
	lemsgid_conf_resp,      /* conf-resp message */
	lemsgid_tshy_timeout,   /* message indicating Tshy timeout */
	lemsgid_tconf_timeout   /* message indicating Tconf timeout */
};

#define TYPEDEF typedef
TYPEDEF enum lemsgid_enum lemsgid;
#undef TYPEDEF

/* Messages sent to/from the peer bcsp-le state machine.  All messages
 * are the same length, simplifying some of the code.   Messages are global
 * as they are used by the receive and transmit paths*/

#define BCSPLE_MSGLEN           (4)

/* BCSP-LE messages are all fixed-format. */
extern const CsrUint8 CsrAbcspLeSyncMsg[];
extern const CsrUint8 CsrAbcspLeSyncrespMsg[];
extern const CsrUint8 CsrAbcspLeConfMsg[];
extern const CsrUint8 CsrAbcspLeConfrespMsg[];

/* Forward references. */
void abcsp_lm_fsm(lemsgid msg, void *_this);
lemsgid match_lemsgid(const CsrUint8 *buf, CsrUint32 len);
void req_bcsple_msg(lemsgid id, void *_this);
void bcspTimeout(void *arg);
void tshyTimeout(void *arg);
void confTimeout(void *arg);
struct le_state {
	enum bcsp_le_state_enum state;

#ifdef ABCSP_USE_OLD_BCSP_LE
	CsrUint8      conf_cnt;
#endif
};

#ifdef __cplusplus
}
#endif

#endif
