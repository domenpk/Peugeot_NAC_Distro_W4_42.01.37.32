
// Author: Bernhard Kuhn, FSL FPS
// This is sample code, intentionlly provided without copyright notice

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/poll.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/kthread.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/nand.h>
#include <linux/mtd/partitions.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/delay.h>

#include <uapi/mtd/vlow_handler.h>
#include "linux/power/power_vlow_handler.h"

#define MX6_VLOW_UNUSED (-2)

#define VLOWCOMMIT_DEFAULT 0 /* default: do not commit when vlow occurs */

#ifndef CONFIG_VLOW_PROXY
static unsigned int vlow_gpio1;
static unsigned int vlow_gpio2;
static int vlow_gpio1_polarity;
static int vlow_gpio2_polarity;
#endif

struct mtd_part {
	struct mtd_info mtd;
	struct mtd_info *master;
	uint64_t offset;
	struct list_head list;
};

/* info about the content of a peb:
 * last_valid_page: the page with the highest index that is programmed
 *                  with consistent data (i.e. not free and no ECC errors)
 * last_used_page: the page with highest index that is not free
 */
struct vlow_peb_status{
    int last_valid_page;
    int last_used_page;
};
#define PART(x)  ((struct mtd_part *)(x))

#define VLOW_MINOR 254

#define dbg_info(...) printk(KERN_INFO"[VLOW]:" __VA_ARGS__)
#ifdef VLOW_DEBUG
#define dbg(...) printk("[VLOW]:" __VA_ARGS__)
#define dbg_verb(...) printk(KERN_INFO"[VLOW]:" __VA_ARGS__)
#else
#define dbg(...)
#define dbg_verb(...)
#endif

/* vlow_condition is located in nand_base.c so that we can
   optionally/potentially make vlow_handler.c a module */
extern volatile unsigned int vlow_condition;

static struct mtd_info *vlow_mtd;
static unsigned int vlow_partition;
static unsigned int vlow_initialized;
static unsigned int vlow_mem_size;
static unsigned char* vlow_mem_active_start;
static unsigned char* vlow_mem_standby_start;
static unsigned int vlow_updated;
/* there are 2 pebs handled by vlow driver */
static unsigned int vlow_peb_id[2];
static unsigned int vlow_active;
static unsigned int vlow_standby;
static unsigned int vlow_pages_per_block;
static unsigned char* vlow_page_buffer;
static unsigned char vlow_request_replace;
static unsigned char vlow_pending_replace_request = 0;
static struct mutex vlow_commit_mutex;
static struct timespec vlow_ts;
static unsigned int vlow_occured;
static unsigned int vlow_reserved_pages;
/* one status for each of the 2 pebs handled by vlow driver */
static struct vlow_peb_status pebs_status[2];

/* calculate the absolute offset (inside an mtd partition) for a page */
#define VLOW_CALCULATE_OFFSET(peb, page) ((peb)*vlow_mtd->erasesize + (page)*vlow_mtd->writesize)
#define VLOW_INVALID_PEB_INDEX (-1)
#define VLOW_INVALID_PAGE_INDEX (-1)
#define VLOW_FIRST_USEABLE_PAGE_IN_PEB (vlow_reserved_pages)
#define VLOW_LAST_PAGE_IN_PEB (vlow_pages_per_block - 1)

/* write a page as fast as possible
 *  - expedite the process currently accessing the nand flash (if any)
 * and check that the data was indeed written without errors
 *  - by reading back the page and compare the content against "data"
 * returns >=0 for success (with verification), <0 in case of failure
 * in case of success, ts_out contains the moment when write call returned (i.e. before checks)
 */
