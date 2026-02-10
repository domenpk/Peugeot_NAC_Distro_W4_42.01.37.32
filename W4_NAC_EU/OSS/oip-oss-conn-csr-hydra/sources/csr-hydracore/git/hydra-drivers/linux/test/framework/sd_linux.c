/*
 *
 * Copyright (c) 2012-2015 The Linux Foundation. All rights reserved.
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
#include <hydra/sd_linux.h>

const struct file_operations memory_fops = {
	open: memory_open,
	release: memory_release,
	unlocked_ioctl: memory_ioctl
};
module_init(memory_init);
module_exit(memory_exit);

static struct class *sd_class;

struct hydra_sd_device {
	int           minor;
	struct device *dev;
	struct cdev   cdev;
};

static struct hydra_sd_device sd_device;
dev_t                         dev = 0;

int memory_init(void)
{
	int   ret;
	dev_t devn;

	ret = alloc_chrdev_region(&dev, 0, 1, "TEST_SD_DEVICE");
	if (ret)
		printk("Cannot alloc_chrdev_region. Error: %d\n", ret);

	sd_class = class_create(THIS_MODULE, "TEST_SD_DEVICE");
	if (IS_ERR(sd_class)) {
		ret = PTR_ERR(sd_class);
		printk("Cannot class_create. Error: %d\n", ret);
	}

	sd_device.minor = 0;
	cdev_init(&sd_device.cdev, &memory_fops);

	devn = MKDEV(MAJOR(dev), MINOR(dev + sd_device.minor));
	ret = cdev_add(&sd_device.cdev, devn, 1);
	if (ret)
		printk("Cannot cdev_add. Error: %d\n", ret);

	sd_device.dev = device_create(sd_class, NULL, sd_device.cdev.dev, NULL, "hydra_test");
	if (sd_device.dev == NULL) {
		ret = -ENOMEM;
		printk("Cannot device_create. Error: %d\n", ret);
	}
	printk("Inserting memory module %d\n", MAJOR(dev));
	return 0;
}

void memory_exit(void)
{
	if (sd_class != NULL) {
		device_destroy(sd_class, MKDEV(MAJOR(dev), 0));
		cdev_del(&sd_device.cdev);
	}
	if (sd_class)
		class_destroy(sd_class);
	unregister_chrdev_region(MKDEV(MAJOR(dev), 0), 1);
	printk("Removing memory module\n");
}

int memory_open(struct inode *inode, struct file *filp)
{
	return 0;
}

int memory_release(struct inode *inode, struct file *filp)
{
	return 0;
}
long memory_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int  m;
	long ret = 0;

	kest = (struct test_box *)kmalloc(sizeof(struct test_box), GFP_KERNEL);
	m = copy_from_user(kest, (void *)arg, sizeof(struct test_box));
/*    printk("<1>An ioctl call seems to have been made with param %d\n",kest->test_id);*/
	if (kest->additional_params)
		if (0 != copy_from_user(kest->additional_params, kest->additional_params, sizeof(int)))
			return -ENOMEM;
	test_manager(kest);
	m = copy_to_user((void *)arg, (void *)kest, sizeof(struct test_box));
	printk("Performing Test: %d, %s\n", kest->test_id, kest->test_pretty_name);
	kfree(kest);
	return ret;
}
