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
#include "csr_random.h"

#include "csr_abcsp.h"
#include "csr_abcsp_prototype.h"
#include "csr_abcsp_events.h"
#include "csr_abcsp_config_event.h"
#include "csr_abcsp_panics.h"
#include "csr_abcsp_log_text.h"
#include "csr_abcsp_le.h"

#include "csr_abcsp_intf_hl.h"

CsrUint32 CsrAbcspTxMsgQueueClean(abcsp *_this); /* Remove queues from layer just above abcsp */

/**/
void CsrAbcspRegisterUartHandle(void *handle, abcsp CsrAbcspInstanceData)
{
	CsrAbcspInstanceData.uartHandle = handle;
}
int CsrAbcspAllocTimers(abcsp *_this)
{
	int ret = 0;

	_this->confTimer = os_alloc(sizeof(os_timer_t));
	_this->tshyTimer = os_alloc(sizeof(os_timer_t));
	_this->bcspTimer = os_alloc(sizeof(os_timer_t));
	if (_this->confTimer)
		os_timer_init(_this->confTimer, &confTimeout, _this);
	else
		return -1;
	if (_this->bcspTimer)
		os_timer_init(_this->bcspTimer, &bcspTimeout, _this);
	else {
		os_free(_this->confTimer);
		return -1;
	}
	if (_this->tshyTimer)
		os_timer_init(_this->tshyTimer, &tshyTimeout, _this);
	else {
		os_free(_this->confTimer);
		os_free(_this->bcspTimer);
		return -1;
	}
	return ret;
}
void CsrAbcspDeallocTimers(abcsp *_this)
{
	CsrAbcspCancelTshyTimer(_this);
	CsrAbcspCancelTconfTimer(_this);
	CsrAbcspCancelBcspTimer(_this);

	os_free(_this->confTimer);
	os_free(_this->tshyTimer);
	os_free(_this->bcspTimer);
}
/****************************************************************************
 * NAME
 *      CsrAbcspInit  -  initialise the abcsp library
 */
int CsrAbcspInit(abcsp *_this)
{
	/* _this->retransmitTimer is calculated elsewhere */

#if CSR_BCSP_RETRANSMISSION_JITTER > 0
	_this->randomState = CsrRandomSeed();
	os_spinlock_init(&_this->spin_lock);
	if (!_this->randomState)
		return -1;

#endif

	if (CsrAbcspAllocTimers(_this) != 0)
		return -1;
	ABCSP_EVENT(ABCSP_EVT_START);

	/* BCSP Link Establishment engine. */
	CsrAbcspBcspLeInit(_this);
	/* The slip reception code block. */
	CsrAbcspUartInit(_this);

	/* Transmit message generator. */
	CsrAbcspTxMsgInit(_this);

	/* Transmit message slip encoder. */
	CsrAbcspTxSlipInit(_this);

	/* We done */
	ABCSP_EVENT(ABCSP_EVT_INITIATED);
	return 0;
}

/****************************************************************************
 * NAME
 *      CsrAbcspDeinit  -  de-initialise the abcsp library
 */
void CsrAbcspDeinit(abcsp *const _this)
{
	/* BCSP Link Establishment engine. */
	CsrAbcspBcspLeDeinit(_this);

	CsrAbcspTxMsgQueueClean(_this); /* Remove queues from layer just above abcsp */

	/* Transmit message generator. */
	CsrAbcspTxMsgDeinit(_this);

#if CSR_BCSP_RETRANSMISSION_JITTER > 0
	CsrPmemFree(_this->randomState);
	_this->randomState = NULL;
#endif
	CsrAbcspDeallocTimers(_this);
}
