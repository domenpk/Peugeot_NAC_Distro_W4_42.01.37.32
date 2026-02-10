/*
 * drivers/watchdog/conti_wdog.c
 *
 * Copyright (C) 2013, Continental Automotive GmbH.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program; if not, write to the Free Software Foundation, Inc., 59 Temple
 * Place - Suite 330, Boston, MA 02111-1307 USA.
 *
 * Watchdog Proxy
 *  the hardware setup is such that an external chip serves as the watchdog and
 *  resets the main CPU/SoC in case of an expired watchdog timer.
 *  the external watchdog (seperate uController) observes the states of three
 *  hardware pins (GPIOs); the pattern on pins 'state1' and 'state2' are used
 *  to determine the state of the system (bootloader started, kernel started, aso)
 *  the 'lifesign' line is expected to toggle regularly - if it does not toggle
 *  anymore, the watchdog chip/controller resets the main SoC.
 *
 *  implementation is such that a timer 'alive' is used to generate the toggling
 *  lifesign signal. a second timer 'death' is used to observe incoming keepalive
 *  triggers - in that case this timer simply is restarted. when the 'death' timer
 *  expires without having received at least one keepalive trigger, the toggling
 *  of the lifesign signal is cancelled by killing the 'alive' timer.
 *
 *  sending of the keepalive pings is the responsibility of the watchdog user,
 *  it follows the standard watchdog API (e.g. systemd can be configured that
 *  way).
 *
 *  heartbeat states:
 *  1.) KERNEL_STARTED - this is signalled at the start of the watchdog device
 *  2.) BASE_RUNNING   - this is signalled as soon as /dev/watchdog is opened
 *
 * Update:
 * 26-jun-2017 - fixed interpretation of gpio_get_value()'s return code
 * 18-jan-2017 - added callback interface for emergency notifciation
 * 16-dec-2014 - added timestamp recording (accessible via sysfs 'timestamp')
 *               fixed: initialize lifesign with current value of GPIO pin
 * 08-may-2014 - added debug messages for easier PR analysis
 * 22-jan-2014 - sysfs interface 'disable' added to disable sending of heartbeats
 *               even in case when the system still is operable, to force restart
 */

/* #define DEBUG */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/watchdog.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <asm/mach-types.h>
#include <linux/gpio.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/string.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/list.h>
#include <linux/slab.h>

#define CONTI_WDP_MAX_TIME      60
#define CONTI_WDP_DEFAULT_TIME   3      /* in seconds */
#define CONTI_WDP_STATUS_OPEN    0
#define CONTI_WDP_ENABLED        1

#define STATE1(state) (unsigned int)( state     & 0x01)
#define STATE2(state) (unsigned int)((state>>1) & 0x01)
#define STATE3(state) (unsigned int)((state>>2) & 0x01)
#define STATE4(state) (unsigned int)((state>>3) & 0x01)

#define CONTI_WDOG_PROXY "conti-wdog-proxy"

enum {
	CONTI_WDOG_STATE_KERNEL_STARTED,
	CONTI_WDOG_STATE_BASE_RUNNING,
	CONTI_WDOG_STATE_NUMOF
};

static struct _conti_wdp {
	unsigned long status;
	unsigned current_state;
	unsigned new_state;
	unsigned lifesign;
	unsigned exitus;
	unsigned disable;
	struct timer_list alive;
	struct timer_list death;
	unsigned int gpio_lifesign;
	unsigned int gpio_state1;
	unsigned int gpio_state2;
	unsigned int gpio_state3; /* not foreseen yet */
	unsigned int gpio_state4; /* not foreseen yet */
	unsigned char state[CONTI_WDOG_STATE_NUMOF];
	unsigned int usestate34;
	unsigned int showtoggle;
	struct timespec timestamp;
} conti_wdp;

static struct miscdevice conti_wdp_miscdev;

static unsigned log_trigger = 1;
static unsigned timeout = CONTI_WDP_DEFAULT_TIME;
module_param(timeout, uint, 0);
MODULE_PARM_DESC(timeout, "Watchdog timeout in seconds (default="
		__MODULE_STRING(CONTI_WDP_DEFAULT_TIME) ")");

