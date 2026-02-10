/*****************************************************************************

 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.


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
#include "csr_pmem.h"
#include "csr_abcsp.h"
#include "csr_queue_lib.h"
//#include "csr_serial_com.h"
#include "csr_abcsp_config_rxmsg.h"
#include "csr_util.h"
//#include "csr_tm_bluecore_transport.h"
#include "csr_transport.h"
//#include "csr_tm_bluecore_transport_descriptor.h"
#include "bcsp_drv.h"
extern TXMSG *CsrAbcspQStart;
extern void CsrAbcspBgintSend(void);

#ifndef CSR_BCSP_RETRANSMISSION_TIMER
#define BCSP_HOST_LATENCY   3 /* ms */
#define MAX_PACKET_LENGTH   1025 /* bytes */
#define UART_BITS_PER_BYTE  11 /* 8 data + start + stop + even parity */

#define BCSP_REXMIT_PERIOD()  (((2 * 2 * UART_BITS_PER_BYTE * MAX_PACKET_LENGTH * 1000) / \
                                (CsrUartDrvGetBaudrate(CsrAbcspInstanceData.uartHandle) * 8) + \
                                2 * BCSP_HOST_LATENCY) * 1000)
#endif

static CsrBool CsrTransportBcspStart(void)
{
    CsrBool rv;

    CsrAbcspInit();
    rv = UartDrv_Start(CsrAbcspInstanceData.uartHandle, 0);

#ifndef CSR_BCSP_RETRANSMISSION_TIMER
    CsrAbcspInstanceData.retransmitTimerPeriod = BCSP_REXMIT_PERIOD();
#endif

    return rv;
}

static CsrBool CsrTransportBcspStop(void)
{
    CsrBool res = UartDrv_Stop(CsrAbcspInstanceData.uartHandle);
    CsrAbcspDeinit();
    return res;
}

static CsrUint16 CsrTransportBcspQuery(void)
{
    return TRANSPORT_TYPE_BCSP;
}

static void CsrTransportBcspMsgTx(void *arg)
{
    TXMSG *msg;

    msg = (TXMSG *) arg;

    CsrQueueMsgStore(&CsrAbcspQStart, msg);
    CsrAbcspBgintSend();
}

static void CsrTransportBcspMsgClean(void *arg)
{
    TXMSG *msg;

    msg = (TXMSG *) arg;

    ABCSP_RXMSG_DESTROY(msg);
}

static void CsrTransportBcspScoTx(void *scoData)
{
    MessageStructure msg;

    msg.buf = scoData;
    msg.buflen = (((CsrUint8 *) scoData)[2] + 3);  /* 3 = HCI_DATA_HEADER_SIZE + HCI_SCO_DATA_LEN_SIZE */

    CsrAbcspMsgSend(&msg, 7, TRANSPORT_CHANNEL_SCO);
}

static CsrBool CsrTransportBcspDriverRestart(CsrUint8 reset)
{
    CsrBool rv;

    rv = FALSE;

    if (CsrUartDrvStop(CsrAbcspInstanceData.uartHandle))
    {
        rv = UartDrv_Start(CsrAbcspInstanceData.uartHandle, reset);

#ifndef CSR_BCSP_RETRANSMISSION_TIMER
        CsrAbcspInstanceData.retransmitTimerPeriod = BCSP_REXMIT_PERIOD();
#endif
    }

    return rv;
}

static void CsrTransportBcspRestart(void)
{
    CsrAbcspDeinit();
    CsrAbcspInit();
}

static void CsrTransportBcspClose(void)
{
}

static struct CsrTmBlueCoreTransport _CsrTransportBcspType =
{
    CsrTransportBcspStart,
    CsrTransportBcspStop,
    CsrTransportBcspQuery,
    CsrTransportBcspMsgTx,
    NULL, /* msgrx */
    CsrTransportBcspMsgClean,
    CsrTransportBcspScoTx,
    CsrTransportBcspDriverRestart,
    CsrTransportBcspRestart,
    CsrTransportBcspClose,
    FALSE,
};
void *CsrBluecoreTransportBcsp = &_CsrTransportBcspType;

void CsrTmBlueCoreBcspInit(void **gash)
{
    CsrTmBlueCoreTransportInit(gash, CsrBluecoreTransportBcsp);
}

void CsrTmBlueCoreRegisterUartHandleBcsp(void *handle)
{
    CsrAbcspRegisterUartHandle(handle);
}