static int vlow_write_page_fast_and_check(unsigned int peb, unsigned int page, unsigned char* data, struct timespec* ts_out)
{
    int ret = 0;
    int offset = VLOW_CALCULATE_OFFSET(peb, page);
    size_t retlen = 0;
    int err;
    struct mtd_part *part = PART(vlow_mtd);
    struct nand_chip *chip = part->master->priv;
    if(chip==0) panic("chip=0!");

    /* expedite the process currently accessing the nand flash (if any) */
    mutex_lock(&chip->mutex_sched);

    if(chip->current_task) {
        struct sched_param param_expedite = { .sched_priority = 40 };
        chip->param_saved.sched_priority = chip->current_task->rt_priority;
        chip->policy_saved = sched_setscheduler(chip->current_task, SCHED_FIFO, &param_expedite);
        chip->access_expedited = 1;
    }

    mutex_unlock(&chip->mutex_sched);

    chip->vlow_abort = 1;
    err = vlow_mtd->_write(vlow_mtd, offset, vlow_mtd->writesize, &retlen, data);
    chip->vlow_abort = 0;
    /* TODO: vlow_abort is a volatile flag that, when set, should provide a fast path to vlow commit
     * 1. Being volatile is enough in order to be visible from threads executed on different cores ?
     *    - maybe a manually caches sync is better ?
     * 2. This flag seems to affect only read operations. How is a concurrent write access preempted ?
     */

    if((err >= 0) && (retlen == vlow_mtd->writesize)){
        /* successful commit */
        ktime_get_ts(ts_out);
        /* read back (just to be sure) */
        err = vlow_mtd->_read(vlow_mtd, offset, vlow_mtd->writesize, &retlen, vlow_page_buffer);
        if((err >= 0) && (retlen == vlow_mtd->writesize)){
            if(0 != memcmp(vlow_page_buffer, data, vlow_mtd->writesize)){
                /* check failed */
                ret = -1;
                dbg_info("write:check failed -> err<%d> retlen<%d>\n", err, retlen);
            }
        }else{
            /* read failed */
            ret = -1;
            dbg_info("write:read back failed -> err<%d> retlen<%d>\n", err, retlen);
        }
    }else{
        ret = -1;
        dbg_info("write:write failed -> err<%d> retlen<%d>\n", err, retlen);
    }

    return ret;
}

/* returns: >= 0 for success, <0 in case of errors (caller should retry) */
static int vlow_commit(void)
{
    int err = 0;
    int page;
    int retval = 0;
    struct timespec ts;

    mutex_lock(&vlow_commit_mutex);

    if(vlow_updated) {
        /* swap active and standby if active is full (but only when standby is available) */
        if(pebs_status[vlow_active].last_used_page == VLOW_LAST_PAGE_IN_PEB) {
            if(pebs_status[vlow_standby].last_used_page != VLOW_INVALID_PAGE_INDEX) {
                /* not possible to switch to standby peb, because it is not empty
                 * so ask for standby peb to be replaced with an empty peb */
                retval = -1;
                if(0 == vlow_pending_replace_request){
                    vlow_request_replace = VLOW_REPLACE_REASON_ALLFULL;
                    vlow_pending_replace_request = 1;
                    dbg_info("vlow_commit => VLOW_REPLACE_REASON_ALLFULL\n");
                }else{
                    dbg_info("vlow_commit: request replace pending (1) !!!\n");
                }
                goto vlow_commit_out;
            }else {
                vlow_active = vlow_standby;
                vlow_standby = (0 == vlow_active) ? 1 : 0;
            }
        }

        /* determine position to write to */
        if(pebs_status[vlow_active].last_used_page == VLOW_INVALID_PAGE_INDEX){
            page = VLOW_FIRST_USEABLE_PAGE_IN_PEB;
        }else{
            page = pebs_status[vlow_active].last_used_page + 1;
        }

        /* write the page as fast as possible */
        err = vlow_write_page_fast_and_check(vlow_peb_id[vlow_active],
        	page, vlow_mem_active_start, &ts);
        pebs_status[vlow_active].last_used_page = page;

        if(err >= 0){
            /* successful commit */
            if(vlow_occured) {
                int t;
                vlow_occured = 0;
                t = (ts.tv_sec-vlow_ts.tv_sec)*1000000 + (ts.tv_nsec-vlow_ts.tv_nsec)/1000;
                printk(KERN_CRIT "vlow: %i microseconds handling time\n",t);
            }
            pebs_status[vlow_active].last_valid_page = page;
            vlow_updated = 0;
            dbg_info("vlow_commit OK for peb[%d] page[%d]\n", vlow_peb_id[vlow_active], page);
            /* if standby is full (i.e. because filled active
             * peb turned into standby), request replacement */
            if(pebs_status[vlow_standby].last_used_page == VLOW_LAST_PAGE_IN_PEB) {
                if(0 == vlow_pending_replace_request){
                    vlow_request_replace = VLOW_REPLACE_REASON_FULL;
                    vlow_pending_replace_request = 1;
                    dbg_info("vlow_commit => VLOW_REPLACE_REASON_FULL\n");
                }else{
                    dbg_info("vlow_commit: request replace pending (2) !!!\n");
                }
            }
        }else{
            /* Something went wrong; probably the peb is bad.
             * But it can not be safely replaced until it is full.
             * Using the other pages in this peb should not be an issue.*/
            retval = -1;
            dbg_info("vlow_commit FAILED for peb[%d] page[%d]\n",
        	    	    vlow_peb_id[vlow_active], page);
        }
    }

vlow_commit_out:
	mutex_unlock(&vlow_commit_mutex);
	return retval;
}

