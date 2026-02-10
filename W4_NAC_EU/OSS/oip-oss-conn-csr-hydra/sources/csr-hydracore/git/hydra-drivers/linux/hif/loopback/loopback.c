/*
 * Hydra driver -- loopback hif linux kernel driver.
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <asm/uaccess.h>
#include <linux/kthread.h>
#include <linux/cdev.h>
#include <linux/kdev_t.h>
MODULE_LICENSE("Dual BSD/GPL");

#include <hydra/loopback_hif.h>
#define LOOPBACK_DEV_NAME       "hydra_loopback"

static int                 major_number;
static struct loopback_dev dev;

ssize_t loopback_write(struct file *filp, const char __user *buf, size_t cnt, loff_t *offp)

{
	ssize_t i = 0;

	pr_info("loopback_write called\n");

	return i;
}
ssize_t loopback_read(struct file *filp, char __user *buf, size_t cnt, loff_t *off)
{
	ssize_t i = 0;

	pr_info("loopback_read called\n");
	return i;
}
int loopback_open(struct inode *inode, struct file *filp)
{
	int i = 0;

	pr_info("loopback_open called\n");
	return i;
}

int loopback_rel(struct inode *inode, struct file *filp)
{
	int i = 0;

	pr_info("loopback_rel called\n");
	return i;
}

long loopback_ioctl(struct file *file, unsigned int ioctl_num, unsigned long ioctl_param)
{
	int i = 0;

	pr_info("loopback_ioctl called\n");
	return i;
}


static const struct file_operations loopback_fops = {
	.write          = loopback_write,
	.read           = loopback_read,
	.open           = loopback_open,
	.release        = loopback_rel,
	.unlocked_ioctl = loopback_ioctl
};
static int loopback_init(void)
{
	int err = 0;

	pr_info("======Loopback Hif Driver=====\n");

	major_number = register_chrdev(0, LOOPBACK_DEV_NAME, &loopback_fops);
	if (major_number < 0) {
		pr_info(KERN_ERR "Loopback: Failed to register\n");
		return major_number;
	}
	err = loopback_hif_probe(&dev);
	if (err < 0) {
		unregister_chrdev(major_number, "loopback");
		return err;
	}
	return 0;
}

static void loopback_exit(void)
{
	pr_info("Loopback Driver Exit\n");
	loopback_hif_remove(&dev);
	unregister_chrdev(major_number, "loopback");
	return;
}
module_init(loopback_init);
module_exit(loopback_exit);

MODULE_DESCRIPTION("Qualcomm Hydra skeleton service driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");