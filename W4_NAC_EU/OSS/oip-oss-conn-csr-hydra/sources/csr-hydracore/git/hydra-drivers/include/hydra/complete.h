/*
 * Hydra driver -- mbuf completion handling.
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
#ifndef HYDRA_COMPLETE_H
#define HYDRA_COMPLETE_H

#include <oska/all.h>
#include <oska/list.h>

#include <hydra/mbuf.h>
#include <hydra/queue.h>

/**
 * @defgroup complete Completion Threads
 *
 * The \e complete sub-module manages completion threads (see struct
 * hydra_complete).
 *
 * Currently, only one completion thread is started per host
 * interface.
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * An mbuf completion thread.
 *
 * This is a thread which calls mbuf->complete callbacks.  The
 * callbacks are called without any locks held in a thread context.
 *
 * Completed mbufs are placed onto a queue for the complete thread to
 * process by calling hydra_complete_enqueue().
 */
struct hydra_complete {
	struct hydra_hif *hif;
	os_thread_t      thread;
	struct os_list   complete_q;
	os_event_t       event;
};

int hydra_complete_start(struct hydra_complete *complete, struct hydra_hif *hif);
void hydra_complete_stop(struct hydra_complete *complete);

void hydra_complete_enqueue(struct hydra_complete *complete, struct hydra_mbuf *mbuf);

void hydra_complete_flush(struct hydra_complete *complete, struct hydra_q *q);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_COMPLETE_H */
