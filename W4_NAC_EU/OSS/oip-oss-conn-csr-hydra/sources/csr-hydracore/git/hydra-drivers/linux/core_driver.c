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
#include <hydra/secondary_hif.h>
#include <hydra/chip_driver.h>
#include <hydra/ccp.h>

static int hydra_bus_match(struct device *dev, struct device_driver *drv)
{
	struct hydra_service        *service = to_service(dev);
	struct hydra_service_driver *driver = to_service_driver(drv);

	if (service->class == driver->class) {
		service->driver = driver;
		return 1;
	}
	return 0;
}

static int hydra_bus_probe(struct device *dev)
{
	struct hydra_service        *service = to_service(dev);
	struct hydra_service_driver *driver = to_service_driver(dev->driver);

	driver->entry(service);
	return 0;
}

static int hydra_bus_remove(struct device *dev)
{
	struct hydra_service        *service = to_service(dev);
	struct hydra_service_driver *driver = to_service_driver(dev->driver);

	driver->exit(service);
	service->driver = NULL;
	return 0;
}

struct bus_type hydra_bus_type = {
	.name   = "hydra",
	.match  = hydra_bus_match,
	.probe  = hydra_bus_probe,
	.remove = hydra_bus_remove,
};

int __hydra_service_driver_register(struct hydra_service_driver *driver,
				    struct module *module, const char *mod_name)
{
	struct hydra_driver *hdrv;
	int                 ret;

	hdrv = kzalloc(sizeof(*hdrv), GFP_KERNEL);
	if (hdrv == NULL)
		return -ENOMEM;

	hdrv->driver.name     = driver->name;
	hdrv->driver.owner    = module;
	hdrv->driver.mod_name = mod_name;
	hdrv->driver.bus      = &hydra_bus_type;
	hdrv->service_driver = driver;

	ret = driver_register(&hdrv->driver);
	if (ret < 0) {
		kfree(hdrv);
		return ret;
	}
	driver->priv = hdrv;
	return 0;
}
EXPORT_SYMBOL(__hydra_service_driver_register);

void hydra_service_driver_unregister(struct hydra_service_driver *driver)
{
	struct hydra_driver *hdrv = driver->priv;

	driver_unregister(&hdrv->driver);
	kfree(hdrv);
	driver->priv = NULL;
}
EXPORT_SYMBOL(hydra_service_driver_unregister);

static ssize_t hydra_store_service_enable(struct device *dev,
					  struct device_attribute *attr,
					  const char *buf, size_t count)
{
	struct hydra_service *service = to_service(dev);
	int                  enable;
	int                  ret;
	OS_UNUSED_PARAMETER(attr);

	if (sscanf(buf, "%d", &enable) < 1)
		return -EINVAL;

	os_trace_info("hydra: S%d: store_enable(%d)", hydra_service_get_sid(service), enable);

	if (enable)
		ret = hydra_service_enable_nomap(service);
	else
		ret = hydra_service_disable(service);
	if (ret < 0)
		os_trace_err("hydra: S%d: enable(%d) failed (%d)", hydra_service_get_sid(service), enable, ret);

	return (ret < 0) ? ret : (ssize_t)strnlen(buf, count);
}

struct hydra_service_info_show_arg {
	int  size;
	char *buf;
};


