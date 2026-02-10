/*
 * Hydra drivers -- Bluetooth service driver (for Linux).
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

#include <linux/module.h>

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/sched.h>
#include <linux/poll.h>
#include <linux/skbuff.h>

#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>

#include <hydra/service_driver.h>
#include <hydra/service.h>
#include <hydra/queue.h>
#include <oska/trace.h>

#define UNUSED(x) ((void) (x))

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 4, 0)
#define btsd_hci_get_drvdata(hdev)         hci_get_drvdata(hdev)
#define btsd_hci_set_drvdata(hdev, data)   hci_set_drvdata(hdev, data)
#else
#define btsd_hci_get_drvdata(hdev)         ((hdev)->driver_data)
#define btsd_hci_set_drvdata(hdev, data)   ((hdev)->driver_data = data)
#endif

#define CSR_BTSD_HCI_BUFFER_COUNT   10
#define CSR_BTSD_HCI_BUFFER_SIZE    512
#define CSR_BTSD_ACL_BUFFER_COUNT   10
#define CSR_BTSD_ACL_BUFFER_SIZE    1024
#define CSR_BTSD_SCO_BUFFER_COUNT   10
#define CSR_BTSD_SCO_BUFFER_SIZE    256

struct btsd_data {
	/* BlueZ HCI dev */
	struct hci_dev       *hdev;

	/* Hydra service */
	struct hydra_service *service;
	struct hydra_q_pair  *hci_queue;
	struct hydra_q_pair  *acl_queue;
	struct hydra_q_pair  *sco_queue;

	/* for Rx data */
	spinlock_t rxlock;

	struct sk_buff *evt_skb;
	struct sk_buff *acl_skb;
	struct sk_buff *sco_skb;
};

/*
 * Mbuf completion handlers
 */
static void btsd_hci_cmd_complete(struct hydra_mbuf *);
static void btsd_hci_evt_complete(struct hydra_mbuf *);
static void btsd_acl_tx_complete(struct hydra_mbuf *);
static void btsd_acl_rx_complete(struct hydra_mbuf *);
static void btsd_sco_tx_complete(struct hydra_mbuf *);
static void btsd_sco_rx_complete(struct hydra_mbuf *);

static int btsd_test_bit(unsigned int nr, const volatile unsigned long *addr)
{
	return ((1UL << (nr % BITS_PER_LONG)) &  (addr[0])) != 0;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,18,0))
 static int btsd_recv_event(struct btsd_data *data, void *buffer, int count)
 {
         struct sk_buff *skb;
         int err = 0;

         spin_lock(&data->rxlock);
         skb = data->evt_skb;

         while (count) {
                 int len;

                 if (!skb) {
                         skb = bt_skb_alloc(HCI_MAX_EVENT_SIZE, GFP_ATOMIC);
                         if (!skb) {
                                 err = -ENOMEM;
                                 break;
                         }

                         bt_cb(skb)->pkt_type = HCI_EVENT_PKT;
                         bt_cb(skb)->expect = HCI_EVENT_HDR_SIZE;
                 }

                 len = min_t(uint, bt_cb(skb)->expect, count);
                 memcpy(skb_put(skb, len), buffer, len);

                 count -= len;
                 buffer += len;
                 bt_cb(skb)->expect -= len;

                 if (skb->len == HCI_EVENT_HDR_SIZE) {
                         /* Complete event header */
                         bt_cb(skb)->expect = hci_event_hdr(skb)->plen;

                         if (skb_tailroom(skb) < bt_cb(skb)->expect) {
                                 kfree_skb(skb);
                                 skb = NULL;

                                 err = -EILSEQ;
                                 break;
                         }
                 }

                 if (bt_cb(skb)->expect == 0) {
                         /* Complete frame */
                         hci_recv_frame(data->hdev, skb);
                         skb = NULL;
                 }
         }

         data->evt_skb = skb;
         spin_unlock(&data->rxlock);

         return err;
 }
