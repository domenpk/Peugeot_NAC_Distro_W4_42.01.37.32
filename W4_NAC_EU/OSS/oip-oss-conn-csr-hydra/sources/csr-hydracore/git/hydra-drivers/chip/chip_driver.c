/*
 * Hydra driver -- chip driver.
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
#include <hydra/chip_driver.h>
#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/hostmsg.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/ptap.h>
#include <hydra/ptap_service_driver_api.h>
#include <hydra/version.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "chip_driver.tmh"
#endif

enum hydra_chip_driver_mode hydra_chip_driver_mode;

static const char * const mode_str[] = {
	"auto", "semi-auto", "manual",
};
int                         user_space_file_server;
/**
 * Setup (initialize) the chip driver.
 *
 * The chip driver must be setup before any HIF drivers can be added.
 *
 * @param mode The chip driver mode: auto, semi-auto or manual.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_chip_driver_setup(enum hydra_chip_driver_mode mode)
{
	int ret;

	os_trace_info("CSR Hydra chip driver v%d%s (%s mode)",
		      HYDRA_RELEASE, HYDRA_RELEASE_EXTRA, mode_str[mode]);
#if __GNUC__ > 4 || \
	(__GNUC__ == 4 && __GNUC_MINOR__ >= 9 )

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdate-time"
	os_trace_info("CSR Hydra chip driver built %s %s",
		      __DATE__, __TIME__);
#pragma GCC diagnostic pop

#else
	os_trace_info("CSR Hydra chip driver built %s %s",
		      __DATE__, __TIME__);
#endif

	user_space_file_server = hydra_chip_read_configkey(USER_SPACE_FILE_SERVER);
	if (user_space_file_server != 0 && user_space_file_server != 2) {
		user_space_file_server = 1;
		os_trace_info("hydra: userspace fileserver");
	} else
		os_trace_info("hydra: kernelspace fileserver");

	hydra_chip_driver_mode = mode;

	hydra_service_module_init();
	hydra_hif_module_init();

	ret = hydra_service_manager_module_setup();
	if (ret < 0)
		goto err_service_manager;
	ptap_service_driver_api_module_init();
#ifdef HYDRA_AUTOMATIC_COREDUMP
	hydra_coredump_init_workqueue();
#endif

	return 0;

err_service_manager:
	hydra_hif_module_cleanup();
	hydra_service_module_cleanup();
	return ret;
}

/**
 * Shutdown the chip driver.
 *
 * All HIFs must have been removed prior to calling this.
 */
void hydra_chip_driver_shutdown(void)
{
	ptap_service_driver_api_module_cleanup();
	hydra_service_manager_module_shutdown();
	hydra_hif_module_cleanup();
	hydra_service_module_cleanup();
#ifdef HYDRA_AUTOMATIC_COREDUMP
	hydra_coredump_exit_workqueue();
#endif
}