static const struct watchdog_info conti_wdp_info = {
	.identity = "conti watchdog proxy",
	.options = WDIOF_KEEPALIVEPING | WDIOF_SETTIMEOUT,
};

static DEFINE_MUTEX(cb_list_lock);
#define LIMIT_NONE	0
#define LIMIT_HEAD	1
#define LIMIT_TAIL	2
static LIST_HEAD(cb_list);
struct cb_entry {
	struct list_head list;
	int limit;
	int priority;
	void (*callback)(void);	
};
#define LIMIT_STR(lim) \
	(lim==LIMIT_NONE ?"LIMIT_NONE" \
	 : (lim==LIMIT_HEAD ?"LIMIT_HEAD" \
	    : (lim==LIMIT_TAIL ?"LIMIT_TAIL" \
	        : "invalid LIMIT")))
static void call_emergency_callbacks(char *msg);

/* SYSFS chip-state attribute get and set functions */
static ssize_t conti_wdp_sys_attr_disable_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t conti_wdp_sys_attr_disable_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t conti_wdp_sys_attr_timestamp_show(struct device *dev, struct device_attribute *attr, char *buf);

/* definition of SYSFS attributes for device */
static DEVICE_ATTR(disable,   0666, conti_wdp_sys_attr_disable_show,   conti_wdp_sys_attr_disable_store);
static DEVICE_ATTR(timestamp, 0444, conti_wdp_sys_attr_timestamp_show, NULL);

/* asynchronous timer function for heart-beat reporting */
static void conti_wdp_heartbeat(long unsigned int arg)
{
	static int disabled = -1; /* force printing of initial state */
	unsigned long jiffies_next = jiffies + CONFIG_CONTI_HEARTBEAT_PULSE * HZ / 1000;

	if (conti_wdp.disable) {
		if (disabled != conti_wdp.disable) {
			dev_alert(conti_wdp_miscdev.parent,
			          "** WATCHDOG DISABLED **\n");

			call_emergency_callbacks("forced watchdog disable");
		}
	} else {
		if (disabled != conti_wdp.disable)
			dev_alert(conti_wdp_miscdev.parent,
			          "** WATCHDOG ENABLED **\n");

		conti_wdp.lifesign = !conti_wdp.lifesign;

		if (conti_wdp.current_state != conti_wdp.new_state) {
			if (conti_wdp.usestate34) {
				dev_alert(conti_wdp_miscdev.parent,
					  "new state: %s (State1=%d State2=%d State3=%d State4=%d)\n",
					  conti_wdp.new_state == CONTI_WDOG_STATE_KERNEL_STARTED
					  ?"KERNEL_STARTED"
					  :(conti_wdp.new_state == CONTI_WDOG_STATE_BASE_RUNNING
					    ?"BASE_RUNNING"
					    :"?"),
					  STATE1(conti_wdp.state[conti_wdp.new_state]),
					  STATE2(conti_wdp.state[conti_wdp.new_state]),
					  STATE3(conti_wdp.state[conti_wdp.new_state]),
					  STATE4(conti_wdp.state[conti_wdp.new_state]));
			}
			else {
				dev_alert(conti_wdp_miscdev.parent,
					  "new state: %s (State1=%d State2=%d)\n",
					  conti_wdp.new_state == CONTI_WDOG_STATE_KERNEL_STARTED
					  ?"KERNEL_STARTED"
					  :(conti_wdp.new_state == CONTI_WDOG_STATE_BASE_RUNNING
					    ?"BASE_RUNNING"
					    :"?"),
					  STATE1(conti_wdp.state[conti_wdp.new_state]),
					  STATE2(conti_wdp.state[conti_wdp.new_state]));
			}
			conti_wdp.current_state = conti_wdp.new_state;
		}

		if (conti_wdp.showtoggle) {
			dev_info(conti_wdp_miscdev.parent,
				 "** WATCHDOG TOGGLE ** (LifeSign=%d; jiffies=%lu, next=%lu)\n",
				 conti_wdp.lifesign, jiffies, jiffies_next);
		}

		gpio_set_value(conti_wdp.gpio_state1,
		               STATE1(conti_wdp.state[conti_wdp.current_state]));
		gpio_set_value(conti_wdp.gpio_state2,
		               STATE2(conti_wdp.state[conti_wdp.current_state]));

		if (conti_wdp.usestate34) {
			gpio_set_value(conti_wdp.gpio_state3,
				STATE3(conti_wdp.state[conti_wdp.current_state]));
			gpio_set_value(conti_wdp.gpio_state4,
				STATE4(conti_wdp.state[conti_wdp.current_state]));
		}

		if (conti_wdp.lifesign) {
			/* switch from low to high -> rising edge
			 * -> store timestamp
			 */
			ktime_get_ts(&conti_wdp.timestamp);
		}

		gpio_set_value(conti_wdp.gpio_lifesign,
		               conti_wdp.lifesign);

		log_trigger = 1;
	}
	disabled = conti_wdp.disable;

	/* (re-)start heart-beat timer */
	mod_timer(&conti_wdp.alive, jiffies_next);
}

