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
#include "bcsp_drv.h"
#include <oska/timer.h>
#include "csr_abcsp_le.h"
#include "csr_random.h"

#ifdef OS_TRACE_INCLUDE_TMH
/*This file is included for WPP trace*//*This is a generated file. For more info, MSDN WPP*/
#include "csr_abcsp_timers.tmh"
#endif

#include <oska/trace.h>

void CsrAbcspCancelBcspTimer(abcsp *_this);
void CsrAbcspCancelTshyTimer(abcsp *_this);
void CsrAbcspCancelTconfTimer(abcsp *_this);
void CsrAbcspStartTconfTimer(abcsp *_this);
void CsrAbcspStartTshyTimer(abcsp *_this);
void CsrAbcspStartBcspTimer(abcsp *_this);
void bcspTimeout(void *arg)
{
	abcsp *_this = (abcsp *)arg;

	os_trace_info("BCSP:BSCP TIMEOUT\n");
	CsrAbcspBcspTimedEvent(_this);
}
void tshyTimeout(void *arg)
{
	abcsp *_this = (abcsp *)arg;

	os_trace_info("BCSP:TSHY TIMEOUT\n");
	CsrAbcspStartTshyTimer(_this);
	abcsp_lm_fsm(lemsgid_tshy_timeout, _this);
}
void confTimeout(void *arg)
{
	abcsp *_this = (abcsp *)arg;

	os_trace_info("BCSP:CONF TIMEOUT\n");
	CsrAbcspStartTconfTimer(_this);
	abcsp_lm_fsm(lemsgid_tconf_timeout, _this);
}
void CsrAbcspCancelBcspTimer(abcsp *_this)
{
	os_timer_cancel(_this->bcspTimer);
	_this->isbcspTimerSet = false;
}
void CsrAbcspCancelTshyTimer(abcsp *_this)
{
	os_timer_cancel(_this->tshyTimer);
	_this->istshyTimerSet = false;
}
void CsrAbcspCancelTconfTimer(abcsp *_this)
{
	os_timer_cancel(_this->confTimer);
	_this->isconfTimerSet = false;
}
void CsrAbcspStartBcspTimer(abcsp *_this)
{
	CsrUint32 bcspPeriod;
	CsrUint8  jitter;

#if CSR_BCSP_RETRANSMISSION_JITTER > 0
	CsrUint32 rnd;
	rnd = CsrRandom(_this->randomState);
	/* JItter +/- N ms */
	jitter = (CsrUint8)rnd % 10; /* (CSR_BCSP_RETRANSMISSION_JITTER / 100); */
	/* If high bit is set, jitter is negative. */
	if (rnd & (1U << 31))
		jitter = -jitter;

#else
	jitter = 0;
#endif
	CsrAbcspCancelBcspTimer(_this);
#ifndef CSR_BCSP_RETRANSMISSION_TIMER
	bcspPeriod = _this->retransmitTimerPeriod;
#else
	bcspPeriod = CSR_BCSP_RETRANSMISSION_TIMER;
#endif

#if CSR_BCSP_RETRANSMISSION_JITTER > 0
	/* Enforce a minimum period */
	if ((CsrInt32)bcspPeriod + jitter /** 1000*/ < CSR_BCSP_RETRANSMISSION_MINIMUM) {
		jitter = 0;
		bcspPeriod = CSR_BCSP_RETRANSMISSION_MINIMUM;
	}
#endif

	os_timer_set(_this->bcspTimer, bcspPeriod + jitter);
	_this->isbcspTimerSet = true;
}

void CsrAbcspStartTshyTimer(abcsp *_this)
{
	CsrAbcspCancelTshyTimer(_this);
	os_timer_set(_this->tshyTimer, CSR_BCSP_TSHY_TIMER);
	_this->istshyTimerSet = true;
}


void CsrAbcspStartTconfTimer(abcsp *_this)
{
	CsrAbcspCancelTconfTimer(_this);
	os_timer_set(_this->confTimer, CSR_BCSP_TCONF_TIMER);
	_this->isconfTimerSet = true;
}
