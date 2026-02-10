/*
 * power_vlow_handler.c
 *
 * Copyright (C) 2017, Continental Automotive GmbH.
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
 * vlow_handler
 *
 *
 * Update:
 */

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
#include <linux/gpio.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/string.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/mm.h>
#include <linux/proc_fs.h>
#include <linux/kthread.h>
#include <linux/interrupt.h>
#include <linux/syscalls.h>
#include <linux/delay.h>

#include <uapi/mtd/vlow_handler.h>
#include "linux/power/power_vlow_handler.h"

static DEFINE_MUTEX(cb_list_lock);
static DEFINE_MUTEX(vlow_commit_mutex);
#define LIMIT_NONE	0
#define LIMIT_HEAD	1
#define LIMIT_TAIL	2
static LIST_HEAD(cb_list_ioctl);
static LIST_HEAD(cb_list_mmap);
struct cb_entry {
	struct list_head list;
	int limit;
	int priority;
	int (*callback)(void*, void*);
};
#define LIMIT_STR(lim) \
	(lim==LIMIT_NONE ?"LIMIT_NONE" \
	 : (lim==LIMIT_HEAD ?"LIMIT_HEAD" \
	    : (lim==LIMIT_TAIL ?"LIMIT_TAIL" \
	        : "invalid LIMIT")))

static int power_vlow_handler_call_callbacks(char *msg,
						void* arg1,
						void* arg2,
						struct list_head *list);
static int power_vlow_handler_call_callbacks_ioctl(char *note,
						unsigned int cmd,
						unsigned long arg);
static int power_vlow_handler_call_callbacks_mmap(char *note,
						struct file *file,
						struct vm_area_struct *vma);
static int power_vlow_handler_register_cb(int (*callback)(void*, void*),
						int priority,
						struct list_head *cb_list);
static int power_vlow_handler_unregister_cb(int (*callback)(void*, void*),
						struct list_head *cb_list);

#define MX6_VLOW_UNUSED (-2)
#define VLOWCOMMIT_DEFAULT 0 /* default: do not commit when vlow occurs */
static int vlowcommit = -1; /* uninitialized */
module_param(vlowcommit, int, 0);
MODULE_PARM_DESC(vlowcommit, "disable/enable commit during vlow with "
		"vlow_handler.vlowcommit=[0|1] (default=0, disabled)");

#define POWER_VLOW_MINOR 254
#define dbg_info(...) printk(KERN_INFO"[VLOW]:" __VA_ARGS__)
#ifdef VLOW_DEBUG
#define dbg(...) printk("[VLOW]:" __VA_ARGS__)
#define dbg_verb(...) printk(KERN_INFO"[VLOW]:" __VA_ARGS__)
#else
#define dbg(...)
#define dbg_verb(...)
#endif
static volatile unsigned int power_vlow_condition;

static struct task_struct *power_vlow_commit_thread;
static unsigned int power_vlow_occured;
static unsigned int power_vlow_event;
static unsigned int power_vlow_newevent;
static struct timespec power_vlow_ts;

static unsigned int power_vlow_gpio1;
static unsigned int power_vlow_gpio2;
static int power_vlow_gpio1_polarity;
static int power_vlow_gpio2_polarity;

static int power_vlow_open(struct inode *inode, struct file *file)
{
	return 0;
};

static DECLARE_WAIT_QUEUE_HEAD(power_vlow_event_wait);

static ssize_t power_vlow_read(struct file *file, char __user *buf,
				size_t count, loff_t *ppos)
{
	DEFINE_WAIT(wait);
	int retval = 0;
	char data = 0;

	if(count!=1) return -EINVAL;

	for(;;) {
		prepare_to_wait(&power_vlow_event_wait, &wait, TASK_INTERRUPTIBLE);
		if(power_vlow_newevent) {
			dbg("%s vlow_event %d\n",__func__, power_vlow_event );
			power_vlow_newevent = 0;
			data = power_vlow_event;
			retval = 1;
			if(copy_to_user(buf, &data, retval))
				retval = -EFAULT;
			break;
		}
		if(signal_pending(current)) {
                        retval = -EINTR;
                        break;
                }
		schedule();
	}
	finish_wait(&power_vlow_event_wait, &wait);

	return retval;
};

