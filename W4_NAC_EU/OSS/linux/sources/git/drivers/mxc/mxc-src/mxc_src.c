/*
 * Copyright 2011, 2013 Freescale Semiconductor, Inc.
 * Copyright 2011 Linaro Ltd.
 *
 * The code contained herein is licensed under the GNU General Public
 * License. You may obtain a copy of the GNU General Public License
 * Version 2 or later at the following locations:
 *
 * http://www.opensource.org/licenses/gpl-license.html
 * http://www.gnu.org/copyleft/gpl.html
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/clk.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/ctype.h>
#include <linux/pagemap.h>
#include <linux/vmalloc.h>
#include <linux/types.h>
#include <linux/version.h>
#include <linux/interrupt.h>
#include <linux/proc_fs.h>
#include <linux/dma-mapping.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/mxc_src.h>
#include <linux/fsl_devices.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/scatterlist.h>
#include <asm/mach/dma.h>
#include <asm/irq.h>
#include <asm/memory.h>

#define SRC_PROC_PATH		"driver/mxc_src"

static struct src_data *g_src; 

/* chip-state attribute get and set functions */
static ssize_t mxc_src_sys_attr_bootmode_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mxc_src_sys_attr_secureboot_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mxc_src_sys_attr_bootdevice_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mxc_src_sys_attr_sbmr1_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mxc_src_sys_attr_sbmr2_show(struct device *dev, struct device_attribute *attr, char *buf);

/* definition of sys fs attributes for device */
DEVICE_ATTR(bootmode,   (S_IRUGO), mxc_src_sys_attr_bootmode_show, NULL);
DEVICE_ATTR(secureboot, (S_IRUGO), mxc_src_sys_attr_secureboot_show, NULL);
DEVICE_ATTR(bootdevice, (S_IRUGO), mxc_src_sys_attr_bootdevice_show, NULL);
DEVICE_ATTR(sbmr1,      (S_IRUGO), mxc_src_sys_attr_sbmr1_show, NULL);
DEVICE_ATTR(sbmr2,      (S_IRUGO), mxc_src_sys_attr_sbmr2_show, NULL);

static ssize_t mxc_src_sys_attr_bootmode_show(struct device *dev, struct device_attribute *attr, char *buf) {

        switch (g_src->bootconfig.boot_mode)
        {
        case BOOTMODE_FUSES:
        	scnprintf(buf, PAGE_SIZE, "FUSES\n");
        break;
        case BOOTMODE_SERIAL:
        	scnprintf(buf, PAGE_SIZE, "SERIAL\n");
        break;
        case BOOTMODE_INTERNAL:
        	scnprintf(buf, PAGE_SIZE, "INTERNAL\n");
        break;
        case BOOTMODE_RESERVED:
        	scnprintf(buf, PAGE_SIZE, "RESERVED\n");
        break;
        default:
        	scnprintf(buf, PAGE_SIZE, "INVALID\n");
        break;
        }

        return strlen(buf);
}

static ssize_t mxc_src_sys_attr_secureboot_show(struct device *dev, struct device_attribute *attr, char *buf) {

        switch (g_src->bootconfig.security)
        {
        case SECURITY_RSVD:
        	scnprintf(buf, PAGE_SIZE, "RESERVED\n");
        break;
        case SECURITY_OPEN:
        	scnprintf(buf, PAGE_SIZE, "OPEN\n");
        break;
        case SECURITY_CLOSED:
        	scnprintf(buf, PAGE_SIZE, "CLOSED\n");
        break;
        default:
        	scnprintf(buf, PAGE_SIZE, "INVALID\n");
        break;

        }
        return strlen(buf);
}

