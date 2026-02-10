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

#include "csr_abcsp.h"
#include "csr_abcsp_config_event.h"
#include "csr_abcsp_events.h"
#include "csr_abcsp_config_timer.h"
#include "csr_util.h"
#include "csr_abcsp_intf_hl.h"

const CsrUint8 CsrAbcspLeSyncMsg[] = { 0xda, 0xdc, 0xed, 0xed };
const CsrUint8 CsrAbcspLeSyncrespMsg[] = { 0xac, 0xaf, 0xef, 0xee };
const CsrUint8 CsrAbcspLeConfMsg[] = { 0xad, 0xef, 0xac, 0xed };
const CsrUint8 CsrAbcspLeConfrespMsg[] = { 0xde, 0xad, 0xd0, 0xd0 };

/* Database mapping messages sent to/from the peer bcsp-le state machine
 * to message identifiers. */

struct lemsg {
	lemsgid        id;      /* Message identifier. */
	const CsrUint8 *msg;    /* The message itself. */
};

static const struct lemsg lemsgs[] = {
	{ lemsgid_sync, CsrAbcspLeSyncMsg },
	{ lemsgid_sync_resp, CsrAbcspLeSyncrespMsg },
	{ lemsgid_conf, CsrAbcspLeConfMsg },
	{ lemsgid_conf_resp, CsrAbcspLeConfrespMsg },
	{ lemsgid_none, (const CsrUint8 *)(NULL) }
};




/****************************************************************************
 * NAME
 *      CsrAbcspBcspLeInit  -  initialise the link establishment entity
 */
void CsrAbcspBcspLeInit(abcsp *_this)
{
	/* Attempt to prevent any existing timed events. */
	ABCSP_CANCEL_TCONF_TIMER(_this);
	ABCSP_CANCEL_TSHY_TIMER(_this);

	/* Start by setting most of the shared data to zero */
	CsrMemSet(&_this->txrx, 0x00, sizeof(struct txrx_info));
	_this->txrx.choke = TRUE;

	/* Configure the initial state of the bcsp-le state machine. */
#ifdef ABCSP_USE_BCSP_LE_PASSIVE_START
	_this->txrx.bcsple_muzzled = TRUE;
#else
	_this->txrx.bcsple_muzzled = FALSE;
#endif

	/* Stop most BCSP traffic flowing. */
	_this->txrx.choke = TRUE;

	/* Arrange to be called after a respectful interval. */
	ABCSP_START_TSHY_TIMER(_this);

	/* Emit the first sync message if not using passive-start. */
#ifndef ABCSP_USE_BCSP_LE_PASSIVE_START
	req_bcsple_msg(lemsgid_sync, _this);
#endif

	/* State machine's initial state. */
	_this->le.state = state_shy;
}

/****************************************************************************
 * NAME
 *      CsrAbcspBcspLeDeinit  -  de-initialise the link establishment entity
 */
void CsrAbcspBcspLeDeinit(abcsp *_this)
{
	/* Attempt to prevent any existing timed events. */
	ABCSP_CANCEL_TCONF_TIMER(_this);
	ABCSP_CANCEL_TSHY_TIMER(_this);

	ABCSP_CANCEL_BCSP_TIMER(_this);
}

/****************************************************************************
 * NAME
 *      CsrAbcspBcspLeMsgPut  -  process an entire bcsp-le message
 */
CsrBool CsrAbcspBcspLeMsgPut(const CsrUint8 *buf, CsrUint32 len, abcsp *_this)
{
	abcsp_lm_fsm(match_lemsgid(buf, len), _this);
	return TRUE;
}

/****************************************************************************
 * NAME
 *      CsrAbcspTshyTimedEvent  -  report a tshy timeout event to the fsm
 */
void CsrAbcspTshyTimedEvent(abcsp *_this)
{
	abcsp_lm_fsm(lemsgid_tshy_timeout, _this);
}

/****************************************************************************
 * NAME
 *      CsrAbcspTconfTimedEvent  -  report a tconf timeout event to the fsm
 */
void CsrAbcspTconfTimedEvent(abcsp *_this)
{
	abcsp_lm_fsm(lemsgid_tconf_timeout, _this);
}

/****************************************************************************
 * NAME
 *      abcsp_lm_fsm  -  the bcsp link establishment entity state machine
 *
 * FUNCTION
 *      The message "msg" is fed into the bcsp-le state machine.
 */