/* asynchronous timer function for heart-beat cancellation */
static void conti_wdp_heartattack(long unsigned int arg)
{
	dev_alert(conti_wdp_miscdev.parent,
	          "** WATCHDOG ERROR -- LifeSign disabled **\n");

	call_emergency_callbacks("watchdog attack!");

	del_timer(&conti_wdp.alive);
}

/* (re-)start the heart-beat observation */
static void conti_wdp_restart_observation(int first_call)
{
	if (log_trigger && !first_call) {
		dev_info(conti_wdp_miscdev.parent,
		         "** KEEP ALIVE TRIGGER **\n");
		log_trigger = 0;
	}

	mod_timer(&conti_wdp.death, jiffies + conti_wdp.exitus * HZ);
}

/* keepalive ping */
static void conti_wdp_lifesign(void)
{
	conti_wdp_restart_observation(0);
}

/* single-instance open - switch state and start monitoring */
static int conti_wdp_open(struct inode *inode, struct file *file)
{
	if (test_and_set_bit(CONTI_WDP_STATUS_OPEN, &conti_wdp.status)) {
		return -EBUSY;
	}

	/* switch to new state */
	conti_wdp.new_state = CONTI_WDOG_STATE_BASE_RUNNING;
	conti_wdp_restart_observation(1);

	return nonseekable_open(inode, file);
}

static int conti_wdp_close(struct inode *inode, struct file *file)
{
	clear_bit(CONTI_WDP_STATUS_OPEN, &conti_wdp.status);
	return 0;
}

static long conti_wdp_ioctl(struct file *file, unsigned int cmd,
                            unsigned long arg)
{
	void __user *argp = (void __user *)arg;
	int __user *p = argp;
	int new_value;

	switch (cmd) {
	case WDIOC_GETSUPPORT:
		return copy_to_user(argp, &conti_wdp_info,
		                    sizeof(struct watchdog_info)) ?-EFAULT :0;

	case WDIOC_GETSTATUS:
	case WDIOC_GETBOOTSTATUS:
		return put_user(0, p);

	case WDIOC_KEEPALIVE:
		conti_wdp_lifesign();
		return 0;

	case WDIOC_SETTIMEOUT:
		if (get_user(new_value, p)) {
			return -EFAULT;
		}
		if ((new_value < 1) || (new_value > CONTI_WDP_MAX_TIME)) {
			return -EINVAL;
		}
		conti_wdp.exitus = new_value;
		conti_wdp_lifesign();

		/* Fallthrough to return current value */
	case WDIOC_GETTIMEOUT:
		return put_user(conti_wdp.exitus, p);

	case WDIOC_SETPRETIMEOUT: /*not used*/
	case WDIOC_GETPRETIMEOUT: /*not used*/
	default:
		return -ENOTTY;
	}
}

static const struct file_operations conti_wdp_fops = {
	.owner = THIS_MODULE,
	.llseek = no_llseek,
	.unlocked_ioctl = conti_wdp_ioctl,
	.open = conti_wdp_open,
	.release = conti_wdp_close,
};

static struct miscdevice conti_wdp_miscdev = {
	.minor = WATCHDOG_MINOR,
	.name = "watchdog",
	.fops = &conti_wdp_fops,
};