static ssize_t mxc_src_sys_attr_bootdevice_show(struct device *dev, struct device_attribute *attr, char *buf) {

    switch(g_src->bootconfig.boot_dev)
        {
        case WEIM_NOR_BOOT:
        	scnprintf(buf, PAGE_SIZE, "WEIM_NOR\n");
        break;
        case ONE_NAND_BOOT:
        	scnprintf(buf, PAGE_SIZE, "ONENAND\n");
        break;
        case PATA_BOOT:
        	scnprintf(buf, PAGE_SIZE, "PATA\n");
        break;
        case SATA_BOOT:
        	scnprintf(buf, PAGE_SIZE, "SATA\n");
        break;
        case I2C_BOOT:
        	scnprintf(buf, PAGE_SIZE, "I2C\n");
        break;
        case SPI_NOR_BOOT:
        	scnprintf(buf, PAGE_SIZE, "SPI_NOR\n");
        break;
        case SD_BOOT:
        	scnprintf(buf, PAGE_SIZE, "SD\n");
        break;
        case MMC_BOOT:
        	scnprintf(buf, PAGE_SIZE, "MMC\n");
        break;
        case NAND_BOOT:
        	scnprintf(buf, PAGE_SIZE, "NAND\n");
        break;
        default:
        	scnprintf(buf, PAGE_SIZE, "INVALID\n");
	break;
	}
        return strlen(buf);
}

static ssize_t mxc_src_sys_attr_sbmr1_show(struct device *dev, struct device_attribute *attr, char *buf) {
	scnprintf(buf, PAGE_SIZE, "0x%08X\n", g_src->bootconfig.sbmr1);	
        return strlen(buf);
}

static ssize_t mxc_src_sys_attr_sbmr2_show(struct device *dev, struct device_attribute *attr, char *buf) {
	scnprintf(buf, PAGE_SIZE, "0x%08X\n", g_src->bootconfig.sbmr2);
        return strlen(buf);
}

int mxc_src_setup_sysfs(void) {
        int err = 0;

        err = device_create_file(g_src->dev, &dev_attr_bootmode);
        if (err) {
                printk(KERN_WARNING "mxc_src_setup_sysfs: error creating 'bootmode' attribute-file");
        }
        else {
                err = device_create_file(g_src->dev, &dev_attr_secureboot);
                if (err) {
                        printk(KERN_WARNING "mxc_src_setup_sysfs: error creating 'secureboot' attribute-file");
                }
                else {
                        err = device_create_file(g_src->dev, &dev_attr_bootdevice);
                        if (err) {
                                printk(KERN_WARNING "mxc_src_setup_sysfs: error creating 'bootdevice' attribute-file");
                        }
                	else {
                        	err = device_create_file(g_src->dev, &dev_attr_sbmr1);
                   	     if (err) {
                        	        printk(KERN_WARNING "mxc_src_setup_sysfs: error creating 'sbmr1' attribute-file");
                        	}
                		else {
                        		err = device_create_file(g_src->dev, &dev_attr_sbmr2);
                   	     		if (err) {
                        		        printk(KERN_WARNING "mxc_src_setup_sysfs: error creating 'sbmr2' attribute-file");
                        		}
                		}
                	}
                }
	}
        return err;
}

void mxc_src_cleanup_sysfs(void) {
        device_remove_file(g_src->dev, &dev_attr_bootmode);
        device_remove_file(g_src->dev, &dev_attr_secureboot);
        device_remove_file(g_src->dev, &dev_attr_bootdevice);
        device_remove_file(g_src->dev, &dev_attr_sbmr1);
        device_remove_file(g_src->dev, &dev_attr_sbmr2);
}

