/*
 *       Copyright (c) Continental AG and subsidiaries 2014.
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
 *  Date            Author                  Reason
 *  28.11.2014      Stefan Bursuc         Creation
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/poll.h>
#include <linux/mutex.h>

#include <src/rtp/rtp_dispatcher.h>

#include "vuc_sim_private.h"

/******************
 * DEFINES
 ******************/
#define MAX_PRINT_CHARS             256   /* Must be multiple of 2 */
#define CHANNEL_ID_MASK             0x3F  /* Channel ID mask (clear priority and message type bits) */
#define MINIMUM_USER_BUFFER_LEN     2     /* Minimum length (channel ID and 1 byte of data) */

static DEFINE_MUTEX(g_fileop_mutex);
/******************
 * PUBLIC FUNCTIONS
 ******************/
const struct file_operations* vuc_sim_get_fops(void);

/******************
 * PRIVATE FUNCTIONS
 ******************/
static int              vuc_rtp_open_sim            (struct inode *inode, struct file *filp);
static int              vuc_rtp_release_sim         (struct inode *inode, struct file *filp);
static unsigned int     vuc_rtp_poll_sim            (struct file *filp, poll_table *wait);
static ssize_t          vuc_rtp_read_sim            (struct file *filp, char __user *buff, size_t count, loff_t *offp);
static ssize_t          vuc_rtp_write_sim           (struct file *filp, const char __user *buff, size_t count, loff_t *offp);

static void             vuc_rtp_sim_print_user_data (char *user_buff, size_t len);


/******************
 * PRIVATE DATA
 ******************/
static const struct file_operations g_vuc_fops_sim = {
        .open = vuc_rtp_open_sim,
        .release = vuc_rtp_release_sim,
        .read = vuc_rtp_read_sim,
        .write = vuc_rtp_write_sim,
        .poll = vuc_rtp_poll_sim,
};


/****************************************************************************
 * Function : vuc_sim_get_fops
 *--------------------------------------------------------------------------
 * Description : function to get a pointer to the file operation structure
 * --------------------------------------------------------------------------
 * IN   : none
 * OUT  : retVal => pointer to file operation structure, (NULL) otherwise
 ***************************************************************************/
const struct file_operations* vuc_sim_get_fops(void)
{
    return &g_vuc_fops_sim;
}

/****************************************************************************
 * Function : vuc_rtp_open_sim
 *--------------------------------------------------------------------------
 * Description : function for device open
 * --------------------------------------------------------------------------
 * IN   : inode => pointer to inode
 *        filp => pointer to file/device
 * OUT  : retVal => (0), success
 ***************************************************************************/
static int vuc_rtp_open_sim(struct inode *inode, struct file *filp)
{
	kmod_trace(VUC_SIM_I"Proc:%s (%i): Char device %s opened as %s.",
            current->comm,
            current->pid,
	        filp->f_path.dentry->d_iname,
			(filp->f_flags & O_NONBLOCK)? "NON-BLOCKING" : "BLOCKING");
	return 0;
}

/****************************************************************************
 * Function : vuc_rtp_release_sim
 *--------------------------------------------------------------------------
 * Description : function for device release
 * --------------------------------------------------------------------------
 * IN   : inode => pointer to inode
 *        filp => pointer to file/device
 * OUT  : retVal => (0), success
 ***************************************************************************/
static int vuc_rtp_release_sim(struct inode *inode, struct file *filp)
{
	kmod_trace(VUC_SIM_I"Proc:%s (%i): Char device %s released.",
            current->comm,
            current->pid,
	        filp->f_path.dentry->d_iname);
	return 0;
}

/****************************************************************************
 * Function : vuc_rtp_poll_sim
 *--------------------------------------------------------------------------
 * Description : function for read poll. not supported by the vuc_sim device
 * --------------------------------------------------------------------------
 * IN   : filp => pointer to file/device
 *        wait => not used
 * OUT  : retVal => (0), not supported
 ***************************************************************************/
static unsigned int vuc_rtp_poll_sim(struct file *filp, poll_table *wait)
{
	kmod_trace(VUC_SIM_I"Poll only supported for write operations. Device: %s", filp->f_path.dentry->d_iname);

	return POLLOUT | POLLWRNORM;
}

/****************************************************************************
 * Function : vuc_rtp_read_sim
 *--------------------------------------------------------------------------
 * Description : read function. operation not supported by the vuc_sim device
 * --------------------------------------------------------------------------
 * IN   : filp => pointer to file/device
 *        buff => userspace data buffer
 *        count => length to be read
 *        offp => not used
 * OUT  : retVal => (0), not supported
 ***************************************************************************/
