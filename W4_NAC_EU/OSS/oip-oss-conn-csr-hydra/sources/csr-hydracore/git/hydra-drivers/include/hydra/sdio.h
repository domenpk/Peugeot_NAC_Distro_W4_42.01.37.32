/*
 * Hydra drivers -- SDIO host interface.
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
#ifndef HYDRA_SDIO_H
#define HYDRA_SDIO_H

#include <oska/types.h>
#include <oska/list.h>
#include <oska/refcount.h>
#include <oska/timer.h>
#include <csr_sdio.h>
#include <sdioemb/sdio.h>

#include <hydra/hif.h>
#include <hydra/sdio_hsp.h>
#include <hydra/sdio_bta.h>
#include <hydra/wakelock.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Maximum number of times to retry a request.
 *
 * Requests that exceed this retry limit will be completed with an
 * -EIO status.
 */
#define HYDRA_SDIO_MAX_REQUEST_RETRIES 3

#define HYDRA_SDIO_NUM_FUNCTIONS 8

/*
 * Per-subsystem registers.
 */
#define FROM_HOST_SCRATCH(n) (0x10 + (n))
#define TO_HOST_SCRATCH(n) (0x20 + (n))

/*
 * Generic function CMD53 address bits.
 */
#define AUTO_REWIND (1 << 15)
#define MMU_HANDLE_MASK 0xff

#define HYDRA_MAX max
#define HYDRA_MIN min

/*
 * SDIO bus frequency limits
 */
#define HYDRA_SDIO_CLOCK_SAFE_MAX_HZ    (25000000)  /* Before Curator config */
#define HYDRA_SDIO_CLOCK_NORMAL_MAX_HZ  (100000000) /* v3 */

struct hydra_sdio_card;
struct hydra_sdio_func;

struct hydra_sdio_io_request {
	struct os_list_node    node;
	enum hydra_q_dir       direction;
	struct hydra_sdio_func *func;
	uint32_t               address;
	uint32_t               length;
	struct hydra_mbuf      *mbuf;
	int                    retries;

	/**
	 * Execute an I/O request.
	 *
	 * The SDIO function driver should perform the request I/O
	 * operation (e.g., packet read or write).
	 *
	 * @param card The SDIO card.
	 * @param req  The I/O request.
	 */
	int (*execute)(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req);
};

struct hydra_sdio_q {
	struct os_list_node    node;
	/**
	 * Requests that are waiting from an mbuf to be queued.  These
	 * requests will always be to-host.
	 */
	struct os_list         pending_reqs;

	struct hydra_sdio_func *func;
	struct hydra_q         *q;
};

struct hydra_sdio_func {
	CsrSdioFunction        *function;
	bool                   is_curator;
	os_refcount_t          refs;

	int                    (*setup)(struct hydra_sdio_func *func, struct hydra_service *service,
					const uint8_t *hif_info, size_t hif_info_len);
	void                   (*shutdown)(struct hydra_sdio_func *func, struct hydra_service *service);
	int                    (*map_q)(struct hydra_sdio_func *func, struct hydra_q *q);
	void                   (*unmap_q)(struct hydra_sdio_func *func, struct hydra_q *q);

	int                    (*interrupt_handler)(struct hydra_sdio_card *card, struct hydra_sdio_func *func);
	void                   (*awake_handler)(struct hydra_sdio_card *card, struct hydra_sdio_func *func);

	struct hydra_sdio_card *card;
	int                    users;
	struct os_list         hard_qs;
	int                    num_qs;

	uint8_t                *scratch_buf;

	union {
		struct {
			uint8_t                            version;
			uint8_t                            status_handle;
			uint8_t                            control_handle;
			uint8_t                            command_handle;
			uint8_t                            control_seq_num;
			uint32_t                           buffer_offset[256];

			struct hydra_sdio_hsp_status_entry *status_entries;
			uint8_t                            status_head;
			int                                non_acked_status_entries;
		} hsp;
		struct {
			uint8_t *header;
			bool    ack_reads;
		} bta;
	};

	/* Functions can optionally install a handler to be run in the context of the IO thread once
	 * the chip is awake.
	 * The data and param parameters are opaque to the Hydra drivers.
	 * run_handler returns zero on success.
	 */
	int           (*run_handler)(struct hydra_sdio_card *card, struct hydra_sdio_func *func);
	void          *run_data;
	unsigned long run_param;

	bool          allow_sleep;
};

#if HYDRA_SDIO_HSP_STATUS_BUF_SIZE > HYDRA_SDIO_BTA_MIN_READ
#  define HYDRA_SDIO_SCRATCH_BUF_SIZE HYDRA_SDIO_HSP_STATUS_BUF_SIZE
#else
#  define HYDRA_SDIO_SCRATCH_BUF_SIZE HYDRA_SDIO_BTA_MIN_READ
#endif

/* event bits */
#define HYDRA_SDIO_EVENT_TX              (1 << 0)
#define HYDRA_SDIO_EVENT_INT(f)          (1 << (f))
#define HYDRA_SDIO_EVENT_INT_MASK        0xfe
#define HYDRA_SDIO_EVENT_RUN_MASK        0xfe0000
#define HYDRA_SDIO_EVENT_CUR_INT         (1 << 1)   /* Curator fn interrupt */
#define HYDRA_SDIO_EVENT_REQUEST_TIMEOUT (1 << 8)

#define HYDRA_SDIO_EVENT_SLEEP_CTRL      (1 << 10)  /* Vote to allow deep sleep */
#define HYDRA_SDIO_EVENT_WAKE_CTRL       (1 << 11)  /* Vote to prevent deep sleep */
#define HYDRA_SDIO_EVENT_EXIT            (1 << 12)  /* Request thread exit */
#define HYDRA_SDIO_EVENT_WAKEUP_TIMEOUT  (1 << 13)  /* Deep sleep wakeup timeout */

