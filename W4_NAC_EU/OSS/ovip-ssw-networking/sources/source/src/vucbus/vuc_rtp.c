/*
 *       Copyright (c) Continental AG and subsidiaries 2010.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

/**
 *  History:
 *  Date         	Author             Reason
 *  11.08.2016      Sergiu Leu         (MRNEVSgp#27649) change device creation order to: cdev_add, create_device
 *  22.06.2016      Sergiu Leu         Add vuc_key3 functionality(MRNEVSgp#24792)
 *  23.04.2016		Sergiu Leu         Changed vucdata->rxbuflen to count in vuc_rtp_read:distrib_up (MRNEVSgp#20368)
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <inc/vuc.h>
#include <inc/rtp.h>
#include <inc/rtp_common.h>
#include <asm/uaccess.h>
#include <linux/poll.h>
#include <inc/conti_dbg.h>
#include <inc/distrib_public.h>
#include <linux/time.h>
#include <linux/slab.h>

#include "inc/rtp_mon.h"

#define MOD_TAG		"VUCBUS"

#define NTW_TEST_CMD_ECHO_TEST			0X00
#define NTW_TEST_SCMD_PERF				0X03
#define NTW_TEST_SCMD_PERF_DELAY		0X01

#define NTW_TEST_CMD_INDEX				1
#define NTW_TEST_SCMD_INDEX				2
#define NTW_TEST_SCMD_PERF_TYPE_INDEX	7
#define NTW_TEST_T1L_INDEX				16
#define NTW_TEST_T1H_INDEX				17


/* vuc char device fops */
static int vuc_rtp_open(struct inode *inode, struct file *filp)
{
	struct vuc_data *vucdata;
	vucdata = container_of(inode->i_cdev, struct vuc_data, chr_dev);
	filp->private_data = vucdata;
	/* check if openning file is vuc_key */
	switch(vucdata->channel_id)
	{
		case CONFIG_CONTI_VUCDEV_KEY_PROTID:
			key_vuc_inc_instance();
		break;
		case CONFIG_CONTI_VUCDEV_KEY2_PROTID:
			key2_vuc_inc_instance();
		break;
		case CONFIG_CONTI_VUCDEV_KEY3_PROTID:
			key3_vuc_inc_instance();
		break;
	}
	cdbg_dbg_vuc(MOD_TAG, "char device %s opened as %s.",filp->f_path.dentry->d_iname,
		(filp->f_flags & O_NONBLOCK)? "NON-BLOCKING" : "BLOCKING" );
	return 0;
}

static int vuc_rtp_release(struct inode *inode, struct file *filp)
{
	struct vuc_data *vucdata;
	vucdata = filp->private_data;
	/* check if release file is vuc_key */
	switch(vucdata->channel_id)
	{
		case CONFIG_CONTI_VUCDEV_KEY_PROTID:
			key_vuc_dec_instance(vucdata->rtpdev);
		break;
		case CONFIG_CONTI_VUCDEV_KEY2_PROTID:
			key2_vuc_dec_instance(vucdata->rtpdev);
		break;
		case CONFIG_CONTI_VUCDEV_KEY3_PROTID:
			key3_vuc_dec_instance(vucdata->rtpdev);
		break;
	}
    cdbg_dbg_vuc(MOD_TAG, "char device %s released.",filp->f_path.dentry->d_iname);
	return 0;
}