static inline void setup_boot_device(unsigned int soc_sbmr, unsigned int soc_sbmr2)
{
        uint bt_mem_ctl = (soc_sbmr & 0x000000FF) >> 4;
        uint bt_mem_type = (soc_sbmr & 0x00000008) >> 3;
	uint bt_bmode_sel = (soc_sbmr2 & 0x03000000)>> 24;
	uint bt_security = (soc_sbmr2 & 0x00000003);

	g_src->bootconfig.sbmr1 = soc_sbmr;
	g_src->bootconfig.sbmr2 = soc_sbmr2;

	switch (bt_bmode_sel)
	{
	case 0x0:
		g_src->bootconfig.boot_mode = BOOTMODE_FUSES;
	break;
	case 0x01:
		g_src->bootconfig.boot_mode = BOOTMODE_SERIAL;
	break;
	case 0x02:
		g_src->bootconfig.boot_mode = BOOTMODE_INTERNAL;
	break;
	case 0x03:
		g_src->bootconfig.boot_mode = BOOTMODE_RESERVED;
	break;
	default:
		g_src->bootconfig.boot_mode = BOOTMODE_INVALID;
	break;
	}

	switch (bt_security)
	{
	case 0x0:
		g_src->bootconfig.security=SECURITY_RSVD;	
	break;
	case 0x1:
		g_src->bootconfig.security=SECURITY_OPEN;
	break;
	case 0x2:
	case 0x3:
		g_src->bootconfig.security=SECURITY_CLOSED;
	break;
	default:
		g_src->bootconfig.security=SECURITY_INVALID;
	break;
	}

        switch (bt_mem_ctl) {
        case 0x0:
                if (bt_mem_type)
                        g_src->bootconfig.boot_dev = ONE_NAND_BOOT;
                else
                        g_src->bootconfig.boot_dev = WEIM_NOR_BOOT;
                break;
        case 0x2:
                        g_src->bootconfig.boot_dev = SATA_BOOT;
                break;
        case 0x3:
                if (bt_mem_type)
                        g_src->bootconfig.boot_dev = I2C_BOOT;
                else
                        g_src->bootconfig.boot_dev = SPI_NOR_BOOT;
                break;
        case 0x4:
        case 0x5:
                g_src->bootconfig.boot_dev = SD_BOOT;
                break;
        case 0x6:
        case 0x7:
                g_src->bootconfig.boot_dev = MMC_BOOT;
                break;
        case 0x8 ... 0xf:
                g_src->bootconfig.boot_dev = NAND_BOOT;
                break;
        default:
                g_src->bootconfig.boot_dev = UNKNOWN_BOOT;
                break;
        }
}

static void src_get_registers(struct src_reg_data *reg_data)
{
	memcpy(reg_data, g_src->vaddr, sizeof (struct src_reg_data));
}

/*!
 * src interface -  function
 *
 * @param inode      struct inode *
 *
 * @param file       struct file *
 *
 * @param cmd    unsigned int
 *
 * @param arg        unsigned long
 *
 * @return           0 success, ENODEV for invalid device instance,
 *                   -1 for other errors.
 */
static long src_ioctl(struct file *file,
		      unsigned int cmd, unsigned long arg)
{
	int err = 0;

	switch (cmd) {
	case IOCTL_SRC_BOOTCONFIG:{
			if (copy_to_user
			    ((void __user *)arg, &(g_src->bootconfig),
			     sizeof(struct src_bootconfig_data)))
				err = -EFAULT;
			break;
		}
	case IOCTL_SRC_STATUS:{
			struct src_reg_data reg_data;
			src_get_registers(&reg_data);
			if (copy_to_user
			    ((void __user *)arg, &reg_data,
			     sizeof(struct src_reg_data)))
				err = -EFAULT;
			break;
		}
	default:
		break;
	}

	return err;
}

/*!
 * src interface - open function
 *
 * @param inode        structure inode *
 *
 * @param file         structure file *
 *
 * @return  status    0 success, ENODEV invalid device instance,
 *      ENOBUFS failed to allocate buffer, ERESTARTSYS interrupted by user
 */
static int mxc_src_open(struct inode *inode, struct file *file)
{
	int err = 0;
	return err;
}

/*!
 * src interface - close function
 *
 * @param inode    struct inode *
 * @param file        structure file *
 *
 * @return status     0 Success, EINTR busy lock error, ENOBUFS remap_page error
 */
static int mxc_src_close(struct inode *inode, struct file *file)
{
	return 0;
}

static struct file_operations src_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl	= src_ioctl,
	.open = mxc_src_open,
	.release = mxc_src_close,
};