static unsigned int power_vlow_poll(struct file *file, poll_table *wait)
{
	unsigned int mask = 0;

	poll_wait(file, &power_vlow_event_wait, wait);
	if(power_vlow_newevent) {
		mask |= POLLIN | POLLRDNORM;
	}

	return mask;
}

static int power_vlow_mmap(struct file *file, struct vm_area_struct *vma)
{
	return power_vlow_handler_call_callbacks_mmap("mmap_cb", file, vma);
};

/*******************************************************************
 * int power_vlow_condition_met(void)
 *
 * This function checks both vlow_gpio1 and vlow_gpio2 to determine
 * if vlow condition is on.
 *
 * Return: 0 if vlow condition is off
 *         1 if vlow condition is on
 *
 *******************************************************************/
static int power_vlow_condition_met(void)
{
	int v1 = -1, v2 = -1, ret = 0;

	if (power_vlow_gpio1 != MX6_VLOW_UNUSED)
	{
		v1 = 1;
		if( gpio_get_value(power_vlow_gpio1) == 0 )
		{
			v1 = 0;
		}
	}
	if (power_vlow_gpio2 != MX6_VLOW_UNUSED)
	{
		v2 = 1;
		if( gpio_get_value(power_vlow_gpio2) == 0 )
		{
			v2 = 0;
		}
	}

	if (v1 == -1) {
		/* vlow_gpio1 is not enabled, use vlow_gpio2 as condition */
		pr_debug("Not using vlow_gpio1\n");
		if (v2 == power_vlow_gpio2_polarity)
			ret = 1;
	} else if (v2 == -1) {
		/* vlow_gpio2 is not enabled, use vlow_gpio1 as condition */
		pr_debug("Not using vlow_gpio2\n");
		if (v1 == power_vlow_gpio1_polarity)
			ret = 1;
	} else if ((v1 == power_vlow_gpio1_polarity) ||
			(v2 == power_vlow_gpio2_polarity)) {
		/* if either of vlow_gpio is active, condition is met */
		pr_debug("Using both vlow_gpio1 and vlow_gpio2 (condition met)\n");
		ret = 1;
	}

	return ret;
}

static DECLARE_WAIT_QUEUE_HEAD(power_vlow_commit_thread_wait);

static irqreturn_t __maybe_unused power_vlow_isr(int irq, void *devid)
{
	ktime_get_ts(&power_vlow_ts);
	wake_up(&power_vlow_commit_thread_wait);
	return IRQ_HANDLED;
}

static int __maybe_unused power_vlow_commit_thread_func(void *data)
{
	while (1) {
		interruptible_sleep_on(&power_vlow_commit_thread_wait);
		if(kthread_should_stop()){
			dbg("thread power_vlow_commit_thread_func stopped\n");
			return 0;
		}
		else {
			if (power_vlow_condition_met() == 1) {
				power_vlow_condition = VLOW_CONDITION_VOLTAGE_LOW;
				if(vlowcommit) {
							struct vlow_ioctl_commit vlow_ioctl_commit;

							power_vlow_occured = 1;
							power_vlow_handler_call_callbacks_ioctl(
								"power_vlow_commit_robust",
								(unsigned int)VLOW_IOCTL_COMMIT,
								(unsigned long)&vlow_ioctl_commit);
				}
				power_vlow_occured = 1;
			}
			else {
				power_vlow_condition = VLOW_CONDITION_VOLTAGE_OK;
			}
			dbg("thread power_vlow_commit_thread_func new state %d\n",
								power_vlow_condition);
			power_vlow_newevent = 1;
			wake_up(&power_vlow_event_wait);

			printk(KERN_INFO "[power_vlow]: power_vlow_condition %d \n",
								power_vlow_condition);
		}
	}
	return 0;
}

