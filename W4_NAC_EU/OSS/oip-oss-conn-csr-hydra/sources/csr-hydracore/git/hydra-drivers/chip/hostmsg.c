/*
 * Hydra driver -- Hostmsg layer.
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
#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/hostmsg.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "hostmsg.tmh"
#endif

struct hydra_hostmsg hostmsg;

static void hydra_hostmsg_to_host_complete(struct hydra_mbuf *mbuf);

static void hydra_hostmsg_requeue_to_host_mbuf(struct hydra_mbuf *mbuf)
{
	struct hydra_isp_network *isp_network = mbuf->priv;

	hydra_mbuf_reuse(mbuf, isp_network->hostmsg.to_host_seg_size);

	mbuf->complete = hydra_hostmsg_to_host_complete;

	hydra_service_enqueue(isp_network->service_manager->curator,
			      isp_network->q_pair, HYDRA_Q_TO_HOST,
			      mbuf);
}

static void hydra_hostmsg_to_host_complete(struct hydra_mbuf *mbuf)
{
	struct hydra_isp_network *isp_network = mbuf->priv;

	/* Don't requeue cancelled mbufs */
	if (mbuf->status == HYDRA_MBUF_STATUS_CANCELED) {
		hydra_mbuf_free(mbuf);
		return;
	}

	/* If the mbuf failed, reuse it immediately. Otherwise, forward it */
	if (mbuf->status == HYDRA_MBUF_STATUS_OK) {
		/* remove hostmsh header and forward it to ISP layer */
		hydra_mbuf_pull(mbuf, HYDRA_HOSTMSG_HEADER_LEN);
		hydra_isp_msg_received(isp_network, mbuf);
	}
	hydra_hostmsg_requeue_to_host_mbuf(mbuf);
}

static int hydra_hostmsg_to_host_mbufs_setup(struct hydra_isp_network *isp_network,
					     uint16_t to_host_count, size_t to_host_size)
{
	struct os_list    to_host;
	struct hydra_mbuf *mbuf;
	int               i;
	int               ret;

	os_list_init(&to_host);

	/* Allocate all the requested to-host mbufs and store then in a
	 * temporary list. */
	for (i = 0; i < to_host_count; i++) {
		mbuf = hydra_mbuf_alloc(to_host_size);
		if (mbuf == NULL) {
			ret = -ENOMEM;
			goto err;
		}
		os_list_add_tail(&to_host, &mbuf->node);
	}

	/* Now enqueue the to-host mbufs. */
	while (!os_list_empty(&to_host)) {
		mbuf = (struct hydra_mbuf *)os_list_head(&to_host);
		os_list_del(&mbuf->node);
		mbuf->complete = hydra_hostmsg_to_host_complete;
		mbuf->priv     = isp_network;
		hydra_service_enqueue(isp_network->service_manager->curator,
				      isp_network->q_pair, HYDRA_Q_TO_HOST,
				      mbuf);
	}

	return 0;

err:
	while (!os_list_empty(&to_host)) {
		mbuf = (struct hydra_mbuf *)os_list_head(&to_host);
		os_list_del(&mbuf->node);
		hydra_mbuf_free(mbuf);
	}
	return ret;
}

int hydra_hostmsg_setup(struct hydra_isp_network *isp_network)
{
	struct hydra_hostmsg *hostmsg = &isp_network->hostmsg;
	int                  ret;

	ret = hydra_service_create_q_pair(isp_network->service_manager->curator,
					  CONID_DEFAULT, &isp_network->q_pair);
	if (ret < 0) {
		os_trace_err("hostmsg: create queue pair failed: %d", ret);
		return ret;
	}

	/*
	 * We can consider negotiating the segment size in from-host direction as
	 * part of the setting up the hostmsg link. For now, hardcode it.
	 */
	hostmsg->to_host_seg_size = HYDRA_HOSTMSG_TO_HOST_MBUF_SEG_SIZE;
	hostmsg->from_host_seg_size = HYDRA_HOSTMSG_FROM_HOST_MBUF_SEG_SIZE;

	/* enqueue 8 to_host mbufs */
	ret = hydra_hostmsg_to_host_mbufs_setup(isp_network,
						HYDRA_HOSTMSG_TO_HOST_MBUF_COUNT,
						hostmsg->to_host_seg_size);
	if (ret < 0) {
		os_trace_err("hostmsg: enable to allocate to-host mbufs: %d", ret);
		goto err;
	}
	return 0;

err:
	hydra_service_destroy_q_pair(isp_network->service_manager->curator, isp_network->q_pair);
	return ret;
}

int hydra_hostmsg_shutdown(struct hydra_isp_network *isp_network)
{
	hydra_service_destroy_q_pair(isp_network->service_manager->curator, isp_network->q_pair);
	return 0;
}

void hydra_hostmsg_from_host_send(struct hydra_isp_network *isp_network,
				  struct hydra_mbuf        *mbuf)
{
	uint16_t hostmsg_header;

	hydra_mbuf_push(mbuf, HYDRA_HOSTMSG_HEADER_LEN);

	/* set a default completion for the mbuf to free it */
	mbuf->complete = hydra_mbuf_free;

	/* In this initial implementation we are only going to set last 2
	 * bits to one and zero the rest of the header */

	hostmsg_header = HYDRA_HOSTMSG_HEADER;

	mbuf->data[0] = (hostmsg_header >> 0) & 0xff;
	mbuf->data[1] = (hostmsg_header >> 8) & 0xff;
	if ((isp_network != NULL) && (isp_network->service_manager))
		hydra_service_enqueue(isp_network->service_manager->curator,
				      isp_network->q_pair, HYDRA_Q_FROM_HOST,
				      mbuf);
}

void hydra_hostmsg_ctrl_send(struct hydra_isp_network *isp_network,
			     struct hydra_mbuf        *mbuf)
{
	uint16_t hostmsg_header;

	hydra_mbuf_push(mbuf, HYDRA_HOSTMSG_HEADER_LEN);

	/* set a default completion for the mbuf to free it */
	mbuf->complete = hydra_mbuf_free;

	/* Special message, in this instance we use it to signal that
	 * chip initialisation has completed to the lower layer.
	 */
	hostmsg_header = HYDRA_HOSTMSG_CTRL;

	mbuf->data[0] = (hostmsg_header >> 0) & 0xff;
	mbuf->data[1] = (hostmsg_header >> 8) & 0xff;
	if ((isp_network != NULL) && (isp_network->service_manager))
		hydra_service_enqueue(isp_network->service_manager->curator,
				      isp_network->q_pair, HYDRA_Q_FROM_HOST,
				      mbuf);
}
