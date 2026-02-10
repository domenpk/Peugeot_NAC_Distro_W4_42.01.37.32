/*
  emergency_dump.c

   Created on: 7 March 2015
       Author: Continental Automotive GmbH

How it works:
The emergency dump can be triggered by irq or manually.
Two parameters exist for that:
- gpio_no -> set the gpio which will be used as irq to trigger the dump
- trigger -> trigger the dump manually
These parameters can be passed as parameters when loading the module or
via /sys/module/<module name>/parameter.

The module itself has only a view functions:
init -> the init function
exit -> the exit function
register_irq -> will be called as consequence from setting the gpio_no
dump_system_info -> the function which finally dumps the system info
emergency_irq -> the irq_handler
parameter call back functions

License information:

GPL-2.0

Copyright (C) 2015 Alexander Block

This program is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation; either version 2 of the License, or (at your option) any later
version.

This program is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program; if not, write to the Free Software Foundation, Inc., 51 Franklin
Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/sysrq.h>
#include <linux/io.h>

#define MODULE_NAME "oip_emergency"

#define TZ_BASE_ADDRESS 0x021d0000
#define TZ_MEM_SIZE 4096

#define TZ1_IRQ_NO 140
#define TZ2_IRQ_NO 141

static int irq_no = -1;
static int gpio_no = -1;
static int trigger;
static int trustzone_ctrl = -1;
static dev_t emergency_dev; /*only the address is needed for register/free irq*/
static int register_interrupt(int local_gpio_no);
static irqreturn_t emergency_irq(int irq, void * dev_id);
static void dump_system_info(void);

static unsigned char *p_trustzone_mem = NULL;

/*
 * Module Init
 */
static int __init oip_emergency_init(void)
{
	pr_info("%s\n",__func__);

	return 0;
}

/*
 * Module Exit
 */
static void __exit oip_emergency_exit(void)
{
	if (irq_no >= 0) {
		free_irq(irq_no,&emergency_dev); //???
		irq_no = -1;
	}

	if (trustzone_ctrl > 0) {
		free_irq(TZ1_IRQ_NO,&emergency_dev);
		free_irq(TZ2_IRQ_NO,&emergency_dev);
	}

	if (p_trustzone_mem) {
		iounmap(p_trustzone_mem);
		release_mem_region(TZ_BASE_ADDRESS, TZ_MEM_SIZE);
	}
	pr_info("%s()\n", __func__);
}
module_init(oip_emergency_init);
module_exit(oip_emergency_exit);

/*
 * IRQ Handler
 */
static irqreturn_t emergency_irq(int irq, void * dev_id)
{
	dump_system_info();

	/* IRQ_HANDLED may cause any other handler on the same line (e.g. vlow)
	 * to be not called from the kernel anymore */
	return IRQ_NONE;
}

/*
 * Trustzone Dump function
 */
static void tz_dump(void)
{
	if( trustzone_ctrl & 0x01 ) {
		pr_alert("tz@00:0x%08x configuration - Configuration Register\n",readl((unsigned int *)(p_trustzone_mem))); /* adress which was accesed */
		pr_alert("tz@20:0x%08x fail_address_low - Fail Address Low Register\n",readl((unsigned int *)(p_trustzone_mem + 0x20))); /* adress which was accesed */
		pr_alert("tz@28:0x%08x fail_control - Fail Control Register\n",readl((unsigned int *)(p_trustzone_mem +0x28))); /* modus which was used */
		pr_alert("tz@2c:0x%08x fail_id - Fail ID Register\n",readl((unsigned int *)(p_trustzone_mem + 0x2c))); /* who accessed the mem */
		pr_alert("tz@10:0x%08x int_status - Interrupt Status Register\n",readl((unsigned int *)(p_trustzone_mem +0x10))); /* irq status */
	}
	if(trustzone_ctrl & 0x02) {
		handle_sysrq('l');
	}
	if(trustzone_ctrl & 0x04) {
		handle_sysrq('m');
	}
	if(trustzone_ctrl & 0x08) {
		handle_sysrq('p');
	}
	if(trustzone_ctrl & 0x10) {
		handle_sysrq('q');
	}
	if(trustzone_ctrl & 0x20) {
		handle_sysrq('t');
	}
	if(trustzone_ctrl & 0x40) {
		handle_sysrq('w');
	}
}

/*
 * IRQ Handler
 */
