/*
 * Linux kernel module support.
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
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

#include <oska/all.h>
#include <oska/list.h>
#include <oska/refcount.h>
#include <oska/version.h>

#define OSKA_EXPORT_SYM EXPORT_SYMBOL

OSKA_EXPORT_SYM(os_list_init);
OSKA_EXPORT_SYM(os_list_empty);
OSKA_EXPORT_SYM(os_list_add_tail);
OSKA_EXPORT_SYM(os_list_add_head);
OSKA_EXPORT_SYM(os_list_del);
OSKA_EXPORT_SYM(os_list_head);
OSKA_EXPORT_SYM(os_list_tail);
OSKA_EXPORT_SYM(os_list_end);
OSKA_EXPORT_SYM(os_list_find);
OSKA_EXPORT_SYM(os_list_for_each);

OSKA_EXPORT_SYM(os_refcount_init);
OSKA_EXPORT_SYM(os_refcount_destroy);
OSKA_EXPORT_SYM(os_refcount_get);
OSKA_EXPORT_SYM(os_refcount_put);

MODULE_DESCRIPTION("Operating System Kernel Abstraction");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");
MODULE_VERSION(OSKA_RELEASE);
