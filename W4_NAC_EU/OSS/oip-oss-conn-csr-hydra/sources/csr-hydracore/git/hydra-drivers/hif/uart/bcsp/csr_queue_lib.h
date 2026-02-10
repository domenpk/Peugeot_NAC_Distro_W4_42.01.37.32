#ifndef CSR_QUEUE_LIB_H__
#define CSR_QUEUE_LIB_H__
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
#include "csr_transport.h"

#ifdef __cplusplus
extern "C" {
#endif


/************************************************************************
 *
 *    FUNCTION:
 *        Generate Message queue structure
 *         This should be used for storing the queues in sequences
 *
 *
 *    RETURN:
 *        0 = fail to place message onto queue
 *        1 = success
 ***************************************************************************/
CsrUint8 CsrQueueMake(TXMSG **theQueue, void *msg, CsrUint8 chan, CsrUint8 rel);


/***************************************************************************
 *
 *    FUNCTION:
 *        Take a message from the queue,
 *           and remove the message from the queue
 *
 *    RETURN.
 *        If message is available return pointer to message
 *         ELSE
 *        return NULL pointer.
 *****************************************************************************/
TXMSG *CsrQueueMsgTake(TXMSG **QStart);


/****************************************************************************
 *
 * FUNCTION
 *        Free the message holding structure and returns the orginale
 *          message, chan, rel values.
 *****************************************************************************/
void CsrQueueDestroy(TXMSG **q, void **msg, CsrUint8 *chan, CsrUint8 *rel);


/****************************************************************************
 *
 *    FUNCTION:
 *        Put the received structure onto the ABCSP queue
 *
 *    RETURN.
 *        NON
 *****************************************************************************/
void CsrQueueMsgStore(TXMSG **theQueue, TXMSG *m);


/****************************************************************************
 *
 * RETURNS
 *        The number of messages stored in the queue "q".
 *
 *****************************************************************************/
CsrUint16 CsrQueueLength(TXMSG *q);

#ifdef __cplusplus
}
#endif

#endif
