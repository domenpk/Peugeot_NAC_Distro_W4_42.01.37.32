/*
 * cdc-acm-conti.c
 *
 * Copyright (c) 1999 Armin Fuerst	<fuerst@in.tum.de>
 * Copyright (c) 1999 Pavel Machek	<pavel@ucw.cz>
 * Copyright (c) 1999 Johannes Erdfelt	<johannes@erdfelt.com>
 * Copyright (c) 2000 Vojtech Pavlik	<vojtech@suse.cz>
 * Copyright (c) 2004 Oliver Neukum	<oliver@neukum.name>
 * Copyright (c) 2005 David Kubicek	<dave@awk.cz>
 * Copyright (c) 2011 Johan Hovold	<jhovold@gmail.com>
 * Copyright (c) Continental AG and subsidiaries 2013
 * USB Abstract Control Model driver for USB modems and ISDN adapters
 *
 * Sponsored by SuSE
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#undef DEBUG
#undef VERBOSE_DEBUG

#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/timer.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/usb.h>
#include <linux/kfifo.h>
#include <linux/usb/cdc.h>
#include <asm/byteorder.h>
#include <asm/unaligned.h>
#include <linux/list.h>
#include <asm/atomic.h>
#include <inc/rtp_mon.h>
#include <linux/kmod_tracing.h>
#include <linux/time.h>
#include <inc/conti_config.h>

#include "cdc-acm-conti.h"
#include "cdc-acm-conti-devnode.h"

#define DRIVER_AUTHOR "Armin Fuerst, Pavel Machek, Johannes Erdfelt, Vojtech Pavlik, David Kubicek, Johan Hovold, Marian Posteuca"
#define DRIVER_DESC "USB Abstract Control Model driver for RAP"

#define RX_BUFFER_SIZE				(64 * 1024)
#define BUFFER_EMPTY				0
#define BUFFER_FILLED				1
#define ACM_THROTTLE_THRESHOLD		((ACM_NR + 1) * 1024)		//at the moment we throttle we could have received additional 16 urbs that can hold 1024 Kb


#define ACM_TEST_SOF_INDEX				0
#define ACM_TEST_SOF_LEN				2
#define ACM_TEST_SOF_VAL_0				0xAA
#define ACM_TEST_SOF_VAL_1				0xAA
#define ACM_TEST_MSG_LEN_INDEX			2
#define ACM_TEST_MSG_LEN_LEN			2
#define ACM_TEST_MSG_LEN_MASK_BYTE		0x03U
#define ACM_TEST_MSG_LEN_MASK			0x03FF
#define ACM_TEST_CHN_ID					0x32
#define ACM_TEST_CHN_ID_INDEX			4
#define ACM_TEST_CMD_ECHO_TEST			0x00
#define ACM_TEST_SCMD_PERF				0x03
#define ACM_TEST_SCMD_PERF_DELAY		0x01

#define ACM_TEST_CMD_INDEX				5
#define ACM_TEST_SCMD_INDEX				6
#define ACM_TEST_SCMD_PERF_TYPE_INDEX	11

#define ACM_TEST_FRAME_HEADER_LEN		(ACM_TEST_SOF_LEN + ACM_TEST_MSG_LEN_LEN)
#define ACM_TEST_CRC_LEN				1
#define ACM_TEST_MIN_MSG_LEN			24
#define ACM_TEST_MIN_FRAME_LEN			(ACM_TEST_FRAME_HEADER_LEN + ACM_TEST_MIN_MSG_LEN + ACM_TEST_CRC_LEN)
#define ACM_TEST_SYNC_MIN_INDEX			12
#define ACM_TEST_SYNC_MAX_INDEX			17
#define ACM_TEST_SYNC_VAL				0Xa5
#define ACM_TEST_T2L_INDEX				22
#define ACM_TEST_T2H_INDEX				23
#define ACM_TEST_T3L_INDEX				24
#define ACM_TEST_T3H_INDEX				25

typedef enum
{
	ePSNotParsing,
	ePSHalfSof,
	ePSSof,
	ePSHalfLen,
	ePSLen,
	ePSChannelId,
	ePSCommandId,
	ePSSubcommandId,
	ePSSubcommandType,
	ePST3L,
	ePST3H,
	ePSCrc,
	ePSMax = ePSCrc
}TParsingState;

static struct usb_driver acm_driver;

static DEFINE_MUTEX(open_mutex);

static DECLARE_WAIT_QUEUE_HEAD(g_read_wait_q);

#define ACM_READY(acm)	((acm) && (acm)->dev)

static struct acm*			g_acm = NULL;
static struct kfifo			g_rx_kfifo;
static unsigned char	 	g_rx_buffer[RX_BUFFER_SIZE];
static atomic_t 			g_read_flag =  ATOMIC_INIT(BUFFER_EMPTY);
static struct timer_list	g_stl_connect_timeout;

void update_sent_test_msg(const unsigned char *buf, int count);
void update_received_test_msg(unsigned char *buf, int count);

/*
 * Functions for ACM control messages.
 */

static int acm_ctrl_msg(struct acm *acm, int request, int value,
							void *buf, int len);
static int acm_wb_alloc(struct acm *acm);
static void acm_write_done(struct acm *acm, struct acm_wb *wb);
static int acm_start_wb(struct acm *acm, struct acm_wb *wb);
static int acm_write_start(struct acm *acm, int wbn);
static void acm_ctrl_irq(struct urb *urb);
static int acm_submit_read_urb(struct acm *acm, int index, gfp_t mem_flags);
static int acm_submit_read_urbs(struct acm *acm, gfp_t mem_flags);
static void acm_process_read_urb(struct acm *acm, struct urb *urb);
static void acm_read_bulk_callback(struct urb *urb);
static void acm_write_bulk(struct urb *urb);
static int acm_init_comm(void);
static void acm_throttle(void);
static void acm_unthrottle(void);
static void acm_write_buffers_free(struct acm *acm);
static void acm_read_buffers_free(struct acm *acm);
static int acm_write_buffers_alloc(struct acm *acm);
static int acm_probe(struct usb_interface *intf,
			 const struct usb_device_id *id);
static void stop_data_traffic(struct acm *acm);
static void acm_disconnect(struct usb_interface *intf);
static bool acm_data_is_avail( void );
static void acm_connect_timeout(unsigned long timeout_data);
#ifdef CONFIG_PM
static int acm_suspend(struct usb_interface *intf, pm_message_t message);
static int acm_resume(struct usb_interface *intf);
static int acm_reset_resume(struct usb_interface *intf);
#endif/* CONFIG_PM */

