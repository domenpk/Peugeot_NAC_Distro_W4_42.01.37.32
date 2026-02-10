/*
 * SEM Shared memory driver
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
 * Date            Author                  Version        Reason
 * 28-06-2017      Sorin Moldoveanu        1.0.0          Creation
 *
 * Shared memory driver functionality
 *
 * The driver registers for kernel dumps and copies the in internal imx ram.
 * The driver only saves data if the phys address was set in dtb in order to avoid mem corruption
 * The driver creates a /proc entry in order to give ioctl functionality to user space app
 */

#include <linux/module.h>
#include <linux/slab.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <linux/memblock.h>
#include <asm/uaccess.h>
#include <asm/ioctl.h>
#include <linux/types.h>
#include <linux/kmsg_dump.h>
#include <uapi/sem/oip-ssw-os-sem-crash.h>
#include <../mach-imx/hardware.h>
#include <linux/mod_devicetable.h>
#include <linux/platform_device.h>
#include <linux/of.h>

#define SPY_ALERT_PREFIX             KERN_ALERT "[SpyShm]:"
#define SPY_INFO_PREFIX              KERN_INFO "[SpyShm]:"
#define SPY_ERROR_PREFIX             KERN_ERR "[SpyShm]:"

#define SPY_STRUCT(ptr)              ((struct spy_crash *)(ptr))

static int spy_shm_init(void);
static void spy_shm_deinit(void);
static int spy_shm_probe(struct platform_device *pdev);
static int spy_shm_remove(struct platform_device *pdev);

static void spy_shm_do_dump(struct kmsg_dumper *dumper, enum kmsg_dump_reason reason);

/* Functions used to create proc entries */
static struct proc_dir_entry *spy_shm_create_proc_parent(char *proc_path);
static int spy_shm_create_proc_entry(umode_t flags, struct proc_dir_entry *parent_entry);

/* Posix functions offered by the driver */
static int spy_shm_open(struct inode *inode, struct file *file);
static int spy_shm_release(struct inode *inode, struct file *file);
static long spy_shm_ioctl(struct file *file, unsigned int cmd, unsigned long arg);

struct spy_shm_oops_context {
    struct kmsg_dumper dump;
    phys_addr_t phys_addr;
    void *virt_addr;
    unsigned int size;
};

/* Global variables */
static struct proc_dir_entry *last_parent = NULL;

static struct spy_shm_oops_context oops_context = {
        {
                .max_reason = KMSG_DUMP_OOPS,
                .dump = spy_shm_do_dump
        },
        0,
        NULL,
        0
};

static const struct of_device_id sem_of_match[] = {
        {
        		.compatible = "conti,shm_sem_driver",
        },
        {		/* end of list */
        },
};

static struct platform_driver sem_shm_driver = {
		.probe = spy_shm_probe,
		.remove = spy_shm_remove,
		.driver = {
				.name  = "SEM SHM driver",
				.owner = THIS_MODULE,
				.of_match_table	= sem_of_match
		},
};

MODULE_DEVICE_TABLE(of, sem_of_match);

static int __init spy_shm_probe(struct platform_device *pdev)
{
    struct proc_dir_entry *parent_entry = NULL;
    struct device_node *node = pdev->dev.of_node;
    int ret = -ENOMEM;
    int proplen = 0;
    const void *propval = NULL;
    phys_addr_t phys_addr_end = 0;

    printk(SPY_INFO_PREFIX "driver probe\n");
    oops_context.size = 0;
    oops_context.phys_addr = 0;

    /* read addresses from dts */
    propval = of_get_property(node, "phys_start", &proplen);
    if ((propval != NULL) && (proplen == sizeof(phys_addr_t))) {
    	oops_context.phys_addr = PAGE_ALIGN(__be32_to_cpu(*(phys_addr_t*)propval));
    }

    propval = of_get_property(node, "phys_end", &proplen);
    if ((propval != NULL) && (proplen == sizeof(phys_addr_t))) {
    	phys_addr_end = PAGE_ALIGN(__be32_to_cpu(*(phys_addr_t*)propval));
    	if (phys_addr_end > oops_context.phys_addr) {
    		oops_context.size = phys_addr_end - oops_context.phys_addr;
    	}
    }

    if ((oops_context.phys_addr == 0) || (oops_context.size == 0)) {
    	printk(SPY_INFO_PREFIX "dts entries not found or incorrect: phys_start: %d  phys_end: %d\n",
    			oops_context.phys_addr, phys_addr_end);
    	return -EINVAL;
    }

    printk(SPY_INFO_PREFIX "phys addr start: 0x%x region size: 0x%x\n",
    		oops_context.phys_addr, oops_context.size);

    oops_context.virt_addr = (void *)IMX_IO_P2V(oops_context.phys_addr);

    parent_entry = spy_shm_create_proc_parent(SPY_SHM_PATH);
    if (parent_entry != NULL) {
        last_parent = parent_entry;
        ret = spy_shm_create_proc_entry(
        		S_IRUSR | S_IRGRP | S_IROTH | S_IWUSR | S_IWGRP | S_IWOTH,
        		parent_entry);
    }

    if (ret == 0) {
        ret = kmsg_dump_register(&oops_context.dump);
    }

    return ret;
}

static int __init spy_shm_remove(struct platform_device *pdev)
{
    printk(SPY_INFO_PREFIX "driver remove\n");

    kmsg_dump_unregister(&oops_context.dump);
    remove_proc_subtree(SPY_SHM_PATH, last_parent);

    return 0;
}


static int __init spy_shm_init(void)
{
	int err = 0;

	printk(SPY_INFO_PREFIX "driver init\n");

	err = platform_driver_register(&sem_shm_driver);

	return err;
}


