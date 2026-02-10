/*
 * Shared memory driver
 *
 * Copyright (C) 2016, Continental Automotive GmbH.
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
 * Date		Author			Version		Reason
 * 29-01-2015	Sorin Moldoveanu	1.0.0		Creation
 *
 * Shared memory driver functionality
 *
 * The driver receives the external variable toc_addr_virt from the kernel.
 * This pointer is the start of toc as described by oip-ssw-boot-img-toc.h
 * This pointer is the only thing this driver needs to create entries in /proc.
 * Entries are created with user rights and offer posix function implementation.
 * Driver also offers mmap functionality.
 * Temporary files can be deleted using ioctl SHM_ACCESS_IOCTL_DELETE.
 * Image size in bytes can be obtained using SHM_ACCESS_IOCTL_GET_SIZE.
 * A work queue is created in order to delete images after user closes the fd.
 */

#include <linux/module.h>
#include <linux/slab.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <linux/workqueue.h>
#include <linux/memblock.h>
#include <asm/uaccess.h>
#include <asm/ioctl.h>
#include <linux/types.h>
#include <uapi/shm/oip-ssw-os-shm-access.h>
#include "oip-ssw-boot-img-toc.h"

#define SHM_ACCESS_WORK_DELAY_MS 100
#define SHM_ACCESS_PREFIX KERN_INFO "[SharedMemDriver]:"
#define SHM_ACCESS_ERROR_PREFIX KERN_ERR "[SharedMemDriver]:"
#define SHM_ACCESS_WORKQUEUE "shm_workqueue"

/* Flags used for entry_details; contains info specific to each image */
#define SHM_ACCESS_FILE_MARKED_FOR_DELETE 0x1

/* Defines used to manipulate the toc using toc pointer - start of toc */
#define SHM_ACCESS_TOC_IMAGE(toc_ptr, index)\
	((struct toc_img_content *)((unsigned char *)(toc_ptr)\
	+ sizeof(struct toc_desc) + (index * sizeof(struct toc_img_content))))
#define SHM_ACCESS_TOC_DESC(toc_ptr) ((struct toc_desc *)(toc_ptr))
#define SHM_ACCESS_NAME_OF_PROC_ENTRY(entry) ((entry)->image_content->name)
#define SHM_ACCESS_START_ADDR_DATA(entry) ((entry)->image_content->addr_start)
#define SHM_ACCESS_END_ADDR_DATA(entry) ((entry)->image_content->addr_end)

static DEFINE_MUTEX(destroy_mutex);

/*
 * The content of one entry in proc fs.
 * It contains only a pointer to toc TOC desc.img and the entry details
 */
struct proc_entry {
	struct toc_img_content *image_content;
		uint32_t image_id;
	unsigned int entry_details;
};


/* Work queue item that contains the name of the entry to be removed */
struct runtime_work {
	struct delayed_work delayed_work;
	unsigned char *name_of_entry;
		uint32_t image_id;
};

static int shm_access_init(void);
static void shm_access_deinit(void);

struct proc_dir_entry *shm_access_create_proc_parent(char *proc_path);
static void shm_access_runqueue_worker_thread(struct work_struct *work);

static ssize_t shm_access_read_from_buffer(void __user * to, size_t count,
		loff_t * ppos, const void *from,
		size_t available);
static ssize_t shm_access_write_to_buffer(void *to, size_t available,
		loff_t * ppos,
		const void __user * from,
		size_t count);

/* Posix functions offered by the driver */
static int shm_access_proc_open(struct inode *inode, struct file *file);
static int shm_access_proc_release(struct inode *inode, struct file *file);
static ssize_t shm_access_proc_read(struct file *file, char __user * buf,
		size_t size, loff_t * ppos);
static ssize_t shm_access_proc_write(struct file *file, const char __user * buf,
		size_t size, loff_t * ppos);