static unsigned int vuc_rtp_poll(struct file *filp, poll_table *wait)
{
	struct vuc_data *vucdata = filp->private_data;
	unsigned int mask = 0;

        cdbg_dbg_vuc(MOD_TAG, "poll char device %s", filp->f_path.dentry->d_iname);
	poll_wait(filp,&vucdata->rtpdev->rx.wait_q, wait);

	if(vucdata->rtpdev->rx.buf.flag == BUF_FILLED)
	{
                cdbg_dbg_vuc(MOD_TAG,"data is ready to read on %s", filp->f_path.dentry->d_iname);
		mask |= POLLIN | POLLRDNORM;
	}

	return mask;
}
/****************************************************************************
* Function : vuc_rtp_read
*--------------------------------------------------------------------------
* Description : reads message from RTP/STL to be accessible to userspace.
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   : filp => pointer to file/device
* 		 buff => userspace data buffer
* 		 count => length to be read
* 		 offp => not used
* OUT  : retval => size of message received
*--------------------------------------------------------------------------
* 	Date        	:    History
* nissan leaf	  	:	 Creation
* 04 sep 2012		: 	 added distributor level for RTP/STL switcher
***************************************************************************/
static ssize_t vuc_rtp_read(struct file *filp, char __user *buff, size_t count, loff_t *offp)
{
	struct vuc_data *vucdata = filp->private_data;
	int retval;

	if(filp->f_flags & O_NONBLOCK)
	{
		cdbg_dbg_vuc(MOD_TAG, "calling rtp_read in NON-BLOCKING mode.");
#if 0
		retval = rtp_read(vucdata->rtpdev, buff, vucdata->rxbuflen, false);
#endif
		retval = distrib_up(vucdata->rtpdev, buff, count, false);
	}
	else
	{
		cdbg_dbg_vuc(MOD_TAG, "calling rtp_read in BLOCKING mode.");
#if 0
        retval = rtp_read(vucdata->rtpdev, buff, vucdata->rxbuflen, true);
#endif
       	retval = distrib_up(vucdata->rtpdev, buff, count, true);
	}

	return retval;
}
/****************************************************************************
* Function : vuc_rtp_write
*--------------------------------------------------------------------------
* Description : function writing message from userspace to RTP/STL.
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   : buff => message in user space to use as payload; count => size of message
* OUT  : 0 => no message sent ; -ENOSPC FIFO is full ; -ERESTARTSYS system restart request detected
*--------------------------------------------------------------------------
* 	Date        	:    History
* nissan leaf	  	:	 Creation
* 29 aug 2012		: 	 added distributor level for RTP/STL switcher
* 07 aug 2012		: 	 no message is sent if message exceeds max size
***************************************************************************/
static ssize_t vuc_rtp_write(struct file *filp, const char __user *buff, size_t count, loff_t *offp)
{
	struct vuc_data *vucdata = filp->private_data;
	int retval = count;
	char buf[CONFIG_CONTI_MAX_PAYLOAD_LENGTH] ;
    int len = 0;
    bool blocking = true;

    // For OVIP, it has be decided NOT to send at all a Payload bigger than max size
    // Hence, there is no reason to send a partial portion of the payload 
    if( ( CONFIG_CONTI_VUCDEV_SPY_PROTID == vucdata->channel_id ) || ( CONFIG_CONTI_VUCDEV_CANSPY_PROTID == vucdata->channel_id ) )
    {
    	//somebody is trying to write to vucdev_spy or vucdev_canspy, this is not permitted, return error
    	retval = -1;
    }
    else
    {
    	len = (count > CONFIG_CONTI_MAX_PAYLOAD_LENGTH)? 0:count;
    	if (len==0)
    		return len;

    	retval=copy_from_user(buf, buff, len);
    	if (!(retval>=0))
    		return retval;

	    /* if the message is sent over the communication test channel and message id is the one for delays measurement,*/
	    /* add the t1 delay, which is the time between sending the packet from test application and receiving it by the RTP driver*/
        if (CONFIG_CONTI_VUCDEV_TEST_PROTID == (0x3FU & vucdata->channel_id))
        {
        	if ((NTW_TEST_CMD_ECHO_TEST == (int)buf[NTW_TEST_CMD_INDEX]) && (NTW_TEST_SCMD_PERF == (int)buf[NTW_TEST_SCMD_INDEX])
        		&& (NTW_TEST_SCMD_PERF_DELAY == (int)buf[NTW_TEST_SCMD_PERF_TYPE_INDEX]))
        	{
				/* dynamically allocate ttms in order to avoid stack frame overflow warning */
				struct timespec* ttms = (struct timespec*)kmalloc(sizeof(struct timespec), GFP_KERNEL);
				if (NULL != ttms)
				{
					unsigned int t1 = 0;
					getrawmonotonic(ttms);
					t1 = 1000U * ttms->tv_sec + ttms->tv_nsec / 1000000U;
					buf[NTW_TEST_T1L_INDEX] = t1 & 0xff;
					buf[NTW_TEST_T1H_INDEX] = (t1 >> 8) & 0xff;
					kfree(ttms);
				}
        	}
        }

    	if( filp->f_flags & O_NONBLOCK )
    	{
    		blocking = false;
    	}
    	else
    	{
    		blocking = true;
    	}

    	retval = distrib_down(vucdata, buf, len, blocking);
    }
	return retval;
}

static struct file_operations vuc_fops = {
	.open = vuc_rtp_open,
	.release = vuc_rtp_release,
	.read = vuc_rtp_read,
	.write = vuc_rtp_write,
	.poll = vuc_rtp_poll,
};

/* vuc_drv methods */
extern struct class *vuc_class;
extern dev_t vuc_region;
static int minor_start = 0;
static int minor_user = 0;

