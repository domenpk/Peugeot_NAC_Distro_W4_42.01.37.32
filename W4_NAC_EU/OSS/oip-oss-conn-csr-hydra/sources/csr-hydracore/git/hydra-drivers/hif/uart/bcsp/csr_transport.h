#ifndef CSR_TRANSPORT_H__
#define CSR_TRANSPORT_H__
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

/* Message struct used when data is sent/received to/from the host controller */
struct bcsp_msg_structure {
	CsrUint8  *buf;
	CsrUint32 buflen;
	CsrUint32 dex;
	CsrUint8  chan;
};

#define TYPEDEF typedef
TYPEDEF struct txmsg {
	struct txmsg     *next;
	struct bcsp_msg_structure m;    /* The message (reference) itself. */
	CsrUint8         chan; /* BCSP channel. */
	CsrUint8         seq;  /* Sequence number. */
} TXMSG;
#undef TYPEDEF

#ifndef DRV_BCSP_SPLIT
/* Definitions for transport channels */

/* Send primitive on a unreliable channel */
#define TRANSPORT_UNRELIABLE_CHANNEL         (0)

/* Send primitive on a reliable channel */
#define TRANSPORT_RELIABLE_CHANNEL           (1)

#define TRANSPORT_CHANNEL_BCCMD              (2)
#define TRANSPORT_CHANNEL_HQ                 (3)
#define TRANSPORT_CHANNEL_DM                 (4)
#define TRANSPORT_CHANNEL_HCI                (5)
#define TRANSPORT_CHANNEL_ACL                (6)
#define TRANSPORT_CHANNEL_SCO                (7)
#define TRANSPORT_CHANNEL_L2CAP              (8)
#define TRANSPORT_CHANNEL_RFCOMM             (9)
#define TRANSPORT_CHANNEL_SDP                (10)
#define TRANSPORT_CHANNEL_DFU                (12)
#define TRANSPORT_CHANNEL_VM                 (13)
#define TRANSPORT_CHANNEL_VENDOR             (14)

/* Defines for setting/resetting the msb of the handle for downstream/upstream primitives */
#define TRANSPORT_HANDLE_ON_CHIP_FLAG_SET    (0x8000)
#define TRANSPORT_HANDLE_ON_CHIP_FLAG_RESET  (0x7FFF)

/* Definitions of transport types */
#define TRANSPORT_TYPE_UNKNOWN               (0x0)
#define TRANSPORT_TYPE_BCSP                  (0x1)
#define TRANSPORT_TYPE_USB                   (0x2)
#define TRANSPORT_TYPE_H4_UART               (0x3) /* Unsupported - Use the H4DS protocol */
#define TRANSPORT_TYPE_H5_THREE_WIRE         (0x6) /* Unsupported - Use the BCSP protocol */
#define TRANSPORT_TYPE_H4_DS                 (0x7)
#define TRANSPORT_TYPE_TYPE_A                (0x8)
#define TRANSPORT_TYPE_PIPE                  (0x9)
#define TRANSPORT_TYPE_RAW                   (0xA) /* Raw - internal usage only */
#define TRANSPORT_TYPE_H4_I                  (0xB)
#define TRANSPORT_TYPE_BLUEZ                 (0xC) /* BlueZ raw socket/device */

void *CsrHciTransportCreate(void *type);
#endif /* DRV_BCSP_SPLIT */

#ifdef __cplusplus
}
#endif


#endif /* CSR_TRANSPORT_H__ */