static int shm_access_proc_mmap(struct file *file, struct vm_area_struct *vm);
static long shm_access_ioctl(struct file *file, unsigned int cmd,
		unsigned long arg);

/* Functions used to manipulate the toc */
static int shm_access_create_proc_entry(const struct proc_entry *image,
		unsigned int flags, unsigned int uid,
		unsigned int gid,
		struct proc_dir_entry *parent_entry);
static int shm_access_validate_toc(void *ptr_toc);
static void shm_access_create_entries_from_toc(void *ptr_toc,
		struct proc_dir_entry
		*parent_entry);

static void shm_access_free_resources(void);

static const struct file_operations proc_file_fops = {
		.owner = THIS_MODULE,
		.unlocked_ioctl = shm_access_ioctl,
		.open = shm_access_proc_open,
		.read = shm_access_proc_read,
		.write = shm_access_proc_write,
		.llseek = default_llseek,
		.mmap = shm_access_proc_mmap,
		.release = shm_access_proc_release,
};

/* Global variables */
static struct proc_entry *list_of_entries = NULL;
static struct proc_dir_entry *last_parent = NULL;
static struct workqueue_struct *work_queue = NULL;
static bool	   driver_deinited = false;
extern void *toc_addr_virt;
/*
 * Init function validates the toc
 * If toc is validated with sucess the workqueue and all entries are created.
 * After init all entries are present; driver accepts user requests for all
 * created entries.
 */
static int __init shm_access_init(void)
{
	struct proc_dir_entry *parent_entry = NULL;
	int ret = 0;

	printk(SHM_ACCESS_PREFIX "driver init - toc virt add 0x%p\n",
			toc_addr_virt);

	ret = shm_access_validate_toc(toc_addr_virt);
	if (ret == 0) {
		printk(SHM_ACCESS_PREFIX
				"TOC validated with sucess: num of images %d\n",
				SHM_ACCESS_TOC_DESC(toc_addr_virt)->num_of_imgs);
		work_queue = create_singlethread_workqueue(SHM_ACCESS_WORKQUEUE);
		/* Proc fs entries only */
		parent_entry = shm_access_create_proc_parent(SHM_ACCESS_PATH);
		if (parent_entry != NULL) {
			last_parent = parent_entry;
			shm_access_create_entries_from_toc(
					toc_addr_virt,
					parent_entry);
		}
	}
	/* init function only fails if the toc was not validated with success
	 * if toc is ok init function will return 0 even if some entries
	 * have not been created - offer partial functionality
	 */
	return ret;
}

/* Deinit function deallocates all resorses and removes entries */
static void __exit shm_access_deinit(void)
{
	printk(SHM_ACCESS_PREFIX "driver deinit\n");
	shm_access_free_resources();
}

static void shm_access_free_resources(void)
{
	 if (work_queue != NULL) {
		destroy_workqueue(work_queue);
		work_queue = NULL;
	 }

	mutex_lock(&destroy_mutex);
	if( last_parent != NULL ) {
		remove_proc_subtree(SHM_ACCESS_PATH,last_parent);
		last_parent = NULL;
	}

	if( list_of_entries!= NULL ) {
		vfree(list_of_entries);
		list_of_entries = NULL;
	}
	driver_deinited = true;
	mutex_unlock(&destroy_mutex);
}

/*
 * Function invoked for each item in the work queue.
 * It removes the entry form /proc and if all temporay images are deleted
 * it frees the temporary image memory.
 */