static int btsd_recv_acl(struct btsd_data *data, void *buffer, int count)
 {
         struct sk_buff *skb;
         int err = 0;

         spin_lock(&data->rxlock);
         skb = data->acl_skb;

         while (count) {
                 int len;

                 if (!skb) {
                         skb = bt_skb_alloc(HCI_MAX_FRAME_SIZE, GFP_ATOMIC);
                         if (!skb) {
                                 err = -ENOMEM;
                                 break;
                         }

                         bt_cb(skb)->pkt_type = HCI_ACLDATA_PKT;
                         bt_cb(skb)->expect = HCI_ACL_HDR_SIZE;
                 }

                 len = min_t(uint, bt_cb(skb)->expect, count);
                 memcpy(skb_put(skb, len), buffer, len);

                 count -= len;
                 buffer += len;
                 bt_cb(skb)->expect -= len;

                 if (skb->len == HCI_ACL_HDR_SIZE) {
                         __le16 dlen = hci_acl_hdr(skb)->dlen;

                         /* Complete ACL header */
                         bt_cb(skb)->expect = __le16_to_cpu(dlen);

                         if (skb_tailroom(skb) < bt_cb(skb)->expect) {
                                 kfree_skb(skb);
                                 skb = NULL;

                                 err = -EILSEQ;
                                 break;
                         }
                 }

                 if (bt_cb(skb)->expect == 0) {
                         /* Complete frame */
                         hci_recv_frame(data->hdev, skb);
                         skb = NULL;
                 }
         }

         data->acl_skb = skb;
         spin_unlock(&data->rxlock);

         return err;
 }

 static int btsd_recv_sco(struct btsd_data *data, void *buffer, int count)
 {
         struct sk_buff *skb;
         int err = 0;

         spin_lock(&data->rxlock);
         skb = data->sco_skb;

         while (count) {
                 int len;

                 if (!skb) {
                         skb = bt_skb_alloc(HCI_MAX_SCO_SIZE, GFP_ATOMIC);
                         if (!skb) {
                                 err = -ENOMEM;
                                 break;
                         }

                         bt_cb(skb)->pkt_type = HCI_SCODATA_PKT;
                         bt_cb(skb)->expect = HCI_SCO_HDR_SIZE;
                 }

                 len = min_t(uint, bt_cb(skb)->expect, count);
                 memcpy(skb_put(skb, len), buffer, len);

                 count -= len;
                 buffer += len;
                 bt_cb(skb)->expect -= len;

                 if (skb->len == HCI_SCO_HDR_SIZE) {
                         /* Complete SCO header */
                         bt_cb(skb)->expect = hci_sco_hdr(skb)->dlen;

                         if (skb_tailroom(skb) < bt_cb(skb)->expect) {
                                 kfree_skb(skb);
                                 skb = NULL;

                                 err = -EILSEQ;
                                 break;
                         }
                 }

                 if (bt_cb(skb)->expect == 0) {
                         /* Complete frame */
                         hci_recv_frame(data->hdev, skb);
                         skb = NULL;
                 }
         }

         data->sco_skb = skb;
         spin_unlock(&data->rxlock);

         return err;
 }
#endif

static void btsd_hci_requeue_to_host_mbuf(struct hydra_mbuf *mbuf)
{
	struct btsd_data     *data = mbuf->priv;
	struct hydra_service *service = data->service;

	hydra_mbuf_reuse(mbuf, CSR_BTSD_HCI_BUFFER_SIZE);

	mbuf->complete = btsd_hci_evt_complete;

	hydra_service_enqueue(service,
			      data->hci_queue, HYDRA_Q_TO_HOST, mbuf);
}

static void btsd_acl_requeue_to_host_mbuf(struct hydra_mbuf *mbuf)
{
	struct btsd_data     *data = mbuf->priv;
	struct hydra_service *service = data->service;

	hydra_mbuf_reuse(mbuf, CSR_BTSD_ACL_BUFFER_SIZE);

	mbuf->complete = btsd_acl_rx_complete;

	hydra_service_enqueue(service,
			      data->acl_queue, HYDRA_Q_TO_HOST, mbuf);
}