static int src_read_proc_attr(struct file *file, char __user *buf,
				size_t count, loff_t *off)
{
	char bootmode_str[25];
	char security_str[25];
	char bootdev_str[25];
	char sbmr1_str[25];
	char sbmr2_str[25];
	char tmpbuf[125];
	int len = 0;
	
	if (*off)
		return 0;

	switch (g_src->bootconfig.boot_mode)
	{
	case BOOTMODE_FUSES:
            	sprintf(bootmode_str, "Bootmode: FUSES\n");
	break;
	case BOOTMODE_SERIAL:
            	sprintf(bootmode_str, "Bootmode: SERIAL\n");
	break;
	case BOOTMODE_INTERNAL:
            	sprintf(bootmode_str, "Bootmode: INTERNAL\n");
	break;
	case BOOTMODE_RESERVED:
            	sprintf(bootmode_str, "Bootmode: RESERVED\n");
	break;
	default:
                sprintf(bootmode_str, "Bootmode: INVALID\n");
	break;
	}

	switch (g_src->bootconfig.security)
	{
	case SECURITY_RSVD:
            	sprintf(security_str, "Security: RESERVED\n");
	break;
	case SECURITY_OPEN:
            	sprintf(security_str, "Security: OPEN\n");
	break;
	case SECURITY_CLOSED:
            	sprintf(security_str, "Security: CLOSED\n");
	break;
	default:
            	sprintf(security_str, "Security: INVALID\n");
	break;
		
	}

	switch(g_src->bootconfig.boot_dev)
	{
	case WEIM_NOR_BOOT:
            	sprintf(bootdev_str, "Boot Device: WEIM NOR\n");
	break;
	case ONE_NAND_BOOT:
            	sprintf(bootdev_str, "Boot Device: ONE NAND\n");
	break;
	case PATA_BOOT:
            	sprintf(bootdev_str, "Boot Device: PATA\n");
	break;
	case SATA_BOOT:
            	sprintf(bootdev_str, "Boot Device: SATA\n");
	break;
	case I2C_BOOT:
            	sprintf(bootdev_str, "Boot Device: I2C\n");
	break;
	case SPI_NOR_BOOT:
            	sprintf(bootdev_str, "Boot Device: SPI NOR\n");
	break;
	case SD_BOOT:
            	sprintf(bootdev_str, "Boot Device: SD\n");
	break;
	case MMC_BOOT:
            	sprintf(bootdev_str, "Boot Device: MMC\n");
	break;
	case NAND_BOOT:
            	sprintf(bootdev_str, "Boot Device: NAND\n");
	break;
	default:
            	sprintf(bootdev_str, "Boot Device: UNKNOWN\n");
	break;
	}
	
	sprintf(sbmr1_str,  "SBMR1: 0x%08X\n", g_src->bootconfig.sbmr1);

	sprintf(sbmr2_str,  "SBMR2: 0x%08X\n", g_src->bootconfig.sbmr2);
	
	len +=
	    sprintf(tmpbuf, "%s\r%s\r%s\r%s\r%s", bootmode_str, security_str,
				bootdev_str, sbmr1_str, sbmr2_str);

	if (len > count)
		return 0;

	if (copy_to_user((void __user *)buf, &tmpbuf, len))
		return -EFAULT;

	*off += len;

	return len;
}

static int src_write_proc_attr(struct file *file, const char __user *buffer,
				size_t count, loff_t *data)
{
	/*Not implemented*/
	return -EINVAL;	
}

static const struct file_operations src_proc_fops = {
	.read		= src_read_proc_attr,
	.write		= src_write_proc_attr,
};

/*!
 * Create proc entry for src data
 *
 */
static int mxc_src_proc_create(void)
{
	int ret = 0;
	struct proc_dir_entry *proc_attr;
	g_src->proc_src = proc_mkdir(SRC_PROC_PATH, NULL);
	
	if (!g_src->proc_src) {
		pr_info("mxc_src: Failed to create proc entry %s\n", SRC_PROC_PATH);
		ret = -1;
		goto out;
	}

	proc_attr = proc_create("bootconfig", S_IFREG | S_IRUGO | S_IWUSR,
				g_src->proc_src, &src_proc_fops);
	if (!proc_attr) {
		remove_proc_entry(SRC_PROC_PATH, NULL);
		pr_info("mxc_src: Failed to create proc attribute entry \n");
		ret = -1;
	}

      out:
	return ret;
}

/*!
 * Entry point for the src device
 *
 * @param	pdev Pointer to the registered platform device
 * @return  Error code indicating success or failure
 */
