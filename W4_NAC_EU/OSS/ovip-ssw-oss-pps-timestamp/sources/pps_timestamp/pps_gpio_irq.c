/*
 *       Copyright (c) Continental AG and subsidiaries 2018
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

/** History

 *  Date  		Version          Author                  Reason
 *  11.10.2015          8      		 Cader         	 	 Removing the compiler warnings
 *  06.08.2015          7      		 Cader         	 	 MRNEVSgp#4055: fix for Inconsistency of systemtime and PPS timestamp
 *  19.06.2015          6      		 Cader         	 	 Porting to 3.10.17 Kernel, unified pps driver
 *  19.05.2015          5		 Andrei Varvaruc         Merge driver changes from pps_gpio_irq-OvipRbt#7.c
 *                                          			 Change FALLING -> RISING (Wave2 HSI Spec)
 *  17.04.2015          4		 Elke Wilhelm            workaround for NAC RCC CN (Kernel 3.10); 
 *                                          			 !!! manually change this file for NAC RCC CN build !!!!
 *  09.04.2015      	3		 Elke Wilhelm            add GPIO for NAC RCC CN, add version number
 *  03.12.2014      	2		 Andrei V. (uidj9038)    Change GPIO pin for SGM358
 *                                          			 Change device path to /dev/1pps
 *                                          			 Added debug traces
 *                                          			 Implemented poll handler
 *  04.08.2014      	1		 Huzum Madalin           First version
 */

/*  Makefile
    obj-m       = pps_gpio_irq.o
PWD         := $(shell pwd)
LDFLAGS     := 
CFLAGS      += 
ARCH        := ${TARGET_ARCH}
PREFIX      := ${TARGET_PREFIX}
obj-k       = ${obj-m:.o=.ko}

.PHONY: clean

all:
make CFLAGS="${CFLAGS}" CROSS_COMPILE="${PREFIX}" ARCH="${ARCH}" -C ${ADK_PREFIX}/imx6x-std-mv-linux/kernel M="${PWD}" modules

clean:
rm -rf *.o *.mod.c *.ko *.cmd .pps* .tmp_versions Module.symvers modules.order
 */

/**
 *  Copy pps_gpio_irq.ko to the target
 *  rmmod pps_gpio_irq  - remove module if already existing on target
 *  insmod pps_gpio_irq.ko - install new module
 *  Debug traces available at 'dmesg | grep pps'
 */
#include <linux/version.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/spinlock.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <asm/uaccess.h>  /* for put_user */
#include <asm/errno.h>
#include <linux/poll.h>
#include <linux/cdev.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/delay.h>

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/of_platform.h>
#else
#include <mach/hardware.h>
#include <mach/iomux-mx6q.h>
#include <mach/iomux-mx6sl.h>
#include <linux/of_device.h>
#endif

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Huzum Madalin (madalin.huzum@continental-corporation.com)");
MODULE_DESCRIPTION("Provide timestamp for each GPS NMEA message received.");

/* Driver name : pps_timestamp */ 
/* Application has to use /dev/pps_timestamp to access this driver */
#define DRV_NAME "pps_timestamp"

/* IOCTL command for 1PPS driver version reading : The same command need to be used in application to read the version */
#define PPS_VERSION_CMD 1 

/* Refer the Author name, date of this changes and version information refer the History section in top of the file */ 
/* If the Driver modified then this version variable also need to be updated for the application to know about the pps driver version */
static unsigned int pps_ver_no = 8;

/* global for irq number storing */
static unsigned int irq_number;

/* global for timestamp storing */
static struct timespec now;

/* global for spinlock */
spinlock_t time_lock;

/* global for sequential number storing */
static unsigned long long count;

/* poll wait flag */
static int read_data_available = 0;

/* pps poll wait queue */
static wait_queue_head_t pps_wait_queue;

static long pps_timestamp_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
static unsigned int pps_timestamp_poll(struct file *file, poll_table *pps_wait);
static int pps_timestamp_open(struct inode *, struct file *);
static ssize_t pps_timestamp_read(struct file *, char *, size_t, loff_t *);

/* gpio number */
unsigned int    g_pps_gpio = 0;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
static int pps_remove(struct platform_device *pdev);
static int pps_probe(struct platform_device *pdev);
#else
static int pps_probe(void);
#endif

static int __init pps_init(void);
static void __exit pps_cleanup(void);

static struct file_operations pps_timestamp_fops = {
	.owner = THIS_MODULE,
	.open = &pps_timestamp_open,
	.read = &pps_timestamp_read,
	.poll = &pps_timestamp_poll,
	.unlocked_ioctl = &pps_timestamp_ioctl,
	.llseek = &noop_llseek
};

static struct miscdevice pps_timestamp_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = DRV_NAME,
	.fops = &pps_timestamp_fops
};

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
static const struct of_device_id pps_of_match[] = {
	{ .compatible = "conti,pps-timestamp", },
	{ /* end of list */ },

};

