/*
 *       Copyright (c) Continental AG and subsidiaries 2013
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

/******************************************************************************************************
 *  History:
 *  Date         	Author           		Reason
 *  24.08.2016      Sergiu Leu				(MRNEVSgp#25660) USB Diag AIO adapting, version 1.1.10
 *
 **/

#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/module.h>
#include "usbdiag.h"
#include "usbdiag_trace.h"
#include "usbdiag_devnode.h"
#include "usbdiag_mon.h"

#define USBDIAG_VERSION	("usb_diag: version 1.1.10\n")
/*! \fn static int __init usbdiag_init(void)
    \brief Called when the driver is loaded
    \retval Zero indicates success, negative number error
*/
static int __init usbdiag_init(void)
{
	int rc = 0;
	usbdiag_trace(USBDIAG_VERSION);
	printk(USBDIAG_VERSION);
	//Host_tr0
	rc = usb_diag_create_debugfs_node();
	if( rc < 0 )
	{
        usbdiag_trace(USBDIAG_E"cannot create debugfs node,exiting!\n");
	}
	else
	{
		rc = usb_diag_setup_dev_node();
		if( rc < 0 )
		{
            usbdiag_trace(USBDIAG_E"cannot setup device node,exiting!\n");
		}
		else
		{
			rc = usb_diag_create_dev_node();
			if( rc < 0 )
			{
                usbdiag_trace(USBDIAG_E"cannot create device node,exiting!\n");
			}
			else
			{
				rc = usb_diag_register_usbcore();
				//Host_tr1 - USB Low Layers are initialized
			}
		}
	}
	return rc;
}

/*! \fn static void __exit usbdiag_exit(void)
    \brief Called when the driver is unloaded
    \retval None
*/
static void __exit usbdiag_exit(void)
{
	usb_diag_destroy_dev_node();
	usb_diag_destroy_debugfs_node();
	usb_diag_deregister_usbcore();
	usb_diag_freeAIOPins();
}

module_init(usbdiag_init);
module_exit(usbdiag_exit);

MODULE_LICENSE("GPL");