static int acm_ctrl_msg(struct acm *acm, int request, int value,
							void *buf, int len)
{
	int retval = usb_control_msg(acm->dev, usb_sndctrlpipe(acm->dev, 0),
		request, USB_RT_ACM, value,
		acm->control->altsetting[0].desc.bInterfaceNumber,
		buf, len, 5000);
	dev_dbg(&acm->control->dev,
			"%s - rq 0x%02x, val %#x, len %#x, result %d\n",
			__func__, request, value, len, retval);
	return retval < 0 ? retval : 0;
}

/* devices aren't required to support these requests.
 * the cdc acm descriptor tells whether they do...
 */
#define acm_set_control(acm, control) \
	acm_ctrl_msg(acm, USB_CDC_REQ_SET_CONTROL_LINE_STATE, control, NULL, 0)
#define acm_set_line(acm, line) \
	acm_ctrl_msg(acm, USB_CDC_REQ_SET_LINE_CODING, 0, line, sizeof *(line))
#define acm_send_break(acm, ms) \
	acm_ctrl_msg(acm, USB_CDC_REQ_SEND_BREAK, ms, NULL, 0)

/*
 * Write buffer management.
 * All of these assume proper locks taken by the caller.
 */

static int acm_wb_alloc(struct acm *acm)
{
	int i, wbn;
	struct acm_wb *wb;

	wbn = 0;
	i = 0;
	for (;;)
	{
		wb = &acm->wb[wbn];
		if (!wb->use)
		{
			wb->use = 1;
			return wbn;
		}
		wbn = (wbn + 1) % ACM_NW;
		if (++i >= ACM_NW)
			return -1;
	}
}


/*
 * Finish write. Caller must hold acm->write_lock
 */
static void acm_write_done(struct acm *acm, struct acm_wb *wb)
{
	wb->use = 0;
	acm->transmitting--;
	usb_autopm_put_interface_async(acm->control);
}

/*
 * Poke write.
 *
 * the caller is responsible for locking
 */

static int acm_start_wb(struct acm *acm, struct acm_wb *wb)
{
	int rc;

	acm->transmitting++;

	wb->urb->transfer_buffer = wb->buf;
	wb->urb->transfer_dma = wb->dmah;
	wb->urb->transfer_buffer_length = wb->len;
	wb->urb->dev = acm->dev;
	rc = usb_submit_urb(wb->urb, GFP_ATOMIC);
	if (rc < 0)
	{
		kmod_trace(KERN_ERR"conti_acm: cannot submit urb, err = %d\n",rc);
		dev_err(&acm->data->dev,
			"%s - usb_submit_urb(write bulk) failed: %d\n",
			__func__, rc);
		acm_write_done(acm, wb);
	}
	return rc;
}

static int acm_write_start(struct acm *acm, int wbn)
{
	unsigned long flags;
	struct acm_wb *wb = &acm->wb[wbn];
	int rc;

	spin_lock_irqsave(&acm->write_lock, flags);
	if (!acm->dev)
	{
		wb->use = 0;
		spin_unlock_irqrestore(&acm->write_lock, flags);
		return -ENODEV;
	}

	dev_vdbg(&acm->data->dev, "%s - susp_count %d\n", __func__,
							acm->susp_count);
	usb_autopm_get_interface_async(acm->control);
	if (acm->susp_count)
	{
		if (!acm->delayed_wb)
			acm->delayed_wb = wb;
		else
			usb_autopm_put_interface_async(acm->control);
		spin_unlock_irqrestore(&acm->write_lock, flags);
		return 0;	/* A white lie */
	}
	usb_mark_last_busy(acm->dev);

	rc = acm_start_wb(acm, wb);
	spin_unlock_irqrestore(&acm->write_lock, flags);

	return rc;
}

/*
 * Interrupt handlers for various ACM device responses
 */

/* control interface reports status changes with "interrupt" transfers */
static void acm_ctrl_irq(struct urb *urb)
{
	struct acm *acm = urb->context;
	struct usb_cdc_notification *dr = urb->transfer_buffer;
	unsigned char *data;
	int newctrl;
	int retval;
	int status = urb->status;

	switch (status)
	{
	case 0:
		/* success */
		break;
	case -ECONNRESET:
	case -ENOENT:
	case -ESHUTDOWN:
		kmod_trace(KERN_ERR"conti_acm: urb shutting down with status: %d\n",status);
		/* this urb is terminated, clean up */
		dev_dbg(&acm->control->dev,
				"%s - urb shutting down with status: %d\n",
				__func__, status);
		return;
	default:
		kmod_trace(KERN_ERR"conti_acm: nonzero urb status received: %d\n",status);
		dev_dbg(&acm->control->dev,
				"%s - nonzero urb status received: %d\n",
				__func__, status);
		goto exit;
	}

	if (!ACM_READY(acm))
		goto exit;

	usb_mark_last_busy(acm->dev);

	data = (unsigned char *)(dr + 1);
	switch (dr->bNotificationType)
	{
	case USB_CDC_NOTIFY_NETWORK_CONNECTION:
		dev_dbg(&acm->control->dev, "%s - network connection: %d\n",
							__func__, dr->wValue);
		break;

	case USB_CDC_NOTIFY_SERIAL_STATE:
		newctrl = get_unaligned_le16(data);

		acm->ctrlin = newctrl;

		dev_dbg(&acm->control->dev,
			"%s - input control lines: dcd%c dsr%c break%c "
			"ring%c framing%c parity%c overrun%c\n",
			__func__,
			acm->ctrlin & ACM_CTRL_DCD ? '+' : '-',
			acm->ctrlin & ACM_CTRL_DSR ? '+' : '-',
			acm->ctrlin & ACM_CTRL_BRK ? '+' : '-',
			acm->ctrlin & ACM_CTRL_RI  ? '+' : '-',
			acm->ctrlin & ACM_CTRL_FRAMING ? '+' : '-',
			acm->ctrlin & ACM_CTRL_PARITY ? '+' : '-',
			acm->ctrlin & ACM_CTRL_OVERRUN ? '+' : '-');
			break;

	default:
		kmod_trace(KERN_WARNING"conti_acm: unknown notification %d received: index %d len %d data0 %d data1 %d\n",
				   dr->bNotificationType, dr->wIndex,
					dr->wLength, data[0], data[1]);
		dev_dbg(&acm->control->dev,
			"%s - unknown notification %d received: index %d "
			"len %d data0 %d data1 %d\n",
			__func__,
			dr->bNotificationType, dr->wIndex,
			dr->wLength, data[0], data[1]);
		break;
	}
exit:
	retval = usb_submit_urb(urb, GFP_ATOMIC);
	if (retval)
	{
		kmod_trace(KERN_ERR"conti_acm: cannot submit control urb, err = %d\n",retval);
		dev_err(&acm->control->dev, "%s - usb_submit_urb failed: %d\n",
							__func__, retval);
	}
}

