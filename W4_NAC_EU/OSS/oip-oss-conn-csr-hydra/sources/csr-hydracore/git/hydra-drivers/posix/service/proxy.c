/*
 * Hydra drivers -- proxy driver used for user space service drivers (for Posix).
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <hydra/service.h>
#include <hydra/service_driver.h>

#include <oska/trace.h>

void ptap_service_driver_entered(struct hydra_service *service);
void ptap_service_driver_exited(struct hydra_service *service);

static void hydra_posix_proxy_entry(struct hydra_service *service)
{
	os_trace_info("posix_proxy: S%d: entry", service->sid);

	ptap_service_driver_entered(service);
}

static void hydra_posix_proxy_exit(struct hydra_service *service)
{
	os_trace_info("posix_proxy: S%d: exit", service->sid);

	ptap_service_driver_exited(service);
}

struct hydra_service_driver proxy_driver = {
	.name  = "posix_proxy",
	.class = HYDRA_SERVICE_CLASS_BLUETOOTH,
	.entry = hydra_posix_proxy_entry,
	.exit  = hydra_posix_proxy_exit,
};

int hydra_posix_proxy_setup(uint16_t class)
{
	proxy_driver.class = class;
	return hydra_service_driver_register(&proxy_driver);
}

void hydra_posix_proxy_shutdown(void)
{
	hydra_service_driver_unregister(&proxy_driver);
}