void shm_access_runqueue_worker_thread(struct work_struct *work)
{
	size_t addr_start = 0;
	struct runtime_work *runtime_work_queue =
		container_of(to_delayed_work(work), struct runtime_work,
					delayed_work);

	mutex_lock(&destroy_mutex);
	if( driver_deinited == false ) {
		addr_start = SHM_ACCESS_TOC_IMAGE(toc_addr_virt,runtime_work_queue->image_id)->addr_start;
		vfree((void*)addr_start);

		SHM_ACCESS_TOC_IMAGE(toc_addr_virt,runtime_work_queue->image_id)->addr_start = 0;
		SHM_ACCESS_TOC_IMAGE(toc_addr_virt,runtime_work_queue->image_id)->addr_end = 0;

		remove_proc_entry(runtime_work_queue->name_of_entry, last_parent);
		printk(SHM_ACCESS_PREFIX "worker thread entry removed: %s\n",
				runtime_work_queue->name_of_entry);
		kfree(runtime_work_queue->name_of_entry);
		vfree(runtime_work_queue);
	}

	mutex_unlock(&destroy_mutex);

	printk(SHM_ACCESS_PREFIX "image[%u] has been freed\n", runtime_work_queue->image_id);
}

/*
 * This function validates the proc_path and creates all sub directories in that path.
 * The returned parent will be used to create entries.
 */
struct proc_dir_entry *shm_access_create_proc_parent(char *proc_path)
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
		if (parent_entry == NULL)
			printk(SHM_ACCESS_ERROR_PREFIX
					"failed to make subdir: %s\n", proc_dir);
	}
	/* free the temporary path since strsep will make proc_path_copy null */
	kfree(tmp_path_copy);

	return parent_entry;
}

/*
 * This function creates an entry under a given parent.
 * It takes as parameters the user rights for that entry and the image content
 * TOC desc.img from the toc.
 */
static int shm_access_create_proc_entry(const struct proc_entry *image,
		unsigned int flags, unsigned int uid,
		unsigned int gid,
		struct proc_dir_entry *parent_entry)
{
	struct proc_dir_entry *child_entry = NULL;
	kuid_t user_id;
	kgid_t group_id;

	if (parent_entry != NULL) {
		child_entry = proc_create_data(
				SHM_ACCESS_NAME_OF_PROC_ENTRY(image),
				flags,
				parent_entry,
				&proc_file_fops,
				(void *)image);
		if (child_entry != NULL) {
			user_id.val = uid;
			group_id.val = gid;
			proc_set_user(child_entry, user_id, group_id);
			printk(SHM_ACCESS_PREFIX"parsed proc entry[%u] start = 0x%p/end = 0x%p\n",image->image_id,
				   (void*)SHM_ACCESS_START_ADDR_DATA(image),  (void*)SHM_ACCESS_END_ADDR_DATA(image));
			return 0;
		} else {
			printk(SHM_ACCESS_ERROR_PREFIX
					"error creating entry in %s: %s\n",
					SHM_ACCESS_PATH,
					SHM_ACCESS_NAME_OF_PROC_ENTRY(image));
			return -EACCES;
		}
	} else
		return -ENOENT;
}

/*
 * This function parses the toc and populates the list_of_entries.
 * list_of_entries is allocated at runtime and it contains global relevant
 * data: num of temp images and data from all /proc entries:
 * TOC desc.img and entry details
 */
static void shm_access_create_entries_from_toc(void *ptr_toc,
		struct proc_dir_entry *parent_entry)
{
	struct proc_entry *current_entry = NULL;
	unsigned int i = 0;
	unsigned int nr_of_entries = SHM_ACCESS_TOC_DESC(ptr_toc)->num_of_imgs;
	int ret = 0;
	int all_entries_ok = true;

	/* all fields are set to 0 including num of temp images and
	 * the number of permanent images that are available
	 */
	list_of_entries =
			vzalloc(SHM_ACCESS_TOC_DESC(ptr_toc)->num_of_imgs *
					sizeof(struct proc_entry));
	if (list_of_entries == NULL)
		return;

	for (i = 0; i < nr_of_entries; i++) {
		current_entry = &list_of_entries[i];
		current_entry->image_content =
				SHM_ACCESS_TOC_IMAGE(ptr_toc, i);
		current_entry->image_id = i;

		ret = shm_access_create_proc_entry(
				current_entry,
				SHM_ACCESS_TOC_IMAGE(ptr_toc,i)->acc_rght_mode,
				SHM_ACCESS_TOC_IMAGE(ptr_toc,i)->acc_rght_uid,
				SHM_ACCESS_TOC_IMAGE(ptr_toc,i)->acc_rght_gid,
				parent_entry);
		if (ret != 0)
			all_entries_ok = false;
	}
	if (all_entries_ok == true)
		printk(SHM_ACCESS_PREFIX "all entries created ok\n");
}

