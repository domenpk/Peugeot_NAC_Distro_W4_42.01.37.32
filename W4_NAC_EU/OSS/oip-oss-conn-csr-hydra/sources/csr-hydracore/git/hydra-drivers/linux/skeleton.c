/*
 * Hydra drivers -- skeleton service driver (for Linux).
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
#include <linux/kernel.h>

#include <hydra/service_driver.h>

#include <oska/trace.h>

static int service_class = -1;
static int service_auto_enable = 1;

module_param_named(class, service_class, int, 0444);
MODULE_PARM_DESC(class,
		 "Service class (e.g. BT: 0x400, WLAN: 0x800), default is BT");
module_param_named(auto_enable, service_auto_enable, int, 0444);
MODULE_PARM_DESC(auto_enable, "Auto enable service upon entry");

static void skeleton_entry(struct hydra_service *service)
{
	int ret = 0;
	char *name;

	os_trace_info("skeleton: S%d: entry", hydra_service_get_sid(service));

	name = hydra_service_get_fw_subdir(service);
	os_trace_info("skeleton: S%d: fw_subdir: %s", hydra_service_get_sid(service), name);

	if (service_auto_enable){
#ifdef HYDRA_NO_SECONDARY_HIF
        ret = hydra_service_enable_nomap(service);
#else
		ret = hydra_service_enable(service);
#endif
	}

	if (ret < 0)
		os_trace_err("skeleton: S%d: enable failed (%d)",
			     hydra_service_get_sid(service), ret);
}

static void skeleton_exit(struct hydra_service *service)
{
	os_trace_info("skeleton: S%d: exit", hydra_service_get_sid(service));

	hydra_service_disable(service);
}
static void skeleton_event(struct hydra_service          *service,
			   enum hydra_service_event_type event)
{
	switch (event) {
	case HYDRA_SERVICE_EVENT_CRASH:
		pr_info("skeleton: S%d: event %d", hydra_service_get_sid(
				service), event);
		break;
	default:
		pr_info("skeleton: Unknown Event");
		break;
	}
}

struct hydra_service_driver skeleton_driver = {
	.name  = "skeleton",
	.class = HYDRA_SERVICE_CLASS_BLUETOOTH,
	.entry = skeleton_entry,
	.exit  = skeleton_exit,
	.event = skeleton_event,
};

static int hydra_skeleton_init(void)
{
	os_trace_info("CSR Hydra skeleton service driver");

	if (service_class != -1) {
		skeleton_driver.class = (uint16_t)service_class;
		os_trace_info("claim class 0x%x", service_class);
	}
	return hydra_service_driver_register(&skeleton_driver);
}
module_init(hydra_skeleton_init);

static void hydra_skeleton_exit(void)
{
	os_trace_info("CSR Hydra skeleton service driver exit");

	hydra_service_driver_unregister(&skeleton_driver);
}
module_exit(hydra_skeleton_exit);

MODULE_DESCRIPTION("Qualcomm Hydra skeleton service driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");
