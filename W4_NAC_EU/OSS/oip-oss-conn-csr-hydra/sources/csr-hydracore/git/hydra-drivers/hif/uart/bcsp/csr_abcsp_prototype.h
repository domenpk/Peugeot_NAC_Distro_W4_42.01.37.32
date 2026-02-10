#ifndef CSR_ABCSP_PROTOTYPE_H__
#define CSR_ABCSP_PROTOTYPE_H__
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

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
 * NAME
 *      CsrAbcspBcspLeInit  -  initialise the link establishment engine
 *
 * FUNCTION
 *      Initialises the BCSP Link Establishment engine, abandoning any
 *      work in progress.
 *
 *      This must be called before all other functions declared in this
 *      file.
 *
 *      This may be called at any time to reinitialise the engine.
 */

void CsrAbcspBcspLeInit(abcsp *);

/****************************************************************************
 * NAME
 *      CsrAbcspUartInit -  initialise the slip reception code block
 *
 * FUNCTION
 *      Initialises the state of the rxslip code block.
 *
 *      This must be called before all other functions described in this
 *      file.
 *
 *      This may be called at any time to reinitialise the state of the
 *      code block.
 */

void CsrAbcspUartInit(abcsp *_this);

/****************************************************************************
 * NAME
 *      CsrAbcspTxMsgInit  -  initialise the transmit message assembler
 *
 * FUNCTION
 *      Initialises the transmit message assembler, abandoning any work
 *      in progress.
 *
 *      This must be called before all other functions declared in this
 *      file.
 *
 *      This may be called at any time to reinitialise the assembler.
 */

void CsrAbcspTxMsgInit(abcsp *_this);

/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipInit  -  initialise the slip encoder
 *
 * FUNCTION
 *      Initialises the state of the txslip code block.
 *
 *      This must be called before all other functions described in this
 *      file.
 *
 *      This may be called at any time to reinitialise the state of the
 *      code block.
 */

void CsrAbcspTxSlipInit(abcsp *_this);

/****************************************************************************
 * NAME
 *      CsrAbcspBcspLeDeinit  -  deinitialise the link establishment engine
 *
 * FUNCTION
 */

void CsrAbcspBcspLeDeinit(abcsp *_this);

/****************************************************************************
 * NAME
 *      CsrAbcspTxMsgDeinit  -  deinitialise the transmit message assembler
 *
 * FUNCTION
 */

void CsrAbcspTxMsgDeinit(abcsp *_this);
/****************************************************************************
 * NAME
 *      ABCSP_UART_GETTXBUF  -  obtain buffer for uart output
 *
 * SYNOPSIS
 *      CsrUint8 *ABCSP_UART_GETTXBUF(abcsp *_this, CsrUint32 *bufsiz);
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

CsrSize CsrAbcspUartTxBufGet(abcsp *_this);

/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipSendBuf -  slip encode buffer and send to uart
 *
 * FUNCTION
 *      Slip-encodes and sends up to bufsiz bytes from "buf" to the UART.
 *
 * RETURNS
 *      The number of bytes consumed from "buf".
 *
 * NOTE
 *      Code under this function makes at most one call to
 *      ABCSP_UART_SENDBYTES().
 */

CsrUint16 CsrAbcspTxSlipSendBuf(CsrUint8 *buf, CsrUint16 bufsiz, abcsp *_this);


/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipFlush  -  send buffer to uart
 *
 * FUNCTION
 *      If the slip-encoder is holding a buffer obtained via a call to
 *      ABCSP_UART_GETBUF() then this is released by making a call to
 *      ABCSP_UART_SENDBYTES().
 */

void CsrAbcspTxSlipFlush(abcsp *_this);

/****************************************************************************
 * NAME
 *      CsrAbcspTxSlipMsgDelim  -  send slip fame message delimiter to uart
 *
 * RETURNS
 *  TRUE if the function has passed a BCSP frame delimiter byte (0xc0) to
 *  the UART buffer, else FALSE.
 */

CsrBool CsrAbcspTxSlipMsgDelim(abcsp *_this);

/****************************************************************************
 * NAME
 *      abcsp_bcsple_putbyte  -  Process an entire bcsp-le message
 *
 * RETURNS
 *  TRUE if all went well, FALSE if something went wrong.
 */

CsrBool CsrAbcspBcspLeMsgPut(const CsrUint8 *buf, CsrUint32 len, abcsp *_this);

