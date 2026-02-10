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
#include "csr_abcsp.h"
#include "csr_abcsp_events.h"
#include "csr_types.h"
#include "bcsp_drv.h"

#include "csr_abcsp_log_text.h"

#ifdef OS_TRACE_INCLUDE_TMH
/*This file is included for WPP trace*//*This is a generated file. For more info, MSDN WPP*/
#include "csr_abcsp_tx_handle.tmh"
#endif
#include <oska/trace.h>
/****************************************************************************
 * FILE
 *      config_txmsg.h  -  wire to the environment's tx message support
 *
 * CONTAINS
 *      ABCSP_UART_GETTXBUF  -  obtain buffer for uart output
 *      ABCSP_UART_SENDBYTES  -  pass a block of bytes to the output uart
 *
 * DESCRIPTION
 *
 */

/****************************************************************************
 * NAME
 *      ABCSP_UART_GETTXBUF  -  obtain buffer for uart output
 *
 * SYNOPSIS
 *      CsrUint8 *ABCSP_UART_GETTXBUF(CsrUint32 *bufsiz);
 *
 * FUNCTION
 *      Obtains a buffer into which to write UART output bytes.
 *
 *      When the abcsp library is ready to write (slipped) bytes to
 *      the UART it calls this function to obtain a buffer.  If this
 *      function obtains a buffer the library writes to the buffer then
 *      calls ABCSP_UART_SENDBYTES().  This requires the UART to transmit
 *      the bytes written to the buffer.  It also returns ownership of
 *      the buffer to external code.
 *
 *      The abcsp library guarantees not to hold more than one of these
 *      buffers at any one time.
 *
 * RETURNS
 *      A buffer into which to write UART output bytes, or address zero
 *      (NULL) if no buffer is available.  The length of any buffer
 *      returned is written to the location pointed to by "bufsiz".
 */
CsrSize CsrAbcspUartTxBufGet(abcsp *_this)
{
	return sizeof(_this->txslip.ubuf);
}

/****************************************************************************
 * NAME
 *      ABCSP_UART_SENDBYTES  -  pass a block of bytes to the output uart
 *
 * SYNOPSIS
 *      void ABCSP_UART_SENDBYTES(CsrUint8 *buf, CsrUint32 n);
 *
 * FUNCTION
 *      Tells external code that it that must pass to the output UART the
 *      "n" bytes in the buffer "buf", obtained by the preceding call
 *      to ABCSP_UART_GETTXBUF().
 *
 *      The call returns ownership of the buffer to the external code.
 */
void CsrAbcspUartBytesSend(CsrUint8 *buf, CsrUint32 n, abcsp *_this)
{
	CsrUint32       numSent; /* The number of bytes put onto the TX queue */
	os_int_status_t intsave;

	os_spinlock_lock_intsave(&_this->spin_lock, &intsave);
	/* Put bytes onto the TX buffer */
	if (!DRV_TX(buf, n, &numSent, _this->Drv_Instance))
		os_trace_err("Error in Tx\n"); /* Coudnt send */

#if 0
	else
		pr_debug("TX: txseq = %d; unackedtxseq = %d rxseq_txack = %d; txack_req = %d; rxack =%d\n", _this->txmsg.txseq, _this->txmsg.msgq_unackd_txseq, _this->txrx.rxseq_txack, _this->txrx.txack_req, _this->txrx.rxack);

#endif
	os_spinlock_unlock_intrestore(&_this->spin_lock, &intsave);
}