/*
 * This function return 0 if toc has correct magic and interface version and
 * if the number of images is at least 1.
 */
static int shm_access_validate_toc(void *ptr_toc)
{
	if (ptr_toc == NULL)
		return -EFAULT;

	if (SHM_ACCESS_TOC_DESC(ptr_toc)->version != STRUCT_VERSION_BOOT_IMG_TOC) {
		printk(SHM_ACCESS_ERROR_PREFIX
				"invalid toc version: %d; expected %d\n",
				SHM_ACCESS_TOC_DESC(ptr_toc)->version,
				STRUCT_VERSION_BOOT_IMG_TOC);
		return -EINVAL;
	}

	if (SHM_ACCESS_TOC_DESC(ptr_toc)->num_of_imgs == 0) {
		printk(SHM_ACCESS_ERROR_PREFIX
				"number of images in toc is %d\n",
				SHM_ACCESS_TOC_DESC(ptr_toc)->num_of_imgs);
		return -EINVAL;
	}

	if (SHM_ACCESS_TOC_DESC(ptr_toc)->magic != TOC_DESC_MAGIC) {
		printk(SHM_ACCESS_ERROR_PREFIX "invalid magic %d\n",
				SHM_ACCESS_TOC_DESC(ptr_toc)->magic);
		return -EFAULT;
	}

	return 0;
}

/* Read from buffer with lseek; ppos is updated for lseek  */
static ssize_t shm_access_read_from_buffer(void __user * to, size_t count,
		loff_t * ppos, const void *from,
		size_t available)
{
	loff_t pos = *ppos;
	size_t ret;

	if (pos < 0)
		return -EINVAL;
	if (pos >= available || !count)
		return 0;
	if (count > available - pos)
		count = available - pos;
	ret = copy_to_user(to, from + pos, count);
	if (ret == count)
		return -EFAULT;
	count -= ret;
	*ppos = pos + count;

	return count;
}

/* Write to buffer with lseek; ppos is updated for lseek */
static ssize_t shm_access_write_to_buffer(void *to, size_t available,
		loff_t * ppos,
		const void __user * from,
		size_t count)
{
	loff_t pos = *ppos;
	size_t res;

	if (pos < 0)
		return -EINVAL;
	if (pos >= available || !count)
		return 0;
	if (count > available - pos)
		count = available - pos;
	res = copy_from_user(to + pos, from, count);
	if (res == count)
		return -EFAULT;
	count -= res;
	*ppos = pos + count;

	return count;
}

/*
 * Function invoked when user opens a file created by this driver.
 * Do not allow another user to open a file that has been marker for delete
 * "get" the file for this module so that the module can not be removed
 * while a client stil has opened fd.
 */
