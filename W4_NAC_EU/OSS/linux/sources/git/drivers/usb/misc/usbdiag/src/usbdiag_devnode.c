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


#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/debugfs.h>
#include <linux/usb.h>
#include <linux/uaccess.h>
#include <linux/kfifo.h>
#include "usbdiag_trace.h"
#include "usbdiag.h"
#include "usbdiag_interface.h"
#include "usbdiag_mon.h"


#define DEV_BIN_MAX_MINOR 1
#define USBDIAG_CLASS_NAME	"conti_usbdiag"

#define USBDIAG_COMMAND_SIZE 4
#define USBDIAG_MON_ENABLED "m 1\n"
#define USBDIAG_MON_DISABLED "m 0\n"

#define USBDIAG_TRACING_ENABLED "t 1\n"
#define USBDIAG_TRACING_DISABLED "t 0\n"

static int usb_diag_open(struct inode *inode, struct file *file);

static ssize_t usb_diag_read(struct file *file, char __user *buf, size_t nbytes, loff_t *ppos);

static ssize_t usb_diag_write(struct file *f, const char __user *buf, size_t len, loff_t *off);

static int usb_diag_release(struct inode *inode, struct file *file);

static ssize_t usb_diag_debugfs_write(struct file *f, const char __user *buf, size_t len, loff_t *off);

struct data_to_transfer
{
	unsigned char sendBuffer[MAXIMUM_BUFFER_SIZE];
	struct kfifo receive_fifo;
	wait_queue_head_t wait_q;
	struct semaphore io_lock;
};

static struct class *g_driver_class = NULL;
static dev_t g_usbdiag_dev;
static struct cdev g_usbdiag_cdev;
static struct dentry *g_usbdiag_dir = NULL;		/* Usually /sys/kernel/debug/usb/conti_usbdiag */
static struct dentry *g_conf_file = NULL;
static struct device* g_devhandle = NULL;
static struct data_to_transfer g_data_to_transfer;
static unsigned char g_transfer_buffer[MAXIMUM_MESSAGE_SIZE];


static const struct file_operations g_usbdiag_fops = {
	.owner =	THIS_MODULE,
	.open =		usb_diag_open,
	.llseek =	no_llseek,
	.read =		usb_diag_read,
	.release =	usb_diag_release,
	.write = usb_diag_write
};

static const struct file_operations g_usbdiag_debugfs_fops = {
	.owner =	THIS_MODULE,
	.open =		usb_diag_open,
	.llseek =	no_llseek,
	.write =	usb_diag_debugfs_write,
	.release =	usb_diag_release,
};
/*! \fn int usb_diag_send_message_to_client( unsigned char *buffer, size_t nbytes )
    \brief Copies the data to be sent the user in the corresponding structure
    		and wakes up the user mode thread
    \param[in] buffer - The buffer that needs to be sent
    \param[in] nbytes - The length of the buffer
    \retval >0 indicates success, negative number error
*/
int usb_diag_send_message_to_client( unsigned char *buffer, size_t nbytes )
{
	int rc = 0;

	if( ( nbytes <= 0 ) || ( nbytes > MAXIMUM_MESSAGE_SIZE ) )
	{
        usbdiag_trace(USBDIAG_E"Error, nbytes = %d\n", nbytes );
		rc = -EINVAL;
	}
	else
	{
		down(&(g_data_to_transfer.io_lock));
		if( kfifo_avail( &g_data_to_transfer.receive_fifo ) < nbytes )
		{
			rc = -EINVAL;
			up(&(g_data_to_transfer.io_lock));
            usbdiag_trace(USBDIAG_E"Error, only %d bytes are free in kfifo, requested = %d\n", kfifo_avail( &g_data_to_transfer.receive_fifo ), nbytes );
		}
		else
		{
			kfifo_in(&g_data_to_transfer.receive_fifo, buffer, nbytes);
			wake_up_interruptible(&(g_data_to_transfer.wait_q));
			up(&(g_data_to_transfer.io_lock));
		}
	}

	return rc;
}

