/*
 * Hydra driver -- Linux platform service driver support.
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
#include <linux/device.h>
#include <oska/trace.h>

#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/hif_driver.h>

#define DRIVER_NAME_MAX 256

static int hydra_hif_bus_match(struct device *dev, struct device_driver *drv)
{
	struct hydra_service    *service;
	struct hydra_hif_driver *hif_driver;

	service = to_service(dev);
	hif_driver = to_hif_driver(drv);

	return service->hif_type == hif_driver->type;
}

static int hydra_hif_bus_probe(struct device *dev)
{
	struct hydra_service    *service = to_service(dev);
	struct hydra_hif_driver *hif_driver = to_hif_driver(dev->driver);

	hif_driver->hif = hydra_hif_create(hif_driver->type);
	if (hif_driver->hif == NULL) {
		os_trace_err("HydraHifBus:hydra_hif_create failed ");
		return -ENOMEM;
	}
	service->hif = hif_driver->hif;
	hif_driver->hif->chip = service->chip;
	return hif_driver->entry(hif_driver);
}

static int hydra_hif_bus_remove(struct device *dev)
{
	struct hydra_hif_driver *hif_driver = to_hif_driver(dev->driver);

	hif_driver->exit(hif_driver);
	return 0;
}
static void hydra_hif_device_release(struct device *dev)
{
	struct hydra_device *hdev = container_of(dev, struct hydra_device, dev);

	kfree(hdev);
}


struct bus_type hydra_hif_bus_type = {
	.name   = "hydra_hif",
	.match  = hydra_hif_bus_match,
	.probe  = hydra_hif_bus_probe,
	.remove = hydra_hif_bus_remove,
};



int __hydra_hif_driver_register(struct hydra_hif_driver *hif_driver,
				struct module *module, const char *mod_name)
{
	struct hydra_hif_bus_driver *hif_drv;
	int                         ret;

	hif_drv = kzalloc(sizeof(*hif_drv), GFP_KERNEL);
	if (hif_drv == NULL)
		return -ENOMEM;
	hif_drv->driver.name     = hif_driver->name;
	hif_drv->driver.owner    = module;
	hif_drv->driver.mod_name = mod_name;
	hif_drv->driver.bus      = &hydra_hif_bus_type;
	hif_drv->hif_driver      = hif_driver;
	ret = driver_register(&hif_drv->driver);
	if (ret < 0) {
		kfree(hif_drv);
		return ret;
	}
	hif_driver->priv = hif_drv;
	return 0;
}
EXPORT_SYMBOL(__hydra_hif_driver_register);

/**
 * Unregisters secondary hif driver from hif bus.
 *
 * @param hif_driver          hif driver stcuture..
 */
void hydra_hif_driver_unregister(struct hydra_hif_driver *hif_driver)
{
	struct hydra_hif_bus_driver *hdrv = hif_driver->priv;

	driver_unregister(&hdrv->driver);
	kfree(hdrv);
	hif_driver->priv = NULL;
}
EXPORT_SYMBOL(hydra_hif_driver_unregister);


void hydra_hif_device_unregister(struct secondary_hif *sec_hif)
{
	if (sec_hif->hif_device != NULL)
		device_unregister(sec_hif->hif_device);
}
EXPORT_SYMBOL(hydra_hif_device_unregister);
struct hydra_device *hydra_hif_device_create(struct hydra_service *service,
					     struct device        *parent)
{
	struct hydra_device *hdev = NULL;
	static unsigned int instance;
	char                hif_id[DRIVER_NAME_MAX];

	instance++;

	snprintf(hif_id, DRIVER_NAME_MAX, "%d", instance);
	hdev = kzalloc(sizeof(*hdev), GFP_KERNEL);
	if (hdev) {
		dev_set_name(&hdev->dev, "%s", hif_id);
		hdev->dev.parent  = parent;
		hdev->dev.bus     = &hydra_hif_bus_type;
		hdev->dev.release = hydra_hif_device_release;
		hdev->service = service;
	}
	return hdev;
}

int hydra_hif_bus_register(void)
{
	int ret;

	ret = bus_register(&hydra_hif_bus_type);
	if (ret < 0)
		return ret;
	return 0;
}

void hydra_hif_bus_unregister(void)
{
	bus_unregister(&hydra_hif_bus_type);
}
