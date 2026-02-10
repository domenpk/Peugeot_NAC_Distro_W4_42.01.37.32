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
#include "csr_abcsp_private.h"
#include "csr_queue_lib.h"
#include "bcsp_drv.h"

TXMSG *CsrAbcspQStart;

/****************************************************************************
 *
 * FUNCTION
 *   Clean the TXMSG queue when deregister
 *
 *  RETURNS
 *        number of messages removed from queue
 */
CsrUint32 CsrAbcspTxMsgQueueClean(abcsp *_this)
{
	/* Since we use a different queue in kernel we clean it up instead of CsrAbcspQueue, that is an old code which remains as it was */
	TXMSG *m;
	CsrUint32 numTaken = 0;

	UART_DRV_TX_MSG_Q_CLEAN(_this->Drv_Instance);

	/* This is that original code which will continue to exist in the interest of CTRL+D with orig version of this file under perforce */
	while (CsrAbcspQStart != NULL) {
		m = CsrQueueMsgTake(&CsrAbcspQStart);

		DELETE_BLOCK(m->m.buf);
		DELETE_BLOCK(m);
		numTaken++;
	}
	return numTaken;
}

/****************************************************************************
 *
 * FUNCTION
 *   Is called from the pump bg interrupt. It takes a message in the abcsp
 *    queue and send the message.
 *   If there is no room in the abcsp the message is not deleted from the
 *    abcsp queue.
 *
 *  RETURNS
 *
 */
void CsrAbcspBgintSend(abcsp *_this)
{
	/* We start next packet from our queue in kernel */
	DRV_START_NEXT_PACKET(_this->Drv_Instance);
}

/****************************************************************************
 * NAME
 *      CsrAbcspPumpTxMsgs  -  send message to the uart
 */
void CsrAbcspPumpTxMsgsOut(abcsp *_this)
{
	CsrAbcspPumpTxMsgs(_this);

	CsrAbcspBgintSend(_this);            /*Check abcsp queue and transmit if necessary */
}

/****************************************************************************
 *    NAME
 *        CsrAbcspReqPumpTxMsgs  -  push messages down the abcsp stack
 */
void CsrAbcspReqPumpTxMsgs(void)
{
}
