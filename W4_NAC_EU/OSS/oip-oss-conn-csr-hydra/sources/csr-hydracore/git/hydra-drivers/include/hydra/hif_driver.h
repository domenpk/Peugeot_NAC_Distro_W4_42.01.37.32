/*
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
#ifndef HIF_DRIVER_H
#define HIF_DRIVER_H

#include <oska/types.h>
#include <oska/list.h>

#include <hydra/types.h>

/**
 * A HIF driver.
 */

struct hydra_device {
	struct device        dev;
	struct hydra_service *service;
	int                  info;
};

struct hydra_driver {
	struct device_driver        driver;
	struct hydra_service_driver *service_driver;
};
struct hydra_hif_bus_driver {
	struct device_driver    driver;
	struct hydra_hif_driver *hif_driver;
};

#define to_hif_driver(drv) (container_of((drv), struct hydra_hif_bus_driver, driver)->hif_driver)
#define to_service(dev) (container_of((dev), struct hydra_device, dev)->service)
#define to_service_driver(drv) (container_of((drv), struct hydra_driver, driver)->service_driver)


struct hydra_device *hydra_hif_device_create(struct hydra_service *service,
					     struct device        *parent);


#if !defined(linux) || !defined(__KERNEL__)

int hydra_hif_driver_register(struct hydra_hif_driver *driver);

#else

int __must_check __hydra_hif_driver_register(struct hydra_hif_driver *driver,
					     struct module           *module,
					     const char              *mod_name);

/**
 * registers secondary hif driver on to hif bus.
 *
 * @param hif_driver          hif driver stcuture..
 */
static inline int __must_check hydra_hif_driver_register(struct hydra_hif_driver *driver)
{
	return __hydra_hif_driver_register(driver, THIS_MODULE, KBUILD_MODNAME);
}

#endif


void hydra_hif_driver_unregister(struct hydra_hif_driver *hif_driver);
int hydra_hif_bus_register(void);
void hydra_hif_bus_unregister(void);
struct hydra_hif_driver {
	/**
	 * Name of the driver.
	 *
	 * This is a short name for the driver.  It should contain only
	 * letters, numbers, underscores and hyphens.
	 */
	const char          *name;

	enum hydra_hif_type type;
	/**
	 * Service class.
	 *
	 * The service class is used to find a suitable service driver for
	 * this service.
	 */

	int               (*entry)(struct hydra_hif_driver *hif_drv);
	void              (*exit)(struct hydra_hif_driver *hif_drv);
	void              (*suspend)(struct hydra_hif_driver *hif_drv);
	void              (*resume)(struct hydra_hif_driver *hif_drv);
	struct hydra_hif  *hif;
	struct hydra_chip *chip;

	void              *driver_data;
	void              *priv;
};





#endif
