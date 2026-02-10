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
 *  Date         	Author           		Reason
 *  24.11.2016      Sergiu Leu              (MRNEVSgp#32955) 1.1.15: /dev/vuc_can encrease rx fifo
 *  30.08.2014      George Nechifor         Remove spy special handling
 *  10.01.2013		Marian Postevca			Removed stl_transmit group and stl_receive group
 *  30.11.2012   	Marian Postevca  		Take over
 */

#include <linux/kmod_tracing.h>
#include "rtp_registration.h"

#include <inc/conti_dbg.h>

#define RTP_REG_TAG      "rtpreg:"
#define RTP_REG_D        KERN_DEBUG RTP_REG_TAG
#define RTP_REG_I        KERN_INFO RTP_REG_TAG
#define RTP_REG_W        KERN_WARNING RTP_REG_TAG
#define RTP_REG_E        KERN_ERR RTP_REG_TAG

#define MOD_TAG		"RTP_REGISTRATION"

static struct semaphore sem;
static struct list_head rtpdev_list;

#define RTP_DEV_NAME_MAX 20 /* maximum number of characters in a device name */
#define RTP_DEV_MAX_NUM_DEVICES 30 /* maximum number of rtp devices */
struct rtp_dev_translation_s {
    char channel_id;
    char device_name[RTP_DEV_NAME_MAX];
};
struct rtp_dev_translation_s rtp_dev_translation_table[RTP_DEV_MAX_NUM_DEVICES];
int rtp_dev_translation_table_size = 0;

int rtp_reg_init(void)
{
	INIT_LIST_HEAD(&rtpdev_list);
	sema_init(&sem,1);
	
	return 0;
}

struct rtp_device* rtp_alloc_device(unsigned int buf_len, char channel_id, char priority, int pq_len)
{
	struct rtp_device *rtmp = NULL;

	down(&sem);

	rtmp = kzalloc(sizeof(struct rtp_device), GFP_KERNEL);
	if (rtmp) {
		if (!is_prot_id_exist(rtmp, channel_id))
		{
			sema_init(&(rtmp->rx.sem),1);
			init_waitqueue_head(&(rtmp->rx.wait_q));
            if(channel_id == CONFIG_CONTI_VUCDEV_CAN_PROTID )
            {
            	kmod_traceL(RTP_REG_W"/dev/vuc_can fifo length: %d", CONFIG_CONTI_VUCDEV_RB_SIZE);
            	kfifo_init( &( rtmp->rx.buf.channel_kfifo ), rtmp->rx.buf.channel_buffer, CONFIG_CONTI_VUCDEV_RB_SIZE);
            }
            else
            {
            	kfifo_init( &( rtmp->rx.buf.channel_kfifo ), rtmp->rx.buf.channel_buffer, CONFIG_CONTI_RB_SIZE);
            }
			rtmp->channel_id = channel_id;
			rtmp->rx.buf.flag = BUF_EMPTY;
			rtmp->priority = priority;
			list_add(&(rtmp->rx.list), &rtpdev_list);
		}
		else
		{
            cdbg_err_rtp(MOD_TAG, "Protocol ID %d exist!",channel_id);
			kfree(rtmp);
			rtmp = NULL;
		}
	}

	up(&sem);
	
	return rtmp;
}

int rtp_add_device_name(char channel_id, const char* name)
{
    int ret_val = 0;
    int i;
    int tgt_index = rtp_dev_translation_table_size;

    down(&sem);
    for (i = 0; i < rtp_dev_translation_table_size; i++)
    {
        if (channel_id == rtp_dev_translation_table[i].channel_id) {
            tgt_index = i;
            break;
        }
    }
    kmod_traceL(RTP_REG_D"registering rtp_dev %x->%s to %d", channel_id, name, tgt_index);
    if (tgt_index < RTP_DEV_MAX_NUM_DEVICES)
    {
        rtp_dev_translation_table[tgt_index].channel_id = channel_id;
        strncpy(rtp_dev_translation_table[tgt_index].device_name, name, RTP_DEV_NAME_MAX - 1);
        rtp_dev_translation_table[tgt_index].device_name[RTP_DEV_NAME_MAX - 1] = '\0';
        if (tgt_index == rtp_dev_translation_table_size)
        {
            rtp_dev_translation_table_size++;
        }
    }
    else
    {
        ret_val = -ENOMEM;
    }
    up(&sem);
    return ret_val;
}

int rtp_remove_device_name(char channel_id)
{
    int i;
    int ret_val = -EINVAL;
    down(&sem);
    for (i = 0; i < rtp_dev_translation_table_size; i++)
    {
        if (channel_id == rtp_dev_translation_table[i].channel_id) {
            rtp_dev_translation_table[i].device_name[0] = '\0';
            ret_val = 0;
        }
    }
    up(&sem);
    return ret_val;
}

char * rtp_get_device_name(char channel_id, char * name, size_t name_length)
{
    int i;
    down(&sem);
    if (name != NULL)
    {
        name[0] = '\0';
        for (i = 0; i < rtp_dev_translation_table_size; i++)
        {
            if (channel_id == rtp_dev_translation_table[i].channel_id) {
                strncpy(name, rtp_dev_translation_table[i].device_name, name_length);
                name[name_length - 1] = '\0';
                break;
            }
        }
    }
    up(&sem);
    return name;
}

int rtp_get_device_index(char channel_id)
{
    int i;
    int ret_val = -EINVAL;
    down(&sem);
    for (i = 0; i < rtp_dev_translation_table_size; i++)
    {
        if (channel_id == rtp_dev_translation_table[i].channel_id) {
            ret_val = i;
            break;
        }
    }
    up(&sem);
    return ret_val;
}

int rtp_get_device_info(int index, char *channel_id, char * name, size_t name_length)
{
    int ret_val = 0;
    down(&sem);
    if ((index >= 0) && (index < rtp_dev_translation_table_size))
    {
        if ((NULL != name) && (name_length > 0))
        {
            strncpy(name, rtp_dev_translation_table[index].device_name, name_length);
            name[name_length - 1] = '\0';
        }
        if (NULL != channel_id) {
            *channel_id = rtp_dev_translation_table[index].channel_id;
        }
    }
    else
    {
        ret_val = -EINVAL;
    }
    up(&sem);
    return ret_val;
}

int is_prot_id_exist(struct rtp_device *rtmp, char channel_id)
{
	int retValue = 0;
	struct list_head *plist;

	if (rtmp) {
		list_for_each(plist, &rtpdev_list) {
			rtmp = list_entry(plist, struct rtp_device, rx.list);
			if (rtmp->channel_id == channel_id) {
				retValue = 1;
				break;
			}
		}
	}
	
	return retValue;
}

struct rtp_device* rtp_get_device(char channel_id)
{
	struct list_head *plist;
	struct rtp_device *rtmp, *retValue = NULL;

	down(&sem);
	
	list_for_each(plist, &rtpdev_list)
	{
		rtmp = list_entry(plist, struct rtp_device, rx.list);
		if (rtmp->channel_id == channel_id)
		{
			retValue = rtmp;
			break;
		}
	}

	up(&sem);
	
	return retValue;
}

int rtp_free_device(char channel_id)
{
	int retValue = 0;
	struct list_head *plist, *q;
	struct rtp_device *rtmp;

	down(&sem);

	list_for_each_safe(plist, q, &rtpdev_list);
	{
		rtmp = list_entry(plist, struct rtp_device, rx.list);
		if (rtmp->channel_id == channel_id) {
			list_del(plist);
			retValue = 1;
		}
	}

	up(&sem);
	
	return retValue;
}