static ssize_t vuc_rtp_read_sim(struct file *filp, char __user *buff, size_t count, loff_t *offp)
{
	kmod_trace(VUC_SIM_I"Read not supported on device: %s", filp->f_path.dentry->d_iname);

	return -EPERM;
}

/****************************************************************************
 * Function : vuc_rtp_write_sim
 *--------------------------------------------------------------------------
 * Description : function writing message from userspace to vuc_sim.
 *     			 returns number of bytes written (received)
 * --------------------------------------------------------------------------
 * IN   : filp => pointer to file/device
 *        buff => message in user space to use as payload
 *        count => length to be written
 *        offp => not used
 * OUT  : retVal => number of bytes written
 ***************************************************************************/
static ssize_t vuc_rtp_write_sim(struct file *filp, const char __user *buff, size_t count, loff_t *offp)
{
    int      retval = 0;
    size_t   payload_len    = 0;
    static char     my_buff[STL_ONEFRAME];

    ssize_t returnValue;

    payload_len = (count > CONFIG_CONTI_MAX_PAYLOAD_LENGTH)? (0) : (count);

    if((payload_len == 0) || (payload_len < MINIMUM_USER_BUFFER_LEN))
    {
        returnValue = -ENOMEM;
    }
    else
    {
        mutex_lock(&g_fileop_mutex);

        /* Zero fill the message header */
        memset(my_buff, 0x00, RTP_HEADER_SIZE);

        retval=copy_from_user(my_buff + RTP_CHANNEL_ID_INDEX, buff, payload_len);
        if (retval != 0)
        {
            kmod_trace(VUC_SIM_E"Could not copy buffer from user: %d.", retval);

            mutex_unlock(&g_fileop_mutex);
            returnValue = -EFAULT;
        }
        else
        {
            /* Clear the first two bits from the channel ID (prio and type(RTP,STL)) */
            my_buff[RTP_CHANNEL_ID_INDEX] &= CHANNEL_ID_MASK;

            /* Zero fill the CRC byte) */
            my_buff[payload_len + RTP_HEADER_SIZE] = 0x00;

            vuc_rtp_sim_print_user_data(my_buff + RTP_HEADER_SIZE, payload_len);

            retval = rtp_dispatch(payload_len + RTP_CHANNEL_ID_INDEX + STL_CRC_SIZE, my_buff, 1 );

            mutex_unlock(&g_fileop_mutex);

            if(SUCCESS == retval)
            {
                returnValue = payload_len;
            }
            else
            {
                returnValue = -EFAULT;
            }
        }
    }

    return returnValue;
}


/****************************************************************************
 * Function : vuc_rtp_sim_print_user_data
 *--------------------------------------------------------------------------
 * Description : function to print the user data as debug trace
 * --------------------------------------------------------------------------
 * IN   : user_buff => pointer to user data buffer
 *        len => length of the buffer
 * OUT  : retVal => none
 ***************************************************************************/
static void vuc_rtp_sim_print_user_data(char *user_buff, size_t len)
{
    int   i = 0, j = 0;
    static char  my_buff_char[MAX_PRINT_CHARS + 1];

    if(NULL == user_buff)
    {
        kmod_trace(VUC_SIM_E"NULL pointer to print_user_data!");
        return;
    }

    kmod_trace(VUC_SIM_E"Proc:%s (%i): Written %d bytes:",
            current->comm,
            current->pid,
            len);

    for(i = 0, j = 0; i < len; i++)
    {
        if(((user_buff[i]>>4) & 0xF) < 0x9) /* From 0 to 9*/
        {
            my_buff_char[j] = ((user_buff[i] >> 4) & 0xF) + '0';
        }
        else /* From A to F*/
        {
            my_buff_char[j] = (((user_buff[i] >> 4) & 0xF) - 0xA) + 'A';
        }

        if((user_buff[i] & 0xF) < 0x9)/* From 0 to 9*/
        {
            my_buff_char[j + 1] = (user_buff[i] & 0xF) + '0';
        }
        else/* From A to F*/
        {
            my_buff_char[j + 1] = ((user_buff[i] & 0xF) - 0xA) + 'A';
        }

        j+=2;

        if(MAX_PRINT_CHARS <= j)
        {
            /* Ensure NULL termination.*/
            my_buff_char[MAX_PRINT_CHARS] = '\0';
            kmod_trace(VUC_SIM_E"Data: \"%s\"", my_buff_char);

            j = 0;
        }
    }

    /* Print the rest */
    if(j > 0)
    {
        /* Ensure NULL termination.*/
        my_buff_char[j] = '\0';
        kmod_trace(VUC_SIM_E"Data: \"%s\"", my_buff_char);
    }
}