static int __init conti_wdp_probe(struct platform_device *pdev)
{
	int ret = -ENODEV;
	struct device_node *np = pdev->dev.of_node;
	u32 len;
	int num_states;

	conti_wdp.showtoggle = 1; /* show toggle by default */
	of_property_read_u32(np, "showtoggle", &conti_wdp.showtoggle);

	conti_wdp.gpio_lifesign = of_get_named_gpio(np, "lifesign-gpio", 0);
	if (!gpio_is_valid(conti_wdp.gpio_lifesign)) {
		dev_err(&pdev->dev, "invalid or missing 'lifesign-gpio'\n");
		return -ENODEV;
	}

	conti_wdp.gpio_state1 = of_get_named_gpio(np, "state1-gpio", 0);
	if (!gpio_is_valid(conti_wdp.gpio_state1)) {
		dev_err(&pdev->dev, "invalid or missing 'state1-gpio'\n");
		return -ENODEV;
	}

	conti_wdp.gpio_state2 = of_get_named_gpio(np, "state2-gpio", 0);
	if (!gpio_is_valid(conti_wdp.gpio_state2)) {
		dev_err(&pdev->dev, "invalid or missing 'state2-gpio'\n");
		return -ENODEV;
	}

	of_property_read_u32(np, "usestate34", &conti_wdp.usestate34);

	if (conti_wdp.usestate34) {

		conti_wdp.gpio_state3 = of_get_named_gpio(np, "state3-gpio", 0);
		if (!gpio_is_valid(conti_wdp.gpio_state3)) {
			dev_err(&pdev->dev, "invalid or missing 'state3-gpio'\n");
			return -ENODEV;
		}
		
		conti_wdp.gpio_state4 = of_get_named_gpio(np, "state4-gpio", 0);
		if (!gpio_is_valid(conti_wdp.gpio_state4)) {
			dev_err(&pdev->dev, "invalid or missing 'state4-gpio'\n");
			return -ENODEV;
		}
	}

	if (!of_find_property(np, "states", &len)) {
		dev_err(&pdev->dev, "missing 'states'\n");
		return -EINVAL;
	}
	num_states = of_property_count_u8_elems(np, "states");
	if (num_states != 2) {
		dev_err(&pdev->dev, "incorrect number of 'states' defined (%d != 2)\n", num_states);
		return ((num_states < 0) ?num_states :-EINVAL);
	}
	of_property_read_u8_array(np, "states", conti_wdp.state, (size_t)num_states);

	conti_wdp_miscdev.parent = &pdev->dev;

	conti_wdp.exitus = clamp_t(unsigned, timeout, 1, CONTI_WDP_MAX_TIME);
	if (conti_wdp.exitus != timeout) {
		dev_warn(&pdev->dev, "Initial timeout out of range! "
		         "Clamped from %u to %u\n", timeout, conti_wdp.exitus);
	}

	if ( (ret = gpio_request(conti_wdp.gpio_lifesign, "LifeSign")) ||
	     (ret = gpio_request(conti_wdp.gpio_state1, "HeartBeat State1")) ||
	     (ret = gpio_request(conti_wdp.gpio_state2, "HeartBeat State2")) ) {
		dev_err(&pdev->dev, "failed to request GPIOs!\n");
		goto fail;
	}

	if (conti_wdp.usestate34) {
		if ( (ret = gpio_request(conti_wdp.gpio_state3, "HeartBeat State3")) ||
		     (ret = gpio_request(conti_wdp.gpio_state4, "HeartBeat State4")) ) {
			dev_err(&pdev->dev, "failed to request state 3&4 GPIOs!\n");
			goto fail;
		}
	}

	ret = misc_register(&conti_wdp_miscdev);
	if (ret) {
		dev_err(&pdev->dev, "failed to register device!\n");
		goto fail;
	}

	setup_timer(&conti_wdp.alive, conti_wdp_heartbeat, 0);
	setup_timer(&conti_wdp.death, conti_wdp_heartattack, 0);

	/* start heart beat */
	conti_wdp.current_state = -1;
	conti_wdp.new_state     = CONTI_WDOG_STATE_KERNEL_STARTED;
	conti_wdp.disable       = !CONTI_WDP_ENABLED;
	conti_wdp.lifesign      = !!gpio_get_value(conti_wdp.gpio_lifesign);
	conti_wdp_heartbeat(0);

	dev_info(&pdev->dev, "started (heart-beat: %u ms; monitoring: %u s)\n",
	         CONFIG_CONTI_HEARTBEAT_PULSE, conti_wdp.exitus);

	return 0;

fail:
	conti_wdp_miscdev.parent = NULL;
	return ret;
}

