#ifndef CSR_ABCSP_CONFIG_EVENT_H__
#define CSR_ABCSP_CONFIG_EVENT_H__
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

#include "csr_abcsp_prototype.h"

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
 * NAME
 *      ABCSP_EVENT  -  report an event from the abcsp code
 *
 * SYNOPSIS
 *      void ABCSP_EVENT(CsrUint32 e);
 *
 * FUNCTION
 *      Reports the occurrence of the event "e".   Values for "e" are
 *  given in abcsp_events.h.
 *
 * NOTE
 *  It is acceptable to #define ABCSP_EVENT() to be nothing.  This should
 *  cause all calls to the macro to drop silently from the code.
 */

#define ABCSP_EVENT(n)           CsrAbcspEvent(n)


/****************************************************************************
 * NAME
 *      ABCSP_REQ_PUMPTXMSGS  -  request external code call CsrAbcspPumpTxMsgs
 *
 * SYNOPSIS
 *      void ABCSP_REQ_PUMPTXMSGS( abcsp *_this );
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

#define ABCSP_REQ_PUMPTXMSGS(t)   CsrAbcspPumpTxMsgsOut(t)

#ifdef __cplusplus
}
#endif

#endif