static void hydra_service_info_show(struct os_list_node *node, void *arg)
{
	struct hydra_service               *service = (struct hydra_service *)node;
	struct hydra_service_info_show_arg *service_info_show_arg = arg;
	int                                written;
	const char                         *subsys_type_name;
	const char                         *level_name;

	if (service->service_info.populated) {
		subsys_type_name = hydra_ccp_subsys_type_to_string(service->subsys_type);
		written = scnprintf(service_info_show_arg->buf,
				  PAGE_SIZE,
				  "> subsys_type=%d (%s), hw_ver=%d (0x%x), fw_rom_ver=%d, fw_patch_ver=%d, ID_STRING=%s, class=0x%x, sid=%d\n",
				  service->subsys_type,
				  subsys_type_name,
				  service->service_info.hw_ver,
				  service->service_info.hw_ver,
				  service->service_info.fw_rom_ver,
				  service->service_info.fw_patch_ver,
				  service->service_info.ver_str,
				  service->class,
				  service->sid
				  );

		if (written > 0) {
			service_info_show_arg->size += written;
			service_info_show_arg->buf += written;
		} else
			os_trace_err("sprintf(service info) failed written = %d", written);
	}
	if (service->host_event_report_populated) {
		level_name = hydra_ccp_level_to_string(service->level);
		written = scnprintf(service_info_show_arg->buf,
				  PAGE_SIZE,
				  "EVENT REPORT: level=0x%x (%s), id=0x%x, CPU=0x%x, occur=0x%x, times=0x%x, arg(length=%d) = 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n",
				  service->level,
				  level_name,
				  service->id,
				  service->CPU,
				  service->occur,
				  service->times,
				  (int)service->host_event_report_arg_length,
				  service->host_event_report_arg[0],
				  service->host_event_report_arg[1],
				  service->host_event_report_arg[2],
				  service->host_event_report_arg[3],
				  service->host_event_report_arg[4],
				  service->host_event_report_arg[5],
				  service->host_event_report_arg[6],
				  service->host_event_report_arg[7],
				  service->host_event_report_arg[8],
				  service->host_event_report_arg[9],
				  service->host_event_report_arg[10],
				  service->host_event_report_arg[11],
				  service->host_event_report_arg[12],
				  service->host_event_report_arg[13],
				  service->host_event_report_arg[14],
				  service->host_event_report_arg[15]);
		if (written > 0) {
			service_info_show_arg->size += written;
			service_info_show_arg->buf += written;
		} else
			os_trace_err("sprintf(event report) failed written = %d", written);
	}
}

static ssize_t hydra_show_info(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct hydra_service_info_show_arg service_info_show_arg;
	OS_UNUSED_PARAMETER(dev);
	OS_UNUSED_PARAMETER(attr);

	service_info_show_arg.size = 0;
	service_info_show_arg.buf = buf;
	hydra_service_for_each(hydra_service_info_show, &service_info_show_arg);
	return service_info_show_arg.size;
}

static DEVICE_ATTR(info, S_IRUGO, hydra_show_info, NULL);
static struct attribute             *dev_attrs_info[] = {
	&dev_attr_info.attr,
	NULL,
};
static struct attribute_group       dev_attr_info_group = {
	.attrs = dev_attrs_info,
};
static const struct attribute_group *dev_attr_info_groups[] = {
	&dev_attr_info_group,
	NULL,
};

static DEVICE_ATTR(enable, S_IWUSR | S_IRUGO, NULL, hydra_store_service_enable);

static struct attribute             *dev_attrs[] = {
	&dev_attr_enable.attr,
	NULL,
};

static struct attribute_group       dev_attr_group = {
	.attrs = dev_attrs,
};

static const struct attribute_group *dev_attr_groups[] = {
	&dev_attr_info_group,
	&dev_attr_group,
	NULL,
};

static void hydra_device_release(struct device *dev)
{
	struct hydra_device *hdev = container_of(dev, struct hydra_device, dev);

	kfree(hdev);
}

static struct hydra_device *hydra_device_create_service(struct hydra_service *service,
							struct device        *parent)
{
	struct hydra_device *hdev;

	hdev = kzalloc(sizeof(*hdev), GFP_KERNEL);
	if (hdev) {
		dev_set_name(&hdev->dev, "%04x", service->bus_id);
		hdev->dev.parent  = parent;
		hdev->dev.bus     = &hydra_bus_type;
		hdev->dev.release = hydra_device_release;
		hdev->service = service;
	}
	return hdev;
}

#ifdef ANDROID_BUILD
static int hydra_usermodehelper_chown(char *path)
{
	int  ret = 0;
	char *argv[] = { "/system/bin/btumh", path, NULL };
	char *envp[] = { "HOME=/", "PATH=/sbin:/bin:/system/sbin:/system/bin", NULL };

	os_trace_info("usermodehelper called: %s %s", argv[0], argv[1]);
	ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
	if (ret != 0)
		os_trace_err("error in usermodehelper: %s, %i", path, ret);

	return ret;
}
#endif

