/*
 * Hydra drivers -- proxy service driver (for Linux).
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
#include <hydra/service.h>
#include <hydra/service_driver.h>

#include <oska/trace.h>

static void hydra_linux_proxy_entry(struct hydra_service *service)
{
	pr_info("proxy: S%d: entry", service->sid);

	ptap_service_driver_entered(service);
}

static void hydra_linux_proxy_exit(struct hydra_service *service)
{
	pr_info("proxy: S%d: exit", service->sid);

	ptap_service_driver_exited(service);
}

struct hydra_service_driver linux_proxy_driver = {
	.name  = "linux_proxy",
	.class = HYDRA_SERVICE_CLASS_BLUETOOTH,
	.entry = hydra_linux_proxy_entry,
	.exit  = hydra_linux_proxy_exit,
};

static int hydra_linux_proxy_init(void)
{
	return hydra_service_driver_register(&linux_proxy_driver);
}
module_init(hydra_linux_proxy_init);

static void hydra_linux_proxy_cleanup(void)
{
	hydra_service_driver_unregister(&linux_proxy_driver);
}
module_exit(hydra_linux_proxy_cleanup);

MODULE_DESCRIPTION("Qualcomm Hydra proxy service driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");