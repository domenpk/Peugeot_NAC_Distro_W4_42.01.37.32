/*
 * Hydra driver -- mbuf completion.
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
#include <hydra/complete.h>
#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/service_driver.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "complete.tmh"
#endif

static void complete_thread(void *arg);

/**
 * Start the completion thread.
 *
 * @param complete The completion thread to start.
 *
 * @return 0 on success; -ve error code if the thread could not be
 * started.
 */
int hydra_complete_start(struct hydra_complete *complete, struct hydra_hif *hif)
{
	int ret;

	complete->hif = hif;

	os_list_init(&complete->complete_q);
	os_event_init(&complete->event);

	ret = os_thread_create(&complete->thread, "hydra/complete", complete_thread, complete);
	if (ret < 0)
		goto err;
	return 0;

err:
	os_event_destroy(&complete->event);
	return ret;
}

/**
 * Stop the completion thread.
 *
 * @param complete The completion thread to stop.
 */
void hydra_complete_stop(struct hydra_complete *complete)
{
	os_thread_stop(&complete->thread, &complete->event);
	os_event_destroy(&complete->event);
}

/**
 * Complete an mbuf.
 *
 * HIF drivers call this when an mbuf has been completed.
 *
 * @note complete->hif->lock must be held.
 */
void hydra_complete_enqueue(struct hydra_complete *complete, struct hydra_mbuf *mbuf)
{
	os_list_add_tail(&complete->complete_q, &mbuf->node);
	os_event_raise(&complete->event, 1);
}

/**
 * Call the complete callbacks of all the mbufs in a list.
 *
 * This complete callback is called without any locks held as it may
 * reenter the chip driver.
 *
 * @param complete    The completion thread.
 * @param to_complete The list of mbufs to complete immediately.
 */
static void hydra_complete_all(struct hydra_complete *complete, struct os_list *to_complete)
{
	os_int_status_t istate;

	os_spinlock_lock_intsave(&complete->hif->lock, &istate);

	for (;; ) {
		struct hydra_mbuf *mbuf = NULL;
		struct hydra_q    *q = NULL;

		if (!os_list_empty(to_complete)) {
			mbuf = (struct hydra_mbuf *)os_list_head(to_complete);
			os_list_del(&mbuf->node);
			q = mbuf->q;
		}
		if (mbuf == NULL)
			break;

		if (q->direction == HYDRA_Q_TO_HOST && q->q_pair->ptap_state == HYDRA_PTAP_Q_SNIFFED)
			hydra_ptap_copy_and_send(q->q_pair->ptap, q, mbuf);

		/* Drop the lock while calling the complete callback. */
		os_spinlock_unlock_intrestore(&complete->hif->lock, &istate);

		if (mbuf->status == HYDRA_MBUF_STATUS_REQUEUE)
			hydra_service_enqueue(q->service, q->q_pair, q->direction, mbuf);
		else
			mbuf->complete(mbuf);

		os_spinlock_lock_intsave(&complete->hif->lock, &istate);

		hydra_q_completed_one_mbuf(q);
	}

	os_spinlock_unlock_intrestore(&complete->hif->lock, &istate);
}

static void complete_thread(void *arg)
{
	struct hydra_complete *complete = arg;

	for (;; ) {
		os_event_wait_interruptible(&complete->event);
		if (os_thread_should_stop(&complete->thread))
			break;
		hydra_complete_all(complete, &complete->complete_q);
	}
}
