/*
 * Hydra driver -- queues (bidirectional logical pipes).
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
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
#ifndef HYDRA_QUEUE_PAIR_H
#define HYDRA_QUEUE_PAIR_H

#include <oska/all.h>
#include <oska/list.h>
#include <oska/refcount.h>

#include <hydra/queue.h>

/**
 * @defgroup q_pair Queue Pair
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_ptap_q_pair;
struct hydra_service;

/**
 * A queue pair.
 *
 * A queue pair is a bidirectional, logical pipe between a service
 * driver (or the chip manager) and the service (or curator) on the
 * chip.  It consists of two unidirectional queues for the from-host
 * and to-host directions.
 *
 * Queues pairs are reference counted.
 */
struct hydra_q_pair {
	struct os_list_node  node;
	os_refcount_t        refs;       /**< Reference count. */

	struct hydra_service *service;   /**< Service this queue pair belongs to. */

	struct hydra_q       *from_host; /**< From-host (Tx) queue. */
	struct hydra_q       *to_host;   /**< To-host (Rx) queue. */
	struct hydra_q       *from_ptap; /**< From-ptap (Tx) queue. */
	struct hydra_q       *to_ptap;   /**< To-ptap (Rx) queue. */

	bool                 used;       /**< Is this queue pair used by a service driver? */
	bool                 mapped;     /**< Is this queue pair mapped? */

	struct os_list_node  ptap_node;

	/**
	 * The state of this queue's attachment to a packet tap (i.e.,
	 * UNATTACHED, SNIFFED or CONTROLLED).
	 *
	 * This state is protected by both q_pair->service->mutex \e and
	 * q_pair->service->hif->lock so the state can be safely read by
	 * holding either of these locks.
	 */
	enum hydra_ptap_q_state ptap_state;
	struct hydra_ptap       *ptap;
	struct hydra_hif        *ptap_hif; /**< HIF at the time the queue pair is attached. */
	size_t                  ptap_mbuf_size;
};

struct hydra_q_pair *hydra_q_pair_create(struct hydra_service *service, uint16_t conid);

void hydra_q_pair_ref(struct hydra_q_pair *q_pair);
void hydra_q_pair_unref(struct hydra_q_pair *q_pair);

struct hydra_q_pair *hydra_q_pair_find_by_conid(struct os_list *list, uint16_t conid);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_QUEUE_PAIR_H */
