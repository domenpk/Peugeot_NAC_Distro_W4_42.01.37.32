#ifndef CSR_ABCSP_INTERFACE_H__
#define CSR_ABCSP_INTERFACE_H__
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

#ifdef __cplusplus
extern "C" {
#endif

#define ABCSP_FRAME_SIZE_TEMP            (2048)

/* Note that the ABCSP RX / TX also should hold the size of the SDP
 * records */

/* Holds the TX slip buffer size for tx data*/
#define ABCSP_TXMSG_MAX_PAYLOAD_LEN      ((ABCSP_FRAME_SIZE_TEMP * 2) + 14)

/* If a received message payload is greater than ABCSP_MAX_MSG_LEN the
 * messages is discarded without further notis */
#define ABCSP_RXMSG_MAX_PAYLOAD_LEN      ((ABCSP_FRAME_SIZE_TEMP * 2) + 14)

/* The #define ABCSP_MAX_MSG_LEN sets the maximum number of bytes that
 * can be carried in a bcsp message payload.  This must be 4095 or
 * smaller.  All real systems use messages much smaller than this.
 * The abcsp library PANIC()s if an attempt is made to send a message
 * with a payload larger than this value.  See
 * ABCSP_RXMSG_MAX_PAYLOAD_LEN */
#define ABCSP_MAX_MSG_LEN                (ABCSP_FRAME_SIZE_TEMP + 14)

#ifdef __cplusplus
}
#endif

#endif