static void btsd_sco_requeue_to_host_mbuf(struct hydra_mbuf *mbuf)
{
	struct btsd_data     *data = mbuf->priv;
	struct hydra_service *service = data->service;

	hydra_mbuf_reuse(mbuf, CSR_BTSD_SCO_BUFFER_SIZE);

	mbuf->complete = btsd_sco_rx_complete;

	hydra_service_enqueue(service,
			      data->sco_queue, HYDRA_Q_TO_HOST, mbuf);
}

static void btsd_hci_cmd_complete(struct hydra_mbuf *mbuf)
{
	if (mbuf->status != HYDRA_MBUF_STATUS_OK)
		os_trace_err(
			"btsd_hci_cmd_complete: mbuf completion failed (%d)",
			mbuf->status);

	hydra_mbuf_free(mbuf);
}

static void btsd_hci_evt_complete(struct hydra_mbuf *mbuf)
{
	struct btsd_data *data = mbuf->priv;
	struct hci_dev   *hdev = data->hdev;

	if (mbuf->status == HYDRA_MBUF_STATUS_CANCELED) {
		os_trace_info("btsd_hci_evt_complete: mbuf status cancelled");
		hydra_mbuf_free(mbuf);
		return;
	}

	if (mbuf->status == HYDRA_MBUF_STATUS_FAILED) {
		os_trace_info("btsd_hci_evt_complete: mbuf status failed");
		goto requeue;
	}

	if (!btsd_test_bit(HCI_RUNNING, &hdev->flags)) {
		os_trace_info("btsd_hci_evt_complete: hci not running");
		goto requeue;
	}

	hdev->stat.byte_rx += mbuf->length;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,18,0))
	if (hci_recv_fragment(hdev, HCI_EVENT_PKT,
			      mbuf->data,
			      mbuf->length) < 0) {
		BT_ERR("%s corrupted event packet", hdev->name);
		hdev->stat.err_rx++;
	}
#else
	if (btsd_recv_event(data,
			      mbuf->data,
			      mbuf->length) < 0) {
		BT_ERR("%s corrupted event packet", hdev->name);
		hdev->stat.err_rx++;
	}

#endif

requeue:
	btsd_hci_requeue_to_host_mbuf(mbuf);
}

static void btsd_acl_tx_complete(struct hydra_mbuf *mbuf)
{
	if (mbuf->status != HYDRA_MBUF_STATUS_OK)
		os_trace_err(
			"btsd_acl_tx_complete: mbuf completion failed (%d)",
			mbuf->status);

	hydra_mbuf_free(mbuf);
}

static void btsd_acl_rx_complete(struct hydra_mbuf *mbuf)
{
	struct btsd_data *data = mbuf->priv;
	struct hci_dev   *hdev = data->hdev;

	if (mbuf->status == HYDRA_MBUF_STATUS_CANCELED) {
		os_trace_info("btsd_acl_rx_complete: mbuf status cancelled");
		hydra_mbuf_free(mbuf);
		return;
	}

	if (mbuf->status == HYDRA_MBUF_STATUS_FAILED) {
		os_trace_info("btsd_acl_rx_complete: mbuf status failed");
		goto requeue;
	}

	if (!btsd_test_bit(HCI_RUNNING, &hdev->flags)) {
		os_trace_info("btsd_acl_rx_complete: hci not running");
		goto requeue;
	}

	hdev->stat.byte_rx += mbuf->length;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,18,0))
	if (hci_recv_fragment(hdev, HCI_ACLDATA_PKT,
			      mbuf->data,
			      mbuf->length) < 0) {
		BT_ERR("%s corrupted acl packet", hdev->name);
		hdev->stat.err_rx++;
	}
