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

/* vuc bus functions */
static int vuc_match_device(struct device *dev, struct device_driver *drv)
{
	//struct vuc_data *tmp = dev->driver_data;
	struct vuc_data * tmp = NULL ;
	tmp = (struct vuc_data *) dev->platform_data ;

	return !strncmp(tmp->driver_name, drv->name, strlen(drv->name));
}

struct bus_type vuc_bus_type = {
	.name = "vuc",
	.match = vuc_match_device,
};
EXPORT_SYMBOL_GPL(vuc_bus_type);

int vuc_bus_register(void)
{
	int ret;

	ret = bus_register(&vuc_bus_type);
	if(ret) {
		cdbg_notice("VUCBUS", "Unable to register %s bus.", vuc_bus_type.name);
	}
	return ret;
}

void vuc_bus_unregister(void)
{
	bus_unregister(&vuc_bus_type);
}