static void __exit spy_shm_deinit(void)
{
	printk(SPY_INFO_PREFIX "driver deinit\n");

	platform_driver_unregister(&sem_shm_driver);
}

/*
 * Function used to register to kernel dumps.
 */
static void spy_shm_do_dump(struct kmsg_dumper *dumper, enum kmsg_dump_reason reason)
{
	size_t len = 0;
	static unsigned char dump_count = 0;
	static char *last_dump_end = NULL;
	static size_t available_size = CRASH_DUMP_REGION_SIZE;

	if (available_size == 0) {
		return;
	}

    dump_count++;
    printk(SPY_ALERT_PREFIX "do dump triggered: %d\n", dump_count);
    /*
     * Memset with 0 on first entry; Set read_flag to true: we have at least one dump;
     * Copy Start/End magic
     */
    if (dump_count == 1) {
    	last_dump_end = SPY_STRUCT(oops_context.virt_addr)->crash_dump;
        memset(SPY_STRUCT(oops_context.virt_addr)->crash_dump, 0, CRASH_DUMP_REGION_SIZE);

        SPY_STRUCT(oops_context.virt_addr)->read_flag = true;
        strncpy(SPY_STRUCT(oops_context.virt_addr)->start_magic, SPY_SHM_CRASH_START,
        		sizeof(SPY_SHM_CRASH_START));
        strncpy(SPY_STRUCT(oops_context.virt_addr)->end_magic, SPY_SHM_CRASH_END,
        		sizeof(SPY_SHM_CRASH_END));
    }

    kmsg_dump_get_buffer(dumper, true, last_dump_end, min(available_size, SINGLE_DUMP_MAX_SIZE), &len);
    printk(SPY_ALERT_PREFIX "copied a dump of size: %d - available size: %d\n", len, available_size);

    memcpy((void *)(last_dump_end + len), SPY_SHM_DUMP_SEPARATOR, sizeof(SPY_SHM_DUMP_SEPARATOR));

    last_dump_end += len + sizeof(SPY_SHM_DUMP_SEPARATOR);
    available_size -= len + sizeof(SPY_SHM_DUMP_SEPARATOR);
}


/*
 * This function validates the proc_path and creates all sub directories in that path.
 * The returned parent will be used to create entries.
 */
static struct proc_dir_entry *spy_shm_create_proc_parent(char *proc_path)
{
    char *proc_path_copy = kstrdup(proc_path, GFP_KERNEL);
    char *tmp_path_copy = proc_path_copy;
    char *proc_dir = NULL;
    struct proc_dir_entry *parent_entry = NULL;

    while (proc_path_copy != NULL) {
        proc_dir = strsep(&proc_path_copy, "/");
        /* exclude: empty string before first /,
         * string "proc" after first /, string without / at the end
         */
        if (((parent_entry == NULL) && (strcmp(proc_dir, "proc") == 0))
                || (proc_path_copy == NULL) || (strlen(proc_dir) == 0))
            continue;

        parent_entry = proc_mkdir(proc_dir, parent_entry);
        if (parent_entry == NULL) {
            printk(SPY_ERROR_PREFIX "failed to make subdir: %s\n", proc_dir);
        }
    }
    /* free the temporary path since strsep will make proc_path_copy null */
    kfree(tmp_path_copy);

    return parent_entry;
}

/*
 * This function creates an entry under a given parent.
 * It takes as parameters the user flags for that entry and the parent
 */

static int spy_shm_create_proc_entry(umode_t flags, struct proc_dir_entry *parent_entry)
{
    int ret = -ENOENT;
    struct proc_dir_entry *child_entry = NULL;
    static const struct file_operations file_fops = {
            .owner = THIS_MODULE,
            .unlocked_ioctl = spy_shm_ioctl,
            .open = spy_shm_open,
            .release = spy_shm_release,
    };

    if (parent_entry != NULL) {
        child_entry = proc_create(SPY_SHM_NAME, flags, parent_entry, &file_fops);
        if (child_entry != NULL) {
            ret = 0;
        } else {
            printk(SPY_ERROR_PREFIX "error creating entry in %s: %s\n",
                    SPY_SHM_PATH, SPY_SHM_NAME);
            ret = -EACCES;
        }
    }

    return ret;
}

/*
 * Function invoked when user opens a file created by this driver.
 */
static int spy_shm_open(struct inode *inode, struct file *file)
{
    try_module_get(THIS_MODULE);

    return 0;
}

/*
 * Function invoked when all user that have opened a file closed the fd.
 */
static int spy_shm_release(struct inode *inode, struct file *file)
{
    module_put(THIS_MODULE);

    return 0;
}


/*
 * Function invoked when user does ioctl on a file
 */
static long spy_shm_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    long ret = 0;
    int i;
    void __user *argp = (void __user *)arg;

    switch (cmd) {
    case SPY_SHM_IOCTL_GET_SIZE:
        put_user(oops_context.size, (unsigned int __user *)argp);
        break;

    case SPY_SHM_IOCTL_GET_ADDR:
        put_user(oops_context.phys_addr, (unsigned long int __user *)argp);
        break;

    case SPY_SHM_IOCTL_READ_DONE:
    	 SPY_STRUCT(oops_context.virt_addr)->read_flag = false;
        break;

    case SPY_SHM_IOCTL_PRINT_MEM:
        for (i=0; i < oops_context.size; i++) {
        	printk("%c", *((char *)(oops_context.virt_addr) + i));
        }
        break;

    default:
        ret = -EINVAL;
        break;
    }

    return ret;
}

module_init(spy_shm_init);
module_exit(spy_shm_deinit);

MODULE_DESCRIPTION("SEM SHM DRIVER");
MODULE_AUTHOR("Continental Corporation");
MODULE_LICENSE("GPL");