static int mxc_src_probe(struct platform_device *pdev)
{
	struct device_node *np; 
	struct resource *res;
	unsigned long sbmr1, sbmr2;
	int err = 0;
	int ret = 0;

	g_src = devm_kzalloc(&pdev->dev, sizeof(struct src_data), GFP_KERNEL);
	if (!g_src)	/* Memory allocation issue */
		return -ENOMEM;

	np = of_find_compatible_node(NULL, NULL, "fsl,imx51-src");
	if (!np) 	/* Check if the device exists */
		return -ENODEV;

	g_src->vaddr = of_iomap(np, 0);
	WARN_ON(!g_src->vaddr);	

	g_src->dev = &pdev->dev;
	
	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		pr_info("mxc_src: platform_get_resource failed!\n");
		return -ENOENT;
	}

	g_src->src_major =
		register_chrdev(g_src->src_major, "mxc_src", &src_fops);
	if (g_src->src_major < 0) {
		pr_info("mxc_src: Unable to register src device\n");
		err = -EBUSY;
		goto error;
	}

	g_src->src_class = class_create(THIS_MODULE, "mxc_src");
	if (IS_ERR(g_src->src_class)) {
		err = PTR_ERR(g_src->src_class);
		pr_info("mxc_src: Could not create class\n");
		goto err_out_chrdev;
	}

	g_src->dev =
		device_create(g_src->src_class, NULL,
			MKDEV(g_src->src_major, 0), NULL, "mxc_src");
	if (IS_ERR(g_src->dev)) {
		err = PTR_ERR(g_src->dev);
		pr_info("mxc_src: Could not create device\n");
		goto err_out_class;
	}

	g_src->paddr = res->start;

	g_src->mxc_src_data =
	    (struct imx_src_platform_data *)pdev->dev.platform_data;

	sbmr1 = readl_relaxed(g_src->vaddr + SRC_SBMR1);
	sbmr2 = readl_relaxed(g_src->vaddr + SRC_SBMR2);

	setup_boot_device(sbmr1, sbmr2);

	ret = mxc_src_setup_sysfs();
	if (ret) {
		err = -EBUSY;
		pr_info("mxc_src: Could not create sysfs entries\n");
		goto err_out_sysfs;
	}
	
	ret = mxc_src_proc_create();
	if (ret) {
		err = -EBUSY;
		pr_info("mxc_src: Could not create proc entries\n");
		goto err_out_sysfs;
	}

	pr_info("mxc_src registered\n");

	goto out;
      err_out_sysfs:
	iounmap(g_src->vaddr);
	mxc_src_cleanup_sysfs();
      err_out_class:
	device_destroy(g_src->src_class, MKDEV(g_src->src_major, 0));
	class_destroy(g_src->src_class);
      err_out_chrdev:
	unregister_chrdev(g_src->src_major, "mxc_src");
      error:
	kfree(g_src);
      out:
	return err;
}

/*!
 * Exit src device
 *
 * @param	pdev Pionter to the registered platform device
 * @return  Error code indicating success or failure
 */
static int mxc_src_remove(struct platform_device *pdev)
{
	g_src->mxc_src_data = NULL;
	mxc_src_cleanup_sysfs();
	iounmap(g_src->vaddr);
	remove_proc_entry("bootconfig", g_src->proc_src);
	remove_proc_entry(SRC_PROC_PATH, NULL);
	device_destroy(g_src->src_class, MKDEV(g_src->src_major, 0));
	class_destroy(g_src->src_class);
	unregister_chrdev(g_src->src_major, "mxc_src");
	kfree(g_src);
	return 0;
}

/*! mxc src driver definition
 * 
 */
static const struct of_device_id mxc_src_ids[] = {
	{ .compatible = "fsl,imx6q-src"}, 
	{ /* sentinel */} 
};
MODULE_DEVICE_TABLE(of, mxc_src_ids);

static struct platform_driver mxc_src_driver = {
	.driver = {
		   .name	= "mxc_src",
		   .of_match_table	= mxc_src_ids,
		   },
	.probe = mxc_src_probe,
	.remove = mxc_src_remove,
};

/*!
 * Register src driver
 *
 */
int __init src_init(void)
{
	int ret = 0;

	ret = platform_driver_register(&mxc_src_driver);
	if (ret != 0)
	{
		printk(KERN_ALERT "SRC driver not registered\n");
		return -ENODEV;
	}
	else
		printk(KERN_INFO "SRC driver loaded\n");

	return ret;
}

/*!
 * Exit and free the src data
 *
 */
void __exit src_exit(void)
{
	platform_driver_unregister(&mxc_src_driver);
	return;
}

module_init(src_init);
module_exit(src_exit);

MODULE_AUTHOR("Freescale Semiconductor, Inc. + Continental Automotive AG");
MODULE_DESCRIPTION("System Reset Controller Driver for i.MX6");
MODULE_LICENSE("GPL");
