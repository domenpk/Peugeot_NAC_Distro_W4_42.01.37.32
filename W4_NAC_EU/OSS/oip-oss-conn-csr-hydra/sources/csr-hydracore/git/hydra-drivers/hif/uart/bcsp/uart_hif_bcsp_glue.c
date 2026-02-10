/*
 * Hydra drivers -- UART HIF BCSP Interface driver
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
 *
 * The platform specific calls should be of the format Uartvrv_*()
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
 */

#include <oska/trace.h>
#include "csr_abcsp.h"
#include "uart_hif_bcsp_glue.h"


struct bcsp_glue {
    struct hydra_uart_hif *uhif;
    abcsp *CsrAbcspInstanceData;
};

int bcsp_glue_proto_init(struct hydra_uart_hif *uhif)
{
    abcsp *CsrAbcspInstanceData;
    struct bcsp_glue *bg;
    int result;

    os_trace_dbg("bcsp: Protocol Init");
    CsrAbcspInstanceData = (abcsp *)os_alloc(sizeof(abcsp));
    bg = (struct bcsp_glue *)os_alloc(sizeof(struct bcsp_glue));

    bg->uhif = uhif;
    bg->CsrAbcspInstanceData = CsrAbcspInstanceData;
    CsrAbcspInstanceData->Drv_Instance = (void *)bg;
    uhif->CsrUartInstanceData = (void *)bg;

    result = CsrAbcspInit(CsrAbcspInstanceData);
    return result;
}

void bcsp_glue_proto_exit(struct hydra_uart_hif *uhif)
{
    struct bcsp_glue *bg;

    os_trace_dbg("bcsp: Protocol Exit");
    bg = (struct bcsp_glue *)uhif->CsrUartInstanceData;
    CsrAbcspDeinit(bg->CsrAbcspInstanceData);

    os_free(bg->CsrAbcspInstanceData);
    os_free(bg);

    uhif->CsrUartInstanceData = NULL;
}

uint32_t bcsp_glue_TxMsgSend(unsigned char *buf, unsigned int buflen, unsigned char chan, void *InstanceData)
{
    struct bcsp_glue *bg;
    struct bcsp_msg_structure msg;

    bg = (struct bcsp_glue *)InstanceData;
    msg.buf = os_alloc(buflen);
    if(msg.buf)
    {
        memcpy(msg.buf,buf,buflen);
        msg.buflen = buflen;
        msg.chan = chan;
        msg.dex = 0;
        if(CsrAbcspMsgSend(&msg, chan, 1, bg->CsrAbcspInstanceData)) {// TRANSPORT_CHANNEL_HCI = 5 (HCI)
            return true;
        } else {
            os_free(msg.buf);
        }
    }
    return false;
}

uint32_t bcsp_glue_RxBytesDeliver(unsigned char *buf, unsigned int len, void *InstanceData)
{
    uint32_t bytesConsumed;
    struct bcsp_glue *bg;

    bg = (struct bcsp_glue *)InstanceData;
    bytesConsumed = csrAbcspUartBytesDeliver(buf, len, bg->CsrAbcspInstanceData);
    return bytesConsumed;
}


bool bcsp_uart_drv_tx(const char* thedata, unsigned len, unsigned* bytes_written, void *bg)
{
    struct bcsp_glue *bglue = (struct bcsp_glue *)bg;
    bool ret;

    ret = UartDrv_Tx(thedata, len, bytes_written, bglue->uhif);
    return ret;
}

void bcsp_uart_drv_rx(unsigned char* buf, unsigned int length, unsigned char chan, void *bg)
{
    struct bcsp_glue *bglue = (struct bcsp_glue *)bg;
    uart_hif_read_complete(buf, length, chan, bglue->uhif);
}

void bcsp_uart_drv_tx_msg_q_clean(void *bg)
{
    struct bcsp_glue *bglue = (struct bcsp_glue *)bg;
    uart_hif_tx_msg_q_clean(bglue->uhif);
}

void bcsp_uart_drv_start_next_packet(void *bg)
{
    struct bcsp_glue *bglue = (struct bcsp_glue *)bg;
    start_next_packet(bglue->uhif);
}

void bcsp_uart_drv_tx_done(void *bg)
{
    struct bcsp_glue *bglue = (struct bcsp_glue *)bg;
    bglue->uhif->already_writing = false;
}
