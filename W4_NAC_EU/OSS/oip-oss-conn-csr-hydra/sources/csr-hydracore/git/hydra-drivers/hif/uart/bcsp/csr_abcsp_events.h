#ifndef CSR_ABCSP_EVENTS_H__
#define CSR_ABCSP_EVENTS_H__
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

#ifdef __cplusplus
extern "C" {
#endif

void CsrAbcspEvent(CsrUint8 e);

/* Initialisation of the abcsp library has started. */
#define ABCSP_EVT_START             ((CsrUint8)(1))

/* Initialisation of the abcsp library has been completed. */
#define ABCSP_EVT_INITIATED         ((CsrUint8)(2))

/* The BCSP Link Establishment engine has established sync with its peer
 * and the choke has been removed locally.  Messages will now be accepted
 * by CsrAbcspMsgSend() and csrAbcspUartBytesDeliver(). */
#define ABCSP_EVT_LE_SYNC           ((CsrUint8)(3))

/* The BCSP Link Establishment engine has received confirmation from the peer
 * that it's in its "garrulous" state, so allowing generation of the sync-lost
 * event below. */
#define ABCSP_EVT_LE_CONF           ((CsrUint8)(4))

/* The BCSP Link Establishment engine has detected that the peer BCSP-LE
 * engine has restarted.  This presumably means that the peer BCSP stack
 * (or system) has been restarted.  A common local response would be to
 * restart (CsrAbcspInit()) the local BCSP stack. */
#define ABCSP_EVT_LE_SYNC_LOST      ((CsrUint8)(5))

/* An attempt has been made to use an uninitialised block of code.  This
 * should only mean that a call has been made to the abcsp library before
 * CsrAbcspInit() has been called. */
#define ABCSP_EVT_UNINITIATED       ((CsrUint8)(6))

/* The rx SLIP engine has established sync on the received byte stream. */
#define ABCSP_EVT_SLIP_SYNC         ((CsrUint8)(7))

/* The rx SLIP engine has lost sync on the received byte stream. */
#define ABCSP_EVT_SLIP_SYNC_LOST    ((CsrUint8)(8))

/* A message received by the BCSP stack has been discarded because the local
 * choke is applied.  This is a reasonable occurrence where the peer BCSP stack
 * has removed its choke (shortly) before the local choke is removed. */
#define ABCSP_EVT_RX_CHOKE_DISCARD ((CsrUint8)(9))

/* A message submitted to CsrAbcspMsgSend() has been rejected because the
 * local choke is applied. */
#define ABCSP_EVT_TX_CHOKE_DISCARD ((CsrUint8)(10))

/* A message submitted to CsrAbcspMsgSend() has been rejected because the
 * BCSP transmit window is full. */
#define ABCSP_EVT_TX_WINDOW_FULL_DISCARD ((CsrUint8)(11))

/* The header of a received message has declared its payload to be
 * longer than the limit set by the #define ABCSP_RXMSG_MAX_PAYLOAD_LEN
 * and the message is being discarded.  (See the #define's description
 * in abcsp.h.) */
#define ABCSP_EVT_OVERSIZE_DISCARD ((CsrUint8)(12))

/* A received reliable message has been rejected because its sequence
 * number is not that expected by the local BCSP stack. */
#define ABCSP_EVT_MISSEQ_DISCARD ((CsrUint8)(13))

/* A received message's header checksum has failed and the message is
 * being discarded. */
#define ABCSP_EVT_CHECKSUM       ((CsrUint8)(14))

/* A received message held fewer bytes than its header declared. */
#define ABCSP_EVT_SHORT_PAYLOAD  ((CsrUint8)(15))

/* A received message is being discarded because its CRC check failed. */
#define ABCSP_EVT_CRC_FAIL       ((CsrUint8)(17))

#ifdef __cplusplus
}
#endif

#endif  /* __ABCSP_EVENTS_H__ */