static int acm_submit_read_urb(struct acm *acm, int index, gfp_t mem_flags)
{
	int res;

	if( !test_and_clear_bit( index, &acm->read_urbs_free ) )
	{
		return 0;
	}

	dev_vdbg(&acm->data->dev, "%s - urb %d\n", __func__, index);

	res = usb_submit_urb(acm->read_urbs[index], mem_flags);
	if (res)
	{
		if (res != -EPERM)
		{
			kmod_trace(KERN_ERR"conti_acm: read urb callback error = %d\n",res);
			dev_err(&acm->data->dev,
					"%s - usb_submit_urb failed: %d\n",
					__func__, res);
		}
		set_bit(index, &acm->read_urbs_free);
		return res;
	}

	return 0;
}

static int acm_submit_read_urbs(struct acm *acm, gfp_t mem_flags)
{
	int res;
	int i;

	for (i = 0; i < acm->rx_buflimit; ++i)
	{
		res = acm_submit_read_urb(acm, i, mem_flags);
		if (res)
			return res;
	}

	return 0;
}

static void acm_process_read_urb(struct acm *acm, struct urb *urb)
{
	int room = 0;
	int bytes_wrote = 0;
	room = kfifo_avail(&g_rx_kfifo);
	if( room >= urb->actual_length )
	{
		bytes_wrote = kfifo_in(&g_rx_kfifo, urb->transfer_buffer, urb->actual_length );
		if( bytes_wrote > 0 )
		{
#if defined(ACM_TEST)					
			unsigned char dir = 1;
			acm_write_data_test(dir, urb->transfer_buffer, urb->actual_length);			
#endif
			atomic_set(&g_read_flag,BUFFER_FILLED);
			wake_up(&g_read_wait_q);
		}
	}
	else
	{
#ifndef RTP_MON_REMOVED
		rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_STL_RX_KFIFO_MIN_BYTES_AVAIL);
#endif /* RTP_MON_REMOVED */
	}
#ifndef RTP_MON_REMOVED
	rtp_mon_atomic_update_space_avail(RTP_BUF_IND_STL_RX_KFIFO_MIN_BYTES_AVAIL, room);
#endif /* RTP_MON_REMOVED */
	
	if( ( room - bytes_wrote ) <= ACM_THROTTLE_THRESHOLD )
	{
		acm_throttle();
	}
}

static void acm_read_bulk_callback(struct urb *urb)
{
	struct acm_rb *rb = urb->context;
	struct acm *acm = rb->instance;
	unsigned long flags;

	dev_vdbg(&acm->data->dev, "%s - urb %d, len %d\n", __func__,
					rb->index, urb->actual_length);
	set_bit(rb->index, &acm->read_urbs_free);

	if (!acm->dev)
	{
		dev_dbg(&acm->data->dev, "%s - disconnected\n", __func__);
		return;
	}
	usb_mark_last_busy(acm->dev);

	if (urb->status)
	{
		dev_dbg(&acm->data->dev, "%s - non-zero urb status: %d\n",
							__func__, urb->status);
		kmod_trace(KERN_WARNING KBUILD_MODNAME ": read urb with status %d\n", urb->status);
		return;
	}
	acm_process_read_urb(acm, urb);

	spin_lock_irqsave(&acm->read_lock, flags);
	acm->throttled = acm->throttle_req;
	if(!acm->throttled && !acm->susp_count)
	{
		spin_unlock_irqrestore(&acm->read_lock, flags);
		acm_submit_read_urb(acm, rb->index, GFP_ATOMIC);
	}
	else
	{
		spin_unlock_irqrestore(&acm->read_lock, flags);
	}
}

/* data interface wrote those outgoing bytes */
static void acm_write_bulk(struct urb *urb)
{
	struct acm_wb *wb = urb->context;
	struct acm *acm = wb->instance;
	unsigned long flags;

	if (urb->status	|| (urb->actual_length != urb->transfer_buffer_length))
	{
		kmod_trace(KERN_WARNING KBUILD_MODNAME ": write urb with status %d and transmitted %d of %d \n", urb->status, urb->actual_length, urb->transfer_buffer_length);
		dev_vdbg(&acm->data->dev, "%s - len %d/%d, status %d\n",
			__func__,
			urb->actual_length,
			urb->transfer_buffer_length,
			urb->status);
	}

	spin_lock_irqsave(&acm->write_lock, flags);
	acm_write_done(acm, wb);
	spin_unlock_irqrestore(&acm->write_lock, flags);
}

static int acm_init_comm(void)
{
	struct acm *acm;
	int rv = -ENODEV;
	int retVal;
	int rc = 0;

	mutex_lock(&open_mutex);

	acm = g_acm;

	if (!ACM_READY(acm))
		goto out;
	else
		rv = 0;

	dev_dbg(&acm->control->dev, "%s\n", __func__);
	retVal = usb_autopm_get_interface(acm->control);
	if ( retVal < 0 )
	{
		goto early_bail;
	}
	else
		acm->control->needs_remote_wakeup = 1;

	mutex_lock(&acm->mutex);
	acm->ctrlurb->dev = acm->dev;
	rc = usb_submit_urb(acm->ctrlurb, GFP_KERNEL);
	if(rc)
	{
		kmod_trace(KERN_ERR"conti_acm: cannot submit control urb, error = %d\n",rc);
		dev_err(&acm->control->dev,
			"%s - usb_submit_urb(ctrl irq) failed\n", __func__);
		goto bail_out;
	}

	if( ( acm_set_control(acm, acm->ctrlout = ACM_CTRL_DTR | ACM_CTRL_RTS) < 0 ) && ( acm->ctrl_caps & USB_CDC_CAP_LINE ) )
	{
		goto bail_out;
	}

	usb_autopm_put_interface(acm->control);

	if (acm_submit_read_urbs(acm, GFP_KERNEL))
	{
		goto bail_out;
	}
	acm->isInited = ACM_DRIVER_ON;
	kmod_trace(KERN_DEBUG"acm: %s: - init done\n",__func__);
	printk(KERN_INFO"acm: %s: - init done\n",__func__);
	mutex_unlock(&acm->mutex);
out:
	mutex_unlock(&open_mutex);
	return rv;

bail_out:
	mutex_unlock(&acm->mutex);
	usb_autopm_put_interface(acm->control);
early_bail:
	mutex_unlock(&open_mutex);
	return -EIO;
}

static void acm_throttle(void)
{
	struct acm *acm = g_acm;
	unsigned long flags;

	if (!ACM_READY(acm))
		return;

	spin_lock_irqsave(&acm->read_lock, flags);
	acm->throttle_req = 1;
	spin_unlock_irqrestore(&acm->read_lock, flags);
}

