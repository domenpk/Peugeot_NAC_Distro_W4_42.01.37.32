/*
 * Hydra driver -- Software loopback HIF driver.
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
 *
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
#include <hydra/service.h>

#include <hydra/loopback_hif.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "loopback_hif.tmh"
#endif

#define LOOPBACK_HIF_NUM_SUB_DEVICES 4
#define LOOPBACK_HIF_NUM_CHANNELS   (16 + 1)

/*
 * Each sub-device has a number of channels.  Channel 0 if reserved
 * for future use for curator emulation.  The rest of the channels are
 * paired (odd, even) and are connected together (i.e., data queued on
 * channel 2N is received on channel 2N+1 and vice-versa).
 */
struct loopback_hif_channel {
	struct hydra_q              *from_host;
	struct hydra_q              *to_host;
	struct loopback_hif_channel *peer;
};

/*
 * Each Loopback HIF has a number of sub-devices (analogous to SDIO
 * functions or USB devices).  Each sub-device may be used by multiple
 * services.
 *
 * Since there isn't any hardware to setup or shutdown when a
 * sub-device is first setup or the last service is shutdown a trace
 * message is printed instead.
 */
struct loopback_hif_sub_device {
	uint16_t                    id;
	unsigned                    users;
	struct loopback_hif_channel channel[LOOPBACK_HIF_NUM_CHANNELS];
};

struct loopback_hif {
	struct hydra_hif               *hif;
	struct loopback_hif_sub_device sub_dev[LOOPBACK_HIF_NUM_SUB_DEVICES];
};

/*
 * Format of the host interface information required to map a service
 * to a loopback HIF.
 *
 * Offset  Len  Description
 * 0       2    Sub-device index.
 */
struct loopback_hif_info {
	uint16_t sub_device_index;
};
#define LOOPBACK_HIF_INFO_LEN (sizeof(struct loopback_hif_info))

