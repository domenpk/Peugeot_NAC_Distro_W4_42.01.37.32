/*
 * Hydra driver -- SDIO HIF driver (SDIO functions).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
#include <oska/mutex.h>

#include <hydra/sdio.h>
#include <hydra/service.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "func.tmh"
#endif

#ifdef HYDRA_TRACE_RUN
# define hydra_run_trace  os_trace_dbg
#else
# define hydra_run_trace(...)
#endif


static void hydra_sdio_func_free(void *arg)
{
	struct hydra_sdio_func *func = arg;

	if (func) {
		os_trace_dbg("hydra_sdio: F%d: func free", func->function ? func->function->sdioId.sdioFunction : -1);
		os_free(func->scratch_buf);
		os_free(func);
	}
}

void hydra_sdio_func_ref(struct hydra_sdio_func *func)
{
	if (func)
		os_refcount_get(&func->refs);
}

void hydra_sdio_func_unref(struct hydra_sdio_func *func)
{
	if (func)
		os_refcount_put(&func->refs);
}

/**
 * Function wants chip to wake and remain awake.
 *
 * Wake is asynchronous
 *
 * @param function The SDIO function.
 *
 */
void hydra_sdio_func_active(struct hydra_sdio_func *func)
{
	if (func) {
		os_trace_dbg("hydra_sdio: F%d: stay awake", func->function->sdioId.sdioFunction);
		if (func->allow_sleep) {
			os_event32_raise(&func->card->event, HYDRA_SDIO_EVENT_WAKE_CTRL);
			func->allow_sleep = false;
		}
	}
}

/**
 * Function allows chip to return to deep sleep
 *
 * @param function The SDIO function.
 *
 */
void hydra_sdio_func_idle(struct hydra_sdio_func *func)
{
	if (func) {
		if (!func->allow_sleep) {
			os_trace_dbg("hydra_sdio: F%d: may sleep", func->function->sdioId.sdioFunction);
			os_event32_raise(&func->card->event, HYDRA_SDIO_EVENT_SLEEP_CTRL);
			func->allow_sleep = true;
		}
	}
}

/**
 * Function has from-host data to send, wants its run_handler() called
 *
 * @param function The SDIO function.
 *
 */
void hydra_sdio_func_run(struct hydra_sdio_func *func)
{
	if (func) {
		hydra_run_trace("sdio: F%d: run", func->function->sdioId.sdioFunction);
		os_event32_raise(&func->card->event, (1 << (func->function->sdioId.sdioFunction + 16)));

	}
}

/**
 * Allocate and initialize a Hydra SDIO function object.
 *
 * @param function The SDIO function.
 *
 * @return The allocated function; or NULL if insufficient memory is
 * available.
 */
struct hydra_sdio_func *hydra_sdio_func_create(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func;

	func = os_alloc(sizeof(*func));
	if (func == NULL)
		goto err;

	func->function = function;
	func->allow_sleep = true;

	os_refcount_init(&func->refs, hydra_sdio_func_free, func);
	os_list_init(&func->hard_qs);

	func->scratch_buf = os_alloc(HYDRA_SDIO_SCRATCH_BUF_SIZE);
	if (func->scratch_buf == NULL) {
		os_trace_err("hydra_sdio: F%d: no memory for scratch buffer",
			     func->function->sdioId.sdioFunction);
		goto err;
	}

	return func;

err:
	hydra_sdio_func_destroy(func);
	return NULL;
}

/**
 * Destroy a Hydra SDIO function object. It will be freed when
 * the refcount reaches zero.
 *
 * @param func The function to free.
 */
void hydra_sdio_func_destroy(struct hydra_sdio_func *func)
{
	/* Ensure a function isn't destroyed while preventing deep sleep */
	hydra_sdio_func_idle(func);
	hydra_sdio_func_unref(func);
}

/**
 * Map a queue to an SDIO function.
 *
 * This creates and adds a hard queue to the function.  The caller
 * will still need to initialize the q's enqueue() and cancel()
 * callbacks.
 *
 * If this is the first queue to be mapped to this function, SDIO
 * interrupts are enabled.
 *
 * @param func The SDIO function.
 * @param func The queue to map.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_sdio_func_map_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	struct hydra_sdio_q *hard_q;

	hard_q = os_alloc(sizeof(*hard_q));
	if (hard_q == NULL)
		return -ENOMEM;

	os_list_init(&hard_q->pending_reqs);

	hard_q->q    = q;
	hard_q->func = func;

	os_list_add_tail(&func->hard_qs, &hard_q->node);

	if (++func->num_qs == 1)
		CsrSdioInterruptEnable(func->function);

	q->hif_data = hard_q;
	return 0;
}


/**
 * Unmap a queue from an SDIO function.
 *
 * This delete and destroys the hard queue previously created and
 * added by hydra_sdio_func_unmap_q().
 *
 * SDIO interrupts are disabled if this is the last queue to be
 * unmapped from this function.
 *
 * @param func The SDIO function.
 * @param q    The queue to unmap.
 */
void hydra_sdio_func_unmap_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	struct hydra_sdio_q          *hard_q = q->hif_data;
	struct hydra_sdio_io_request *req;
	int                          discarded = 0;

	if (--func->num_qs == 0)
		CsrSdioInterruptDisable(func->function);

	/*
	 * Discard any pending I/O requests.
	 */
	while (!os_list_empty(&hard_q->pending_reqs)) {
		req = (struct hydra_sdio_io_request *)os_list_head(&hard_q->pending_reqs);
		os_list_del(&req->node);
		os_free(req);
		discarded++;
	}
	if (discarded > 0)
		os_trace_err("sdio: F%d: discarded %d pending requests on %d/%04x %s",
			     func->function->sdioId.sdioFunction, discarded,
			     q->service->sid, q->conid, hydra_q_dir_string(q));

	os_list_del(&hard_q->node);
	os_free(hard_q);

	q->hif_data = NULL;
}
