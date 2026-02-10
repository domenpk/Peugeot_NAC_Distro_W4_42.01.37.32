#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <linux/sysfs.h>
#include <linux/string.h>
#include <linux/kobject.h>
#include <linux/device.h>

MODULE_DESCRIPTION("BT RECOVERY MODULE");
MODULE_AUTHOR("Continental Corporation");
MODULE_LICENSE("GPL");

#define BTREC_INFO              KERN_INFO "[BtRecovery]:"
#define BTREC_ERROR             KERN_ERR "[BtRecovery]:"
#define T_PAUSE		50U

static int gpio = 0;
static struct kobject *btrec_kobject_root, *btrec_kobject;
static struct device * btrec_dev;
static unsigned last_t_pulse = 0;

module_param(gpio, int, S_IRUGO);
MODULE_PARM_DESC(gpio, "gpio number");

static void btrec_execute_recovery_sequence(unsigned t_pulse)
{
	printk(BTREC_INFO "Execution of Qualcomm sequence started\n");
	bool gpioOn = true;
	gpio_request(gpio, "sysfs");
	gpio_direction_output(gpio, gpioOn);
	gpio_export(gpio, false);

	gpio_set_value(gpio, 0);
	mdelay(200);

	gpio_set_value(gpio, 1);
	udelay(t_pulse);

	gpio_set_value(gpio, 0);
	udelay(T_PAUSE);

	gpio_set_value(gpio, 1);

	last_t_pulse = t_pulse;

	printk(BTREC_INFO "Execution of Qualcomm sequence completed for sequence corresponding to %u microseconds\n", t_pulse);
}

static ssize_t btrec_file_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "%u %u\n", last_t_pulse, T_PAUSE);
}

static ssize_t btrec_file_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	ssize_t ret = 0;
	unsigned t_pulse = 0;

	sscanf(buf, "%du", &t_pulse);

	if((t_pulse <= 38) && (t_pulse >= 28))
	{
		btrec_execute_recovery_sequence(t_pulse);
		ret = (ssize_t)count;
	}
	else
	{
		printk(BTREC_ERROR "Incorrect trigger value written(%u). Correct value should be in range 28-38.\n", t_pulse);
		ret = -1;
	}
	return ret;
}

static struct kobj_attribute btrec_attribute =__ATTR(value, 0660, btrec_file_show, btrec_file_store);


static int __init btrec_init(void)
{
	int ret = 0;
	printk(BTREC_INFO "Init BT Recovery module!\n");
	printk(BTREC_INFO "The GPIO used is: %d \n", gpio);
	if (!gpio_is_valid(gpio))
	{
		printk(BTREC_ERROR "GPIO_TEST: invalid GPIO!\n");
		ret = -1;
	}
	else
	{
		btrec_dev = root_device_register("btrecovery");
		btrec_kobject_root = &btrec_dev->kobj;
		ret = sysfs_create_file(btrec_kobject_root, &btrec_attribute.attr);
        	if (ret) {
                	printk(BTREC_ERROR"Failed to create the foo file in /sys/devices/btrecovery \n");
			sysfs_remove_file(btrec_kobject_root, &btrec_attribute.attr);
			kobject_put(btrec_kobject_root);
        	}
	}

	return ret;
}

static void __exit btrec_end(void)
{
	sysfs_remove_file(btrec_kobject_root, &btrec_attribute.attr);
	kobject_put(btrec_kobject_root);
	printk(BTREC_INFO "Exit BT Recovery module!\n");

}

module_init(btrec_init);
module_exit(btrec_end);
