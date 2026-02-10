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
#include <hydra/queue_pair.h>
#include <hydra/service.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "queue_pair.tmh"
#endif

static bool match_conid(struct os_list_node *node, void *arg)
{
	struct hydra_q_pair *q_pair = (struct hydra_q_pair *)node;
	uint16_t            conid = *(uint16_t *)arg;

	return q_pair->to_host->conid == conid;
}

static void hydra_q_pair_free(void *arg)
{
	struct hydra_q_pair *q_pair = arg;

	hydra_service_unref(q_pair->to_host->service);
	hydra_q_unref(q_pair->from_host);
	hydra_q_unref(q_pair->to_host);
	hydra_q_unref(q_pair->from_ptap);
	hydra_q_unref(q_pair->to_ptap);

	os_refcount_destroy(&q_pair->refs);
	os_free(q_pair);
}

/**
 * Create a queue pair.
 *
 * This allocates and iniatializes a queue pair for a given service,
 * and CONID.
 *
 * The queue has an initial reference count of 1 and should be
 * dereferenced (by calling hydra_q_pair_unref()) when no longer
 * required.
 *
 * @param service The service this queue pair is for.
 * @param conid   The CONID.
 *
 * @return A pointer to the new queue pair; or NULL if insufficient
 * memory is available.
 */
struct hydra_q_pair *hydra_q_pair_create(struct hydra_service *service, uint16_t conid)
{
	struct hydra_q_pair *q_pair;

	q_pair = os_alloc(sizeof(*q_pair));
	if (q_pair == NULL)
		goto err;

	os_refcount_init(&q_pair->refs, hydra_q_pair_free, q_pair);

	q_pair->service = service;

	q_pair->from_host = hydra_q_create(q_pair, conid, HYDRA_Q_FROM_HOST);
	if (q_pair->from_host == NULL)
		goto err;
	q_pair->to_host = hydra_q_create(q_pair, conid, HYDRA_Q_TO_HOST);
	if (q_pair->to_host == NULL)
		goto err;
	q_pair->from_ptap = hydra_q_create(q_pair, conid, HYDRA_Q_TO_HOST);
	if (q_pair->from_ptap == NULL)
		goto err;
	q_pair->to_ptap = hydra_q_create(q_pair, conid, HYDRA_Q_FROM_HOST);
	if (q_pair->to_ptap == NULL)
		goto err;

	/*
	 * Reference the service as some of the q_pair state (the ptap
	 * state in each of the queues) is protected by service->mutex.
	 */
	hydra_service_ref(service);

	return q_pair;

err:
	hydra_q_pair_unref(q_pair);
	return NULL;
}

/**
 * Increase a queue pair's reference count.
 *
 * @param q_pair The queue pair.
 */
void hydra_q_pair_ref(struct hydra_q_pair *q_pair)
{
	os_refcount_get(&q_pair->refs);
}

/**
 * Decrease a queue pair's reference count.
 *
 * If the queue's reference count reaches zero the reference count of
 * the to-host and from-host queues will de decreased and the memory
 * will be freed.
 *
 * This function does nothing if \e q_pair is NULL.
 *
 * @param q_pair The queue pair.
 */
void hydra_q_pair_unref(struct hydra_q_pair *q_pair)
{
	if (q_pair)
		os_refcount_put(&q_pair->refs);
}

/**
 * Find a queue pair in a list with a specific CONID.
 *
 * @note The lock protecting access to the list must be held.
 *
 * @return The pointer to the matching queue pair; or NULL if no queue
 * pair matches.
 */
struct hydra_q_pair *hydra_q_pair_find_by_conid(struct os_list *list, uint16_t conid)
{
	struct os_list_node *node;

	node = os_list_find(list, match_conid, &conid);
	if (node)
		return (struct hydra_q_pair *)node;
	return NULL;
}