static void update_vlow_condition(struct vlow_status *status_ptr, int status)
{
	unsigned int condition;
	status_ptr->status = status;

	/* Retrieve current GPIO value */
	if (power_vlow_condition_met() == 1) {
		condition = VLOW_CONDITION_VOLTAGE_LOW;
	}
	else {
		condition = VLOW_CONDITION_VOLTAGE_OK;
	}

	if (condition == power_vlow_condition) {
		/* GPIO value hasn't changed since last interrupt. */
		/* We can safely use GPIO value.                   */
		status_ptr->vlow_condition = power_vlow_condition;
	}
	else {
		/* Warning: GPIO value has changed since last interrupt! */
		/* Some interrupts might have been missed.               */
		/* Take the new GPIO value into account and reschedule   */
		/* the worker thread as a recovery mechanism.            */
		status_ptr->vlow_condition = condition;
		ktime_get_ts(&power_vlow_ts);
		wake_up(&power_vlow_commit_thread_wait);
	}
}


static long power_vlow_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{

	struct vlow_ioctl_update* vlow_ioctl_common =
						(struct vlow_ioctl_update*)arg;

	mutex_lock(&vlow_commit_mutex);
	vlow_ioctl_common->status.status = VLOW_IOCTL_STATUS_OK;
	power_vlow_handler_call_callbacks_ioctl
		("callback function for all registered clients", cmd, arg );
	update_vlow_condition(&vlow_ioctl_common->status,
			vlow_ioctl_common->status.status);
	mutex_unlock(&vlow_commit_mutex);

	return 0;
}

static int power_vlow_release(struct inode *inode, struct file *file)
{
	return 0;
}

static int  power_vlow_handler_call_callbacks_ioctl(char *note,
							unsigned int cmd,
							unsigned long arg)
{
	return power_vlow_handler_call_callbacks(note,
						(void*)cmd,
						(void*)arg,
						&cb_list_ioctl);
}

static int  power_vlow_handler_call_callbacks_mmap(char *note,
							struct file *file,
							struct vm_area_struct *vma)
{
	return power_vlow_handler_call_callbacks(note,
						(void*)file,
						(void*)vma,
						&cb_list_mmap);
}

static int  power_vlow_handler_call_callbacks(char *note,
						void* arg1,
						void* arg2,
						struct list_head* cb_list)
{
	struct cb_entry *it, *tmp;
	static int ret = -ENODEV;

	mutex_lock(&cb_list_lock);
	dbg( "vlow_handler calling registered CallBacks [%s]:\n", note);
	dbg( "  cb_list@%p { head@%p, tail@%p } = {\n",
	       cb_list, cb_list->next, cb_list->prev);
	list_for_each_entry_safe(it, tmp, cb_list, list) {
		dbg(   "    @%08p { { prv@%p, nxt@%p }, %s, prio:%08x, cb:%p }\n",
		       it, it->list.prev, it->list.next,
		       LIMIT_STR(it->limit), it->priority, it->callback);
		mutex_unlock(&cb_list_lock);
		ret = it->callback(arg1, arg2);
		mutex_lock(&cb_list_lock);
	}
	dbg( "  }\n");
	mutex_unlock(&cb_list_lock);
	return ret;
}
/*call-back register function wrapper for ioctl*/
int power_vlow_handler_register_cb_ioctl(int (*callback)(unsigned int, unsigned long),
									int priority)
{
	return power_vlow_handler_register_cb((int(*)(void*, void*))callback,
							priority, &cb_list_ioctl);
}
EXPORT_SYMBOL(power_vlow_handler_register_cb_ioctl);

/*call-back register function wrapper for mmap*/
int power_vlow_handler_register_cb_mmap(int (*callback)(struct file *file,
				struct vm_area_struct *vma), int priority)
{
	return power_vlow_handler_register_cb((int(*)(void*, void*))callback,
							priority, &cb_list_mmap);
}
EXPORT_SYMBOL(power_vlow_handler_register_cb_mmap);