MODULE_DEVICE_TABLE(of, pps_of_match);

static struct platform_driver pps_timestamp_of_driver = {
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.of_match_table = pps_of_match,
	},
	.probe      = pps_probe,
	.remove     = pps_remove,
};
#endif

static long pps_timestamp_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int __user *argp = (void __user *)arg;
	int retVal = 0;

	switch (cmd) {

		/* IOCTL COMMAND FOR PPS Driver version read */
		case PPS_VERSION_CMD:
			if (copy_to_user(argp, &pps_ver_no, sizeof(int)))
			{
				retVal = -EFAULT;
			}
			return retVal;

		default:
			return -ENOTTY;
	}
}

static unsigned int pps_timestamp_poll(struct file *file, poll_table *pps_wait)
{
	unsigned long flags_state;
	unsigned int mask = 0;
	static  bool    traceON = true;

	if(traceON)
	{
		printk(KERN_INFO "pps: pps_timestamp_poll: before wait");
	}
	spin_lock_irqsave(&time_lock, flags_state);
	if(read_data_available)
	{
		/* POLLIN       - bit set if the device can be read without blocking */
		/* POLLRDNORM   - bit set if "normal" data is available for reading*/
		mask |= POLLIN | POLLRDNORM; /* set device readable */
		read_data_available = 0;
	}
	spin_unlock_irqrestore(&time_lock, flags_state);

	poll_wait(file, &pps_wait_queue, pps_wait);

	if(traceON)
	{
		printk(KERN_INFO "pps: pps_timestamp_poll: after wait");
	}

	traceON = false;

	return mask;
}

static int pps_timestamp_open(struct inode * inode_filez, struct file * filez)
{
	/* this does nothing since no preparation is required */
	return 0;
};

/* Called when a process, which already opened the pps_timestamp dev file, attempts to
 *  read from it.
 */
static ssize_t pps_timestamp_read(struct file *filp,
		char *buffer,    /* The buffer to fill with data    */
		size_t length,   /* The length of the buffer        */
		loff_t *offset_not_used)  /* Our offset in the file */
{
	unsigned long long  pps_timestamp;
	unsigned long       pps_buffer;
	unsigned long       flags_state;
	int                 bytes_read = -1;

	spin_lock_irqsave(&time_lock, flags_state);
	pps_timestamp = (unsigned long long)((unsigned long long)now.tv_sec * 1000U) ;

	pps_buffer = (unsigned int)now.tv_nsec/1000000U;
	spin_unlock_irqrestore(&time_lock, flags_state);
	pps_timestamp =  pps_timestamp + pps_buffer; //msec

	if( length >= (sizeof(pps_timestamp) + sizeof(count)) )
	{
		if( copy_to_user(buffer,&pps_timestamp,sizeof(pps_timestamp)) == 0 )
		{
			bytes_read = sizeof(pps_timestamp);
			if( copy_to_user((buffer + sizeof(pps_timestamp)), &count, sizeof(count)) == 0 )
			{
				bytes_read += sizeof(count);
			}
		}
	}

	return (ssize_t)bytes_read;
}

irqreturn_t irq_handler(int irq, void *dev_id)
{
	unsigned long flags_state;
	static      bool    traceON = true;

	/*getting timestamp as fast as possible */
	spin_lock_irqsave(&time_lock, flags_state);
	
	/* Get the time using ktime_get_ts Kernel API : MRNEVSgp#4055 : Added below API for the time sync */
        ktime_get_ts(&now);
	
	/* increment sequential number */
	count++;

	/* set read flag */
	read_data_available = 1;

	/* wake up waiting processes */
	wake_up(&pps_wait_queue);
	spin_unlock_irqrestore(&time_lock, flags_state);

	if(traceON)
	{
		/* Uncomment if need to debug the interrupt  */
		//printk(KERN_INFO "pps: irq_handler() called\n");
		traceON = false;
	}

	return IRQ_HANDLED;
}

static int __init pps_init(void)
{
	int ret = 0;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
	ret = platform_driver_register(&pps_timestamp_of_driver);
	if( 0 == ret )
	{
		printk(KERN_INFO "pps: PPS GPS timestamping module loading...\n");
		spin_lock_init(&time_lock);
		memset(&now, 0x00, (size_t) sizeof(struct timespec));
	}
	else  
	{
		printk(KERN_ERR "pps: Can't register platform driver, ret = %d\n",ret);
	}
#else
	printk(KERN_INFO "pps: PPS GPS timestamping module loading...\n");
	spin_lock_init(&time_lock);

	memset(&now, 0x00, (size_t) sizeof(struct timespec));
	ret = pps_probe();
#endif
	return ret;
}


