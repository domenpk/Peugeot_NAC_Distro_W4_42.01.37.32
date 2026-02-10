/*
 *       Copyright (c) Continental AG and subsidiaries 2014.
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

/**
 *  History:
 *  Date         	Author           		Reason
 *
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
#include <linux/kmod_tracing.h>
#include <linux/jiffies.h>
#include "cdc-acm-conti-devnode.h"
#include <inc/conti_config.h>

#if defined(ACM_TEST)
#define METADATA			(sizeof(unsigned int) + sizeof(unsigned char) + sizeof(u16))
#define DEV_BIN_MAX_MINOR 1
#define ACM_BUFFER_SIZE (64u*1024u) /* 64 kbytes */
#define ACM_TEST_NOT_INITIALIZED	(-1)
#define ACM_TEST_INITIALIZED		(0)
static unsigned char		g_acmTestBuffer[ACM_BUFFER_SIZE];
static unsigned char		g_acmTransferBuffer[ACM_BUFFER_SIZE];
static unsigned int			g_offsetInTestBuffer = 0u;
static unsigned long		g_test_last_js = 0u;
static struct dentry *g_acm_dir = NULL;		/* Usually /sys/kernel/debug/conti_acm */
static struct dentry *g_conf_file = NULL;
static atomic_t g_monitoring = ATOMIC_INIT(1);
static struct class *g_driver_class = NULL;
static dev_t g_acm_dev;
static struct cdev g_acm_cdev;
static struct device* g_devhandle = NULL;
static wait_queue_head_t g_read_wait_q;
static DEFINE_SPINLOCK(g_urblock);
static int 			g_acm_test_initialized = ACM_TEST_NOT_INITIALIZED;
#endif

#if defined(ACM_TEST)
static int __init acm_test_create_debugfs_node(void);
static int __init acm_test_setup_dev_node(void);
static int __init acm_test_create_dev_node(void);

static int acm_read_data_test( unsigned char *buffer, unsigned int dataSize );
static int acm_test_debugfs_release(struct inode *inode, struct file *file);
static ssize_t acm_test_debugfs_write(struct file *f, const char __user *buf, size_t len, loff_t *off);
static int acm_test_debugfs_open(struct inode *inode, struct file *file);
static bool acm_test_is_data_avail( void );
static ssize_t acm_test_debugfs_read(struct file *file, char __user *buf, size_t nbytes, loff_t *ppos);
static ssize_t acm_test_write(struct file *f, const char __user *buf, size_t len, loff_t *off);
static void acm_test_destroy_dev_node(void);
static void   acm_test_destroy_debugfs_node(void);

static const struct file_operations g_acm_debugfs_fops = {
	.owner =	THIS_MODULE,
	.open =		acm_test_debugfs_open,
	.llseek =	no_llseek,
	.write =	acm_test_debugfs_write,
	.release =	acm_test_debugfs_release,
};

static const struct file_operations g_acm_fops = {
	.owner =	THIS_MODULE,
	.open =		acm_test_debugfs_open,
	.llseek =	no_llseek,
	.read =		acm_test_debugfs_read,
	.release =	acm_test_debugfs_release,
	.write = acm_test_write
};

void __init acm_test_init(void)
{
	int retval = 0;	
	g_acm_test_initialized = ACM_TEST_NOT_INITIALIZED;
	retval = acm_test_create_debugfs_node();
	if( retval < 0 )
	{
	    kmod_trace(KERN_ERR"conti_acm: cannot create debugfs node,exiting!\n");
        printk(KERN_ERR"conti_acm: cannot create debugfs node,exiting!\n");
	}
	else
	{
		retval = acm_test_setup_dev_node();
		if( retval < 0 )
		{
		    kmod_trace(KERN_ERR"conti_acm: cannot setup device node,exiting!\n");
            printk(KERN_ERR"conti_acm: cannot setup device node,exiting!\n");
		}
		else
		{
			retval = acm_test_create_dev_node();
			if( retval < 0 )
			{
			    kmod_trace(KERN_ERR"conti_acm: cannot create device node,exiting!\n");
                printk(KERN_ERR"conti_acm: cannot create device node,exiting!\n");
			}
			else
			{
				g_acm_test_initialized = ACM_TEST_INITIALIZED;
			}
		}
	}
	
	if( ACM_TEST_NOT_INITIALIZED == g_acm_test_initialized )  /*cleanup, if any part of acm_test failed to initiliaze*/
	{
		acm_test_deinit();
	}
	
}

void acm_test_deinit(void)
{
	acm_test_destroy_dev_node();
	acm_test_destroy_debugfs_node();
}