static void acm_unthrottle(void)
{
	struct acm *acm = NULL;
	unsigned int was_throttled;
	unsigned long flags;

	mutex_lock(&open_mutex);
	acm = g_acm;
	if(ACM_READY(acm))
	{
		spin_lock_irqsave(&acm->read_lock, flags);
		was_throttled = acm->throttled;
		acm->throttled = 0;
		acm->throttle_req = 0;
		spin_unlock_irqrestore(&acm->read_lock, flags);

		if( was_throttled )
		{
			acm_submit_read_urbs(acm, GFP_KERNEL);
		}
	}
	mutex_unlock(&open_mutex);
}

/* Little helpers: write/read buffers free */
static void acm_write_buffers_free(struct acm *acm)
{
	int i;
	struct acm_wb *wb;
	struct usb_device *usb_dev = interface_to_usbdev(acm->control);

	for (wb = &acm->wb[0], i = 0; i < ACM_NW; i++, wb++)
		usb_free_coherent(usb_dev, acm->writesize, wb->buf, wb->dmah);
}

static void acm_read_buffers_free(struct acm *acm)
{
	struct usb_device *usb_dev = interface_to_usbdev(acm->control);
	int i;

	for (i = 0; i < acm->rx_buflimit; i++)
		usb_free_coherent( usb_dev,
						   acm->readsize,
						   acm->read_buffers[i].base,
						   acm->read_buffers[i].dma);
}

static int acm_write_buffers_alloc(struct acm *acm)
{
	int i;
	struct acm_wb *wb;

	for (wb = &acm->wb[0], i = 0; i < ACM_NW; i++, wb++)
	{
		wb->buf = usb_alloc_coherent(acm->dev, acm->writesize, GFP_KERNEL,
			&wb->dmah);
		if (!wb->buf)
		{
			while (i != 0)
			{
				--i;
				--wb;
				usb_free_coherent(acm->dev, acm->writesize,
					wb->buf, wb->dmah);
			}
			return -ENOMEM;
		}
	}
	return 0;
}

