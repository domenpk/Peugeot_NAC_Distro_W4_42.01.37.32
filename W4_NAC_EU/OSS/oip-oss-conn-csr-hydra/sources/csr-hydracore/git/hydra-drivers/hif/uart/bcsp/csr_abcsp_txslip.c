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

#include "csr_abcsp_config_txmsg.h"
#include "csr_abcsp.h"
#include "csr_abcsp_crc.h"
#include "csr_abcsp_prototype.h"

/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipInit  -  initialise the slip encoder
 */
void CsrAbcspTxSlipInit(abcsp *_this)
{
	_this->txslip.escaping = FALSE;
	_this->txslip.ubufsiz = 0;
}

/****************************************************************************
 * NAME
 *      get_uart_buffer  -  slip encode buffer and send to uart
 */
static
CsrInt32 get_uart_buffer(abcsp *_this)
{
	if (_this->txslip.ubufsiz == 0) {
		_this->txslip.ubufsiz = (CsrUint32)ABCSP_UART_GETTXBUF(_this);
		_this->txslip.ubufindex = 0;
	}

	return _this->txslip.ubufsiz - _this->txslip.ubufindex;
}

/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipMsgDelim  -  send slip fame message delimiter to uart
 */
CsrBool CsrAbcspTxSlipMsgDelim(abcsp *_this)
{
	if (get_uart_buffer(_this) <= 0)
		return FALSE;

	_this->txslip.ubuf[_this->txslip.ubufindex++] = 0xc0;
	return TRUE;
}

/****************************************************************************
 * NAME
 *      xabcsp_txslip_sendbuf -  slip encode buffer and send to uart
 */
static
CsrUint16 xabcsp_txslip_sendbuf(CsrUint8 *buf, CsrUint16 bufsiz, abcsp *_this)
{
	CsrUint16 nsent = 0;
	CsrUint8  c;
	CsrUint32 spaces, spaces_at_start;
	CsrUint8  *ubuf;


	spaces = spaces_at_start = get_uart_buffer(_this);
	ubuf = (CsrUint8 *)_this->txslip.ubuf + _this->txslip.ubufindex;

	if (_this->txslip.escaping && spaces) {
		--spaces;
		*ubuf++ = *buf == 0xc0 ? 0xdc : 0xdd;
		++buf;
		++nsent;
		_this->txslip.escaping = FALSE;
	}

	while (nsent < bufsiz && spaces) {
		--spaces;
		switch (c = *buf++) {
		case 0xc0:
			*ubuf++ = 0xdb;
			if (spaces != 0) {
				--spaces;
				*ubuf++ = 0xdc;
				break;
			}
			_this->txslip.escaping = TRUE;
			_this->txslip.ubufindex += spaces_at_start - spaces;
			return nsent;

		case 0xdb:
			*ubuf++ = 0xdb;
			if (spaces != 0) {
				--spaces;
				*ubuf++ = 0xdd;
				break;
			}
			_this->txslip.escaping = TRUE;
			_this->txslip.ubufindex += spaces_at_start - spaces;
			return nsent;

		default:
			*ubuf++ = c;
			break;
		}
		++nsent;
	}

	_this->txslip.ubufindex += spaces_at_start - spaces;
	return nsent;
}

/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipSendBuf -  slip encode buffer and send to uart
 */
CsrUint16 CsrAbcspTxSlipSendBuf(CsrUint8 *buf, CsrUint16 bufsiz, abcsp *_this)
{
	CsrUint16 nsent = xabcsp_txslip_sendbuf(buf, bufsiz, _this);

#ifdef CSR_ABCSP_TXCRC
	if ((nsent > 0) && _this->txrx.txcrc)
		CsrAbcspCrcUpdate(&_this->txmsg.crc, buf, nsent);

#endif  /* CSR_ABCSP_TXCRC */

	return nsent;
}

/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipFlush  -  send buffer to uart
 */
void CsrAbcspTxSlipFlush(abcsp *_this)
{
	if (_this->txslip.ubufsiz != 0) {
		ABCSP_UART_SENDBYTES(_this->txslip.ubufindex, _this);
		_this->txslip.ubufsiz = 0;
	}
}
