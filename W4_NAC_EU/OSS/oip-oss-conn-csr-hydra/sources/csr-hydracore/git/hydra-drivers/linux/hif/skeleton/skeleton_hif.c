/*
 * Hydra drivers -- Skeleton Hif driver.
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


#include <hydra/service_driver.h>
#include <hydra/hif.h>
#include <hydra/hif_driver.h>
#include <hydra/service.h>
#include <hydra/queue.h>
#include <oska/trace.h>
struct hydra_q *from_host;
struct hydra_q *to_host;

int skeleton_hif_setup(struct hydra_hif *hif, struct hydra_service *service,
		       const uint8_t *hif_info, size_t hif_info_len)
{
	pr_info("skeleton_hif_setup called\n");

	return 1;
}
void skeleton_hif_shutdown(struct hydra_hif *hif, struct hydra_service *service)
{
	pr_info("skeleton_hif_setup: shutdown called\n");
	return;
}
bool skeleton_hif_cancel(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf,
			 enum hydra_mbuf_status status)
{
	pr_info("skeleton_hif_cancel: shutdown called\n");
	return true;
}
bool skeleton_hif_enqueue(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf)
{
	struct hydra_mbuf *dst, *src;
	size_t            to_copy;

	if (q->direction == HYDRA_Q_FROM_HOST) {
		src = mbuf;
		dst = hydra_hif_dequeue(hif, to_host);
	} else {
		src = hydra_hif_dequeue(hif, from_host);
		dst = mbuf;
	}
	if (src == NULL || dst == NULL)
		return false;

	to_copy = min(src->length, dst->length);
	memcpy(dst->data, src->data, to_copy);
	hydra_mbuf_put(dst, to_copy);

	hydra_hif_complete(q->hif, src, HYDRA_MBUF_STATUS_OK);
	hydra_hif_complete(q->hif, dst, HYDRA_MBUF_STATUS_OK);

	return true;
}

int skeleton_hif_map_q(struct hydra_hif *hif, struct hydra_q *q)
{
	pr_info("skeleton_hif_map_q called\n");
	if (q->direction == HYDRA_Q_FROM_HOST)
		from_host = q;
	else
		to_host = q;

	q->enqueue = skeleton_hif_enqueue;
	q->cancel  = skeleton_hif_cancel;
	return 0;
}
void skeleton_hif_unmap_q(struct hydra_hif *hif, struct hydra_q *q)
{
	pr_info("skeleton_hif_unmap_q called\n");

	q->cancel  = NULL;
	q->enqueue = NULL;
}

static int skeleton_hif_entry(struct hydra_hif_driver *hif_drv)
{
	pr_info("skeleton_hif_entry called\n");
	/*hif_drv will have hif created. we need to fill in the funtion pointers here*/
	hif_drv->hif->setup    = skeleton_hif_setup;
	hif_drv->hif->shutdown = skeleton_hif_shutdown;
	hif_drv->hif->map_q    = skeleton_hif_map_q;
	hif_drv->hif->unmap_q  = skeleton_hif_unmap_q;

	hydra_hif_add_secondary(hif_drv->hif, hif_drv->hif->chip);

	return 0;
}

static void skeleton_hif_exit(struct hydra_hif_driver *hif_drv)
{
	pr_info("skeleton_hif_exit called\n");
	hydra_hif_del(hif_drv->hif);
}

static struct hydra_hif_driver skel_hif_data = {
	"hydra_hif_uart",
	HYDRA_HIF_TYPE_UART,
	skeleton_hif_entry,
	skeleton_hif_exit,
	NULL, /* suspend not used */
	NULL, /* resume not used */
	NULL, /*Hif struct. will be filled later*/
	NULL, /*chip struct. will be filled later*/
	NULL, /*Driver Data*/
	NULL, /* priv not used */
};

static int __init hydra_hif_skeleton_init(void)
{
	pr_info("hydra_hif_skeleton_init called\n");
	return hydra_hif_driver_register(&skel_hif_data);
}

static void __exit hydra_hif_skeleton_exit(void)
{
	pr_info("hydra_hif_skeleton_exit called\n");
	hydra_hif_driver_unregister(&skel_hif_data);
}

module_init(hydra_hif_skeleton_init);
module_exit(hydra_hif_skeleton_exit);

MODULE_DESCRIPTION("Qualcomm Hydra Skeleton HIF Driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");