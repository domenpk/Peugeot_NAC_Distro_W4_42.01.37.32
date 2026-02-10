/*
 * Hydra drivers -- SDIO HIF driver and SDIO HSP function driver module.
 *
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
 */
#include <linux/module.h>
#include <linux/init.h>

#include <hydra/sdio.h>

#define HYDRA_SDIO_EXPORT_SYM EXPORT_SYMBOL
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_card_add_func);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_card_del_func);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_func_create);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_func_destroy);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_func_map_q);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_func_unmap_q);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_func_active);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_func_idle);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_func_run);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_request_cancel);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_request_complete);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_request_dequeue);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_request_enqueue);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_request_requeue);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_hsp_suspend_card);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_hsp_resume_card);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_card_deep_sleep_timeout);
HYDRA_SDIO_EXPORT_SYM(hydra_sdio_card_wake);

static int __init hydra_sdio_module_init(void)
{
	return hydra_sdio_driver_setup();
}
module_init(hydra_sdio_module_init);

static void __exit hydra_sdio_module_exit(void)
{
	hydra_sdio_driver_shutdown();
}
module_exit(hydra_sdio_module_exit);
void setup_extra_driver_data(void *device, void **extra_drv_data)
{
	OS_UNUSED_PARAMETER(device);
	OS_UNUSED_PARAMETER(extra_drv_data);
	/* This is a dummy function, useful only in its Windows counterpart */
}
MODULE_DESCRIPTION("Qualcomm Hydra SDIO HIF driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");