#else
	if (btsd_recv_acl(data,
			      mbuf->data,
			      mbuf->length) < 0) {
		BT_ERR("%s corrupted acl packet", hdev->name);
		hdev->stat.err_rx++;
	}

#endif
requeue:
	btsd_acl_requeue_to_host_mbuf(mbuf);
}

static void btsd_sco_tx_complete(struct hydra_mbuf *mbuf)
{
	if (mbuf->status != HYDRA_MBUF_STATUS_OK)
		os_trace_err(
			"btsd_sco_tx_complete: mbuf completion failed (%d)",
			mbuf->status);

	hydra_mbuf_free(mbuf);
}

static void btsd_sco_rx_complete(struct hydra_mbuf *mbuf)
{
	struct btsd_data *data = mbuf->priv;
	struct hci_dev   *hdev = data->hdev;

	if (mbuf->status == HYDRA_MBUF_STATUS_CANCELED) {
		hydra_mbuf_free(mbuf);
		return;
	}

	if (mbuf->status == HYDRA_MBUF_STATUS_FAILED)
		goto requeue;

	if (!btsd_test_bit(HCI_RUNNING, &hdev->flags))
		goto requeue;

	hdev->stat.byte_rx += mbuf->length;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,18,0))
	if (hci_recv_fragment(hdev, HCI_SCODATA_PKT,
			      mbuf->data,
			      mbuf->length) < 0) {
		BT_ERR("%s corrupted sco packet", hdev->name);
		hdev->stat.err_rx++;
	}
#else
	if (btsd_recv_sco(data,
			      mbuf->data,
			      mbuf->length) < 0) {
		BT_ERR("%s corrupted sco packet", hdev->name);
		hdev->stat.err_rx++;
	}
#endif
requeue:
	btsd_sco_requeue_to_host_mbuf(mbuf);
}

static int btsd_open(struct hci_dev *hdev)
{
	int                  ret, i;
	struct hydra_mbuf    *mbuf;
	struct btsd_data     *data = btsd_hci_get_drvdata(hdev);
	struct hydra_service *service = data->service;

	BT_DBG("%s", hdev->name);

	os_trace_info("btsd_open");

	ret = hydra_service_enable(service);
	if (ret < 0) {
		os_trace_err("btsd: S%d: enable failed (%d)",
			     hydra_service_get_sid(service), ret);
		return ret;
	}

	ret = hydra_service_create_q_pair(service,
					  CONID_BLUETOOTH_HCI_CMD_EVT,
					  &data->hci_queue);
	if (ret < 0) {
		os_trace_err("btsd: S%d: create hci queue pair failed (%d)",
			     hydra_service_get_sid(service), ret);
		return ret;
	}

	ret = hydra_service_create_q_pair(service,
					  CONID_BLUETOOTH_HCI_ACL,
					  &data->acl_queue);
	if (ret < 0) {
		os_trace_err("btsd: S%d: create acl queue pair failed (%d)",
			     hydra_service_get_sid(service), ret);
		hydra_service_destroy_q_pair(service, data->hci_queue);
		return ret;
	}

	ret = hydra_service_create_q_pair(service,
					  CONID_BLUETOOTH_HCI_SCO,
					  &data->sco_queue);
	if (ret < 0) {
		os_trace_err("btsd: S%d: create sco queue pair failed (%d)",
			     hydra_service_get_sid(service), ret);
		hydra_service_destroy_q_pair(service, data->hci_queue);
		hydra_service_destroy_q_pair(service, data->acl_queue);
		return ret;
	}

	for (i = 0; i < CSR_BTSD_HCI_BUFFER_COUNT; i++) {
		mbuf = hydra_mbuf_alloc_atomic(CSR_BTSD_HCI_BUFFER_SIZE);
		if (mbuf == NULL) {
			hydra_service_destroy_q_pair(service, data->hci_queue);
			hydra_service_destroy_q_pair(service, data->acl_queue);
			hydra_service_destroy_q_pair(service, data->sco_queue);
			return -ENOMEM;
		} else {
			mbuf->complete = btsd_hci_evt_complete;
			mbuf->priv = data;
			hydra_service_enqueue(service,
					      data->hci_queue, HYDRA_Q_TO_HOST,
					      mbuf);
		}
	}

	for (i = 0; i < CSR_BTSD_ACL_BUFFER_COUNT; i++) {
		mbuf = hydra_mbuf_alloc_atomic(CSR_BTSD_ACL_BUFFER_SIZE);
		if (mbuf == NULL) {
			hydra_service_destroy_q_pair(service, data->hci_queue);
			hydra_service_destroy_q_pair(service, data->acl_queue);
			hydra_service_destroy_q_pair(service, data->sco_queue);
			return -ENOMEM;
		} else {
			mbuf->priv = data;
			mbuf->complete = btsd_acl_rx_complete;
			hydra_service_enqueue(service,
					      data->acl_queue, HYDRA_Q_TO_HOST,
					      mbuf);
		}
	}

	for (i = 0; i < CSR_BTSD_SCO_BUFFER_COUNT; i++) {
		mbuf = hydra_mbuf_alloc_atomic(CSR_BTSD_SCO_BUFFER_SIZE);
		if (mbuf == NULL) {
			hydra_service_destroy_q_pair(service, data->hci_queue);
			hydra_service_destroy_q_pair(service, data->acl_queue);
			hydra_service_destroy_q_pair(service, data->sco_queue);
			return -ENOMEM;
		} else {
			mbuf->priv = data;
			mbuf->complete = btsd_sco_rx_complete;
			hydra_service_enqueue(service,
					      data->sco_queue, HYDRA_Q_TO_HOST,
					      mbuf);
		}
	}

	set_bit(HCI_RUNNING, &hdev->flags);

	return 0;
}

