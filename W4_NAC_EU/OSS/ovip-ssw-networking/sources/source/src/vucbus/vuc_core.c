/*
 *       Copyright (c) Continental AG and subsidiaries 2010.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <inc/vuc.h>

extern dev_t vuc_region;
extern struct class *vuc_class;
extern int vuc_bus_register(void);
extern void vuc_bus_unregister(void);
extern int vuc_rtp_register(void);
extern void vuc_rtp_unregister(void);
extern int vuc_class_create(void);
extern void vuc_class_destroy(void);
extern int vuc_region_create(void);
extern void vuc_region_destroy(void); 

int vuc_dev_register(struct device *dev)
{
	//struct vuc_data *drv_data = dev->driver_data;
	struct vuc_data * drv_data = NULL ;
	drv_data = (struct vuc_data *) dev->platform_data;

	dev_set_name(dev,"%s:%02x",drv_data->name,drv_data->channel_id);
	return device_register(dev);
}
EXPORT_SYMBOL_GPL(vuc_dev_register);

void vuc_dev_unregister(struct device *dev)
{
	device_unregister(dev);
}
EXPORT_SYMBOL_GPL(vuc_dev_unregister);

int __init vuc_init(void)
{
	int ret = 0;

	cdbg_notice("VUCBUS", "Initialize VUCBUS");
	ret = vuc_bus_register();
	if (ret) {
		cdbg_err("VUCBUS", "Failed to register vuc bus!");
		goto fail_bus;
	}

	ret = vuc_class_create();
	if (ret) {
		cdbg_err("VUCBUS", "Failed to create vuc class!");
		goto fail_class;
	}
	
	ret = vuc_region_create();
	if (ret) {
		cdbg_err("VUCBUS", "Failed to create vuc region!");
		goto fail_region;
	}
#ifndef CONFIG_CONTI_VUCDRV_PQ 
	cdbg_notice("VUCBUS", "Initialize VUCBUS");
	// If PQMGR test framework is enable, vuc_rtp driver must be disabled
	ret = vuc_rtp_register();
	if (ret) {
		cdbg_err("VUCBUS", "Failed to register vuc driver!");
		goto fail_drv;
	}
#else
	cdbg_notice("VUCBUS", "CONFIG_CONTI_VUCDRV_PQ is defined! - %s -", CONFIG_CONTI_VUCDRV_PQ);
#endif

	goto exit;

fail_drv:
	vuc_region_destroy();
fail_region:
	vuc_class_destroy();
fail_class:
	vuc_bus_unregister();
fail_bus:
exit:
	return ret;
}
 
void vuc_exit(void)
{
	vuc_rtp_unregister();
	vuc_region_destroy();
	vuc_class_destroy();
	vuc_bus_unregister();
}