int hydra_hif_create_child(struct hydra_hif *hif, struct hydra_service *service, bool is_hif)
{
	struct hydra_device  *hdev = NULL;
	int                  ret;
	struct secondary_hif *sec_hif = NULL;

	if (is_hif) {
		sec_hif = check_if_hif_exists(hif->chip, service->hif_type);
		if (sec_hif == NULL) {
			os_trace_err("check_if_hif_exists didnot fine the created sec hif");
			return -EINVAL;
		}
		hdev = hydra_hif_device_create(service, hif->os_device);
		if (hdev) {
			sec_hif->hif_device = &hdev->dev;
			ret = device_register(&hdev->dev);
			if (ret < 0) {
				os_trace_err("dev_reg failed");
				sec_hif->hif_device = NULL;
				kfree(hdev);
			}
			hif->destroy_sec_hif_device = hydra_hif_device_unregister;
		} else {
			os_trace_err("hdev is null ");
			ret = -ENOMEM;
		}
	} else {
		hdev = hydra_device_create_service(service, hif->os_device);
		if (hdev) {
			if (service->class == HYDRA_SERVICE_CLASS_BLUETOOTH)
				hdev->dev.groups = dev_attr_groups;
			else
				hdev->dev.groups = dev_attr_info_groups;
			service->os_device = &hdev->dev;
			ret = device_register(&hdev->dev);
#ifdef ANDROID_BUILD
			if (ret >= 0) {
				if (service->class == HYDRA_SERVICE_CLASS_BLUETOOTH) {
					int  len;
					char *path, *devpath;
					char *prefix = "/sys";
					char *suffix = "/enable";

					devpath = kobject_get_path(&hdev->dev.kobj, GFP_KERNEL);
					if (!devpath) {
						os_trace_err("can't get object path: %i", ret);
						ret = -ENOENT;
						goto exit;
					}

					len = strlen(prefix) + strlen(devpath) + strlen(suffix) + 1;
					path = kzalloc(len, GFP_KERNEL);
					if (path == NULL) {
						os_trace_err("can't create device path");
						kfree(devpath);
						ret = -ENOMEM;
						goto exit;
					}

					sprintf(path, "%s%s%s", prefix, devpath, suffix);
					hydra_usermodehelper_chown(path);
					kfree(devpath);
					kfree(path);
				}
			} else {
#else
			if (ret < 0) {
#endif
				service->os_device = NULL;
				kfree(hdev);
			}
		} else
			ret = -ENOMEM;
	}

#ifdef ANDROID_BUILD
exit:
#endif
	return ret;
}
EXPORT_SYMBOL(hydra_hif_create_child);

void hydra_hif_destroy_child(struct hydra_hif *hif, struct hydra_service *service, bool is_hif)
{
	struct secondary_hif *sec_hif = NULL;

	if (is_hif) {
		sec_hif = check_if_hif_exists(hif->chip, service->hif_type);
		if (sec_hif != NULL)
			if (sec_hif->hif_device != NULL) {
				device_unregister(sec_hif->hif_device);
				sec_hif->hif_device = NULL;
			}
	} else if (service->os_device) {
		device_unregister(service->os_device);
		service->os_device = NULL;
	}
}
EXPORT_SYMBOL(hydra_hif_destroy_child);

int hydra_bus_register(void)
{
	int ret;

	ret = bus_register(&hydra_bus_type);
	if (ret < 0)
		return ret;
	return 0;
}

void hydra_bus_unregister(void)
{
	bus_unregister(&hydra_bus_type);
}

void hydra_chip_log_system_error(void *os_device, int subsys, int level, int id, int cpu, int occur, int times)
{
	OS_UNUSED_PARAMETER(os_device);
	OS_UNUSED_PARAMETER(subsys);
	OS_UNUSED_PARAMETER(level);
	OS_UNUSED_PARAMETER(id);
	OS_UNUSED_PARAMETER(cpu);
	OS_UNUSED_PARAMETER(occur);
	OS_UNUSED_PARAMETER(times);
	/* This is a dummy function only useful in its windows counterpart */
}
