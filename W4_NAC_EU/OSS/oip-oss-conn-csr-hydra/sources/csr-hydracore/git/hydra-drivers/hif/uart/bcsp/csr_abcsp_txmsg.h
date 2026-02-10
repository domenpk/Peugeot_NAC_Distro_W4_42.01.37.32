#ifndef CSR_ABCSP_TXMSG_H__
#define CSR_ABCSP_TXMSG_H__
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
#include "csr_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ABCSP_TXMSG             void

#ifndef CSR_ABCSP_TXWINSIZE
#define CSR_ABCSP_TXWINSIZE                                         (4)
#endif /* CSR_ABCSP_TXWINSIZE */
/* Message builder's state. */
enum txstate_enum {
	txstate_idle,           /* Waiting for new message to send. */
	txstate_msgstart,       /* Sending slip frame start byte. */
	txstate_hdr1,           /* Sending first bcsp header byte. */
	txstate_hdr2,           /* Sending second bcsp header byte. */
	txstate_hdr3,           /* Sending third bcsp header byte. */
	txstate_hdr4,           /* Sending last bcsp header byte. */
	txstate_payload,        /* Sending message payload. */
	txstate_crc1,           /* Sending first crc byte. */
	txstate_crc2,           /* Sending second crc byte. */
	txstate_msgend          /* Sending slip frame end byte. */
};

/* An internally-generated message (bcsp-le or ack). */
struct INTMSG {
	CsrUint8 *buf;              /* Message byte buffer. */
	CsrUint8 outdex;            /* Buffer extraction point. */
	CsrUint8 chan;              /* BCSP channel. */
};

/* The message currently being transmitted. */
struct CURRMSG {
	CsrUint16 len;        /* Message length. */
	CsrBool   rel;        /* Reliable message? */
	/* Discriminated union. */
#define CURRMSG_TYPE_TXMSG      (0)
#define CURRMSG_TYPE_INTMSG     (1)
	CsrBool   type;      /* Discrim: TXMSG or internally-generated. */
	CsrUint8  seq;       /* Sequence number. */
	union {
		TXMSG  *txmsg;
		struct INTMSG inter;
	} m;
};

struct txmsg_state {
	/* The ''state''. */
	enum txstate_enum   state;

	/* The current message */
	struct CURRMSG   curr;

	/* Array of reliable CsrAbcspMsgSend() messages. */
	TXMSG     rel[8];

	/* This is the sequence number of the next packet passed to
	 * us.  This is also the index into the circular buffer where
	 * we will add a new message.  No message actual has this
	 * sequence number at the moment. */
	CsrUint32 msgq_txseq;

	/* This is the sequence number of the oldest packet that we
	 * sent that has not ackd yet.  Imagine that msgq_unackd_seq
	 * is less than or equal to msgq_txseq.  We have packets in
	 * this range (though not including msgq_txseq) in the
	 * retransmit Q. */
	CsrUint32 msgq_unackd_txseq;

	/* Reliable packet sequence number - used by fsm to emit
	 * packets.  This is the sequence number that will be used for
	 * the next packet that we send. */
	CsrUint32 txseq;

	/* Although we dont queue unreliable messages, we still need
	 * two slots here.  In one we store the message that we are
	 * sending, and in the other we store a new message that might
	 * be sent to us.
	 *
	 * unrel_index points to the slot that we can store a new
	 * message into.
	 */
	CsrBool   unrelUsed[2];
	TXMSG     unrel[2];
	CsrUint32 unrel_index;

	/* BCSP packet header checksum. */
	CsrUint8  cs;

	/* BCSP packet crc. */
	CsrUint16 crc;
};

#ifdef __cplusplus
}
#endif

#endif
