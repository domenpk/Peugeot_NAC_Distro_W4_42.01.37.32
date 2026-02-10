/*
 * Hydra drivers -- Core library for POSIX platforms.
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <hydra/chip_driver.h>
#include <hydra/posix/core.h>
#include <hydra/generic.h>
#include "core_internal.h"

int hydra_posix_core_setup(enum hydra_chip_driver_mode mode)
{
	int ret;

	ret = hydra_chip_driver_setup(mode);
	if (ret < 0)
		goto err_chip_driver;
	ret = hydra_generic_driver_module_setup();
	if (ret < 0)
		goto err_generic;
	ret = hydra_ptap_tcp_setup();
	if (ret < 0)
		goto err_ptap;
	return 0;

err_ptap:
	hydra_generic_driver_module_shutdown();
err_generic:
	hydra_chip_driver_shutdown();
err_chip_driver:
	return ret;
}

void hydra_posix_core_shutdown(void)
{
	hydra_ptap_tcp_shutdown();
	hydra_generic_driver_module_shutdown();
	hydra_chip_driver_shutdown();
}
