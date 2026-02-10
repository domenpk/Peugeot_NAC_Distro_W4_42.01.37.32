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
#ifndef HYDRA_CHIP_DRIVER_H
#define HYDRA_CHIP_DRIVER_H

/**
 * @mainpage Hydra Drivers
 *
 * @section overview Overview
 *
 * The Hydra driver stack is a collection of drivers for Hydra
 * architecture chips. The three main types of driver are:
 *
 * - The low-level driver for the physical host interface (the @ref
 *   hif "HIF driver").
 *
 * - The driver providing the host interface independent API (the @ref
 *   chip_driver "chip driver").
 *
 * - The driver interfacing with a technology's protocol stack (the
 *   @ref service_driver "service driver").
 *
 * Also included is:
 *
 * - The chip manager which manages the chip's services and subsystems
 *   on behalf of the service drivers.
 * - An interface for test software and tools (@ref ptap "Packet taps").
 *
 * @section porting Porting Notes
 *
 * @subsection porting_driver_mgr Driver Manager
 *
 * The driver manager is collection of platform dependant code that is
 * responsible for starting and configuring all the hydra driver
 * modules.
 *
 * It should do the following steps in this order:
 *
 * - Call hydra_chip_driver_setup().
 * - Start the file server.
 * - Setup any service drivers.
 * - Add one or more HIFs by calling hydra_hif_add() or by setting-up
 *   any HIF drivers (e.g., hydra_sdio_driver_setup()).
 *
 * @subsection porting_service_drv_api Service Driver API
 *
 * Every platform must provide implementations of these functions to
 * support service drivers:
 *
 * - hydra_service_driver_register()
 * - hydra_service_driver_unregister()
 * - hydra_hif_create_child()
 * - hydra_hif_destroy_child()
 *
 * Generic (plaform-independent) implemenations of these functions are
 * available in generic/driver.h if no platform-specific code is
 * required.
 *
 * @subsection platforms Existing Platforms
 *
 * - @subpage linux "Linux"
 * - @subpage windows "Windows"
 * - @subpage posix "Posix (Linux userspace)"
 *
 * @section refs References
 *
 * - Hydra Driver Architecture
 *   (<a href="http://cognidox/CS-210209-DD">CS-210209-DD</a>)
 * - Hydra Host Software Architecture Diagram
 *   (<a href="http://cognidox/CS-212301-DD">CS-212301-DD</a>)
 */

/**
 * @defgroup chip_driver Chip Driver
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

enum hydra_chip_config_data {
	HYDRA_CHIP_DEEPSLEEP,
	HYDRA_CHIP_SDIO_FREQUENCY,
	USER_SPACE_FILE_SERVER,
	HYDRA_CRASH_RECOVERY,
	HYDRA_POLL_WAKE,
	HYDRA_IDLE_TIMEOUT,
	HYDRA_DISABLE_SNIFF,
	EEPROM_CACHING_FILE_LAYER,
};

#define INVALID_CONFIG_KEY 0xFFFFFFFF

/* Returns the value of a config key if it is valid, else 0 */
#define HYDRA_CONFIG_KEY_GET(k)   (((k) == INVALID_CONFIG_KEY) ? 0 : (k))

enum hydra_chip_driver_mode {
	HYDRA_CHIP_DRIVER_MODE_AUTO,
	HYDRA_CHIP_DRIVER_MODE_SEMIAUTO,
	HYDRA_CHIP_DRIVER_MODE_MANUAL,
	HYDRA_CHIP_DRIVER_MODE_DEFAULT = HYDRA_CHIP_DRIVER_MODE_AUTO,
};

extern enum hydra_chip_driver_mode hydra_chip_driver_mode;

int hydra_chip_driver_setup(enum hydra_chip_driver_mode mode);
void hydra_chip_driver_shutdown(void);
int hydra_chip_read_configkey(enum hydra_chip_config_data config_data);
#ifdef HYDRA_AUTOMATIC_COREDUMP
void hydra_coredump_init_workqueue(void);
void hydra_coredump_exit_workqueue(void);
#endif

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_CHIP_DRIVER_H */