#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
static int pps_probe(struct platform_device *pdev)
#else
static int pps_probe(void)
#endif
{
	/* setup GPIO interrupt */
	int err = 0;
	int irq_available = 0;
	int result = 0;
	int ret_val = 0;
	int gpio_edge = 0;

	printk(KERN_INFO"pps: probe called\n");

	init_waitqueue_head(&pps_wait_queue);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
	g_pps_gpio = of_get_named_gpio(pdev->dev.of_node, "pps-gpio", 0);
	if(!gpio_is_valid( g_pps_gpio ) )
	{
		printk(KERN_ERR"pps: invalid or missing pps-gpio\n");
		ret_val = -ENODEV;
		goto get_gpio_failed;
	}
	/* Reading the pin edge from the DTS file  : 1 for falling and 2 for rising : This will be changes based on the project HSI */
	of_property_read_u32(pdev->dev.of_node, "gpio_edge", &gpio_edge);	
#else
	g_pps_gpio = IMX_GPIO_NR(1, 25); // SGM358 Not migrated to kernel 3.10.17
#endif

	err = gpio_request(g_pps_gpio, "PPS_GPS_IRQ");
	if (err) {
		ret_val = err;
		printk(KERN_ERR "pps: failed to request GPIO %d: %d\n", g_pps_gpio, err);
		goto gpio_req_err;        
	}else{
		printk(KERN_INFO "pps: Successfull GPIO request.\n");
		result = gpio_direction_input(g_pps_gpio);
		if (result != 0){
			printk(KERN_ERR "pps: Failure to set GPIO as input request.\n");
			ret_val = result;
			goto gpio_err;        
		}else{
			printk(KERN_INFO "pps: Successfull GPIO set as input request.\n");
			result = gpio_export(g_pps_gpio, true);
			if (result != 0){
				printk(KERN_ERR "pps: Failure to export GPIO.\n");
				ret_val = result;
				goto gpio_err;
			}else{
				printk(KERN_INFO "pps: Successfull GPIO export request.\n");
				irq_available = gpio_to_irq(g_pps_gpio);
				if(irq_available < 0){
					printk(KERN_ERR "pps: Failed to map GPIO %d to interrupt: %d\n", g_pps_gpio, irq_available);
					ret_val = irq_available;
					goto gpio_err_export;
				}else{
					printk(KERN_INFO "pps: GPIO %d mapped to IRQ %d\n", g_pps_gpio, irq_available);
					irq_number = irq_available;

					if ((gpio_edge ==  IRQF_TRIGGER_RISING) ||  (gpio_edge ==  IRQF_TRIGGER_FALLING))
					{
						result = request_irq(irq_number, irq_handler, gpio_edge, "PPS_GPS_IRQ", NULL);
					}
					else
					{
						printk(KERN_ERR"pps: invalid GPIO Edge parameter in the DTS file: Check the dts file : Configuring the default edge as rising \n");
						result = request_irq(irq_number, irq_handler, IRQF_TRIGGER_RISING, "PPS_GPS_IRQ", NULL);
					}
					switch(result) {
						case -EBUSY:
							printk(KERN_ERR "pps: irq %d busy\n", irq_available);
							ret_val = -EBUSY;
							break;
						case -EINVAL:
							printk(KERN_ERR "pps: bad irq number or handler\n");
							ret_val =  -EINVAL;
							break;
						default:
							printk(KERN_INFO "pps: success, Irq %d, gpio %d obtained\n", irq_available, g_pps_gpio);
							ret_val = 0;
							break;
					}
					if( ret_val != 0 )
					{
						goto gpio_err_export;
					}
					result = misc_register(&pps_timestamp_device);
					if (result != 0){
						printk(KERN_ERR "pps: Failure to register misc character device.\n");
						ret_val = result;
						goto gpio_irq_err;
					}else{
						printk(KERN_INFO "pps: PPS GPS timestamping module completely loaded.\n");
						goto ok;
					}
				}
			}
		}
	}
gpio_irq_err:
	free_irq(irq_number, NULL);
gpio_err_export:
	gpio_unexport(g_pps_gpio);
gpio_err:
	gpio_free(g_pps_gpio);
gpio_req_err:
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
get_gpio_failed:
#endif

ok:
	return ret_val;    /* Non-zero return means that the module couldn't be loaded. */
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
static int pps_remove(struct platform_device *pdev)
{
	return 0;
}
#endif

static void __exit pps_cleanup(void)
{
	printk(KERN_INFO "pps: Cleaning up pps timestamp module.\n");

	misc_deregister(&pps_timestamp_device);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,17)
	platform_driver_unregister(&pps_timestamp_of_driver);
#endif

	free_irq(irq_number, NULL);
	gpio_unexport(g_pps_gpio);
	gpio_free(g_pps_gpio);
}

module_init(pps_init);
module_exit(pps_cleanup);