static int btsd_close(struct hci_dev *hdev)
{
	struct btsd_data     *data = btsd_hci_get_drvdata(hdev);
	struct hydra_service *service = data->service;

	os_trace_info("btsd_close");

	if (!test_and_clear_bit(HCI_RUNNING, &hdev->flags))
		return 0;

	hydra_service_disable(service);

	return 0;
}

static int btsd_flush(struct hci_dev *hdev)
{
	UNUSED(hdev);

	os_trace_info("btsd_flush");

	return 0;
}
#if LINUX_VERSION_CODE < KERNEL_VERSION(3, 12, 0)
static int btsd_send(struct sk_buff *skb)
{
	struct hci_dev    *hdev = (struct hci_dev *)skb->dev;
#else
static int btsd_send(struct hci_dev *hdev, struct sk_buff *skb)
{
#endif
	struct btsd_data  *data;
	struct hydra_mbuf *mbuf;

	if (!hdev) {
		BT_ERR("Frame for unknown HCI device (hdev=NULL)");
		kfree_skb(skb);
		return -ENODEV;
	}

	if (!btsd_test_bit(HCI_RUNNING, &hdev->flags)) {
		os_trace_info("btsd_send error: not running");
		kfree_skb(skb);
		return -EBUSY;
	}

	data = btsd_hci_get_drvdata(hdev);

	hdev->stat.byte_tx += skb->len;

	switch (bt_cb(skb)->pkt_type) {
	case HCI_COMMAND_PKT: {
		mbuf = hydra_mbuf_alloc_atomic(skb->len);
		if (mbuf == NULL) {
			kfree_skb(skb);
			return -ENOMEM;
		}

		memcpy(mbuf->data, skb->data, skb->len);
		kfree_skb(skb);

		mbuf->complete = btsd_hci_cmd_complete;
		mbuf->priv = data;

		hydra_service_enqueue(data->service,
				      data->hci_queue, HYDRA_Q_FROM_HOST,
				      mbuf);

		hdev->stat.cmd_tx++;
		break;
	}

	case HCI_ACLDATA_PKT: {
		mbuf = hydra_mbuf_alloc_atomic(skb->len);
		if (mbuf == NULL) {
			kfree_skb(skb);
			return -ENOMEM;
		}

		memcpy(mbuf->data, skb->data, skb->len);
		kfree_skb(skb);

		mbuf->complete = btsd_acl_tx_complete;
		mbuf->priv = data;

		hydra_service_enqueue(data->service,
				      data->acl_queue, HYDRA_Q_FROM_HOST,
				      mbuf);

		hdev->stat.acl_tx++;
		break;
	}

	case HCI_SCODATA_PKT: {
		mbuf = hydra_mbuf_alloc_atomic(skb->len);
		if (mbuf == NULL) {
			kfree_skb(skb);
			return -ENOMEM;
		}

		memcpy(mbuf->data, skb->data, skb->len);
		kfree_skb(skb);

		mbuf->complete = btsd_sco_tx_complete;
		mbuf->priv = data;

		hydra_service_enqueue(data->service,
				      data->sco_queue, HYDRA_Q_FROM_HOST,
				      mbuf);

		hdev->stat.sco_tx++;
		break;
	}
	}

	return 0;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(3, 4, 0)
static void btsd_destruct(struct hci_dev *hdev)
{
	kfree(hdev->driver_data);
}
#endif

static void btsd_entry(struct hydra_service *service)
{
	struct btsd_data *data;
	struct hci_dev   *hdev;

	os_trace_info("btsd: S%d: entry", hydra_service_get_sid(service));

	data = kzalloc(sizeof(struct btsd_data), GFP_KERNEL);
	if (!data)
		return;

	hdev = hci_alloc_dev();
	if (!hdev) {
		kfree(data);
		return;
	}

	data->hdev = hdev;
	data->service = service;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 34)
	hdev->bus = HCI_VIRTUAL;
#endif
	btsd_hci_set_drvdata(hdev, data);

	hdev->open     = btsd_open;
	hdev->close    = btsd_close;
	hdev->flush    = btsd_flush;
	hdev->send     = btsd_send;
#if LINUX_VERSION_CODE < KERNEL_VERSION(3, 4, 0)
	hdev->destruct = btsd_destruct;

	hdev->owner = THIS_MODULE;
#endif

	if (hci_register_dev(hdev) < 0) {
		BT_ERR("Can't register HCI device");
		hci_free_dev(hdev);
		kfree(data);
		return;
	}

	service->driver_data = data;
}

static void btsd_exit(struct hydra_service *service)
{
	struct btsd_data *data = service->driver_data;
	struct hci_dev   *hdev;

	os_trace_info("btsd: S%d: exit", hydra_service_get_sid(service));

	if (!data)
		return;

	hdev = data->hdev;

	btsd_close(hdev);

	hci_unregister_dev(hdev);

	hci_free_dev(hdev);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 4, 0)
	kfree(data);
#endif
}

static void btsd_event(struct hydra_service          *service,
		       enum hydra_service_event_type event)
{
	switch (event) {
	case HYDRA_SERVICE_EVENT_CRASH:
		BT_INFO("btsd: S%d: event %d", hydra_service_get_sid(
				service), event);
		break;
	default:
		BT_ERR("btsd: Unknown Event");
		break;
	}
}

struct hydra_service_driver btsd = {
	.name  = "btsd",
	.class = HYDRA_SERVICE_CLASS_BLUETOOTH,
	.entry = btsd_entry,
	.exit  = btsd_exit,
	.event = btsd_event
};

static int __init hydra_btsd_init(void)
{
	BT_INFO("Hydra HCI driver");
	os_trace_info("hydra_btsd_init");
	return hydra_service_driver_register(&btsd);
}

static void __exit hydra_btsd_exit(void)
{
	os_trace_info("hydra_btsd_exit");
	hydra_service_driver_unregister(&btsd);
}

module_init(hydra_btsd_init);
module_exit(hydra_btsd_exit);

MODULE_DESCRIPTION("Qualcomm Hydra bluetooth service driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");