static int acm_probe(struct usb_interface *intf,
			 const struct usb_device_id *id)
{
	struct usb_cdc_union_desc *union_header = NULL;
	unsigned char *buffer = intf->altsetting->extra;
	int buflen = intf->altsetting->extralen;
	struct usb_interface *control_interface;
	struct usb_interface *data_interface;
	struct usb_endpoint_descriptor *epctrl = NULL;
	struct usb_endpoint_descriptor *epread = NULL;
	struct usb_endpoint_descriptor *epwrite = NULL;
	struct usb_device *usb_dev = interface_to_usbdev(intf);
	struct acm *acm;
	int ctrlsize, readsize;
	u8 *buf;
	u8 ac_management_function = 0;
	u8 call_management_function = 0;
	int call_interface_num = -1;
	int data_interface_num = -1;
	unsigned long quirks;
	int num_rx_buf;
	int i;
	int combined_interfaces = 0;

	kmod_trace(KERN_INFO KBUILD_MODNAME ": stl acm usb probe \n");
	del_timer(&g_stl_connect_timeout);

	/* normal quirks */
	quirks = (unsigned long)id->driver_info;
	num_rx_buf = (quirks == SINGLE_RX_URB) ? 1 : ACM_NR;

	/* handle quirks deadly to normal probing*/
	if (quirks == NO_UNION_NORMAL)
	{
		data_interface = usb_ifnum_to_if(usb_dev, 1);
		control_interface = usb_ifnum_to_if(usb_dev, 0);
		goto skip_normal_probe;
	}

	/* normal probing*/
	if (!buffer)
	{
		dev_err(&intf->dev, "Weird descriptor references\n");
		return -EINVAL;
	}

	if (!buflen)
	{
		if (intf->cur_altsetting->endpoint &&
				intf->cur_altsetting->endpoint->extralen &&
				intf->cur_altsetting->endpoint->extra)
		{
			dev_dbg(&intf->dev,
				"Seeking extra descriptors on endpoint\n");
			buflen = intf->cur_altsetting->endpoint->extralen;
			buffer = intf->cur_altsetting->endpoint->extra;
		}
		else
		{
			dev_err(&intf->dev,
				"Zero length descriptor references\n");
			return -EINVAL;
		}
	}

	while (buflen > 0)
	{
		if (buffer[1] != USB_DT_CS_INTERFACE)
		{
			dev_err(&intf->dev, "skipping garbage\n");
			goto next_desc;
		}

		switch (buffer[2])
		{
		case USB_CDC_UNION_TYPE: /* we've found it */
			if (union_header)
			{
				dev_err(&intf->dev, "More than one "
					"union descriptor, skipping ...\n");
				goto next_desc;
			}
			union_header = (struct usb_cdc_union_desc *)buffer;
			break;
		case USB_CDC_COUNTRY_TYPE: /* export through sysfs*/
			break;
		case USB_CDC_HEADER_TYPE: /* maybe check version */
			break; /* for now we ignore it */
		case USB_CDC_ACM_TYPE:
			ac_management_function = buffer[3];
			break;
		case USB_CDC_CALL_MANAGEMENT_TYPE:
			call_management_function = buffer[3];
			call_interface_num = buffer[4];
			if ( (quirks & NOT_A_MODEM) == 0 && (call_management_function & 3) != 3)
				dev_err(&intf->dev, "This device cannot do calls on its own. It is not a modem.\n");
			break;
		default:
			/* there are LOTS more CDC descriptors that
			 * could legitimately be found here.
			 */
			dev_dbg(&intf->dev, "Ignoring descriptor: "
					"type %02x, length %d\n",
					buffer[2], buffer[0]);
			break;
		}
next_desc:
		buflen -= buffer[0];
		buffer += buffer[0];
	}

	if (!union_header)
	{
		if (call_interface_num > 0)
		{
			dev_dbg(&intf->dev, "No union descriptor, using call management descriptor\n");
			/* quirks for Droids MuIn LCD */
			if (quirks & NO_DATA_INTERFACE)
				data_interface = usb_ifnum_to_if(usb_dev, 0);
			else
				data_interface = usb_ifnum_to_if(usb_dev, (data_interface_num = call_interface_num));
			
			if (NULL == data_interface)
			{
			dev_err(&intf->dev, "data_interface is NULL\n");
			return -ENODEV;
			}
			control_interface = intf;
		}
		else
		{
			if (intf->cur_altsetting->desc.bNumEndpoints != 3)
			{
				dev_dbg(&intf->dev,"No union descriptor, giving up\n");
				return -ENODEV;
			}
			else
			{
				dev_warn(&intf->dev,"No union descriptor, testing for castrated device\n");
				combined_interfaces = 1;
				control_interface = data_interface = intf;
				goto look_for_collapsed_interface;
			}
		}
	}
	else
	{
		control_interface = usb_ifnum_to_if(usb_dev, union_header->bMasterInterface0);
		data_interface = usb_ifnum_to_if(usb_dev, (data_interface_num = union_header->bSlaveInterface0));
		if (!control_interface || !data_interface)
		{
			dev_dbg(&intf->dev, "no interfaces\n");
			return -ENODEV;
		}
	}

	if (data_interface_num != call_interface_num)
		dev_dbg(&intf->dev, "Separate call control interface. That is not fully supported.\n");

	if (control_interface == data_interface)
	{
		/* some broken devices designed for windows work this way */
		dev_warn(&intf->dev,"Control and data interfaces are not separated!\n");
		combined_interfaces = 1;
		/* a popular other OS doesn't use it */
		quirks |= NO_CAP_LINE;
		if (data_interface->cur_altsetting->desc.bNumEndpoints != 3)
		{
			dev_err(&intf->dev, "This needs exactly 3 endpoints\n");
			return -EINVAL;
		}
look_for_collapsed_interface:
		for (i = 0; i < 3; i++)
		{
			struct usb_endpoint_descriptor *ep;
			ep = &data_interface->cur_altsetting->endpoint[i].desc;

			if (usb_endpoint_is_int_in(ep))
				epctrl = ep;
			else if (usb_endpoint_is_bulk_out(ep))
				epwrite = ep;
			else if (usb_endpoint_is_bulk_in(ep))
				epread = ep;
			else
				return -EINVAL;
		}
		if (!epctrl || !epread || !epwrite)
			return -ENODEV;
		else
			goto made_compressed_probe;
	}

skip_normal_probe:

	/*workaround for switched interfaces */
	if (data_interface->cur_altsetting->desc.bInterfaceClass
						!= CDC_DATA_INTERFACE_TYPE)
	{
		if (control_interface->cur_altsetting->desc.bInterfaceClass
						== CDC_DATA_INTERFACE_TYPE)
		{
			struct usb_interface *t;
			dev_dbg(&intf->dev,
				"Your device has switched interfaces.\n");
			t = control_interface;
			control_interface = data_interface;
			data_interface = t;
		}
		else
		{
			return -EINVAL;
		}
	}

	/* Accept probe requests only for the control interface */
	if (!combined_interfaces && intf != control_interface)
		return -ENODEV;

	if (!combined_interfaces && usb_interface_claimed(data_interface))
	{
		/* valid in this context */
		dev_dbg(&intf->dev, "The data interface isn't available\n");
		return -EBUSY;
	}


	if (data_interface->cur_altsetting->desc.bNumEndpoints < 2)
		return -EINVAL;

	epctrl = &control_interface->cur_altsetting->endpoint[0].desc;
	epread = &data_interface->cur_altsetting->endpoint[0].desc;
	epwrite = &data_interface->cur_altsetting->endpoint[1].desc;


	/* workaround for switched endpoints */
	if (!usb_endpoint_dir_in(epread))
	{
		/* descriptors are swapped */
		struct usb_endpoint_descriptor *t;
		dev_dbg(&intf->dev,
			"The data interface has switched endpoints\n");
		t = epread;
		epread = epwrite;
		epwrite = t;
	}
made_compressed_probe:
	dev_dbg(&intf->dev, "interfaces are valid\n");

	acm = kzalloc(sizeof(struct acm), GFP_KERNEL);
	if (acm == NULL)
	{
		dev_err(&intf->dev, "out of memory (acm kzalloc)\n");
		goto alloc_fail;
	}

	ctrlsize = le16_to_cpu(epctrl->wMaxPacketSize);
	readsize = le16_to_cpu(epread->wMaxPacketSize) *
				(quirks == SINGLE_RX_URB ? 1 : 2);

	acm->combined_interfaces = combined_interfaces;
	acm->writesize = le16_to_cpu(epwrite->wMaxPacketSize) * 20;
	acm->control = control_interface;
	acm->data = data_interface;
	acm->dev = usb_dev;
	acm->ctrl_caps = ac_management_function;
	if (quirks & NO_CAP_LINE)
		acm->ctrl_caps &= ~USB_CDC_CAP_LINE;
	acm->ctrlsize = ctrlsize;
	acm->readsize = readsize;
	acm->rx_buflimit = num_rx_buf;
	spin_lock_init(&acm->write_lock);
	spin_lock_init(&acm->read_lock);
	mutex_init(&acm->mutex);
	acm->rx_endpoint = usb_rcvbulkpipe(usb_dev, epread->bEndpointAddress);
	acm->is_int_ep = usb_endpoint_xfer_int(epread);
	if (acm->is_int_ep)
		acm->bInterval = epread->bInterval;

	buf = usb_alloc_coherent(usb_dev, ctrlsize, GFP_KERNEL, &acm->ctrl_dma);
	if (!buf)
	{
		dev_err(&intf->dev, "out of memory (ctrl buffer alloc)\n");
		goto alloc_fail2;
	}
	acm->ctrl_buffer = buf;

	if (acm_write_buffers_alloc(acm) < 0)
	{
		dev_err(&intf->dev, "out of memory (write buffer alloc)\n");
		goto alloc_fail4;
	}

	acm->ctrlurb = usb_alloc_urb(0, GFP_KERNEL);
	if (!acm->ctrlurb)
	{
		dev_err(&intf->dev, "out of memory (ctrlurb kmalloc)\n");
		goto alloc_fail5;
	}
	for (i = 0; i < num_rx_buf; i++)
	{
		struct acm_rb *rb = &(acm->read_buffers[i]);
		struct urb *urb;

		rb->base = usb_alloc_coherent(acm->dev, readsize, GFP_KERNEL,
								&rb->dma);
		if (!rb->base)
		{
			dev_err(&intf->dev, "out of memory "
					"(read bufs usb_alloc_coherent)\n");
			goto alloc_fail6;
		}
		rb->index = i;
		rb->instance = acm;

		urb = usb_alloc_urb(0, GFP_KERNEL);
		if (!urb)
		{
			dev_err(&intf->dev,
				"out of memory (read urbs usb_alloc_urb)\n");
			goto alloc_fail6;
		}
		urb->transfer_flags |= URB_NO_TRANSFER_DMA_MAP;
		urb->transfer_dma = rb->dma;
		if (acm->is_int_ep)
		{
			usb_fill_int_urb(urb, acm->dev,
					 acm->rx_endpoint,
					 rb->base,
					 acm->readsize,
					 acm_read_bulk_callback, rb,
					 acm->bInterval);
		}
		else
		{
			usb_fill_bulk_urb(urb, acm->dev,
					  acm->rx_endpoint,
					  rb->base,
					  acm->readsize,
					  acm_read_bulk_callback, rb);
		}

		acm->read_urbs[i] = urb;
		__set_bit(i, &acm->read_urbs_free);
	}
	for (i = 0; i < ACM_NW; i++)
	{
		struct acm_wb *snd = &(acm->wb[i]);

		snd->urb = usb_alloc_urb(0, GFP_KERNEL);
		if (snd->urb == NULL)
		{
			dev_err(&intf->dev,
				"out of memory (write urbs usb_alloc_urb)\n");
			goto alloc_fail7;
		}

		if (usb_endpoint_xfer_int(epwrite))
			usb_fill_int_urb(snd->urb, usb_dev,
				usb_sndbulkpipe(usb_dev, epwrite->bEndpointAddress),
				NULL, acm->writesize, acm_write_bulk, snd, epwrite->bInterval);
		else
			usb_fill_bulk_urb(snd->urb, usb_dev,
				usb_sndbulkpipe(usb_dev, epwrite->bEndpointAddress),
				NULL, acm->writesize, acm_write_bulk, snd);
		snd->urb->transfer_flags |= URB_NO_TRANSFER_DMA_MAP;
		snd->instance = acm;
	}

	usb_set_intfdata(intf, acm);

	usb_fill_int_urb(acm->ctrlurb, usb_dev,
			 usb_rcvintpipe(usb_dev, epctrl->bEndpointAddress),
			 acm->ctrl_buffer, ctrlsize, acm_ctrl_irq, acm,
			 /* works around buggy devices */
			 epctrl->bInterval ? epctrl->bInterval : 0xff);
	acm->ctrlurb->transfer_flags |= URB_NO_TRANSFER_DMA_MAP;
	acm->ctrlurb->transfer_dma = acm->ctrl_dma;

	dev_info(&intf->dev, "ACM: USB ACM device\n");

	acm_set_control(acm, acm->ctrlout);

	acm->line.dwDTERate = cpu_to_le32(230400);
	acm->line.bDataBits = 8;
	acm_set_line(acm, &acm->line);

	usb_driver_claim_interface(&acm_driver, data_interface, acm);
	usb_set_intfdata(data_interface, acm);

	usb_get_intf(control_interface);

	g_acm = acm;
	acm_init_comm();
	return 0;
alloc_fail7:
	for (i = 0; i < ACM_NW; i++)
		usb_free_urb(acm->wb[i].urb);
alloc_fail6:
	for (i = 0; i < num_rx_buf; i++)
		usb_free_urb(acm->read_urbs[i]);
	acm_read_buffers_free(acm);
	usb_free_urb(acm->ctrlurb);
alloc_fail5:
	acm_write_buffers_free(acm);
alloc_fail4:
	usb_free_coherent(usb_dev, ctrlsize, acm->ctrl_buffer, acm->ctrl_dma);
alloc_fail2:
	kfree(acm);
alloc_fail:
	return -ENOMEM;
}