/*! \fn static ssize_t usb_diag_debugfs_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
    \brief Called in case some one writes to the debugfs file conf
    \retval >0 indicates success, negative number error
*/
static ssize_t usb_diag_debugfs_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
{
	ssize_t ret = 0;

	if( ( len != USBDIAG_COMMAND_SIZE ) || ( NULL == buf ) )
	{
        usbdiag_trace(USBDIAG_W"length is out of range = %d or buf is NULL\n", len);
		ret = -EINVAL;
	}
	else
	{
		if( 0 == memcmp(buf,USBDIAG_MON_ENABLED, USBDIAG_COMMAND_SIZE))
		{
			usbdiag_trace(USBDIAG_I"Must enable monitoring\n");
			usb_diag_enable_monitoring( true );
		}
		else if( 0 == memcmp(buf,USBDIAG_MON_DISABLED, USBDIAG_COMMAND_SIZE))
		{
			usbdiag_trace(USBDIAG_I"Must disable monitoring\n");
			usb_diag_enable_monitoring( false );
		}
		else if( 0 == memcmp(buf,USBDIAG_TRACING_ENABLED, USBDIAG_COMMAND_SIZE))
		{
			usbdiag_trace(USBDIAG_I"enable tracing\n");
            usbdiag_set_trace_destination( USB_DIAG_TRACE_KMOD );
		}
		else if( 0 == memcmp(buf,USBDIAG_TRACING_DISABLED, USBDIAG_COMMAND_SIZE))
		{
			usbdiag_trace(USBDIAG_I"disable tracing\n");
            usbdiag_set_trace_destination( USB_DIAG_TRACE_OFF );
		}
		else
		{
			usbdiag_trace(USBDIAG_I"unknown command\n");
		}
		ret = len;
	}
	return ret;
}

/*! \fn static int usb_diag_release(struct inode *inode, struct file *file)
    \brief Called in case the file descriptor is closed
    \retval >0 indicates success, negative number error
*/
static int usb_diag_release(struct inode *inode, struct file *file)
{
	return 0;
}

/*! \fn static int usb_diag_open(struct inode *inode, struct file *file)
    \brief Called in case some one opens the device node
    \retval >0 indicates success, negative number error
*/
static int usb_diag_open(struct inode *inode, struct file *file)
{
	return 0;
}

/*! \fn static ssize_t usb_diag_read(struct file *file, char __user *buf,
    			size_t nbytes, loff_t *ppos)
    \brief Called in case some one reads from the device node
    \retval >0 indicates success, negative number error
*/
static ssize_t usb_diag_read(struct file *file, char __user *buf,
    size_t nbytes, loff_t *ppos)
{
	ssize_t ret = 0;
	unsigned int copied = 0;

	if( ( NULL == buf ) || ( nbytes <= 0 ) )
	{
		ret = -EINVAL;
	}
	else
	{
		if(!(file->f_flags & O_NONBLOCK) )
		{
			if(wait_event_interruptible(g_data_to_transfer.wait_q, kfifo_len( &g_data_to_transfer.receive_fifo ) > 0 ) )
			{
                usbdiag_trace(USBDIAG_I"wait event interrupted!!!\n");
				ret = -ERESTARTSYS;
			}
		}

		if( 0 == ret )
		{
			down(&(g_data_to_transfer.io_lock));
			if( kfifo_len( &g_data_to_transfer.receive_fifo ) > 0 )
			{
				ret = kfifo_to_user(&g_data_to_transfer.receive_fifo, buf, nbytes, &copied);
				if( ret < 0 )
				{
                    usbdiag_trace(USBDIAG_W"Cannot copy all the data to the user\n");
				}
				else
				{
					ret = (int)copied;
				}
			}
			up(&(g_data_to_transfer.io_lock));
		}
	}
	return ret;
}

/*! \fn static ssize_t usb_diag_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
    \brief Called in case some one writes to the device node
    \retval >0 indicates success, negative number error
*/
static ssize_t usb_diag_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
{
	ssize_t ret = 0;
	if( ( len <= 0 ) || ( len > MAXIMUM_MESSAGE_SIZE ) || ( NULL == buf ) )
	{
        usbdiag_trace(USBDIAG_W"length is out of range = %d\n", len);
		ret = -EINVAL;
	}
	else
	{
		down(&(g_data_to_transfer.io_lock));
		if(copy_from_user( g_transfer_buffer, buf, len))
		{
            usbdiag_trace(USBDIAG_W"Cannot copy all the data from the user\n");
			ret = -EFAULT;
		}
		else
		{
            ssize_t retSts = 0;
            retSts = usb_diag_parse_command(g_transfer_buffer, len);
			if( 0 ==  retSts)
			{
				ret = len;
			}
			else
			{
                if (-1 == retSts)
                {
				    ret = -EFAULT;
                }
                else
                {
                	usbdiag_trace(USBDIAG_W"Operation not required. It's already in progress. Ret:=%d \n", retSts);
                    ret = retSts;
                }
			}
		}
		up(&(g_data_to_transfer.io_lock));
	}
	return ret;
}