static int vlow_commit_robust(void){
    int ret = 0;
    int retries = 0;
    /* there are situations when a pending peb replace or a write failure
     * can cause the commit to fail.
     * To avoid this, let's perform some retries (with short non-busy sleeps
     * in order to allow user space service to replace the peb)
     * We should retry for at most 10-20ms, so we use at most 100 retries of 100-200us each
     */
    do{
        ret = vlow_commit();
        if(ret < 0){
            if(retries > 0){
                /* in some situations a simple retry is enough,
                 * so use sleep only after the first retry */
                usleep_range(100, 200);
            }
            retries++;
        }
    }while((ret < 0) && (retries < 100));
    dbg_info("vlow_commit: %s after %d retries\n", (ret >= 0) ? "OK" : "Failed", retries);

    return ret;
}

/* Scan the pages backward (from VLOW_LAST_PAGE_IN_PEB to VLOW_FIRST_USEABLE_PAGE_IN_PEB)
 * inside a PEB; a page can be found in one of the following states: free (unprogrammed),
 * programmed with consistent data, programmed with inconsistent data (i.e. affected by ECC errors)
 * Stop scanning when the first page with consistent data is found.
 */
static void vlow_get_status_for_peb(int peb, struct vlow_peb_status* peb_status)
{
    int i;
    struct vlow_page *vlow_page = (struct vlow_page*)vlow_page_buffer;
    /* initialize peb_status */
    peb_status->last_valid_page = VLOW_INVALID_PAGE_INDEX;
    peb_status->last_used_page = VLOW_INVALID_PAGE_INDEX;

    for(i = VLOW_LAST_PAGE_IN_PEB; i >= VLOW_FIRST_USEABLE_PAGE_IN_PEB; i--) {
        size_t retlen = 0;
        int ret;

        ret = vlow_mtd->_read(vlow_mtd, VLOW_CALCULATE_OFFSET(peb, i),
                                vlow_mtd->writesize, &retlen, vlow_page_buffer);
        dbg_verb("peb[%d] page[%d] ret=%d retlen=%d\n", peb, i, ret, retlen);
        if(ret >= 0){
            if(vlow_page->magic!=-1){ /* -1 <=> FFs <=> unprogrammed*/
                /* a consistent and not-free page*/
                peb_status->last_valid_page = i;
                if(VLOW_INVALID_PAGE_INDEX == peb_status->last_used_page){
                    peb_status->last_used_page = i;
                }
                break;
            }
        }else{
            /* uncorrectable ECC error ? */
            if(VLOW_INVALID_PAGE_INDEX == peb_status->last_used_page){
                peb_status->last_used_page = i;
            }
            dbg_info("ECC? peb[%d] page[%d] ret=%d retlen=%d\n", peb, i, ret, retlen);
        }
    }
    dbg_verb("peb[%d] -> last_valid=%d last_used=%d\n",
            peb, peb_status->last_valid_page, peb_status->last_used_page);
}