#define HYDRA_SDIO_IDLE_TIMEOUT_MS   50     /* Deep sleep idle timeout */
#define HYDRA_SDIO_WAKEUP_TIMEOUT_MS 250    /* Time to allow for chip to wake */

enum hydra_sdio_sleep_state {
	HYDRA_SDIO_AWAKE = 0,
	HYDRA_SDIO_WAKING = 1,
	HYDRA_SDIO_SLEEP = 2
};

struct hydra_sdio_card {
	struct os_list_node          node;
	os_refcount_t                refs;

	void                         *parent; /* Parent OS device for all functions. */
	struct hydra_hif             *hif;
	bool                         hif_added;

	struct hydra_sdio_func       *func[HYDRA_SDIO_NUM_FUNCTIONS];
	int                          num_funcs;
	struct hydra_sdio_func       *curator;

	os_thread_t                  io_thread;
	os_thread_t                  reset_thread;
	struct os_list               io_requests;
	os_event32_t                 event;
	struct hydra_sdio_io_request *in_progress_request;
	os_timer_t request_timer;

	struct {
		uint8_t                               *control_buf;
		struct hydra_sdio_hsp_control_command *control_cmd;
		struct hydra_wakelock                 wl;
	} hsp;

	enum hydra_sdio_sleep_state sleep_state;
	bool                        sleep_enabled; /* deep sleep is enabled */
	bool                        sleep_allowed; /* HIF function drivers may clear this to keep chip awake */
	uint8_t                     sdio_active;
	struct hydra_wakelock       io_thread_wl;
	os_timer_t                  wakeup_timer;
	int                         wakeup_retries;
	bool                        resetting;
	os_mutex_t                  state_lock;
	os_event32_t                test_resume_event;
	unsigned long               sleep_timeout;
	os_mutex_t                  io_lock;
	bool                        io_locked;
};

struct hydra_sdio_func *hydra_sdio_func_create(CsrSdioFunction *function);
void hydra_sdio_func_destroy(struct hydra_sdio_func *func);
int hydra_sdio_func_map_q(struct hydra_sdio_func *func, struct hydra_q *q);
void hydra_sdio_func_unmap_q(struct hydra_sdio_func *func, struct hydra_q *q);

void hydra_sdio_func_active(struct hydra_sdio_func *func);
void hydra_sdio_func_idle(struct hydra_sdio_func *func);
void hydra_sdio_func_run(struct hydra_sdio_func *func);

int hydra_sdio_card_add_func(struct hydra_sdio_func *func);
void hydra_sdio_card_del_func(struct hydra_sdio_func *func);
void hydra_sdio_card_del_func_on_wd_reset(struct hydra_sdio_func *func);
void hydra_sdio_card_deep_sleep_timeout(struct hydra_sdio_func *func, uint32_t timeout);

void hydra_sdio_func_ref(struct hydra_sdio_func *func);
void hydra_sdio_func_unref(struct hydra_sdio_func *func);

int hydra_sdio_card_start_io_thread(struct hydra_sdio_card *card);
void hydra_sdio_card_stop_io_thread(struct hydra_sdio_card *card);
void hydra_sdio_card_request_timeout(void *arg);
void hydra_sdio_card_wakeup_timeout(void *arg);

int hydra_sdio_driver_setup(void);
void hydra_sdio_driver_shutdown(void);

void hydra_sdio_request_enqueue(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req);
struct hydra_sdio_io_request *hydra_sdio_request_dequeue(struct hydra_sdio_card *card);
void hydra_sdio_request_complete(struct hydra_sdio_card       *card,
				 struct hydra_sdio_io_request *req,
				 enum hydra_mbuf_status       status);
void hydra_sdio_request_requeue(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req);
bool hydra_sdio_request_pending(struct hydra_sdio_card *card);
bool hydra_sdio_request_cancel(struct hydra_sdio_card *card, struct hydra_q *q,
			       struct hydra_mbuf *mbuf,
			       enum hydra_mbuf_status status);

int hydra_sdio_hsp_driver_setup(void);
void hydra_sdio_hsp_driver_shutdown(void);

int hydra_sdio_hsp_control_command_std(struct hydra_sdio_card *card, struct hydra_sdio_func *func,
				       uint8_t type, uint16_t data);
int hydra_sdio_hsp_control_command_ext(struct hydra_sdio_card *card, struct hydra_sdio_func *func,
				       uint8_t type, uint16_t data0, uint32_t data1);
int hydra_sdio_hsp_read_request(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req);
int hydra_sdio_hsp_write_request(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req);

int hydra_sdio_bta_driver_setup(void);
void hydra_sdio_bta_driver_shutdown(void);

void hydra_sdio_hsp_inserted_wrapper(CsrSdioFunction *function);
void hydra_sdio_hsp_removed_wrapper(CsrSdioFunction *function);
void setup_extra_driver_data(void *device, void **extra_drv_data);

int hydra_write_chip_sleep_state(struct hydra_sdio_card *card, enum hydra_sdio_sleep_state state);
int hydra_sdio_card_wake(struct hydra_sdio_card *card);
void hydra_sdio_card_idle(struct hydra_sdio_card *card);
void hydra_sdio_card_active(struct hydra_sdio_card *card);
void hydra_sdio_set_bus_freq(struct hydra_sdio_card *card, unsigned long set_freq);
int hydra_sdio_hsp_suspend_card(struct hydra_sdio_card *card);
int hydra_sdio_hsp_resume_card(struct hydra_sdio_card *card);
#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* #ifndef HYDRA_SDIO_H */
