#ifndef CSR_ABCSP_CONFIG_RXMSG_H__
#define CSR_ABCSP_CONFIG_RXMSG_H__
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

/* Use #defines rather than typedefs to aid portability.  The abcsp code
 * treats these types as opaque references, so void* is appropriate. */

#include "csr_abcsp_intf_hl.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef ABCSP_RXMSG
#define ABCSP_RXMSG             void
#endif

/* The maximum length of the payload field of a received BCSP packet.
 *
 * A check is made on the payload length field in received BCSP headers
 * and any that declare a payload length greater than this value are
 * consumed and discarded without bothering the ABCSP_RXMSG_*()
 * functions.  It is presumed the length value is invalid because of UART
 * line corruption.  If this value is #defined then its value must be set
 * with knowledge of the transmit packet length settings on the peer.
 * This length excludes the BCSP header and possible CRC.
 *
 * If this value is not #defined then no check or limit on the length of packets
 * is imposed. */


/****************************************************************************
 * NAME
 *      ABCSP_DELIVERMSG  -  pass abcsp message to higher level code
 *
 * SYNOPSIS
 *      void ABCSP_DELIVERMSG(abcsp *_this, ABCSP_RXMSG *msg, CsrUint32 chan, CsrUint32 rel);
 *
 * FUNCTION
 *  Passes the BCSP message "msg" up to higher level code.  The message
 *  was received on BCSP channel "chan".  If the message was received on
 *  the reliable BCSP path then "rel" is 1, else it is 0.
 *
 *  This function only passes a reference to the message to the higher
 *  level code.  The reference was obtained by a previous call to
 *  ABCSP_RXMSG_CREATE() - see config_rxmsg.h.  This call indicates that
 *  the abcsp library passes all control of the message back to external
 *  code.
 */
#define ABCSP_DELIVERMSG(m, c, r, x)    CsrUartBcspMsgRx(m, x)


/****************************************************************************
 * NAME
 *      ABCSP_RXMSG_DESTROY  -  destroy a abcsp receive message
 *
 * SYNOPSIS
 *      void ABCSP_RXMSG_DESTROY(abcsp *_this, ABCSP_RXMSG *m);
 *
 * FUNCTION
 *      Destroys the message identified by the message reference "m".
 *
 *  All resources identified by "m" are no longer of interest to the
 *  abcsp library.
 */

#define ABCSP_RXMSG_DESTROY(m)    CsrAbcspRxMsgDestroy(m)

#ifdef __cplusplus
}
#endif

#endif