static void vlow_readactive(void)
{
    struct last_valid_page_info{
        int peb;
        int page;
    };

    struct last_valid_page_info lastValidPageInfo = {
        .peb = VLOW_INVALID_PEB_INDEX,
        .page = VLOW_INVALID_PAGE_INDEX
    };

    vlow_get_status_for_peb(vlow_peb_id[0], &pebs_status[0]);
    vlow_get_status_for_peb(vlow_peb_id[1], &pebs_status[1]);

    dbg_info("peb[%d] -> last_valid=%d last_used=%d\n",
            vlow_peb_id[0], pebs_status[0].last_valid_page, pebs_status[0].last_used_page);
    dbg_info("peb[%d] -> last_valid=%d last_used=%d\n",
            vlow_peb_id[1], pebs_status[1].last_valid_page, pebs_status[1].last_used_page);

    if(pebs_status[0].last_used_page == VLOW_INVALID_PAGE_INDEX){
        /* this peb is empty => select the other one */
        vlow_active = 1;
    }else if(pebs_status[1].last_used_page == VLOW_INVALID_PAGE_INDEX){
        /* this peb is empty => select the other one */
        vlow_active = 0;
    }else{
        /* both pebs contains used pages => one is full and the other not full
         * => select the peb that is not full*/
        if(pebs_status[0].last_used_page == VLOW_LAST_PAGE_IN_PEB){
            vlow_active = 1;
        }else{
            vlow_active = 0;
        }
    }
    vlow_standby = (0 == vlow_active) ? 1 : 0;
    if(pebs_status[vlow_active].last_valid_page != VLOW_INVALID_PAGE_INDEX){
        lastValidPageInfo.peb = vlow_peb_id[vlow_active];
        lastValidPageInfo.page = pebs_status[vlow_active].last_valid_page;
    }else{
        lastValidPageInfo.peb = vlow_peb_id[vlow_standby];
        lastValidPageInfo.page = pebs_status[vlow_standby].last_valid_page;
    }

    if(lastValidPageInfo.page != VLOW_INVALID_PAGE_INDEX){
        int offset = VLOW_CALCULATE_OFFSET(lastValidPageInfo.peb, lastValidPageInfo.page);
        size_t retlen = 0;
        int err = vlow_mtd->_read(vlow_mtd, offset, vlow_mtd->writesize, &retlen, vlow_mem_active_start);
        if(err < 0){
            /* unexpected as the previous read from the same page was succesful */
            /* TODO: check that ECC correction is enabled
             * (might be disabled by concurrent access from NBA)*/
            dbg_info("ERROR read(peb[%d], page[%d])-><%d>\n",
                lastValidPageInfo.peb, lastValidPageInfo.page, err);
            memset(vlow_mem_active_start, 0xff, vlow_mtd->writesize);
        }else{
            /* read ok; copy the data also into vlow_mem_standby_start */
            memcpy(vlow_mem_standby_start, vlow_mem_active_start, vlow_mtd->writesize);
        }
    }else{
        /* no valid page found */
        dbg_info("no valid page found\n");
        memset(vlow_mem_active_start, 0xff, vlow_mtd->writesize);
    }

    if(     (pebs_status[vlow_active].last_valid_page != VLOW_INVALID_PAGE_INDEX)
        &&  (pebs_status[vlow_standby].last_used_page == VLOW_LAST_PAGE_IN_PEB)
        &&  (0 == vlow_pending_replace_request)){
        /* the last condition is always true (because it is checked only at startup,
         * so vlow_pending_replace_request is initialized to 0 at that time) */
        dbg_info("peb[%d]:last_valid=(%d) peb[%d]:last_used=(%d) => VLOW_REPLACE_REASON_FULL\n",
                vlow_peb_id[vlow_active], pebs_status[vlow_active].last_valid_page,
                vlow_peb_id[vlow_standby], pebs_status[vlow_standby].last_used_page);
        vlow_request_replace = VLOW_REPLACE_REASON_FULL;
        vlow_pending_replace_request = 1;
    }
    dbg_info("peb[%d]-active; peb[%d]-standby\n", vlow_peb_id[vlow_active], vlow_peb_id[vlow_standby]);
};

static DECLARE_WAIT_QUEUE_HEAD(vlow_event_wait);

static int vlow_mmap(struct file *file, struct vm_area_struct *vma)
{
	unsigned long start = vma->vm_start;
	unsigned long size = vma->vm_end - vma->vm_start;
	unsigned long offset = vma->vm_pgoff << PAGE_SHIFT;
	unsigned long page, pos;

	if (offset + size > PAGE_ALIGN(vlow_mem_size)) {
		return -EINVAL;
	}

	pos = (unsigned long)vlow_mem_standby_start + offset;

	while (size > 0) {
		page = vmalloc_to_pfn((void *)pos);
		if (remap_pfn_range(vma, start, page, PAGE_SIZE, PAGE_SHARED)) {
			return -EAGAIN;
		}
		start += PAGE_SIZE;
		pos += PAGE_SIZE;
		if (size > PAGE_SIZE)
			size -= PAGE_SIZE;
		else
			size = 0;
	}

	return 0;
}

static void *rvmalloc(unsigned long size)
{
	void *mem;
	unsigned long adr;

	size = PAGE_ALIGN(size);
	mem = vmalloc_32(size);
	if (!mem)
		return NULL;

	memset(mem, 0, size);
	adr = (unsigned long) mem;
	while (size > 0) {
		SetPageReserved(vmalloc_to_page((void *)adr));
		adr += PAGE_SIZE;
		size -= PAGE_SIZE;
	}

	return mem;
}