/*common call-back register function */
static int power_vlow_handler_register_cb(int (*callback)(void*, void*),
					int priority, struct list_head *cb_list)
{
	struct cb_entry *head = NULL, *tail = NULL, *entry = NULL, *it;
	int err = 0;
	int prio_head = 1, prio_tail = 0x7FFFFFFE;

	entry = kmalloc(sizeof(struct cb_entry), GFP_KERNEL);
	if (!entry)
		err = -ENOMEM;
	else {
		mutex_lock(&cb_list_lock);
		if (!list_empty(cb_list)) {
			head = list_first_entry(cb_list, struct cb_entry, list);
			prio_head = head->priority;
			if (head->limit != LIMIT_HEAD)
				head = NULL;

			tail = list_last_entry(cb_list, struct cb_entry, list);
			prio_tail = tail->priority;
			if (tail->limit != LIMIT_TAIL)
				tail = NULL;
		}

		entry->limit = LIMIT_NONE;
		entry->callback = callback;

		switch (priority) {
		  case POWER_VLOW_HANDLER_CB_ADD_FIRST:
			if (head) {
				err = -ENOTEMPTY;
			} else {
				entry->limit = LIMIT_HEAD;
				entry->priority = 0;
				list_add(&entry->list, cb_list);
			}
			break;

		  case POWER_VLOW_HANDLER_CB_ADD_HEAD:
			if (head) {
				entry->priority = prio_head + 1;
				list_add(&entry->list, &head->list);
			} else {
				entry->priority = prio_head;
				list_add(&entry->list, cb_list);
			}
			break;

		  case POWER_VLOW_HANDLER_CB_ADD_TAIL:
			if (tail) {
				entry->priority = prio_tail - 1;
				list_add_tail(&entry->list, &tail->list);
			} else {
				entry->priority = prio_tail;
				list_add_tail(&entry->list, cb_list);
			}
			break;

		  case POWER_VLOW_HANDLER_CB_ADD_LAST:
			if (tail) {
				err = -ENOTEMPTY;
			} else {
				entry->limit = LIMIT_TAIL;
				entry->priority = 0x7FFFFFFF;
				list_add_tail(&entry->list, cb_list);
			}
			break;

		  default:
			priority &= POWER_VLOW_HANDLER_CB_PRIO_MASK;
			list_for_each_entry(it, cb_list, list) {
				if (it->priority >= priority) {
					entry->priority = priority;
					list_add(&entry->list, &it->list);
					break;
				}
			}
			break;
		}
		mutex_unlock(&cb_list_lock);

		if (err)
			kfree(entry);
		else
			err = entry->priority;
	}
	return err;
}

int power_vlow_handler_unregister_cb_ioctl(int (*callback)(unsigned int, unsigned long))
{
	return power_vlow_handler_unregister_cb((int(*)(void*, void*))callback,
								&cb_list_ioctl);
}
EXPORT_SYMBOL(power_vlow_handler_unregister_cb_ioctl);

int power_vlow_handler_unregister_cb_mmap(int (*callback)(struct file *file,
						struct vm_area_struct *vma))
{
	return power_vlow_handler_unregister_cb((int(*)(void*, void*))callback,
								&cb_list_mmap);
}
EXPORT_SYMBOL(power_vlow_handler_unregister_cb_mmap);

static int power_vlow_handler_unregister_cb(int (*callback)(void*, void*),
						struct list_head *cb_list)
{
	struct cb_entry *entry, *tmp;
	int err = -ENOENT;

	mutex_lock(&cb_list_lock);
	list_for_each_entry_safe(entry, tmp, cb_list, list) {
		if (entry->callback == callback) {
			list_del(&entry->list);
			kfree(entry);
			err = 0;
		}
	}
	mutex_unlock(&cb_list_lock);

	return err;
}

static struct file_operations power_vlow_fops = {
	.owner          = THIS_MODULE,
	.open           = power_vlow_open,
	.read           = power_vlow_read,
	.poll           = power_vlow_poll,
	.mmap           = power_vlow_mmap,
	.unlocked_ioctl = power_vlow_ioctl,
	.release        = power_vlow_release
};