static int __exit conti_wdp_remove(struct platform_device *pdev)
{
	misc_deregister(&conti_wdp_miscdev);

	conti_wdp_miscdev.parent = NULL;
	return 0;
}

static void dbg_cb_list(char *note)
{
	struct cb_entry *it;

	if (list_empty(&cb_list)) {
		printk(KERN_INFO "[%s] empty list!\n", note);
	} else {
		printk(KERN_INFO "[%s]\n", note);
		printk(KERN_INFO "  cb_list@%08p { head@%p, tail@%p } = {\n",
		       &cb_list, cb_list.next, cb_list.prev);
		list_for_each_entry(it, &cb_list, list) {
			printk(KERN_INFO
			       "    @%08p { { prv@%08p, nxt@%08p }, %s, prio:%08x, cb:%p }\n",
			       it, it->list.prev, it->list.next,
			       LIMIT_STR(it->limit), it->priority, it->callback);
		}
		printk(KERN_INFO "  }\n");
	}
}

static void call_emergency_callbacks(char *note)
{
	struct cb_entry *it, *tmp;

	mutex_lock(&cb_list_lock);
	printk(KERN_INFO "watchdog calling registered CallBacks [%s]:\n", note);
	printk(KERN_INFO "  cb_list@%08p { head@%p, tail@%p } = {\n",
	       &cb_list, cb_list.next, cb_list.prev);
	list_for_each_entry_safe(it, tmp, &cb_list, list) {
		printk(KERN_INFO
		       "    @%08p { { prv@%08p, nxt@%08p }, %s, prio:%08x, cb:%p }\n",
		       it, it->list.prev, it->list.next,
		       LIMIT_STR(it->limit), it->priority, it->callback);
		mutex_unlock(&cb_list_lock);
		it->callback();
		mutex_lock(&cb_list_lock);
	}
	printk(KERN_INFO "  }\n");
	mutex_unlock(&cb_list_lock);
}

int watchdog_register_emergency_cb(void (*callback)(void), int priority)
{
	struct cb_entry *head = NULL, *tail = NULL, *entry = NULL, *it;
	int err = 0;
	int prio_head = 1, prio_tail = 0x7FFFFFFE;

	entry = kmalloc(sizeof(struct cb_entry), GFP_KERNEL);
	if (!entry)
		err = -ENOMEM;
	else {
		mutex_lock(&cb_list_lock);
		if (!list_empty(&cb_list)) {
			head = list_first_entry(&cb_list, struct cb_entry, list);
			prio_head = head->priority;
			if (head->limit != LIMIT_HEAD)
				head = NULL;

			tail = list_last_entry(&cb_list, struct cb_entry, list);
			prio_tail = tail->priority;
			if (tail->limit != LIMIT_TAIL)
				tail = NULL;
		}

		entry->limit = LIMIT_NONE;
		entry->callback = callback;

		dbg_cb_list("watchdog_register_emergency_cb IN");
		switch (priority) {
		  case WDG_CB_ADD_FIRST:
			if (head) {
				err = -ENOTEMPTY;
			} else {
				entry->limit = LIMIT_HEAD;
				entry->priority = 0;
				list_add(&entry->list, &cb_list);
			}
			break;

		  case WDG_CB_ADD_HEAD:
			if (head) {
				entry->priority = prio_head + 1;
				list_add(&entry->list, &head->list);
			} else {
				entry->priority = prio_head;
				list_add(&entry->list, &cb_list);
			}
			break;

		  case WDG_CB_ADD_TAIL:
			if (tail) {
				entry->priority = prio_tail - 1;
				list_add_tail(&entry->list, &tail->list);
			} else {
				entry->priority = prio_tail;
				list_add_tail(&entry->list, &cb_list);
			}
			break;

		  case WDG_CB_ADD_LAST:
			if (tail) {
				err = -ENOTEMPTY;
			} else {
				entry->limit = LIMIT_TAIL;
				entry->priority = 0x7FFFFFFF;
				list_add_tail(&entry->list, &cb_list);
			}
			break;

		  default:
			priority &= WDG_CB_PRIO_MASK;
			list_for_each_entry(it, &cb_list, list) {
				if (it->priority >= priority) {
					entry->priority = priority;
					list_add(&entry->list, &it->list);
					break;
				}
			}
			break;
		}
		dbg_cb_list("watchdog_register_emergency_cb OUT");
		mutex_unlock(&cb_list_lock);

		if (err)
			kfree(entry);
		else
			err = entry->priority;
	}

	return err;
}
EXPORT_SYMBOL(watchdog_register_emergency_cb);