void acm_write_data_test( unsigned char direction, unsigned char *buffer, unsigned int dataSize )
{
	unsigned int elapsed;
	unsigned long flags;

	if( ACM_TEST_INITIALIZED == g_acm_test_initialized )
	{
		if( 1 == atomic_read(&g_monitoring) )
		{
			elapsed = jiffies_to_msecs(jiffies - g_test_last_js);
			spin_lock_irqsave(&g_urblock, flags);
			if( dataSize + g_offsetInTestBuffer + METADATA < ACM_BUFFER_SIZE )
			{
				memcpy( g_acmTestBuffer + g_offsetInTestBuffer, &elapsed, sizeof(elapsed));
				g_offsetInTestBuffer += sizeof(elapsed);

				memcpy( g_acmTestBuffer + g_offsetInTestBuffer, &direction, sizeof(direction));
				g_offsetInTestBuffer += sizeof(direction);

				memcpy( g_acmTestBuffer + g_offsetInTestBuffer, &dataSize, sizeof(u16));
				g_offsetInTestBuffer += sizeof(u16);

				memcpy(g_acmTestBuffer + g_offsetInTestBuffer, buffer, dataSize );
				g_offsetInTestBuffer += dataSize;
				spin_unlock_irqrestore(&g_urblock, flags);

				wake_up_interruptible(&(g_read_wait_q));
			}
			else
			{
				spin_unlock_irqrestore(&g_urblock, flags);
			}
		}
	}
}

static int acm_read_data_test( unsigned char *buffer, unsigned int dataSize )
{
	int retValue = 0;
	unsigned long flags;

	spin_lock_irqsave(&g_urblock, flags);
	if( g_offsetInTestBuffer > 0 )
	{
		if( dataSize > g_offsetInTestBuffer )
		{
			dataSize = g_offsetInTestBuffer;
		}
		memcpy( g_acmTransferBuffer, g_acmTestBuffer, dataSize );
		g_offsetInTestBuffer = 0;
		spin_unlock_irqrestore(&g_urblock, flags);

		if( copy_to_user( buffer, g_acmTransferBuffer, dataSize ) )
		{
			retValue = -EFAULT;
		}
		else
		{
			retValue = dataSize;
		}
	}
	else
	{
		spin_unlock_irqrestore(&g_urblock, flags);
	}

	return retValue;
}

static int __init acm_test_create_debugfs_node(void)
{
	struct dentry *acm_dir;
	int rc = 0;

	acm_dir = debugfs_create_dir("conti_acm", NULL);
	if (IS_ERR(acm_dir))
	{
	    kmod_trace(KERN_ERR"conti_acm: debugfs is not available\n");
        printk(KERN_ERR"conti_acm: debugfs is not available\n");
		rc = -ENODEV;
	}
	if( NULL == acm_dir )
	{
	    kmod_trace(KERN_ERR"conti_acm: unable to create acm directory\n");
        printk(KERN_ERR"conti_acm: unable to create acm directory\n");
		rc = -ENODEV;
	}
	g_acm_dir = acm_dir;

	g_conf_file = debugfs_create_file("conf", 0600, acm_dir, NULL, &g_acm_debugfs_fops);
	if( NULL == g_conf_file )
	{
	    kmod_trace(KERN_ERR"unable to create conf file\n");
        printk(KERN_ERR"unable to create conf file\n");
		rc = -ENODEV;
	}

	return rc;
}

static void acm_test_destroy_debugfs_node(void)
{
	if( g_conf_file != NULL )
	{
		debugfs_remove(g_conf_file);
		g_conf_file = NULL;
	}

	if( g_acm_dir != NULL )
	{
		debugfs_remove(g_acm_dir);
		g_acm_dir = NULL;
	}
}


static int acm_test_debugfs_release(struct inode *inode, struct file *file)
{
	return 0;
}

static ssize_t acm_test_debugfs_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
{	
	ssize_t ret = 0;
	if( ACM_TEST_NOT_INITIALIZED == g_acm_test_initialized)
	{
		ret = -EIO;
	}
	else
	{
		if( ( len <= 0 ) || ( NULL == buf ) )
		{
			ret = -EINVAL;
		}
		else
		{
			if( 0 == memcmp(buf,"m 1", sizeof("m 1")))
			{
			    kmod_trace(KERN_DEBUG"conti_acm: monitoring enabled!\n");
				atomic_set(&g_monitoring, 1);
			}
			else if( 0 == memcmp(buf,"m 0", sizeof("m 0")))
			{
			    kmod_trace(KERN_DEBUG"conti_acm: monitoring disabled!\n");
				atomic_set(&g_monitoring, 0);
			}
			ret = len;
		}	
	}	

	return ret;
}