void abcsp_lm_fsm(lemsgid msg, void *_this_instance)
{
	abcsp *_this = (abcsp *)_this_instance;

	switch (_this->le.state) {
	case state_shy:
		switch (msg) {
		case lemsgid_tshy_timeout:
			if (!_this->txrx.bcsple_muzzled)
				req_bcsple_msg(lemsgid_sync, _this);
			ABCSP_START_TSHY_TIMER(_this);
			break;
		case lemsgid_sync:
			_this->txrx.bcsple_muzzled = FALSE;
			req_bcsple_msg(lemsgid_sync_resp, _this);
			break;
		case lemsgid_sync_resp:
			ABCSP_EVENT(ABCSP_EVT_LE_SYNC);
#ifdef ABCSP_USE_OLD_BCSP_LE
			_this->txrx.choke = FALSE;
			_this->le.conf_cnt = 0;
#else
			req_bcsple_msg(lemsgid_conf, _this);
#endif
			ABCSP_CANCEL_TSHY_TIMER(_this);
			ABCSP_START_TCONF_TIMER(_this);
			_this->le.state = state_curious;
			break;
		default:
			break;
		}
		break;
	case state_curious:
		switch (msg) {
		case lemsgid_tconf_timeout:
#ifdef ABCSP_USE_OLD_BCSP_LE
			if (_this->le.conf_cnt < ABCSP_USE_BCSP_LE_CONF_CNT_LIMIT) {
				++_this->le.conf_cnt;
				req_bcsple_msg(lemsgid_conf, _this);
				ABCSP_START_TCONF_TIMER(_this);
			}
#else
			req_bcsple_msg(lemsgid_conf, _this);
			ABCSP_START_TCONF_TIMER(_this);
#endif
			break;
		case lemsgid_sync:
			req_bcsple_msg(lemsgid_sync_resp, _this);
			break;
		case lemsgid_conf:
			req_bcsple_msg(lemsgid_conf_resp, _this);
			break;
		case lemsgid_conf_resp:
			ABCSP_EVENT(ABCSP_EVT_LE_CONF);
#ifndef ABCSP_USE_OLD_BCSP_LE
			_this->txrx.choke = FALSE;
#endif
			ABCSP_CANCEL_TCONF_TIMER(_this);
			_this->le.state = state_garrulous;
			break;
		default:
			break;
		}
		break;
	case state_garrulous:
		switch (msg) {
		case lemsgid_conf:
			req_bcsple_msg(lemsgid_conf_resp, _this);
			break;
		case lemsgid_sync:
			/* Peer has apparently restarted. */
			ABCSP_EVENT(ABCSP_EVT_LE_SYNC_LOST);
			/* HERE Re-do the link establishment */
			CsrAbcspBcspLeInit(_this);
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
}

/****************************************************************************
 * NAME
 *      match_lemsgid  -  match a link establishment message
 *
 * RETURNS
 *      An identifier for the bcsp-le wire message at "msg", or
 *      lemsgid_none if the message could not be recognised.
 */
lemsgid match_lemsgid(const CsrUint8 *buf, CsrUint32 len)
{
	const struct lemsg *m;

	/* The message should be 4 bytes long.  If so, match this against
	 * the expected message byte patterns and deliver any corresponding
	 * token to the bcsp-le state machine. */

	if (len == BCSPLE_MSGLEN)
		for (m = lemsgs; m->msg != (const CsrUint8 *)(NULL); m++)
			if (CsrMemCmp(buf, m->msg, BCSPLE_MSGLEN) == 0)
				return m->id;

	return lemsgid_none;
}

/****************************************************************************
 * NAME
 *      req_bcsple_msg  -  request transmission of a bcsp-le message
 *
 * FUNCTION
 *      Requests the transmit path of the abcsp library to emit one
 *      of the (fixed content) bcsp-le messages.
 */
void req_bcsple_msg(lemsgid id, void *_this_instance)
{
	abcsp *_this = (abcsp *)_this_instance;

	/* <Sigh.>  The bitfield abcsp_txrx means we can't table-drive. */
	switch (id) {
	case lemsgid_sync:
		_this->txrx.txsync_req = 1;
		break;
	case lemsgid_sync_resp:
		_this->txrx.txsyncresp_req = 1;
		break;
	case lemsgid_conf:
		_this->txrx.txconf_req = 1;
		break;
	case lemsgid_conf_resp:
		_this->txrx.txconfresp_req = 1;
		break;
	default:
		return;
	}

	/* Kick the transmit path into wakefulness. */
	ABCSP_REQ_PUMPTXMSGS(_this);
}