int watchdog_unregister_emergency_cb(void (*callback)(void))
{
	struct cb_entry *entry, *tmp;
	int err = -ENOENT;

	mutex_lock(&cb_list_lock);
	dbg_cb_list("watchdog_unregister_emergency_cb IN");
	list_for_each_entry_safe(entry, tmp, &cb_list, list) {
		if (entry->callback == callback) {
			list_del(&entry->list);
			kfree(entry);
			err = 0;
		}
	}
	dbg_cb_list("watchdog_unregister_emergency_cb OUT");
	mutex_unlock(&cb_list_lock);

	return err;
}
EXPORT_SYMBOL(watchdog_unregister_emergency_cb);

static const struct of_device_id conti_wdp_driver_dt_ids[] = {
	{ .compatible = "conti,watchdog", },
	{ /* sentinel */ }
};

static struct platform_driver conti_wdp_driver = {
	.remove = conti_wdp_remove,
	.driver = {
		.name  = CONTI_WDOG_PROXY,
		.owner = THIS_MODULE,
		.of_match_table	= conti_wdp_driver_dt_ids,
	},
};

static ssize_t conti_wdp_sys_attr_disable_show(struct device *dev,
  struct device_attribute *attr, char *buf)
{
	if (conti_wdp.disable)
		scnprintf(buf, PAGE_SIZE, "disable [1|0]: 1\n");
	else
		scnprintf(buf, PAGE_SIZE, "disable [1|0]: 0\n");

	return strlen(buf);
}

static ssize_t conti_wdp_sys_attr_disable_store(struct device *dev,
  struct device_attribute *attr, const char *buf, size_t count)
{
	if (strncmp(buf, "1", 1) == 0)
		conti_wdp.disable = 1;
	else
		conti_wdp.disable = 0;

	return count;
}

static ssize_t conti_wdp_sys_attr_timestamp_show(struct device *dev,
  struct device_attribute *attr, char *buf)
{
	scnprintf(buf, PAGE_SIZE, "%ldsec+%ldnsec\n",
	          conti_wdp.timestamp.tv_sec, conti_wdp.timestamp.tv_nsec);

	return strlen(buf);
}

static int conti_wdp_setup_sysfs(struct device *pdev)
{
	return device_create_file(pdev, &dev_attr_disable) ||
	       device_create_file(pdev, &dev_attr_timestamp);
}

static void conti_wdp_cleanup_sysfs(struct device *pdev)
{
	device_remove_file(pdev, &dev_attr_timestamp);
	device_remove_file(pdev, &dev_attr_disable);
}

static void conti_wdp_exit(void)
{
	conti_wdp_cleanup_sysfs(conti_wdp_miscdev.parent);
	platform_driver_unregister(&conti_wdp_driver);
}
module_exit(conti_wdp_exit);

static int __init conti_wdp_init(void)
{
	int err = platform_driver_probe(&conti_wdp_driver, conti_wdp_probe);
	if (!err) {
		/* these sysfs interfaces are exposed under:
		 * "/sys/bus/platform/drivers/conti-wdog-proxy/contiwdog.<nn>/"
		 * "/sys/class/misc/watchdog/device/"
		 * "/sys/devices/soc0/contiwdog.<nn>/"
		 * <nn>: device number; this is related to position within .dts
		 */
		err = conti_wdp_setup_sysfs(conti_wdp_miscdev.parent);
		if (err)
			conti_wdp_exit();
	}
	return err;
}
module_init(conti_wdp_init);

MODULE_AUTHOR("Joerg Scheuermann");
MODULE_DESCRIPTION("Continental Watchdog proxy");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS_MISCDEV(WATCHDOG_MINOR);
MODULE_ALIAS("platform:" CONTI_WDOG_PROXY);