static void rvfree(void *mem, unsigned long size)
{
	unsigned long adr;

	if (!mem)
		return;

	adr = (unsigned long) mem;
	while ((long) size > 0) {
		ClearPageReserved(vmalloc_to_page((void *)adr));
		adr += PAGE_SIZE;
		size -= PAGE_SIZE;
	}
	vfree(mem);
}

static int vlow_init_mtd(void)
{
	int ret = 0;
	mutex_init(&vlow_commit_mutex);
	vlow_mtd = get_mtd_device(NULL, vlow_partition);

	if (vlow_mtd<=0)
		return PTR_ERR(vlow_mtd);

	vlow_page_buffer = kmalloc(vlow_mtd->writesize, GFP_KERNEL);
	vlow_pages_per_block = vlow_mtd->erasesize / vlow_mtd->writesize;

	vlow_mem_size = vlow_mtd->writesize;
	vlow_mem_active_start = rvmalloc(PAGE_ALIGN(vlow_mem_size));
	vlow_mem_standby_start = rvmalloc(PAGE_ALIGN(vlow_mem_size));

	return ret;
}

static void vlow_exit_mtd(void)
{
	rvfree(vlow_mem_active_start, PAGE_ALIGN(vlow_mem_size));
	rvfree(vlow_mem_standby_start, PAGE_ALIGN(vlow_mem_size));

	kfree(vlow_page_buffer);
	put_mtd_device(vlow_mtd);
}

static void vlow_update_status(struct vlow_status *status_ptr, int status)
{
	status_ptr->status = status;

	status_ptr->request_replace = vlow_request_replace;
	status_ptr->peb_active = vlow_peb_id[vlow_active];
	status_ptr->peb_standby = vlow_peb_id[vlow_standby];
	status_ptr->peb_active_page_count =
		(VLOW_INVALID_PEB_INDEX == pebs_status[vlow_active].last_used_page) ?
		0 : (pebs_status[vlow_active].last_used_page + 1 - VLOW_FIRST_USEABLE_PAGE_IN_PEB);
	status_ptr->peb_standby_page_count =
		(VLOW_INVALID_PEB_INDEX == pebs_status[vlow_standby].last_used_page) ?
		0 : (pebs_status[vlow_standby].last_used_page + 1 - VLOW_FIRST_USEABLE_PAGE_IN_PEB);
}