static int vuc_rtp_probe(struct device *dev)
{
	int ret = 0;
	int vuc_major;
	int add_name_ret;

	struct vuc_data * tmp = NULL;
	tmp = (struct vuc_data *) dev->platform_data ;

	tmp->rtpdev = rtp_alloc_device(tmp->rxbuflen, tmp->channel_id, tmp->prio, tmp->pq_len);
	if (tmp->rtpdev == NULL)
	{
		cdbg_err(MOD_TAG, "RTP device allocation failed.");
		ret = -ENODEV;
		goto vuc_rtp_probe_rtpdev_fail;
	}
	add_name_ret = rtp_add_device_name(tmp->channel_id, tmp->name);
	if (add_name_ret < 0)
	{
	    cdbg_err(MOD_TAG, "rtp_add_device_name Failed - too many devices");
	}

	vuc_major = MAJOR(vuc_region);
	tmp->minor = minor_start + minor_user++;

	if (minor_user < VUC_CDEV_MAX)
	{
		cdbg_info(MOD_TAG, "Device %s is probed. Prot ID: 0x%04x", dev_name(dev), tmp->channel_id);
		//tmp->chr_dev = cdev_alloc();
		cdev_init(&tmp->chr_dev, &vuc_fops);
		tmp->chr_dev.owner = THIS_MODULE;
		
		ret = cdev_add(&tmp->chr_dev, MKDEV(vuc_major,tmp->minor), 3);
		if (ret)
		{
			cdbg_err(MOD_TAG, "Unable to add char device.");
			goto vuc_rtp_probe_fail_cdev;
		}
        cdbg_dbg_vuc(MOD_TAG, "cdev created");

		tmp->class_dev = device_create(vuc_class, NULL, MKDEV(vuc_major,tmp->minor), NULL, "%s", tmp->name);
		if (IS_ERR(tmp->class_dev))
		{
			ret = -ENOMEM;
			cdbg_err(MOD_TAG, "Unable to create class device.");
			goto vuc_rtp_probe_class_dev_fail;
		}
		cdbg_dbg_vuc(MOD_TAG, "device created");
	}
	else
	{
		cdbg_err(MOD_TAG, "Maximum number of char device is reached for vuc.");
	}

	goto vuc_rtp_probe_success;

vuc_rtp_probe_fail_cdev:
	if(minor_user != 0)
		minor_user--;
	device_destroy(vuc_class, MKDEV(vuc_major,tmp->minor));
vuc_rtp_probe_class_dev_fail:
	rtp_free_device(tmp->channel_id);		
vuc_rtp_probe_rtpdev_fail:
vuc_rtp_probe_success:
	return ret;
}

static int vuc_rtp_remove(struct device *dev)
{
	
	int vuc_major;

	struct vuc_data * tmp = NULL;
	tmp = (struct vuc_data *) dev->platform_data ;

	vuc_major = MAJOR(vuc_region);

	cdev_del(&tmp->chr_dev);
	device_destroy(vuc_class, MKDEV(vuc_major, tmp->minor));
	rtp_free_device(tmp->channel_id);
	rtp_remove_device_name(tmp->channel_id);
	/* FIXME: the minor number was not decremented due to the deletion of char dev
	   might not be in sequence. So the minor number will keep increasing regardless
	   there is any char device being deleted.
	*/
        cdbg_dbg_vuc(MOD_TAG, "Device %s is removed.", dev_name(dev));
	return 0;
}

static int vuc_rtp_resume(struct device *dev)
{
        cdbg_dbg_vuc(MOD_TAG, "Device %s is resumed.", dev_name(dev));
	
	return 0;
}

static int vuc_rtp_suspend(struct device *dev, pm_message_t state)
{
        cdbg_dbg_vuc(MOD_TAG, "Device %s is suspended.", dev_name(dev));
	
	return 0;
}

static void vuc_rtp_shutdown(struct device *dev)
{
        cdbg_dbg_vuc(MOD_TAG, "Device %s is shutting down.", dev_name(dev));
}


static struct device_driver vuc_drv = {
	.name = "vuc_rtp",
	.bus = &vuc_bus_type,
	.probe = vuc_rtp_probe,
	.remove = vuc_rtp_remove,
	.resume = vuc_rtp_resume,
	.suspend = vuc_rtp_suspend,
	.shutdown = vuc_rtp_shutdown,
};

ssize_t vuc_rtp_sync_state_show(struct device_driver *driver, char *buf)
{
	if(rtp_admin_get_sync_state())
		sprintf(buf, "1\n");	// Sync state is marked by "1"
	else
		sprintf(buf, "0\n");	// Unsync state is marked by "0"

	return 2;
}

DRIVER_ATTR(sync_state, 0444, vuc_rtp_sync_state_show, NULL);

int vuc_rtp_register(void)
{
	int ret = 0;
	ret = driver_register(&vuc_drv);
	if (ret) {
		cdbg_err(MOD_TAG, "Unable to register %s driver.", vuc_drv.name);
		goto vuc_rtp_register_driver_fail;
	}

	ret = distrib_init();
	if (ret) {
		cdbg_err(MOD_TAG, "RTP Initialization failed!");
		goto vuc_rtp_register_init_fail;
   	}
	ret = rtp_mon_init(vuc_class, vuc_region, minor_start, &minor_user);
	if (ret) {
	    cdbg_err(MOD_TAG, "RTP Mon Init failed!");
	    goto vuc_rtp_mon_init_fail;
	}
	ret = driver_create_file(&vuc_drv, &driver_attr_sync_state);
	if(ret) {
		cdbg_err(MOD_TAG, "Fail to create driver attribute sync_state");
		goto vuc_rtp_register_drv_attr_fail;
	}

	goto vuc_rtp_register_success;

vuc_rtp_register_drv_attr_fail:
	// suppose to clean up rtp here
vuc_rtp_mon_init_fail:
vuc_rtp_register_init_fail:
	driver_unregister(&vuc_drv);	
vuc_rtp_register_driver_fail:
vuc_rtp_register_success:
	return ret;
}

void vuc_rtp_unregister(void)
{
	driver_remove_file(&vuc_drv, &driver_attr_sync_state);
	rtp_cleanup();	
	driver_unregister(&vuc_drv);
}