static void stop_data_traffic(struct acm *acm)
{
	int i;

	dev_dbg(&acm->control->dev, "%s\n", __func__);

	usb_kill_urb(acm->ctrlurb);
	for (i = 0; i < ACM_NW; i++)
		usb_kill_urb(acm->wb[i].urb);
	for (i = 0; i < acm->rx_buflimit; i++)
		usb_kill_urb(acm->read_urbs[i]);
}

static void acm_disconnect(struct usb_interface *intf)
{
	struct acm *acm = usb_get_intfdata(intf);
	struct usb_device *usb_dev = interface_to_usbdev(intf);

	rtp_mon_increment_indicator(RTP_INDICATOR_STL_ACM_DISCONNECT);

	/* sibling interface is already cleaning up */
	if (!acm)
		return;

	mutex_lock(&open_mutex);

	acm->dev = NULL;
	usb_set_intfdata(acm->control, NULL);
	usb_set_intfdata(acm->data, NULL);

	stop_data_traffic(acm);

	acm_write_buffers_free(acm);
	usb_free_coherent( usb_dev,
					   acm->ctrlsize,
					   acm->ctrl_buffer,
					   acm->ctrl_dma );
	acm_read_buffers_free(acm);

	if( !acm->combined_interfaces )
		usb_driver_release_interface( &acm_driver,
									  intf == acm->control ? acm->data : acm->control);
	g_acm = NULL;
	kmod_trace(KERN_WARNING KBUILD_MODNAME ": device has been disconnected\n");
	printk(KERN_WARNING KBUILD_MODNAME ": device has been disconnected\n");
	mutex_unlock(&open_mutex);
}

static bool acm_data_is_avail( void )
{
	bool ret_value = false;

	mb();
	if( atomic_read(&g_read_flag) == BUFFER_FILLED )
	{
		ret_value = true;
	}

	return ret_value;
}

#ifdef CONFIG_PM
static int acm_suspend(struct usb_interface *intf, pm_message_t message)
{
	struct acm *acm = usb_get_intfdata(intf);
	int cnt;

	if (message.event & PM_EVENT_AUTO)
	{
		int b;

		spin_lock_irq(&acm->write_lock);
		b = acm->transmitting;
		spin_unlock_irq(&acm->write_lock);
		if (b)
			return -EBUSY;
	}

	spin_lock_irq(&acm->read_lock);
	spin_lock(&acm->write_lock);
	cnt = acm->susp_count++;
	spin_unlock(&acm->write_lock);
	spin_unlock_irq(&acm->read_lock);

	if (cnt)
		return 0;
	/*
	we treat opened interfaces differently,
	we must guard against open
	*/
	mutex_lock(&acm->mutex);

	if(acm->isInited)
		stop_data_traffic(acm);

	mutex_unlock(&acm->mutex);
	return 0;
}

static int acm_resume(struct usb_interface *intf)
{
	struct acm *acm = usb_get_intfdata(intf);
	struct acm_wb *wb;
	int rv = 0;
	int cnt;

	spin_lock_irq(&acm->read_lock);
	acm->susp_count -= 1;
	cnt = acm->susp_count;
	spin_unlock_irq(&acm->read_lock);

	if (cnt)
		return 0;

	mutex_lock(&acm->mutex);
	if(acm->isInited)
	{
		rv = usb_submit_urb(acm->ctrlurb, GFP_NOIO);

		spin_lock_irq(&acm->write_lock);
		if(acm->delayed_wb)
		{
			wb = acm->delayed_wb;
			acm->delayed_wb = NULL;
			spin_unlock_irq(&acm->write_lock);
			acm_start_wb(acm, wb);
		}
		else
		{
			spin_unlock_irq(&acm->write_lock);
		}

		/*
		 * delayed error checking because we must
		 * do the write path at all cost
		 */
		if (rv < 0)
			goto err_out;

		rv = acm_submit_read_urbs(acm, GFP_NOIO);
	}

err_out:
	mutex_unlock(&acm->mutex);
	return rv;
}

static int acm_reset_resume(struct usb_interface *intf)
{
	return acm_resume(intf);
}

#endif /* CONFIG_PM */