int vlow_ioctl(unsigned int cmd, unsigned long arg)
{
	if((vlow_initialized==0)&&(cmd!=VLOW_IOCTL_INIT)) {
		return -EAGAIN;
	}

	switch(cmd) {

	case VLOW_IOCTL_INIT:
	{
		struct vlow_ioctl_init* vlow_ioctl_init = (struct vlow_ioctl_init*)arg;
		dbg_verb("VLOW_IOCTL_INIT\n");
		if(!vlow_initialized) {
			int ret;
			vlow_partition = vlow_ioctl_init->partition;
			vlow_reserved_pages = vlow_ioctl_init->resvd_pages;
			ret = vlow_init_mtd();
			dbg_verb("vlow_init_mtd() = %d\n", ret);
			mutex_lock(&vlow_commit_mutex);
			vlow_peb_id[0] = vlow_ioctl_init->peb_id1;
			vlow_peb_id[1] = vlow_ioctl_init->peb_id2;
			vlow_readactive();
			vlow_update_status(&vlow_ioctl_init->status, VLOW_IOCTL_STATUS_OK);
			mutex_unlock(&vlow_commit_mutex);
			vlow_initialized = (ret == 0);
		}
		else {
			vlow_update_status(&vlow_ioctl_init->status, VLOW_IOCTL_STATUS_NOINIT);
		};
		memcpy(vlow_mem_standby_start, vlow_mem_active_start, vlow_mem_size);
		vlow_ioctl_init->pages_per_block = vlow_pages_per_block;
		vlow_ioctl_init->payloadsize = vlow_mem_size;
		vlow_ioctl_init->interface_version = SSW_VLOW_HANDLER_INTERFACE_VERSION;
		break;
	}

	case VLOW_IOCTL_UPDATE:
	{
		struct vlow_ioctl_update* vlow_ioctl_update = (struct vlow_ioctl_update*)arg;
		mutex_lock(&vlow_commit_mutex);
		if(memcmp(vlow_mem_active_start, vlow_mem_standby_start, vlow_mem_size)!=0) {
			memcpy(vlow_mem_active_start, vlow_mem_standby_start, vlow_mem_size);
			vlow_update_status(&vlow_ioctl_update->status, VLOW_IOCTL_STATUS_OK);
			vlow_updated = 1;
			dbg_verb("VLOW_IOCTL_UPDATE\n");
		}
		else {
			vlow_update_status(&vlow_ioctl_update->status, VLOW_IOCTL_STATUS_NOUPDATE);
			dbg_verb("VLOW_IOCTL_UPDATE -> VLOW_IOCTL_STATUS_NOUPDATE\n");
		}
		mutex_unlock(&vlow_commit_mutex);
		break;
	}

	case VLOW_IOCTL_COMMIT:
	{
		struct vlow_ioctl_commit* vlow_ioctl_commit = (struct vlow_ioctl_commit*)arg;
		int status;
		dbg_verb("VLOW_IOCTL_COMMIT\n");
		/* vlow_commit_robust internally locks/unlocks vlow_commit_mutex*/
		status = vlow_commit_robust();
		mutex_lock(&vlow_commit_mutex);
		vlow_update_status(&vlow_ioctl_commit->status, status);
		mutex_unlock(&vlow_commit_mutex);
		break;
	}

	case VLOW_IOCTL_QUERY:
	{
		struct vlow_ioctl_query* vlow_ioctl_query = (struct vlow_ioctl_query*)arg;
		dbg_verb("VLOW_IOCTL_QUERY\n");
		mutex_lock(&vlow_commit_mutex);
		vlow_update_status(&vlow_ioctl_query->status, VLOW_IOCTL_STATUS_OK);
		mutex_unlock(&vlow_commit_mutex);
		break;
	}

	case VLOW_IOCTL_REPLACE:
	{
		struct vlow_ioctl_replace* vlow_ioctl_replace = (struct vlow_ioctl_replace*)arg;
		mutex_lock(&vlow_commit_mutex);
		dbg_verb("VLOW_IOCTL_REPLACE: active: peb[%d] last_used[%d] last_valid[%d]\n",
			vlow_peb_id[vlow_active], pebs_status[vlow_active].last_used_page,
			pebs_status[vlow_active].last_valid_page);
		dbg_verb("VLOW_IOCTL_REPLACE: standby: peb[%d] last_used[%d] last_valid[%d]\n",
			vlow_peb_id[vlow_standby], pebs_status[vlow_standby].last_used_page,
			pebs_status[vlow_standby].last_valid_page);
		vlow_ioctl_replace->peb_old = vlow_peb_id[vlow_standby];
		vlow_peb_id[vlow_standby] = vlow_ioctl_replace->peb_new;
		pebs_status[vlow_standby].last_used_page = VLOW_INVALID_PAGE_INDEX;
		pebs_status[vlow_standby].last_valid_page = VLOW_INVALID_PAGE_INDEX;
		vlow_request_replace = VLOW_REPLACE_REASON_NONE;
		vlow_update_status(&vlow_ioctl_replace->status, VLOW_IOCTL_STATUS_OK);
		vlow_pending_replace_request = 0;
		mutex_unlock(&vlow_commit_mutex);
		dbg_info("VLOW_IOCTL_REPLACE (peb[%d] -> peb[%d])\n",
				vlow_ioctl_replace->peb_old, vlow_ioctl_replace->peb_new);
		break;
	}

	case VLOW_IOCTL_EXIT:
	{
		struct vlow_ioctl_exit* vlow_ioctl_exit = (struct vlow_ioctl_exit*)arg;
		dbg_info("VLOW_IOCTL_EXIT\n");
		mutex_lock(&vlow_commit_mutex);
		vlow_update_status(&vlow_ioctl_exit->status, VLOW_IOCTL_STATUS_OK);
		mutex_unlock(&vlow_commit_mutex);
		vlow_exit_mtd();
		vlow_initialized = 0;
		break;
	}

	}

	return 0;
};

int vlow_init(void)
{

	vlow_initialized = 0;
	power_vlow_handler_register_cb_ioctl(vlow_ioctl, POWER_VLOW_HANDLER_CB_ADD_FIRST);
	power_vlow_handler_register_cb_mmap(vlow_mmap, POWER_VLOW_HANDLER_CB_ADD_FIRST);
	printk("successfully probed and callback registered\n");
	return 0;
}

void vlow_cleanup(void)
{
	power_vlow_handler_unregister_cb_mmap(vlow_mmap);
	power_vlow_handler_unregister_cb_ioctl(vlow_ioctl);
	printk("successfully removed and callback unregistered\n");
}
