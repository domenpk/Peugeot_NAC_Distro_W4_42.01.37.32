/*
 * Hydra drivers -- Chip driver Linux kernel module.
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

#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/ptap.h>
#include <hydra/chip_driver.h>
#include <hydra/service_driver.h>
#include <hydra/eeprom_cache.h>
#include <hydra/generic.h>
#include "core_internal.h"
#include <hydra/hif_driver.h>
#include <hydra/wakelock.h>
#include <hydra/isp_client.h>
/**
 * @page linux Linux Implementation Notes
 *
 * @section linux_driver_mgr Driver Manager
 *
 * - hydra_chip_driver_setup() is called by the hydra_core.ko module's
 *   module_init().
 *
 * - The file server will be a userspace daemon that is
 *   started/stopped by the distribution's service management
 *   infrastructure (sysvinit, upstart, systemd etc.).
 *
 * - Each service driver is a kernel module (e.g., hydra_skeleton.ko)
 *   and the service driver's setup function is called from the
 *   module_init() function.
 *
 * - Each HIF driver is a kernel module and will typically call
 *   hydra_hif_add() from the driver's probe() callback.  For SDIO,
 *   hydra_sdio_driver_setup() is called by hydra_sdio.ko's
 *   module_init() function.
 *
 * @section linux_service_drv_api Service Drivers
 *
 * The child devices managed by hydra_hif_create_child() and
 * hydra_hif_destroy_child() are created as devices on the virtual \em
 * hydra bus. hydra_service_driver_register() and
 * hydra_service_driver_unregister() register/unregister a hydra bus
 * driver.  This allows the Linux kernel's driver core to bind the
 * drivers to the devices in the usual way.
 */
#define HYDRA_CORE_EXPORT_SYM EXPORT_SYMBOL

HYDRA_CORE_EXPORT_SYM(hydra_mbuf_alloc);
HYDRA_CORE_EXPORT_SYM(hydra_mbuf_free);
HYDRA_CORE_EXPORT_SYM(hydra_mbuf_pull);
HYDRA_CORE_EXPORT_SYM(hydra_mbuf_push);
HYDRA_CORE_EXPORT_SYM(hydra_mbuf_put);
HYDRA_CORE_EXPORT_SYM(hydra_mbuf_alloc_atomic);
HYDRA_CORE_EXPORT_SYM(hydra_mbuf_reuse);

HYDRA_CORE_EXPORT_SYM(hydra_q_dequeue);
HYDRA_CORE_EXPORT_SYM(hydra_q_dir_string);

HYDRA_CORE_EXPORT_SYM(hydra_hif_add);
HYDRA_CORE_EXPORT_SYM(hydra_hif_add_secondary);
HYDRA_CORE_EXPORT_SYM(hydra_hif_del_secondary);
HYDRA_CORE_EXPORT_SYM(hydra_hif_add_debug);
HYDRA_CORE_EXPORT_SYM(hydra_hif_del_debug);
HYDRA_CORE_EXPORT_SYM(hydra_hif_complete);
HYDRA_CORE_EXPORT_SYM(hydra_hif_create);
HYDRA_CORE_EXPORT_SYM(hydra_hif_del);
HYDRA_CORE_EXPORT_SYM(hydra_hif_unref);
HYDRA_CORE_EXPORT_SYM(hydra_hif_dequeue);
HYDRA_CORE_EXPORT_SYM(hydra_hif_watchdog_reset_event_notification);

HYDRA_CORE_EXPORT_SYM(hydra_service_get_driver_data);
HYDRA_CORE_EXPORT_SYM(hydra_service_set_driver_data);
HYDRA_CORE_EXPORT_SYM(hydra_service_get_sid);
HYDRA_CORE_EXPORT_SYM(hydra_service_failed);
HYDRA_CORE_EXPORT_SYM(hydra_service_enable);
HYDRA_CORE_EXPORT_SYM(hydra_service_enable_nomap);
HYDRA_CORE_EXPORT_SYM(hydra_service_disable);
HYDRA_CORE_EXPORT_SYM(hydra_service_create_q_pair);
HYDRA_CORE_EXPORT_SYM(hydra_service_destroy_q_pair);
HYDRA_CORE_EXPORT_SYM(hydra_service_enqueue);
HYDRA_CORE_EXPORT_SYM(hydra_service_set_fw_subdir);
HYDRA_CORE_EXPORT_SYM(hydra_service_get_fw_subdir);

HYDRA_CORE_EXPORT_SYM(hydra_chip_suspend);
HYDRA_CORE_EXPORT_SYM(hydra_chip_resume);

HYDRA_CORE_EXPORT_SYM(ptap_service_driver_entered);
HYDRA_CORE_EXPORT_SYM(ptap_service_driver_exited);

HYDRA_CORE_EXPORT_SYM(hydra_wake_lock);
HYDRA_CORE_EXPORT_SYM(hydra_wake_unlock);
HYDRA_CORE_EXPORT_SYM(hydra_wake_lock_timeout);
HYDRA_CORE_EXPORT_SYM(hydra_is_wake_lock_active);
HYDRA_CORE_EXPORT_SYM(hydra_wake_lock_exit);
HYDRA_CORE_EXPORT_SYM(hydra_wake_lock_init);