/*! \fn int __init usb_diag_setup_dev_node(void)
    \brief Creates the class and character device node
    \retval Zero indicates success, negative number error
*/
int __init usb_diag_setup_dev_node(void)
{
	int rc = 0;

	g_driver_class = class_create( THIS_MODULE, USBDIAG_CLASS_NAME );
	if (IS_ERR(g_driver_class))
	{
        usbdiag_trace(USBDIAG_E"error creating class!\n");
		rc = PTR_ERR(g_driver_class);
	}
	else
	{
		rc = alloc_chrdev_region(&g_usbdiag_dev, 0, DEV_BIN_MAX_MINOR, USBDIAG_CLASS_NAME);
		if (rc < 0)
		{
            usbdiag_trace(USBDIAG_E"error allocating region, error = %d!\n",rc);
			class_destroy(g_driver_class);
			g_driver_class = NULL;
		}
		else
		{
			cdev_init(&g_usbdiag_cdev, &g_usbdiag_fops);
			g_usbdiag_cdev.owner = THIS_MODULE;

			rc = cdev_add(&g_usbdiag_cdev, g_usbdiag_dev, DEV_BIN_MAX_MINOR);
			if (rc < 0)
			{
                usbdiag_trace(USBDIAG_E"error adding cdev, error = %d!\n",rc);
				unregister_chrdev_region(g_usbdiag_dev, DEV_BIN_MAX_MINOR);
				class_destroy(g_driver_class);
				g_driver_class = NULL;
			}
			else
			{
                usbdiag_trace(USBDIAG_I"device node allocated successfully!\n");
			}
		}
	}

	return rc;
}

/*! \fn int __init usb_diag_create_dev_node(void)
    \brief Creates the device used by user mode applications to communicate with the driver
    \retval None
*/
int __init usb_diag_create_dev_node(void)
{
	int rc = 0;

	memset(g_data_to_transfer.sendBuffer, 0, sizeof(g_data_to_transfer.sendBuffer));
	init_waitqueue_head(&(g_data_to_transfer.wait_q));
	sema_init(&(g_data_to_transfer.io_lock),1);
	kfifo_init(&g_data_to_transfer.receive_fifo, g_data_to_transfer.sendBuffer, MAXIMUM_BUFFER_SIZE );

	g_devhandle = device_create(g_driver_class, NULL, MKDEV(MAJOR(g_usbdiag_dev), 0), NULL, "%s", USBDIAG_CLASS_NAME);
	if (IS_ERR(g_devhandle))
	{
        usbdiag_trace(USBDIAG_E"cannot create device!\n");
		g_devhandle = NULL;
		rc = -1;
	}
	else
	{
        usbdiag_trace(USBDIAG_I"Created successfully the device\n");
	}
	return rc;
}


/*! \fn void usb_diag_destroy_dev_node(void)
    \brief Destroys the class and character device node
    \retval None
*/
void usb_diag_destroy_dev_node(void)
{
	device_destroy(g_driver_class, g_devhandle->devt);
	cdev_del(&g_usbdiag_cdev);
	unregister_chrdev_region(g_usbdiag_dev, DEV_BIN_MAX_MINOR);
	class_destroy(g_driver_class);
	g_driver_class = NULL;
}

/*! \fn int __init usb_diag_create_debugfs_node(void)
    \brief Create a debugfs node for tracing
    \retval Zero indicates success, negative number error
*/
int __init usb_diag_create_debugfs_node(void)
{
	struct dentry *usbdiag_dir;
	int rc = 0;

	usbdiag_dir = debugfs_create_dir(USBDIAG_CLASS_NAME, usb_debug_root);
	if (IS_ERR(usbdiag_dir))
	{
        usbdiag_trace(USBDIAG_W"debugfs is not available\n");
		rc = -ENODEV;
	}
	if( NULL == usbdiag_dir )
	{
        usbdiag_trace(USBDIAG_W"unable to create usbmon directory\n");
		rc = -ENODEV;
	}
	g_usbdiag_dir = usbdiag_dir;

	g_conf_file = debugfs_create_file("conf", 0600, g_usbdiag_dir, NULL, &g_usbdiag_debugfs_fops);
	if( NULL == g_conf_file )
	{
        usbdiag_trace(USBDIAG_W"unable to create conf file\n");
		rc = -ENODEV;
	}

	return rc;
}

/*! \fn void usb_diag_destroy_debugfs_node(void)
    \brief Destroys the debugfs node for tracing
    \retval Zero indicates success, negative number error
*/
void usb_diag_destroy_debugfs_node(void)
{
	if( g_conf_file != NULL )
	{
		debugfs_remove(g_conf_file);
		g_conf_file = NULL;
	}

	if( g_usbdiag_dir != NULL )
	{
		debugfs_remove(g_usbdiag_dir);
		g_usbdiag_dir = NULL;
	}
}