static irqreturn_t trustzone_irq(int irq, void * dev_id)
{
	static int printed = 0;

	if (trustzone_ctrl & 0x30000000) {
		if (!printed) {
			tz_dump();
			printed = 1;
		}
	} else {
		tz_dump();
	}

	if ((trustzone_ctrl & 0x10000000) && (printed)) {
		pr_alert("tz@20:0x%08x tz@28:0x%08x tz@2c:0x%08x\n",readl((unsigned int *)(p_trustzone_mem + 0x20)), readl((unsigned int *)(p_trustzone_mem + 0x28)), readl((unsigned int *)(p_trustzone_mem + 0x2c)));
	}

	writel (0,(p_trustzone_mem + 0x14)); /* ack irq */

	return IRQ_HANDLED;
}

/*
 * System Information Dump
 */
static void dump_system_info(void)
{
	pr_info("%s\n", __func__);
	/* set loglevel for console output */
	handle_sysrq('7');

	/* print sysrq info */
	handle_sysrq('l');
	handle_sysrq('m');
	handle_sysrq('p');
	handle_sysrq('q');
	handle_sysrq('t');
	handle_sysrq('w');
	handle_sysrq('s');
	handle_sysrq('u');
}

/*
 * GPIO IRQ Register
 */
static int register_interrupt(int local_gpio_no)
{
	int ret = 0;

	pr_info("register_interrupt()\n");

	/* is another gpio requested */
	if (local_gpio_no != gpio_no) {
		/* was another IRQ already requested before? Free it */
		if (irq_no >= 0) {
			pr_info("freeing irq %d\n", irq_no);
			free_irq(irq_no,&emergency_dev);
			irq_no = -1;
		}

		gpio_no = local_gpio_no;

		/* a value >= 0 will request a new irq, a negative will keep it disabled */
		if (gpio_no >= 0) {
			irq_no = gpio_to_irq(gpio_no);
			if (irq_no >= 0) {
				ret = request_irq(irq_no, emergency_irq, IRQF_SHARED|IRQF_TRIGGER_RISING|IRQF_TRIGGER_FALLING, "IRQ_EMERGENCY_DUMP", &emergency_dev);
				if (ret < 0 ) {
					pr_err("request_irq() failed %d\n", ret);
				} else {
					pr_info("registered gpio 0x%x irq 0x%x\n", gpio_no, irq_no);
				}
			} else {
				pr_err("gpio_to_irq() failed %d\n", irq_no);
			}
		} else {
			pr_info("no irq registered for gpio %d\n", gpio_no);
		}
	}
	return ret;
}

/*
 * GPIO Parameter Callback
 */
static int param_set_gpio_no(const char *val, const struct kernel_param *kp)
{
	int ret = 0;
	long new_gpio_no;

	ret = kstrtol(val, 10, &new_gpio_no);
	if (ret) {
		pr_err("Invalid parameter format. No Integer.\n");
		ret = -EINVAL;
		goto exit;
	}

	register_interrupt((int)new_gpio_no);
exit:
	return ret;
}

static struct kernel_param_ops param_ops_gpio_no = {
 .set = param_set_gpio_no,
 .get = param_get_int,
};

module_param_cb(gpio_no, &param_ops_gpio_no, &gpio_no, S_IRUSR | S_IWUSR | S_IRGRP);
MODULE_PARM_DESC(gpio_no, "GPIO number to use. This GPIO must be able to generate interrupts. A value < 0 disables the interrupt trigger");

/*
 * Trigger Parameter Callback
 */
static int param_set_trigger(const char *val, const struct kernel_param *kp)
{
	int ret = 0;
	unsigned long trigger;

	ret = kstrtoul(val, 10, &trigger);
	if (ret) {
		pr_err("Invalid parameter format. No Integer.\n");
		ret = -EINVAL;
		goto exit;
	}

	dump_system_info();
exit:
	return ret;
}

static struct kernel_param_ops param_ops_trigger = {
 .set = param_set_trigger,
 .get = NULL,
};

module_param_cb(trigger, &param_ops_trigger, &trigger, S_IRUSR | S_IWUSR | S_IRGRP);
MODULE_PARM_DESC(trigger, "Manual trigger for the system dump. Write a value >=0 to this parameter under /sys/modules/<module>/parameters to trigger the dump");

/*
 * Trustzone Parameter Callback
 */
