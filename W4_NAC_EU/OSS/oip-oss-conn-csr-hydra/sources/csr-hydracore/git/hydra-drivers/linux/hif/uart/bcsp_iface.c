/*
 * Hydra drivers -- UART HIF BCSP Interface driver
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
 *
 * The platform specific calls should be of the format Uartvrv_*()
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

#include "uart_hif_bcsp_glue.h"
#include <linux/module.h>

#ifndef VERSION
#define VERSION "1.0"
#endif
static struct uart_proto bcsp_proto = {
    .id             = BCSP,
    .init           = bcsp_glue_proto_init,
    .exit           = bcsp_glue_proto_exit,
    .TxMsgSend      = bcsp_glue_TxMsgSend,
    .RxBytesDeliver = bcsp_glue_RxBytesDeliver,
};

static int __init bcsp_glue_init(void)
{
    int res = 0;

    os_trace_dbg("%s",__FUNCTION__);
    res = uart_proto_init(&bcsp_proto);
    if(res < 0)
        os_trace_dbg("%s BCSP: protocol registration failed", __FUNCTION__);

    return res;
}

static void __exit bcsp_glue_exit(void)
{
    os_trace_dbg("%s",__FUNCTION__);
    uart_proto_exit(&bcsp_proto);
}

module_init(bcsp_glue_init);
module_exit(bcsp_glue_exit);

MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_DESCRIPTION("BCSP HYDRA UART GLUE driver ver " VERSION);
MODULE_VERSION(VERSION);
MODULE_LICENSE("Dual BSD/GPL");