HYDRA_CORE_EXPORT_SYM(hydra_isp_from_host_send);
HYDRA_CORE_EXPORT_SYM(hydra_isp_unregister);
HYDRA_CORE_EXPORT_SYM(hydra_isp_register);

HYDRA_CORE_EXPORT_SYM(hydra_service_cache_eeprom);

static int  chip_driver_mode = HYDRA_CHIP_DRIVER_MODE_DEFAULT;
static int  disable_deepsleep;
static int  sdio_frequency;
static int  us_file_server;
static int  poll_wake;
static int  idle_timeout;
static int  disable_sniff;
static int  disable_crash_recovery = 1;
static int  eeprom_cache_config_layer=2;
module_param_named(SDIOFrequency, sdio_frequency, int, 0444);
MODULE_PARM_DESC(SDIOFrequency, "SDIO Frequency (Enter frequency)");

module_param_named(mode, chip_driver_mode, int, 0444);
MODULE_PARM_DESC(mode, "chip driver mode (0 = auto, 1 = semi-auto, 2 = manual)");

module_param_named(DisableDeepsleep, disable_deepsleep, int, 0444);
MODULE_PARM_DESC(DisableDeepsleep, "disable deepsleep (0 = enable, 1 = disable)");

module_param_named(UserSpaceFileServer, us_file_server, int, 0444);
MODULE_PARM_DESC(UserSpaceFileServer, "Hydra fileserver (0 = in kernel, 1 = in userspace, 2 = in kernel in manual mode)");

module_param_named(DisableCrashRecovery, disable_crash_recovery, int, 0444);
MODULE_PARM_DESC(DisableCrashRecovery, "disable crash recovery (0: subsystem recover after crash, 1: no recovery)");

module_param_named(PollWake, poll_wake, int, 0444);
MODULE_PARM_DESC(PollWake, "Polled wake from deep sleep (0 = interrupt, 1 = poll)");
module_param_named(IdleTimeout, idle_timeout, int, 0444);
MODULE_PARM_DESC(IdleTimeout, "Deep sleep idle timeout (0 is default)");

module_param_named(ConfigLayer, eeprom_cache_config_layer, int, 0444);
MODULE_PARM_DESC(ConfigLayer, "Config for Layer on EEPROM to be Cached (2 is default, valid values between 1-15)");

#ifdef HYDRA_DEBUG
module_param_named(DisableSniff, disable_sniff, int, 0444);
MODULE_PARM_DESC(DisableSniff, "disable sniffed queues for test");
#endif

int hydra_chip_read_configkey(enum hydra_chip_config_data config_data)
{
	int ret = INVALID_CONFIG_KEY;

	switch (config_data) {
	case HYDRA_CHIP_DEEPSLEEP:
		ret = disable_deepsleep;
		break;
	case HYDRA_IDLE_TIMEOUT:
		ret = idle_timeout;
		break;
	case HYDRA_CHIP_SDIO_FREQUENCY:
		ret = sdio_frequency;
		break;
	case USER_SPACE_FILE_SERVER:
		ret = us_file_server;
		break;
	case HYDRA_CRASH_RECOVERY:
		ret = disable_crash_recovery;
		break;
	case HYDRA_POLL_WAKE:
		ret = poll_wake;
		break;
	case HYDRA_DISABLE_SNIFF:
		ret = disable_sniff;
		break;
	case EEPROM_CACHING_FILE_LAYER:/* User can change Layer number of config file in EEPROM to be cached*/
		if((eeprom_cache_config_layer<=15) && (eeprom_cache_config_layer >=1))
			ret = eeprom_cache_config_layer;
	default:
		break;
	}
	return ret;
}
HYDRA_CORE_EXPORT_SYM(hydra_chip_read_configkey);

static int __init hydra_core_module_init(void)
{
	int ret;

	ret = hydra_chip_driver_setup(chip_driver_mode);
	if (ret < 0)
		goto err_chip_driver;
	ret = hydra_bus_register();
	if (ret < 0)
		goto err_driver;
	ret = hydra_hif_bus_register();
	if (ret < 0)
		goto err_hif_driver;
	ret = hydra_ptap_device_setup();
	if (ret < 0)
		goto err_ptap;
	return 0;

err_ptap:
	hydra_hif_bus_unregister();
err_hif_driver:
	hydra_bus_unregister();
err_driver:
	hydra_chip_driver_shutdown();
err_chip_driver:
	return ret;
}
module_init(hydra_core_module_init);

static void __exit hydra_core_module_exit(void)
{
	hydra_ptap_device_shutdown();
	hydra_bus_unregister();
	hydra_hif_bus_unregister();
	hydra_chip_driver_shutdown();
}
module_exit(hydra_core_module_exit);

MODULE_DESCRIPTION("Qualcomm Hydra driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");