/*
 * Core BT Type-A operations.
 *
 * Copyright (c) 2008-2015 The Linux Foundation. All rights reserved.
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
#include <linux/module.h>

#include <sdioemb/sdio_bt_a.h>
#include <sdioemb/version.h>

#define SDIOEMB_BTA_EXPORT_SYM EXPORT_SYMBOL

SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_setup);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_cleanup);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_start);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_stop);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_send);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_handle_interrupt);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_set_sleep_state);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_rx_on);
SDIOEMB_BTA_EXPORT_SYM(sdioemb_bt_a_rx_off);

MODULE_DESCRIPTION("Bluetooth Type-A library for Embedded SDIO device driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");
MODULE_VERSION(SDIOEMB_RELEASE_STR);