static struct miscdevice power_vlow_miscdev = {
	.minor = POWER_VLOW_MINOR,
	.name = "vlow-handler",
	.fops = &power_vlow_fops,
	.nodename = "vlow",
};

int power_vlow_probe(struct platform_device *pdev)
{
	int ret;
	struct device_node *np = pdev->dev.of_node;
	enum of_gpio_flags flags;
	struct sched_param param = { .sched_priority = 50 };

	power_vlow_gpio1 = MX6_VLOW_UNUSED;
	power_vlow_gpio1 = of_get_named_gpio_flags(np, "vlow-gpio1", 0, &flags);
	if (!gpio_is_valid(power_vlow_gpio1)) {
		power_vlow_gpio1 = MX6_VLOW_UNUSED;
		dev_warn(&pdev->dev, "invalid or missing vlow-gpio1\n");
	}
	power_vlow_gpio1_polarity = ((flags & OF_GPIO_ACTIVE_LOW) ?0 :1);

	power_vlow_gpio2 = MX6_VLOW_UNUSED;
	power_vlow_gpio2 = of_get_named_gpio_flags(np, "vlow-gpio2", 0, &flags);
	if (!gpio_is_valid(power_vlow_gpio2)) {
		power_vlow_gpio2 = MX6_VLOW_UNUSED;
		dev_warn(&pdev->dev, "invalid or missing vlow-gpio2\n");
	}
	power_vlow_gpio2_polarity = ((flags & OF_GPIO_ACTIVE_LOW) ?0 :1);

	power_vlow_commit_thread = kthread_create(power_vlow_commit_thread_func,
							0, "power_vlow_commit");
	sched_setscheduler(power_vlow_commit_thread, SCHED_FIFO, &param);
	wake_up_process(power_vlow_commit_thread);

	if (power_vlow_gpio1 != MX6_VLOW_UNUSED) {
		gpio_request(power_vlow_gpio1, "vlow1");
		gpio_direction_input(power_vlow_gpio1);
		ret = request_irq(gpio_to_irq(power_vlow_gpio1), power_vlow_isr,
				  IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING,
				  "power_vlow1", NULL);
		if(ret)
			return -EBUSY;
		else
			dev_info(&pdev->dev, "%s vlow1_gpio %d\n",__func__,
							power_vlow_gpio1 );
	}

	if (power_vlow_gpio2 != MX6_VLOW_UNUSED) {
		gpio_request(power_vlow_gpio2, "vlow2");
		gpio_direction_input(power_vlow_gpio2);
		ret = request_irq(gpio_to_irq(power_vlow_gpio2), power_vlow_isr,
				  IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING,
				  "power_vlow2", NULL);
		if(ret)
			return -EBUSY;
		else
			dev_info(&pdev->dev, "%s vlow2_gpio %d\n",__func__,
							power_vlow_gpio2 );

	}
	of_parameter_setup_u32(np, "vlowcommit", &vlowcommit, VLOWCOMMIT_DEFAULT);

	misc_register(&power_vlow_miscdev);
	dev_info(&pdev->dev, "successfully probed!\n");
	return 0;
}

static int power_vlow_remove(struct platform_device *pdev)
{
	kthread_stop(power_vlow_commit_thread);
	misc_deregister(&power_vlow_miscdev);
	return 0;
}

static const struct of_device_id power_vlow_driver_ids[] = {
	{ .compatible = "fsl,imx-vlowhandler", },
	{}
};
MODULE_DEVICE_TABLE(of, power_vlow_driver_ids);

static struct platform_driver power_vlow_driver = {
	.probe = power_vlow_probe,
	.remove = power_vlow_remove,
	.driver = {
		.name = "vlowhandler",
		.owner = THIS_MODULE,
		.of_match_table = power_vlow_driver_ids,
	},
};

module_platform_driver(power_vlow_driver);

MODULE_AUTHOR("Continental Automotive GmbH");
MODULE_DESCRIPTION("i.MX V-Low Driver");
MODULE_LICENSE("GPL");