/****************************************************************************
 * NAME
 *      ABCSP_UART_GETTXBUF  -  obtain buffer for uart output
 *
 * SYNOPSIS
 *      CsrUint8 *ABCSP_UART_GETTXBUF(abcsp *_this, CsrUint32 *bufsiz);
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

#define ABCSP_UART_GETTXBUF(t)            CsrAbcspUartTxBufGet(t)


/****************************************************************************
 * NAME
 *      ABCSP_UART_SENDBYTES  -  pass a block of bytes to the output uart
 *
 * SYNOPSIS
 *      void ABCSP_UART_SENDBYTES(abcsp *_this, CsrUint8 *buf, CsrUint32 n);
 *
 * FUNCTION
 *      Tells external code that it that must pass to the output UART the
 *      "n" bytes in the buffer "buf", obtained by the preceding call
 *      to ABCSP_UART_GETTXBUF().
 *
 *      The call returns ownership of the buffer to the external code.
 */
void CsrAbcspUartBytesSend(CsrUint8 *buf, CsrUint32 n, abcsp *_this);

/****************************************************************************
 * NAME
 *      ABCSP_TXMSG_INIT_READ  -  initialise reading a bcsp transmit message
 *
 * SYNOPSIS
 *      void ABCSP_TXMSG_INIT_READ(ABCSP_TXMSG *msg);
 *
 * FUNCTION
 *  Tells the surrounding code that it wishes to start reading the
 *  message identified by "msg" from its start.
 *
 *  The next call to ABCSP_TXMSG_GETBUF() is expected to obtain the first
 *  raw message bytes from "msg".
 */
void CsrAbcspTxMsgInitRead(void *msg);

/****************************************************************************
 * NAME
 *      ABCSP_TXMSG_LENGTH  -  how long is a transmit message
 *
 * SYNOPSIS
 *      CsrUint32 ABCSP_TXMSG_LENGTH(ABCSP_TXMSG *msg);
 *
 * RETURNS
 *      The number of bytes in the message "msg".
 */
CsrUint32 CsrAbcspTxMsgLength(void *msg);

/****************************************************************************
 * NAME
 *      ABCSP_TXMSG_GETBUF  -  access raw message bytes in a message
 *
 * SYNOPSIS
 *      CsrUint8 *ABCSP_TXMSG_GETBUF(ABCSP_TXMSG *msg, CsrUint32 *buflen);
 *
 * RETURNS
 *  The address of a buffer containing the next raw message bytes to be
 *  read from "msg", or address zero (NULL) if all of the bytes have been
 *  read.
 *
 *      If a buffer is returned its size is written at "buflen".
 */
CsrUint8 *CsrAbcspTxMsgBufGet(void *msg, CsrUint32 *buflen);

/****************************************************************************
 * NAME
 *      ABCSP_TXMSG_TAKEN  -  tell message how many bytes have been read
 *
 * SYNOPSIS
 *      void ABCSP_TXMSG_TAKEN(ABCSP_TXMSG *msg, CsrUint32 ntaken);
 *
 * FUNCTION
 *      Tells surrounding code that the abcsp library has read "ntaken"
 *      bytes from the buffer obtained from the preceding call to
 *      ABCSP_TXMSG_GETBUF().
 */
void CsrAbcspTxMsgTaken(void *msg, CsrUint32 ntaken);

/****************************************************************************
 * NAME
 *      ABCSP_TXMSG_DONE  -  signal that message has been delivered
 *
 * SYNOPSIS
 *      void ABCSP_TXMSG_DONE(ABCSP_TXMSG *msg);
 *
 * FUNCTION
 *  Tells the surrounding code that the abcsp library has finished with
 *  "msg".  For unreliable messages this means it has been sent to the
 *  UART.  For reliable messages this means the peer BCSP stack has
 *  acknowledged reception of the message.
 */
void CsrAbcspTxMsgDone(void *msg, abcsp *_this);

/****************************************************************************
 * NAME
 *      ABCSP_REQ_PUMPTXMSGS  -  request external code call CsrAbcspPumpTxMsgs
 *
 * SYNOPSIS
 *      void ABCSP_REQ_PUMPTXMSGS(void);
 *
 * FUNCTION
 *  Tells external code that there is work to be done on the abcsp
 *  library's transmit path, and requests that it make a call to
 *  CsrAbcspPumpTxMsgs() at its earliest convenience.
 *
 * NOTE
 *      This macro must not be wired directly to CsrAbcspPumpTxMsgs() or the
 *      code will go re-entrant and bomb.  This function should normally set
 *      a flag that should provoke a call to CsrAbcspPumpTxMsgs() after the
 *      current call into the abcsp library has returned.
 */

void CsrAbcspReqPumpTxMsgs(void);
/****************************************************************************
 * NAME
 *      ABCSP_RXMSG_DESTROY  -  destroy a abcsp receive message
 *
 * SYNOPSIS
 *      void ABCSP_RXMSG_DESTROY(ABCSP_RXMSG *m);
 *
 * FUNCTION
 *      Destroys the message identified by the message reference "m".
 *
 *  All resources identified by "m" are no longer of interest to the
 *  abcsp library.
 */

void CsrAbcspRxMsgDestroy(ABCSP_RXMSG *m);

#ifdef __cplusplus
}
#endif

#endif