static bool loopback_hif_enqueue(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf)
{
	struct loopback_hif_channel *channel = q->hif_data;
	struct hydra_mbuf           *dst, *src;
	size_t                      to_copy;

	/* Check there is a peer channel to loop the data to/from. */
	if (channel->peer == NULL)
		return false;
	if (channel->peer->to_host == NULL || channel->peer->from_host == NULL)
		return false;

	if (q->direction == HYDRA_Q_FROM_HOST) {
		src = mbuf;
		dst = hydra_hif_dequeue(hif, channel->peer->to_host);
	} else {
		src = hydra_hif_dequeue(hif, channel->peer->from_host);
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

static bool loopback_hif_cancel(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf,
				enum hydra_mbuf_status status)
{
	/* No hardware queues. */
	return false;
}

static int loopback_hif_setup(struct hydra_hif *hif, struct hydra_service *service,
			      const uint8_t *hif_info, size_t hif_info_len)
{
	struct loopback_hif            *shif = hif->drv_data;
	uint16_t                       index;
	struct loopback_hif_sub_device *sub_dev;

	os_trace_dbg("hif%d: setup service %d", hif->id, service->sid);

	if (service->class == HYDRA_SERVICE_CLASS_CURATOR)
		index = 0;
	else {
		if (hif_info_len != LOOPBACK_HIF_INFO_LEN) {
			os_trace_err("hif%d: hif_info_len %d != %d", hif->id,
				     (int)hif_info_len, (int)LOOPBACK_HIF_INFO_LEN);
			return -EINVAL;
		}
		index = *(uint16_t *)hif_info;
		if (index >= LOOPBACK_HIF_NUM_SUB_DEVICES) {
			os_trace_err("hif%d: no such sub-device %d", hif->id, index);
			return -EINVAL;
		}
	}

	sub_dev = &shif->sub_dev[index];

	if (sub_dev->users == 0)
		os_trace_dbg("hif%d: sub-device %d setup", hif->id, sub_dev->id);
	shif->sub_dev[index].users++;

	service->hif_data = sub_dev;

	return 0;
}

static void loopback_hif_shutdown(struct hydra_hif *hif, struct hydra_service *service)
{
	struct loopback_hif_sub_device *sub_dev = service->hif_data;

	os_trace_dbg("hif%d: shutdown service %d", hif->id, service->sid);

	sub_dev->users--;
	if (sub_dev->users == 0)
		os_trace_dbg("hif%d: sub-device %d shutdown", hif->id, sub_dev->id);
}

static int loopback_hif_map_q(struct hydra_hif *hif, struct hydra_q *q)
{
	struct loopback_hif_sub_device *sub_dev = q->service->hif_data;

	os_trace_dbg("hif%d: map %s queue %d/%04x", hif->id,
		     hydra_q_dir_string(q), q->service->sid, q->conid);

	if (q->conid >= LOOPBACK_HIF_NUM_CHANNELS) {
		os_trace_err("hif%d: sub-device %d channel %d out of range", hif->id,
			     sub_dev->id, q->conid);
		return -EINVAL;
	}

	if (q->direction == HYDRA_Q_FROM_HOST)
		sub_dev->channel[q->conid].from_host = q;
	else
		sub_dev->channel[q->conid].to_host = q;

	q->enqueue = loopback_hif_enqueue;
	q->cancel  = loopback_hif_cancel;
	q->hif_data = &sub_dev->channel[q->conid];

	return 0;
}

static void loopback_hif_unmap_q(struct hydra_hif *hif, struct hydra_q *q)
{
	struct loopback_hif_sub_device *sub_dev = q->service->hif_data;

	os_trace_dbg("hif%d: unmap %s queue %d/%04x", hif->id,
		     hydra_q_dir_string(q), q->service->sid, q->conid);

	if (q->direction == HYDRA_Q_FROM_HOST)
		sub_dev->channel[q->conid].from_host = NULL;
	else
		sub_dev->channel[q->conid].to_host = NULL;
	q->cancel  = NULL;
	q->enqueue = NULL;
	q->hif_data = NULL;
}

int loopback_hif_probe(struct loopback_dev *dev)
{
	struct loopback_hif *shif = NULL;
	struct hydra_hif    *hif = NULL;
	uint16_t            s, c;
	int                 ret = -ENOMEM;

	shif = os_alloc(sizeof(*shif));
	if (shif == NULL)
		return ret;

	for (s = 0; s < LOOPBACK_HIF_NUM_SUB_DEVICES; s++) {
		shif->sub_dev[s].id = s;
		for (c = 1; c < LOOPBACK_HIF_NUM_CHANNELS; c += 2) {
			shif->sub_dev[s].channel[c].peer = &shif->sub_dev[s].channel[c + 1];
			shif->sub_dev[s].channel[c + 1].peer = &shif->sub_dev[s].channel[c];
		}
	}

	hif = hydra_hif_create(HYDRA_HIF_TYPE_LOOPBACK);
	if (hif == NULL)
		goto err1;

	shif->hif = hif;

	hif->setup         = loopback_hif_setup;
	hif->shutdown      = loopback_hif_shutdown;
	hif->map_q         = loopback_hif_map_q;
	hif->unmap_q       = loopback_hif_unmap_q;
	hif->create_child  = hydra_hif_create_child;
	hif->destroy_child = hydra_hif_destroy_child;
	hif->drv_data      = shif;

	ret = hydra_hif_add(hif);
	if (ret < 0)
		goto err;

	dev->drv_data = shif;
	return 0;

err:
	hydra_hif_unref(hif);
err1:
	os_free(shif);
	return ret;
}

void loopback_hif_remove(struct loopback_dev *dev)
{
	struct loopback_hif *shif = dev->drv_data;

	hydra_hif_del(shif->hif);
	hydra_hif_unref(shif->hif);

	os_free(shif);
	dev->drv_data = NULL;
}
