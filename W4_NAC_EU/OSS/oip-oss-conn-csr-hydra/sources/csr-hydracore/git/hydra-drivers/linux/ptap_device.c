/*
 * Hydra drivers -- packet taps (character device interface).
 *
 * Copyright (c) 2009-2015 The Linux Foundation. All rights reserved.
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
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/poll.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/cdev.h>

#include <linux/kernel-compat.h>

#include <hydra/ptap.h>
#include "core_internal.h"

/*
 * This packet tap interface is a single character device (/dev/ptap)
 * that packets can be written to and read from.  Each time the device
 * is opened a new (independent) packet tap instance is created.
 *
 * Packets must be written in a single write.
 *
 * Packets may be read in multiple reads.  The end of packet indicated
 * by a read returning fewer bytes than requested.
 */

#define PTAP_DEV_MAX 1

struct hydra_ptap_device {
	int           minor;
	struct device *dev;
	struct cdev   cdev;
};

struct hydra_ptap_instance {
	struct hydra_ptap ptap;
	struct mutex      mutex;
	wait_queue_head_t wq;
	bool              need_zero_length_read;
};

static void ptap_send(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf)
{
	struct hydra_ptap_instance *pt = (struct hydra_ptap_instance *)ptap;

	hydra_ptap_send_enqueue(ptap, mbuf);
	wake_up(&pt->wq);
}

static int ptap_open(struct inode *inode, struct file *file)
{
	struct hydra_ptap_instance *pt;
	OS_UNUSED_PARAMETER(inode);

	pt = (struct hydra_ptap_instance *)hydra_ptap_create(sizeof(*pt));
	if (pt == NULL)
		return -ENOMEM;

	mutex_init(&pt->mutex);
	init_waitqueue_head(&pt->wq);

	pt->ptap.send   = ptap_send;
	pt->ptap.cancel = hydra_ptap_send_cancel;

	file->private_data = pt;
	return 0;
}

static int ptap_release(struct inode *inode, struct file *file)
{
	struct hydra_ptap_instance *pt = file->private_data;
	struct hydra_ptap          *ptap = &pt->ptap;
	OS_UNUSED_PARAMETER(inode);

	hydra_ptap_destroy(ptap);
	hydra_ptap_unref(ptap);

	return 0;
}

static ssize_t ptap_read(struct file *file, char __user *buf, size_t len, loff_t *offset)
{
	struct hydra_ptap_instance *pt = file->private_data;
	struct hydra_ptap          *ptap = &pt->ptap;
	struct hydra_mbuf          *mbuf = NULL;
	int                        read;
	OS_UNUSED_PARAMETER(offset);

	if (!access_ok(VERIFY_WRITE, buf, len))
		return -EFAULT;

	mutex_lock(&pt->mutex);

	if (pt->need_zero_length_read) {
		pt->need_zero_length_read = false;
		read = 0;
		goto out;
	}

	for (;; ) {
		mbuf = hydra_ptap_send_fragment_prepare(ptap);
		if (mbuf)
			break;

		mutex_unlock(&pt->mutex);
		if (file->f_flags & O_NONBLOCK)
			return -EAGAIN;
		if (wait_event_interruptible(pt->wq, hydra_ptap_send_ready(ptap)))
			return -ERESTARTSYS;
		mutex_lock(&pt->mutex);
	}

	read = min(len, mbuf->length);
	if (__copy_to_user(buf, mbuf->data, read))
		read = -EFAULT;
	else
	/* Need a zero length read to mark the end of this packet? */
	if (read == (int)len && read == (int)mbuf->length)
		pt->need_zero_length_read = true;

	hydra_ptap_send_fragment_done(ptap, mbuf, read > 0 ? read : 0);

out:
	mutex_unlock(&pt->mutex);

	return read;
}

static ssize_t ptap_write(struct file *file, const char __user *buf, size_t len, loff_t *offset)
{
	struct hydra_ptap_instance *pt = file->private_data;
	struct hydra_ptap          *ptap = &pt->ptap;
	struct hydra_mbuf          *mbuf;
	OS_UNUSED_PARAMETER(offset);

	/* Need at least the packet tap type field. */
	if (len < PTAP_MIN_LEN)
		return -EINVAL;

	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL)
		return -ENOMEM;

	if (copy_from_user(mbuf->data, buf, len)) {
		hydra_mbuf_free(mbuf);
		return -EFAULT;
	}

	mutex_lock(&pt->mutex);
	hydra_ptap_received(ptap, mbuf);
	mutex_unlock(&pt->mutex);

	return len;
}

static unsigned ptap_poll(struct file *file, poll_table *wait)
{
	struct hydra_ptap_instance *pt = file->private_data;
	struct hydra_ptap          *ptap = &pt->ptap;
	unsigned                   mask;

	poll_wait(file, &pt->wq, wait);

	mask = POLLOUT | POLLWRNORM;

	mutex_lock(&pt->mutex);
	if (hydra_ptap_send_ready(ptap) || pt->need_zero_length_read)
		mask |= POLLIN | POLLRDNORM;
	mutex_unlock(&pt->mutex);

	return mask;
}

static const struct file_operations   ptap_fops = {
	.owner       = THIS_MODULE,
	.open        = ptap_open,
	.release     = ptap_release,
	.read        = ptap_read,
	.write       = ptap_write,
	.poll        = ptap_poll,
};

static dev_t                    ptap_dev_first;
static struct class             *ptap_class;
static struct hydra_ptap_device ptap_device;

int hydra_ptap_device_setup(void)
{
	dev_t devn;
	int   ret;

	ret = alloc_chrdev_region(&ptap_dev_first, 0, PTAP_DEV_MAX, "hydra_packet_tap");
	if (ret)
		goto error;

	ptap_class = class_create(THIS_MODULE, "hydra_packet_tap");
	if (IS_ERR(ptap_class)) {
		ret = PTR_ERR(ptap_class);
		goto error;
	}

	ptap_device.minor = 0;
	cdev_init(&ptap_device.cdev, &ptap_fops);

	devn = MKDEV(MAJOR(ptap_dev_first), MINOR(ptap_dev_first + ptap_device.minor));
	ret = cdev_add(&ptap_device.cdev, devn, 1);
	if (ret)
		goto error;

	ptap_device.dev = device_create(ptap_class, NULL, ptap_device.cdev.dev, NULL, "ptap");
	if (ptap_device.dev == NULL) {
		ret = -ENOMEM;
		goto err_device_create;
	}

	return 0;

err_device_create:
	cdev_del(&ptap_device.cdev);
error:
	class_destroy(ptap_class);
	if (ptap_dev_first)
		unregister_chrdev_region(ptap_dev_first, PTAP_DEV_MAX);
	return ret;
}

void hydra_ptap_device_shutdown(void)
{
	device_destroy(ptap_class, ptap_device.cdev.dev);
	cdev_del(&ptap_device.cdev);
	class_destroy(ptap_class);
	unregister_chrdev_region(ptap_dev_first, PTAP_DEV_MAX);
}
