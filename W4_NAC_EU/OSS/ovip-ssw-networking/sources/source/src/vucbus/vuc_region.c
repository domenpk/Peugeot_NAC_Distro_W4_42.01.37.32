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

dev_t vuc_region;


int vuc_region_create(void)
{
	int ret;

	ret = alloc_chrdev_region(&vuc_region, 0,5, "vuc");
	if (ret) {
		cdbg_err("VUCBUS", "Failed to allocate vuc device major number.");
		return ret;
	}
	return 0;

}

void vuc_region_destroy(void)
{
	unregister_chrdev_region(vuc_region, 5);	
}