static int shm_access_proc_open(struct inode *inode, struct file *file)
{
	struct proc_entry *entry = NULL;
	int ret = 0;

	mutex_lock(&destroy_mutex);
	if( driver_deinited == false ) {
		entry = PDE_DATA(file_inode(file));

		if ((entry->entry_details & SHM_ACCESS_FILE_MARKED_FOR_DELETE) == 0) {
			try_module_get(THIS_MODULE);
		} else {
			printk(SHM_ACCESS_ERROR_PREFIX
					"file is marked for delete; open not allowed %s\n",
					SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
			ret = -EACCES;
		}
	}
	else {
		ret = -EACCES;
		printk(SHM_ACCESS_ERROR_PREFIX
					"driver is deinited; open not allowed: %s\n",
					SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
	}
	mutex_unlock(&destroy_mutex);
	return ret;
}

/*
 * Function invoked when all user that haved opened a file closed the fd.
 * Add work to the workque; file can not be removed from proc in this function
 * Work queue will contain the name of the image. Copy the name for safety
 */
static int shm_access_proc_release(struct inode *inode, struct file *file)
{
	struct proc_entry *entry = NULL;
	struct runtime_work *runtime_work_queue = NULL;

	mutex_lock(&destroy_mutex);
	if( driver_deinited == false ) {
		entry =	PDE_DATA(file_inode(file));
		if ((entry->entry_details & SHM_ACCESS_FILE_MARKED_FOR_DELETE) != 0) {
			runtime_work_queue = vzalloc(sizeof(struct runtime_work));
			INIT_DELAYED_WORK(
					&runtime_work_queue->delayed_work,
					shm_access_runqueue_worker_thread);

			runtime_work_queue->name_of_entry =
					kstrdup(entry->image_content->name, GFP_KERNEL);

			runtime_work_queue->image_id = entry->image_id;

			if ((work_queue != NULL) && (runtime_work_queue != NULL)) {
				if (queue_delayed_work(
						work_queue,
						&runtime_work_queue->delayed_work,
						msecs_to_jiffies(SHM_ACCESS_WORK_DELAY_MS))
						== true)
					printk(SHM_ACCESS_PREFIX
							"delete task added to queue\n");
			}
		}
	}
	else {
		printk(SHM_ACCESS_ERROR_PREFIX
				"driver is deinited; release not relevant: %s\n",
				SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
	}
	mutex_unlock(&destroy_mutex);
	module_put(THIS_MODULE);

	return 0;
}

/* Function invoked when user reads from a file */
static ssize_t shm_access_proc_read(struct file *file, char __user * buf,
		size_t size, loff_t * ppos)
{
	struct proc_entry *entry = NULL;
	ssize_t ret = 0;
	size_t available_size = 0;

	mutex_lock(&destroy_mutex);
	if( driver_deinited == false ) {
		entry = PDE_DATA(file_inode(file));
		available_size = SHM_ACCESS_END_ADDR_DATA(entry) - SHM_ACCESS_START_ADDR_DATA(entry);
		printk(SHM_ACCESS_PREFIX
				"proc read: requested %d bytes from file: %s\n", size,
				SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
		ret = shm_access_read_from_buffer(
						buf,
						size,
						ppos,
						(const void *)SHM_ACCESS_START_ADDR_DATA(entry),
						available_size);
	}
	else {
		ret = -EACCES;
		printk(SHM_ACCESS_ERROR_PREFIX
				"driver is deinited; read is not allowed: %s\n",
				SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
	}
	mutex_unlock(&destroy_mutex);
	return ret;
}

/* Function invoked when user writes from a file */
static ssize_t shm_access_proc_write(struct file *file, const char __user * buf,
		size_t size, loff_t * ppos)
{
	struct proc_entry *entry = NULL;
	ssize_t ret = 0;
	size_t available_size = 0;

	mutex_lock(&destroy_mutex);
	if( driver_deinited == false ) {
		entry = PDE_DATA(file_inode(file));
		available_size = SHM_ACCESS_END_ADDR_DATA(entry) - SHM_ACCESS_START_ADDR_DATA(entry);
		printk(SHM_ACCESS_PREFIX "proc write: requested %d bytes to file: %s\n",
			size, SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));

		ret = shm_access_write_to_buffer(
			(void *)SHM_ACCESS_START_ADDR_DATA(entry),
			available_size,
			ppos,
			buf,
			size);
	}
	else {
		ret = -EACCES;
		printk(SHM_ACCESS_ERROR_PREFIX
				"driver is deinited; write is not allowed: %s\n",
				SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
	}
	mutex_unlock(&destroy_mutex);
	return ret;
}

/*
 * Function invoked when user asks for mmap on a file
 * Important validation: size if ok and start address is at start of a page;
 * since vm_insert_page only remaps a complete page it is very dangerous
 * to allow operations without this tests due to memory corruption
 */
static int shm_access_proc_mmap(struct file *file, struct vm_area_struct *vm)
{
	struct proc_entry *entry = NULL;
	unsigned long start = vm->vm_start;
	unsigned long size = vm->vm_end - vm->vm_start;
	unsigned long offset = vm->vm_pgoff << PAGE_SHIFT;
	unsigned long pos;
	unsigned long available_size = 0;
	int ret = 0;
	struct page *page = NULL;

	mutex_lock(&destroy_mutex);
	if( driver_deinited == false ) {
		entry = PDE_DATA(file_inode(file));
		available_size = entry->image_content->addr_end - entry->image_content->addr_start;
		if (offset + size > PAGE_ALIGN(available_size)) {
			printk(SHM_ACCESS_ERROR_PREFIX
					"mmap requested with size > available_size: %s\n",
					SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
			ret = -EINVAL;
		}

		if (!IS_ALIGNED(entry->image_content->addr_start, PAGE_SIZE)) {
			printk(SHM_ACCESS_ERROR_PREFIX
					"mmap image start address not aligned at page start: %s\n",
					SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
			ret = -EPERM;
		}
		if( ret == 0 ) {
			pos = entry->image_content->addr_start + offset;
			while (size > 0) {
				page = vmalloc_to_page((void *) pos);
				ret = vm_insert_page(vm, start, page);
				if (ret < 0) {
					ret = -EAGAIN;
					printk(SHM_ACCESS_ERROR_PREFIX"mmap failed remap\n");
					break;
				}
				start += PAGE_SIZE;
				pos += PAGE_SIZE;
				if (size > PAGE_SIZE)
					size -= PAGE_SIZE;
				else
					size = 0;
			}
		}
	}
	else {
		ret = -EACCES;
		printk(SHM_ACCESS_ERROR_PREFIX
				"driver is deinited; mmap is not allowed: %s\n",
				SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
	}
	mutex_unlock(&destroy_mutex);
	return ret;
}

/*
 * Function invoked when user does ioctl on a file
 * SHM_ACCESS_IOCTL_DELETE - marks file for delete;
 * Image will be deletd (aded to work queue) after release.
 * SHM_ACCESS_IOCTL_GET_SIZE - gets the size of the image
 */
static long shm_access_ioctl(struct file *file, unsigned int cmd,
		unsigned long arg)
{
	long ret = 0;
	struct proc_entry *entry = NULL;
	void __user *argp = (void __user *)arg;
	size_t available_size = 0;

	mutex_lock(&destroy_mutex);
	if( driver_deinited == false ) {
		entry = PDE_DATA(file_inode(file));
		available_size = (SHM_ACCESS_END_ADDR_DATA(entry) - SHM_ACCESS_START_ADDR_DATA(entry));
		switch (cmd) {
		case SHM_ACCESS_IOCTL_DELETE:
			printk(SHM_ACCESS_PREFIX
					"mark image for delete at user request: %s\n",
					SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));

			entry->entry_details |= SHM_ACCESS_FILE_MARKED_FOR_DELETE;
			break;

		case SHM_ACCESS_IOCTL_GET_SIZE:
			put_user(available_size, (unsigned int __user *)argp);
			break;

		default:
			ret = -EINVAL;
			break;
		}
	}
	else {
		ret = -EACCES;
		printk(SHM_ACCESS_ERROR_PREFIX
				"driver is deinited; ioctl is not allowed: %s\n",
				SHM_ACCESS_NAME_OF_PROC_ENTRY(entry));
	}
	mutex_unlock(&destroy_mutex);
	return ret;
}

module_init(shm_access_init);
module_exit(shm_access_deinit);

MODULE_DESCRIPTION("SHM ACCESS DRIVER");
MODULE_AUTHOR("Continental Corporation");
MODULE_LICENSE("GPL");