static int param_set_trustzone_ctrl(const char *val, const struct kernel_param *kp)
{
	int ret = 0;
	long new_tz_ctrl_val;

	ret = kstrtol(val, 16, &new_tz_ctrl_val);
	if (ret) {
		pr_err("Invalid parameter format. No Integer.\n");
		ret = -EINVAL;
		goto exit;
	}

	if ((new_tz_ctrl_val > 0) && (trustzone_ctrl <= 0)) {
		if (!request_mem_region(TZ_BASE_ADDRESS, TZ_MEM_SIZE, "tz_mem")) {
			pr_err("err:req mem reg failed\n");
			ret = -EBUSY;
			goto exit;
		}
		p_trustzone_mem = ioremap(TZ_BASE_ADDRESS, TZ_MEM_SIZE);
		if ( !p_trustzone_mem ) {
			pr_err("err:tz mem remap failed\n");
			goto release_mem_region;
		}

		ret = request_irq(TZ1_IRQ_NO, trustzone_irq, IRQF_SHARED|IRQF_TRIGGER_HIGH, "IRQ_TZASC1", &emergency_dev);
		if (ret < 0) {
			pr_err("request_irq() failed %d\n", ret);
			goto iounmap;
		}
		ret = request_irq(TZ2_IRQ_NO, trustzone_irq, IRQF_SHARED|IRQF_TRIGGER_HIGH, "IRQ_TZASC2", &emergency_dev);
		if (ret < 0) {
			pr_err("request_irq() failed %d\n", ret);
			goto free_tzasc_irq1;
		}
		
		if (new_tz_ctrl_val & 0x000f0000) {
		    writel ( ((new_tz_ctrl_val >> 16) - 1), (p_trustzone_mem + 0x04)); /* set action register */
		}
	}

	if ((new_tz_ctrl_val <= 0) && (trustzone_ctrl > 0)) {
		pr_info("Disable trustzone control\n");
		trustzone_ctrl = new_tz_ctrl_val;
		goto free_tzasc_irq2;
	}

	trustzone_ctrl = new_tz_ctrl_val;

	goto exit;

free_tzasc_irq2:
	free_irq(TZ2_IRQ_NO,&emergency_dev);

free_tzasc_irq1:
	free_irq(TZ1_IRQ_NO,&emergency_dev);

iounmap:
	iounmap(p_trustzone_mem);

release_mem_region:
	release_mem_region(TZ_BASE_ADDRESS, TZ_MEM_SIZE);

exit:
	return ret;
}

static struct kernel_param_ops param_ops_tzasc = {
 .set = param_set_trustzone_ctrl,
 .get = NULL,
};

module_param_cb(trustzone_ctrl, &param_ops_tzasc, &trustzone_ctrl, S_IRUSR | S_IWUSR | S_IRGRP);
MODULE_PARM_DESC(trustzone_ctrl, "Change the trustzone action (hex val e.g trustzone_ctrl=40000001). Write a value > 0 to this parameter under /sys/modules/<module>/parameters to enable the TZ IRQ, 0 disables the interrupt\n"
				"A value > 0 will change the output to be written in case of an trustzone interrupt (bitfield)\n"
				"00000001 -> print the content of the trustzone registers\n"
				"00000002 -> show-backtrace-all-active-cpus\n"
				"00000004 -> show-memory-usage\n"
				"00000008 -> show-registers\n"
				"00000010 -> show-all-timers\n"
				"00000020 -> show-task-states\n"
				"00000040 -> show-blocked-tasks\n"
				"10000000 -> print once all configured dumps and a oneliner for all other tz irqs\n"
				"20000000 -> print only once in a lifecycle\n"
				"Define the response of TZASC when a permission fail appears: 0x00 = don't touch, use the default from Bootloader\n"
				"00010000 -> set int LOW ann issue an OKAY response\n"
				"00020000 -> set int LOW ann issue an DECERR response\n"
				"00030000 -> set int HIGH ann issue an OKAY response\n"
				"00040000 -> set int HIGH ann issue an DECERR response\n"
);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("A.Block @ Continental Automotive GmbH");
MODULE_DESCRIPTION("Module to dump as much information as possible from the current state of the system.\n"
			"It can be used to get information from a system which does not responce anymore but is still able to react on interrupts.\n"
			"It may be triggered by an interrupt or manualy via the sysfs.\n"
			"Be sure that the sysrq mask is set to 1 to get all informations (/proc/sys/kernel/sysrq).\n"
		   "Currently these sysrq informations are dumped:\n"
		   " l -> show-backtrace-all-active-cpus\n"
		   " m -> show-memory-usage\n"
		   " p -> show-registers\n"
		   " q -> show-all-timers\n"
		   " t -> show-task-states\n"
		   " w -> show-blocked-tasks\n"

		   " s -> sync\n"
		   " u -> umount\n"
);

MODULE_VERSION("2:0.0");