static int acm_test_debugfs_open(struct inode *inode, struct file *file)
{
	return 0;
}

static int __init acm_test_setup_dev_node(void)
{
	int rc = 0;
	g_test_last_js = jiffies;
	g_driver_class = class_create( THIS_MODULE, "conti_acm" );
	if (IS_ERR(g_driver_class))
	{
	    kmod_trace(KERN_ERR"conti_acm: error creating class!\n");
        printk(KERN_ERR"conti_acm: error creating class!\n");
		rc = PTR_ERR(g_driver_class);
	}
	else
	{
		rc = alloc_chrdev_region(&g_acm_dev, 0, DEV_BIN_MAX_MINOR, "conti_acm");
		if (rc < 0)
		{
		    kmod_trace(KERN_ERR"conti_acm: error allocating region, error = %d!\n",rc);
            printk(KERN_ERR"conti_acm: error allocating region, error = %d!\n",rc);
			class_destroy(g_driver_class);
			g_driver_class = NULL;
		}
		else
		{
			cdev_init(&g_acm_cdev, &g_acm_fops);
			g_acm_cdev.owner = THIS_MODULE;

			rc = cdev_add(&g_acm_cdev, g_acm_dev, DEV_BIN_MAX_MINOR);
			if (rc < 0)
			{
			    kmod_trace(KERN_ERR"conti_acm: error adding cdev, error = %d!\n",rc);
                printk(KERN_ERR"conti_acm: error adding cdev, error = %d!\n",rc);
				unregister_chrdev_region(g_acm_dev, DEV_BIN_MAX_MINOR);
				class_destroy(g_driver_class);
				g_driver_class = NULL;
			}
			else
			{
			    kmod_trace(KERN_DEBUG"conti_acm: device node allocated successfully!\n");
                printk(KERN_INFO"conti_acm: device node allocated successfully!\n");
			}
		}
	}

	return rc;
}

static bool acm_test_is_data_avail( void )
{
	bool ret_value = false;
	unsigned long flags = 0U;

	spin_lock_irqsave(&g_urblock, flags);
	if( g_offsetInTestBuffer > 0 )
	{
		ret_value = true;
	}
	spin_unlock_irqrestore(&g_urblock, flags);

	return ret_value;
}

static ssize_t acm_test_debugfs_read(struct file *file, char __user *buf, size_t nbytes, loff_t *ppos)
{
	ssize_t ret = 0;
	
	if( ACM_TEST_NOT_INITIALIZED == g_acm_test_initialized )
	{
		ret = -EIO;
	}
	else
	{	
		if( ( NULL == buf ) || ( nbytes <= 0 ) )
		{
			ret = -EINVAL;
		}
		else
		{
			if(!(file->f_flags & O_NONBLOCK) )
			{
				do
				{
					ret = wait_event_interruptible_timeout(g_read_wait_q, acm_test_is_data_avail() == true, msecs_to_jiffies(WAIT_EVENT_TIMEOUT));
					if( ret == -ERESTARTSYS )
					{
						break;
					}
				}while( ret <= 0 );
			}

			if( ret > 0 )
			{
				ret = acm_read_data_test(buf,nbytes);
			}
		}
	}

	return ret;
}

static ssize_t acm_test_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
{
	return 0;
}

static int __init acm_test_create_dev_node(void)
{
	int rc = 0;

	init_waitqueue_head(&(g_read_wait_q));

	g_devhandle = device_create(g_driver_class, NULL, MKDEV(MAJOR(g_acm_dev), 0), NULL, "%s", "conti_acm");
	if (IS_ERR(g_devhandle))
	{
	    kmod_trace(KERN_ERR"cannot create device!\n");
        printk(KERN_ERR"cannot create device!\n");
		g_devhandle = NULL;
		rc = -1;
	}
	else
	{
	    kmod_trace(KERN_DEBUG"Created successfully the device\n");
        printk(KERN_INFO"Created successfully the device\n");
	}
	return rc;
}

static void acm_test_destroy_dev_node(void)
{
	if( (NULL != g_devhandle) && (g_driver_class != NULL) )
	{	
		device_destroy(g_driver_class, g_devhandle->devt);
	}
		
	
	if( NULL != g_driver_class )
	{
		cdev_del(&g_acm_cdev);
		unregister_chrdev_region(g_acm_dev, DEV_BIN_MAX_MINOR);
		class_destroy(g_driver_class);
		g_driver_class = NULL;
	}
}

#endif