static const struct usb_device_id acm_ids[] = {

	/* control interfaces with various AT-command sets */
	{ USB_DEVICE(0x4255, 0x0006) },
	{ }
};

MODULE_DEVICE_TABLE(usb, acm_ids);

static struct usb_driver acm_driver = {
	.name =		"cdc_acm_conti",
	.probe =	acm_probe,
	.disconnect =	acm_disconnect,
#ifdef CONFIG_PM
	.suspend =	acm_suspend,
	.resume =	acm_resume,
	.reset_resume =	acm_reset_resume,
#endif
	.id_table =	acm_ids,
#ifdef CONFIG_PM
	.supports_autosuspend = 1,
#endif
};

/*
 * Init / exit.
 */

int __init acm_init(void)
{
	int retval = 0;

#if defined(ACM_TEST)
	acm_test_init();	
#endif			
	setup_timer(&g_stl_connect_timeout, acm_connect_timeout, 0);
	mod_timer(&g_stl_connect_timeout, jiffies + msecs_to_jiffies(CONFIG_STL_SYNC_TIMEOUT * 1000));

	retval = usb_register(&acm_driver);
	if( !retval )
	{
		kfifo_init(&g_rx_kfifo, g_rx_buffer, RX_BUFFER_SIZE);
		kmod_trace(KERN_DEBUG KBUILD_MODNAME ": " DRIVER_DESC "\n");
		printk(KERN_INFO KBUILD_MODNAME ": " DRIVER_DESC "\n");
	}
	else
	{
		del_timer(&g_stl_connect_timeout);
#if defined(ACM_TEST)
		acm_test_deinit();
#endif
	}
	return retval;
}

void acm_exit(void)
{
	usb_deregister(&acm_driver);
#if defined(ACM_TEST)
	acm_test_deinit();
#endif
}

static void acm_connect_timeout(unsigned long timeout_data)
{
	kmod_trace(KERN_WARNING KBUILD_MODNAME ": acm connect timeout");
	rtp_mon_increment_indicator(RTP_INDICATOR_STL_ACM_TIMEOUT);
}

/* Adds t2 timestamp to the message sent from test application to RAP and recompute the value of CRC byte*/
void update_sent_test_msg(const unsigned char *buf, int count)
{
	if ((NULL != buf) && (count >= ACM_TEST_MIN_FRAME_LEN)) /* the buffer is not NULL and the length is valid */
	{
		if ((ACM_TEST_SOF_VAL_0 == buf[ACM_TEST_SOF_INDEX]) && (ACM_TEST_SOF_VAL_1 == buf[ACM_TEST_SOF_INDEX + 1]) /* first bytes are SOF */
			&& (ACM_TEST_CHN_ID == buf[ACM_TEST_CHN_ID_INDEX]) && (ACM_TEST_CMD_ECHO_TEST == buf[ACM_TEST_CMD_INDEX]) /* valid channel id, ECHO_TEST command */
			&& (ACM_TEST_SCMD_PERF == buf[ACM_TEST_SCMD_INDEX]) && (ACM_TEST_SCMD_PERF_DELAY == buf[ACM_TEST_SCMD_PERF_TYPE_INDEX])) /* PERF sub-command, delay type */
		{
			unsigned char* pBuf = (unsigned char*)buf;
			unsigned int uLen = pBuf[2] & ACM_TEST_MSG_LEN_MASK_BYTE;
			uLen <<= 8;
			uLen += pBuf[3];
			if (uLen >= ACM_TEST_MIN_MSG_LEN)
			{
				unsigned int uCrcPos = ACM_TEST_FRAME_HEADER_LEN + uLen;
				unsigned char uchCrc = pBuf[uCrcPos]; /*old CRC*/
				unsigned int uTimestamp = 0;
				struct timespec tts;

				pBuf[ACM_TEST_MSG_LEN_INDEX] &= ACM_TEST_MSG_LEN_MASK_BYTE;
				getrawmonotonic(&tts);
				uTimestamp = 1000U * tts.tv_sec + tts.tv_nsec / 1000000U;
				/*in order not to compute the CRC again, XOR with the old values of the bytes that will change, then XOR with the new values*/
				uchCrc ^= pBuf[ACM_TEST_T2L_INDEX];
				uchCrc ^= pBuf[ACM_TEST_T2H_INDEX];

				pBuf[ACM_TEST_T2L_INDEX] = uTimestamp & 0xFFU;
				pBuf[ACM_TEST_T2H_INDEX] = (uTimestamp >> 8U) & 0xFFU;

				uchCrc ^= pBuf[ACM_TEST_T2L_INDEX];
				uchCrc ^= pBuf[ACM_TEST_T2H_INDEX];

				pBuf[uCrcPos] = uchCrc;
			}
		}
	}
}

/* Added a write and read function so that the STL driver can communicate with this driver */
int conti_acm_write(const unsigned char *buf, int count)
{
	int stat;
	unsigned long flags;
	int wbn;
	struct acm_wb *wb;
	int retVal = 1;
	struct acm *acm = NULL;

	mutex_lock(&open_mutex);

	acm = g_acm;

	if( ( NULL == buf ) || ( count < 0 ))
	{
		retVal = -EINVAL;
	}
	else if(!ACM_READY(acm))
	{
		retVal = -EINVAL;
	}
	else if( 0 == count )
	{
		retVal = 0;
	}
	else if( count > 1024 )
	{
		retVal = -EFBIG;
	}

	if( retVal > 0 )
	{
		dev_vdbg(&acm->data->dev, "%s - count %d\n", __func__, count);

		/* if test message is recognized, change the value for t2 timestamp */
		update_sent_test_msg(buf, count);

		spin_lock_irqsave(&acm->write_lock, flags);
		wbn = acm_wb_alloc(acm);
		if (wbn < 0)
		{
			kmod_trace(KERN_ERR"conti_acm: cannot find free urb\n");
			retVal = 0;
			spin_unlock_irqrestore(&acm->write_lock, flags);
		}
		else
		{
#if defined(ACM_TEST)			
			unsigned char dir = 0;
			acm_write_data_test(dir, (unsigned char *)buf, count);
#endif			
			wb = &acm->wb[wbn];
			count = (count > acm->writesize) ? acm->writesize : count;
			dev_vdbg(&acm->data->dev, "%s - write %d\n", __func__, count);
			memcpy(wb->buf, buf, count);
			wb->len = count;
			spin_unlock_irqrestore(&acm->write_lock, flags);

			stat = acm_write_start(acm, wbn);
			if (stat < 0)
			{
				retVal = stat;
			}
			else
			{
				retVal = count;
			}
		}
	}
	mutex_unlock(&open_mutex);
	return retVal;
}

