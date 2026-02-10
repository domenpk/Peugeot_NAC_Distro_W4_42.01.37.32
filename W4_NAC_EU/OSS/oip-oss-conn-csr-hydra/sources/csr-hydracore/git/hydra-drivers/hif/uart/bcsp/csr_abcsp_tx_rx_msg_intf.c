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
#include "csr_abcsp_config_panic.h"
#include "csr_abcsp_config_rxmsg.h"
#include "csr_abcsp_config_timer.h"
#include "csr_abcsp_config_txmsg.h"
#include "csr_abcsp_config_le.h"
#include "csr_pmem.h"
#include "csr_abcsp_private.h"
#include "csr_queue_lib.h"
#include "bcsp_drv.h"

/****************************************************************************
 * NAME
 *        void temp_abcsp_rxmsg_destroy(ABCSP_RXMSG *m)
 * FUNCTION
 *        Destroy the Rx message buffer and structure
 * RETURNS
 *        NON
 */
void CsrAbcspRxMsgDestroy(ABCSP_RXMSG *m)
{
}

/****************************************************************************
 * NAME
 *        void CsrAbcspTxMsgInitRead(ABCSP_TXMSG *msg)
 * FUNCTION
 *        Set the index pointer to start
 * RETURNS
 *        NON
 */
void CsrAbcspTxMsgInitRead(void *msg)
{
	struct bcsp_msg_structure *mm = (struct bcsp_msg_structure *)(msg);

	mm->dex = 0;
}

/****************************************************************************
 * NAME
 *        CsrUint32 CsrAbcspTxMsgLength(ABCSP_TXMSG *msg)
 * FUNCTION
 *
 * RETURNS
 *        how many payload bytes are in a message.
 */
CsrUint32 CsrAbcspTxMsgLength(ABCSP_TXMSG *msg)
{
	struct bcsp_msg_structure *mm = (struct bcsp_msg_structure *)(msg);

	return mm->buflen;
}

/****************************************************************************
 * NAME
 *        CsrUint8 *CsrAbcspTxMsgBufGet(ABCSP_TXMSG *msg, CsrUint32 *buflen)
 * FUNCTION
 *
 * RETURNS
 *        The remaining buffer space
 *        A pointer to the free space, if no more bytes return NULL
 */
CsrUint8 *CsrAbcspTxMsgBufGet(ABCSP_TXMSG *msg, CsrUint32 *buflen)
{
	struct bcsp_msg_structure *mm = (struct bcsp_msg_structure *)(msg);

	*buflen = mm->buflen - mm->dex;

	if (*buflen == 0)
		return NULL;
	else
		return &(mm->buf[mm->dex]);
}

/****************************************************************************
 * NAME
 *        void CsrAbcspTxMsgTaken(ABCSP_TXMSG *msg, CsrUint32 ntaken)
 * FUNCTION
 *        Update the number o bytes been consumed from the buffer obtained
 *        by the preceding call to CsrAbcspTxMsgBufGet.
 *
 * RETURNS
 *        NON
 */
void CsrAbcspTxMsgTaken(ABCSP_TXMSG *msg, CsrUint32 ntaken)
{
	struct bcsp_msg_structure *mm = (struct bcsp_msg_structure *)(msg);

	mm->dex += ntaken;
}

/****************************************************************************
 * NAME
 *        void CsrAbcspTxMsgDone(ABCSP_TXMSG *msg)
 * FUNCTION
 *        For an unreliable BCSP message (SCO) this means that the message has been send.
 *        For a reliable BCSP message this means that the message has been send to the peer
 *        and that the peer has returned acknowledgement of its reception. This can
 *        be used as the basics of a "recorded delivery" mechanism.
 *
 * RETURNS
 *        NON
 */
void CsrAbcspTxMsgDone(ABCSP_TXMSG *msg, abcsp *_this)
{
	/* We will remove this for hydra mbuf sake. The mbufs are freed by the sender */

	struct bcsp_msg_structure      *mm = (struct bcsp_msg_structure *)(msg);

	os_free(mm->buf);
	mm->buf = NULL;

	UART_DRV_TX_DONE(_this->Drv_Instance);
}
