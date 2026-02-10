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

#include "csr_abcsp_events.h"
#include "csr_abcsp.h"
#include "csr_pmem.h"
#include "csr_abcsp_log_text.h"

#ifdef CSR_LOG_ENABLE
#include "csr_log_gsp.h"
#endif
#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "csr_abcsp_events.tmh"
#endif

void CsrAbcspEvent(CsrUint8 e)
{
	switch (e) {
	/* Initialisation of the abcsp library has started. */
	case ABCSP_EVT_START:
		os_trace_dbg("BCSP:EVT_START");
		break;

	/* Initialisation of the abcsp library has been completed. */
	case ABCSP_EVT_INITIATED:
		os_trace_dbg("BCSP:EVT_INITIATED\n");
		break;

	/* The BCSP Link Establishment engine has established sync with its peer
	 * and the choke has been removed locally.  Messages will now be accepted
	 * by CsrAbcspMsgSend() and csrAbcspUartBytesDeliver(). */
	case ABCSP_EVT_LE_SYNC:
		os_trace_dbg("BCSP:EVT_LE_SYNC\n");
		break;

	/* The BCSP Link Establishment engine has received confirmation from the peer
	 * that it's in its "garrulous" state, so allowing generation of the sync-lost
	 * event below. */
	case ABCSP_EVT_LE_CONF:
		os_trace_dbg("BCSP:EVT_LE_CONF\n");
		break;

	/* The BCSP Link Establishment engine has detected that the peer BCSP-LE
	 * engine has restarted.  This presumably means that the peer BCSP stack
	 * (or system) has been restarted.  A common local response would be to
	 * restart (CsrAbcspInit()) the local BCSP stack. */
	case ABCSP_EVT_LE_SYNC_LOST:
		os_trace_info("BCSP:EVT_LE_SYNC_LOST\n");
		break;

	/* An attempt has been made to use an uninitialised block of code.  This
	 * should only mean that a call has been made to the abcsp library before
	 * CsrAbcspInit() has been called. */
	case ABCSP_EVT_UNINITIATED:
		os_trace_dbg("BCSP:EVT_UNINITIAITED\n");
		break;

	/* The rx SLIP engine has established sync on the received byte stream. */
	case ABCSP_EVT_SLIP_SYNC:
		os_trace_dbg("BCSP:EVT_SLIP_SYNC\n");
		break;

	/* The rx SLIP engine has lost sync on the received byte stream. */
	case ABCSP_EVT_SLIP_SYNC_LOST:
		os_trace_info("BCSP:EVT_SLIP_SYNC_LOST\n");
		break;

	/* A message received by the BCSP stack has been discarded because the local
	 * choke is applied.  This is a reasonable occurrence where the peer BCSP stack
	 * has removed its choke (shortly) before the local choke is removed. */
	case ABCSP_EVT_RX_CHOKE_DISCARD:
		os_trace_dbg("BCSP:EVT_RX_CHOKE_DISCARD\n");
		break;

	/* A message submitted to CsrAbcspMsgSend() has been rejected because the
	 * local choke is applied. */
	case ABCSP_EVT_TX_CHOKE_DISCARD:
		os_trace_dbg("BCSP:EVT_TX_CHOKE_DISCARD\n");

		break;

	/* A message submitted to CsrAbcspMsgSend() has been rejected because the
	 * BCSP transmit window is full. */
	case ABCSP_EVT_TX_WINDOW_FULL_DISCARD:
		os_trace_dbg("BCSP:EVT_TX_WINDOW_FULL_DISCARD\n");
		break;

	/* The header of a received message has declared its payload to be
	 * longer than the limit set by the #define ABCSP_RXMSG_MAX_PAYLOAD_LEN
	 * and the message is being discarded.  (See the #define's description
	 * in abcsp.h ) */
	case ABCSP_EVT_OVERSIZE_DISCARD:
		os_trace_info("BCSP:EVT_OVERSIZE_DISCARD\n");
		break;

	/* A received reliable message has been rejected because its sequence
	 * number is not that expected by the local BCSP stack. */
	case ABCSP_EVT_MISSEQ_DISCARD:
		os_trace_info("BCSP:EVT_MISSEQ_DISCARD\n");
		break;

	/* A received message's header checksum has failed and the message is
	 * being discarded. */
	case ABCSP_EVT_CHECKSUM:
		os_trace_dbg("BCSP:EVT_CHECKSUM\n");
		break;

	/* A received message held fewer bytes than its header declared. */
	case ABCSP_EVT_SHORT_PAYLOAD:
		os_trace_dbg("BCSP:EVT_SHORT_PAYLOAD\n");
		break;

	/* A received message is being discarded because its CRC check failed. */
	case ABCSP_EVT_CRC_FAIL:
		os_trace_info("BCSP:EVT_CRC_FAIL\n");
		break;

	default:
		os_trace_info("BCSP:UNKNOWN EVENT\n");
		break;
	}
}