/* update_received_test_msg
 * If the test message is received from RAP, writes the t3 timestamp and updates the CRC
 * Considers the buffer can contain a portion of the frame, or even portions of different frames
 */
void update_received_test_msg(unsigned char *buf, int count)
{
	static unsigned int uLenBytes = 0;
	static unsigned int uCrtIndexInMsg = 0;
	static unsigned char uchCrcRec = 0;
	static unsigned int t3 = 0;
	static TParsingState nState = ePSNotParsing;
	unsigned int i = 0;
	unsigned int uCrtPacketByte = 0;
	bool bResetValues = false;

	for (i = 0; i < count; i++)
	{
		uCrtPacketByte = (unsigned int)buf[i];
		switch (nState)
		{
		case ePSNotParsing:
			if (ACM_TEST_SOF_VAL_0 == uCrtPacketByte)
			{
				nState = ePSHalfSof;
			}
			break;
		case ePSHalfSof:
			nState = ((ACM_TEST_SOF_VAL_1 == uCrtPacketByte) ? ePSSof : ePSNotParsing);
			break;
		case ePSSof:
			uLenBytes = uCrtPacketByte & ACM_TEST_MSG_LEN_MASK_BYTE;
			uLenBytes <<= 8;
			nState = ePSHalfLen;
			break;
		case ePSHalfLen:
			uLenBytes += uCrtPacketByte;
			if (uLenBytes >= ACM_TEST_MIN_MSG_LEN)
			{
				nState = ePSLen;
			}
			else
			{
				bResetValues = true;
			}
			break;
		case ePSLen:
			if (ACM_TEST_CHN_ID == uCrtPacketByte)
			{
				nState = ePSChannelId;
			}
			else
			{
				/* Not the expected channel. Reset*/
				bResetValues = true;
			}
			break;
		case ePSChannelId:
			if (ACM_TEST_CMD_ECHO_TEST == uCrtPacketByte)
			{
				struct timespec ttms;
				getrawmonotonic(&ttms);
				t3 = 1000U * ttms.tv_sec + ttms.tv_nsec / 1000000U;
				nState = ePSCommandId;
			}
			else
			{
				/* Not ECHO_TEST command. Reset */
				bResetValues = true;
			}
			break;
		case ePSCommandId:
			if (ACM_TEST_SCMD_PERF == uCrtPacketByte)
			{
				nState = ePSSubcommandId;
			}
			else
			{
				/* Not PERF sub-command. Reset */
				bResetValues = true;
			}
			break;
		case ePSSubcommandId:
			if (uCrtIndexInMsg >= ACM_TEST_SCMD_PERF_TYPE_INDEX)
			{
				if ((ACM_TEST_SCMD_PERF_TYPE_INDEX == uCrtIndexInMsg) && (ACM_TEST_SCMD_PERF_DELAY == uCrtPacketByte))
				{
					nState = ePSSubcommandType;
				}
				else
				{
					/* Not a delay test. Reset */
					bResetValues = true;
				}
			}
			break;
		case ePSSubcommandType:
			if ((uCrtIndexInMsg >= ACM_TEST_SYNC_MIN_INDEX) && (uCrtIndexInMsg <= ACM_TEST_SYNC_MAX_INDEX))
			{
				/* check the 6 sync bytes */
				if (ACM_TEST_SYNC_VAL != uCrtPacketByte)
				{
					bResetValues = true;
				}
			}
			else if (ACM_TEST_T3L_INDEX == uCrtIndexInMsg)
			{
				/* write the low byte for t3 */
				buf[i] = t3 & 0xFFU;
				nState = ePST3L;
			}
			else if (ACM_TEST_T3L_INDEX < uCrtIndexInMsg)
			{
				/* if the index for t3 low byte passed and state did not change, something went wrong. Reset*/
				bResetValues = true;
			}
			else
			{
				/* do nothing, these are T0L - T2H bytes */
			}
			break;
		case ePST3L:
			if (ACM_TEST_T3H_INDEX == uCrtIndexInMsg)
			{
				buf[i] = (t3 >> 8U) & 0xFFU;
				nState = ePST3H;
			}
			else
			{
				/* if the index for t3 high byte passed and the state did not change, something went wrong. Reset
				 * Most probably the packet will be rejected by STL driver because low byte for t3 was already modified,
				 * but the CRC will not be updated
				*/
				bResetValues = true;
			}
			break;
		case ePST3H:
			if (uCrtIndexInMsg == ACM_TEST_FRAME_HEADER_LEN + uLenBytes)
			{
				/* Update the CRC and change state*/
				buf[i] = uchCrcRec;
				nState = ePSCrc;
			}
			break;
		default:
			bResetValues = true;
			break;
		}

		if ((true == bResetValues) || (ePSCrc == nState))
		{
			nState = ePSNotParsing;
			uCrtIndexInMsg = 0;
			uLenBytes = 0;
			uchCrcRec = 0;
			t3 = 0;
			bResetValues = false;
		}
		else
		{
			if (ePSNotParsing != nState)
			{
				/*SOF does not count for CRC*/
				if (uCrtIndexInMsg >= ACM_TEST_MSG_LEN_INDEX)
				{
					uchCrcRec ^= buf[i];
				}
				++uCrtIndexInMsg;
			}
		}
	}
}

int conti_acm_read( unsigned char *buf, const int count )
{
	int 			retVal = 0;
	int				length = 0;
	int 			room = 0;

	do
	{
		retVal = wait_event_interruptible_timeout( g_read_wait_q, acm_data_is_avail() == true, msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
		if( retVal == -ERESTARTSYS )
		{
			break;
		}
	}while( retVal <= 0 );

	if( retVal > 0 )
	{
		length = kfifo_len( &g_rx_kfifo );
		retVal = 0;
		if( length > 0 )
		{
			retVal = kfifo_out( &g_rx_kfifo, buf, count );

			/* if test message is recognized, change the value for t3 timestamp */
			update_received_test_msg(buf, retVal);

			if( length - retVal == 0 )
			{
				atomic_set(&g_read_flag,BUFFER_EMPTY);
				mb();
			}
		}
		else
		{
			/* something strange happened, the atomic flag says that there is some data but the kfifo is empty*/
			kmod_trace(KERN_ERR"conti_acm: atomic flag is set = %d, but the kfifo is empty\n",atomic_read(&g_read_flag));
		}

		room = kfifo_avail(&g_rx_kfifo);
		if( room > ACM_THROTTLE_THRESHOLD )
		{
			acm_unthrottle();
		}
	}
	return retVal;
}

int conti_acm_is_ready( void )
{
	int retVal = 0;
	struct acm *acm = NULL;

	mutex_lock(&open_mutex);
	acm = g_acm;
	if(!ACM_READY(acm))
	{
		retVal = -EINVAL;
	}
	mutex_unlock(&open_mutex);
	return retVal;
}
