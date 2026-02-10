/*
 * Hydra drivers -- SDIO HIF driver (per-card I/O thread).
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
#include <hydra/sdio.h>
#include <hydra/service.h>
#include <hydra/chip_driver.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "card_io.tmh"
#endif

#include "card_event_log.h"
#define SDIO_CSR_HOST_WAKEUP 0xf0
#define HYDRA_SDIO_TRIES           3
#define HYDRA_SDIO_TRY_REPEATS     700
#define HYDRA_SDIO_TRY_TIMEOUT_MS  10
#define HYDRA_WAKEUP_RETRIES       3

#ifdef HYDRA_TRACE_DEEP_SLEEP
# define hydra_ds_trace  os_trace_err
#else
# define hydra_ds_trace(...)
#endif


static struct hydra_sdio_func *curator_func_from_card(struct hydra_sdio_card *card)
{
	return card ? card->func[1] : NULL;
}

static bool is_curator_interrupt(struct hydra_sdio_card *card, uint32_t pending)
{
	struct hydra_sdio_func *func;

	func = curator_func_from_card(card);
	if (func && (pending & (1 << func->function->sdioId.sdioFunction)))
		return true;
	return false;
}

static void ack_any_data_interrupts(struct hydra_sdio_card *card, uint16_t pending)
{
	int f;

	for (f = 1; f < HYDRA_SDIO_NUM_FUNCTIONS; f++) {
		struct hydra_sdio_func *func;

		func = card->func[f];
		if (func && (pending & (1 << func->function->sdioId.sdioFunction))) {
			card_event_log(CARD_EVENT_INT_ACK, func->function->sdioId.sdioFunction);
			CsrSdioInterruptAcknowledge(func->function);
		}
	}
}

static void ack_any_curator_interrupt(struct hydra_sdio_card *card, uint32_t pending)
{
	struct hydra_sdio_func *func;

	func = curator_func_from_card(card);
	if (is_curator_interrupt(card, pending)) {
		card_event_log(CARD_EVENT_INT_ACK, func->function->sdioId.sdioFunction);
		CsrSdioInterruptAcknowledge(func->function);
	}
}

static int handle_run_requests(struct hydra_sdio_card *card, uint16_t pending)
{
	/* Called WITHOUT hif mutex held */
	int f;
	int r = 0;

	os_mutex_lock(&card->hif->mutex);

	for (f = 1; f < HYDRA_SDIO_NUM_FUNCTIONS; f++) {
		struct hydra_sdio_func *func;

		func = card->func[f];
		if (func && func->run_handler && (pending & (1 << func->function->sdioId.sdioFunction))) {
			card_event_log(CARD_EVENT_RUN_CALL, func->function->sdioId.sdioFunction);
			hydra_ds_trace("hydra_sdio: F%d run_handler()", func->function->sdioId.sdioFunction);
			r = func->run_handler(card, func);
			if (r)
				break; /* Run handler returned a fatal error, chip needs reset */
		}
	}

	os_mutex_unlock(&card->hif->mutex);
	return r;
}

static void handle_all_interrupts(struct hydra_sdio_card *card, uint8_t pending)
{
	/* Called with hif mutex held */
	int f;
	int r = 0;

	for (f = 1; f < HYDRA_SDIO_NUM_FUNCTIONS; f++) {
		struct hydra_sdio_func *func;

		func = card->func[f];
		if (func && (pending & (1 << func->function->sdioId.sdioFunction))) {
			card_event_log(CARD_EVENT_INT_CALL, func->function->sdioId.sdioFunction);
			if ((func->interrupt_handler(card, func) == 0) && func->run_handler) {
				r = func->run_handler(card, func);
				if (r)
					break; /* Run handler returned a fatal error, chip needs reset */

			}
		}
	}
}

static int do_retrying_f0_read8(CsrSdioFunction *function, uint32_t addr, uint8_t *val)
{
	CsrResult result;
	int       tries = 0;

	do {
		result = CsrSdioF0Read8(function, addr, val);
		if (result == CSR_SDIO_RESULT_NO_DEVICE)
			return -ENODEV;
	} while ((result != CSR_RESULT_SUCCESS) && (++tries < HYDRA_SDIO_TRIES));

	return (result == CSR_RESULT_SUCCESS) ? 0 : -EIO;
}


static int retrying_f0_read8(CsrSdioFunction *function, uint32_t addr, uint8_t *val)
{
	int		r;
	int		tries = 0;
	unsigned long	now;
	unsigned long	retry_start_ms = 0;

	do {
		/* Try a burst of accesses, which may fail in deep sleep */
		r = do_retrying_f0_read8(function, addr, val);
		if (r == 0 || r == -ENODEV)
			return r; /* OK or card removed */

		/* Initial burst failed. With fast SDIO controllers,
		 * there may be time to try again.
		 */
		now = os_current_time_ms();

		if (tries == 0)
			retry_start_ms = now;

		tries += HYDRA_SDIO_TRIES;

		/* Give up if we didn't succeed in time */
		if (os_time_after(now, retry_start_ms + HYDRA_SDIO_TRY_TIMEOUT_MS)) {
			hydra_ds_trace("hydra: %s took too long", __func__);
			return -EIO; /* Failed */
		}

	} while (tries++ < HYDRA_SDIO_TRY_REPEATS);

	hydra_ds_trace("hydra: %s too many retries", __func__);

	return -EIO;
}

static int do_retrying_f0_write8(CsrSdioFunction *function, uint32_t addr, uint8_t val)
{
	CsrResult result;
	int       tries = 0;

	do {
		result = CsrSdioF0Write8(function, addr, val);
		if (result == CSR_SDIO_RESULT_NO_DEVICE)
			return -ENODEV;
	} while ((result != CSR_RESULT_SUCCESS) && (++tries < HYDRA_SDIO_TRIES));

	return (result == CSR_RESULT_SUCCESS) ? 0 : -EIO;
}

static int retrying_f0_write8(CsrSdioFunction *function, uint32_t addr, uint8_t val)
{
	int		r;
	int		tries = 0;
	unsigned long	now;
	unsigned long	retry_start_ms = 0;

	do {
		/* Try a burst of accesses, which may fail in deep sleep */
		r = do_retrying_f0_write8(function, addr, val);
		if (r == 0 || r == -ENODEV)
			return r; /* OK or card removed */

		/* Initial burst failed. With fast SDIO controllers,
		 * there may be time to try again.
		 */
		now = os_current_time_ms();

		if (tries == 0)
			retry_start_ms = now;

		tries += HYDRA_SDIO_TRIES;

		/* Give up if we didn't succeed in time */
		if (os_time_after(now, retry_start_ms + HYDRA_SDIO_TRY_TIMEOUT_MS)) {
			hydra_ds_trace("hydra: %s took too long", __func__);
			return -EIO; /* Failed */
		}
	} while (tries++ < HYDRA_SDIO_TRY_REPEATS);

	hydra_ds_trace("hydra: %s too many retries", __func__);

	return -EIO;
}

static int __apply_card_interrupt_mask(struct hydra_sdio_card *card, uint8_t mask, uint8_t *int_enables)
{
	int             r;
	CsrSdioFunction *function = curator_func_from_card(card)->function;
	uint8_t         enables;

	/* Read/Write the interrupt enables register in function 0. Access during wakeup
	 * might time out, so allow a number of retries
	 */
	r = retrying_f0_read8(function, SDIO_CCCR_INT_EN, &enables);
	if (r) {
		os_trace_err("hydra sdio: failed to read interrupt enables (%d)", r);
		return r;
	}

	*int_enables = enables; /* Preserve the old enable mask */
	enables &= mask;

	card_event_log(CARD_EVENT_INT_MASK, enables);

	r = retrying_f0_write8(function, SDIO_CCCR_INT_EN, enables);
	if (r) {
		os_trace_err("hydra sdio: failed to write interrupt enables 0x%x (%d)", enables, r);
		return r;
	}


	return 0;
}

static int mask_any_data_interrupts(struct hydra_sdio_card *card, uint8_t *int_enables)
{
	/* Mask out all but Curator and global enables */
	return __apply_card_interrupt_mask(card, 0x3, int_enables);
}

static int unmask_any_data_interrupts(struct hydra_sdio_card *card, uint8_t *int_enables)
{
	int             r;
	CsrSdioFunction *function = curator_func_from_card(card)->function;

	/* Defensive check: don't restore zero enables */
	if (*int_enables == 0) {
		os_trace_err("hydra sdio: invalid enables to restore");
		return -EINVAL;
	}

	card_event_log(CARD_EVENT_INT_MASK, *int_enables);

	/* Write the interrupt enables register in function 0. Access during wakeup
	 * might time out, so allow a number of retries. We assume that no function driver
	 * will have changed the enable status during the wakeup, so only write back the
	 * saved status
	 */
	r = retrying_f0_write8(function, SDIO_CCCR_INT_EN, *int_enables);
	if (r) {
		os_trace_err("hydra sdio: failed to write interrupt re-enables 0x%x (%d)", *int_enables, r);
		return r;
	}

	*int_enables = 0;

	return 0;
}

#ifdef HYDRA_SDIO_EDGE_TRIGGER
/* Momentarily mask and unmask SDIO interrupts to cause edge-triggered
 * SDIO controllers to interrupt again
 */
static int mask_unmask_data_interrupts(struct hydra_sdio_card *card)
{
	int             r;
	CsrSdioFunction *function = curator_func_from_card(card)->function;
	uint8_t         enables, enables_save;

	/* Read/Write the interrupt enables register in function 0. Access during wakeup
	 * might time out, so allow a number of retries
	 */
	r = retrying_f0_read8(function, SDIO_CCCR_INT_EN, &enables);
	if (r) {
		os_trace_err("hydra sdio: failed to read interrupt enables (%d)", r);
		return r;
	}

	enables_save = enables;	/* Preserve the old enable mask */
	enables = 0;            /* Mask out all  */

	card_event_log(CARD_EVENT_INT_MASK, enables);
	r = retrying_f0_write8(function, SDIO_CCCR_INT_EN, enables);
	if (r) {
		os_trace_err("hydra sdio: failed to write interrupt enables 0x%x (%d)", enables, r);
		return r;
	}

	card_event_log(CARD_EVENT_INT_MASK, enables_save);
	r = retrying_f0_write8(function, SDIO_CCCR_INT_EN, enables_save);
	if (r) {
		os_trace_err("hydra sdio: failed to write interrupt enables 0x%x (%d)", enables_save, r);
		return r;
	}

	return 0;
}
#endif

static int mask_card_interrupts(struct hydra_sdio_card *card, uint8_t *int_enable)
{
	/* Mask out the global card interrupt enables bit */
	return __apply_card_interrupt_mask(card, ~0x1, int_enable);
}

static int unmask_card_interrupts(struct hydra_sdio_card *card, uint8_t *int_enables)
{
	/* Relies upon mask_card_interrupts() having been called to
	 * save int_enables with the global enables bit set.
	 */
	return unmask_any_data_interrupts(card, int_enables);
}

void hydra_sdio_set_bus_freq(struct hydra_sdio_card *card, unsigned long set_freq)
{
	unsigned long frequency;
	CsrResult res;
	CsrSdioFunction *function = curator_func_from_card(card)->function;

	/* Optional limit of SDIO clock */
	frequency = hydra_chip_read_configkey(HYDRA_CHIP_SDIO_FREQUENCY);
	if (frequency != 0xFFFFFFFF && frequency != 0)
		set_freq = HYDRA_MIN(set_freq, frequency);

	os_trace_info("hydra_sdio: SDIO clock limit %lu", set_freq);
	card_event_log(CARD_EVENT_FREQ, set_freq);

	res = CsrSdioMaxBusClockFrequencySet(function, set_freq);
	if (res != CSR_RESULT_SUCCESS)
		os_trace_err("hydra sdio: failed to set SDIO clock freq");
}

static void handle_request_timeout(struct hydra_sdio_card *card)
{
	struct hydra_sdio_io_request *req;

	req = card->in_progress_request;
	if (req) {
		os_trace_err("sdio: request with mbuf %p on %d/%04x %s timed out",
			     req->mbuf, req->mbuf->q->service->sid, req->mbuf->q->conid,
			     hydra_q_dir_string(req->mbuf->q));
		hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_FAILED);
	}
}

void hydra_sdio_card_idle(struct hydra_sdio_card *card)
{
	int i;

	if (card->sdio_active == 1)
		return;
	card_event_log(CARD_EVENT_ACTIVE, 0);
	card->sdio_active = 1;
	for (i = 0; i < HYDRA_SDIO_NUM_FUNCTIONS; i++)
		if (card->func[i])
			CsrSdioFunctionIdle(card->func[i]->function);
}

void hydra_sdio_card_active(struct hydra_sdio_card *card)
{
	int i;

	if (card->sdio_active == 0)
		return;
	card->sdio_active = 0;
	card_event_log(CARD_EVENT_ACTIVE, 1);
	for (i = 0; i < HYDRA_SDIO_NUM_FUNCTIONS; i++)
		if (card->func[i])
			CsrSdioFunctionActive(card->func[i]->function);
}

static int try_one_io_request(struct hydra_sdio_card *card)
{
	struct hydra_sdio_io_request *req;
	int                          status = 0;

	req = hydra_sdio_request_dequeue(card);
	if (req) {
		int dir = req->direction;
		int fn = req->func->function->sdioId.sdioFunction;
		OS_UNUSED_PARAMETER(dir); /* in release build */
		OS_UNUSED_PARAMETER(fn);  /* in release build */

		status = req->execute(card, req);
		card_event_log(CARD_EVENT_IO_REQ, fn, dir, status);
	}
	return status;
}

static void reset_thread(void *arg)
{
	struct hydra_sdio_card *card = arg;
	struct hydra_wakelock  reset_wl;

	hydra_wake_lock_init(&reset_wl, "hydra_reset_wl");
	hydra_wake_lock(&reset_wl);

	os_trace_info("hydra: %s: removing HSP", __func__);
	if (card && card->func[1]) {

		card->resetting = true;
		hydra_sdio_hsp_removed_wrapper(card->func[1]->function);
		os_trace_info("hydra: %s: HSP removed. Start insert", __func__);
		hydra_sdio_hsp_inserted_wrapper(card->func[1]->function);
		os_trace_info("hydra: %s: HSP reinserted", __func__);
	}

	os_trace_info("hydra: %s: exit", __func__);
	hydra_wake_unlock(&reset_wl);
	hydra_wake_lock_exit(&reset_wl);
}

int hydra_write_chip_sleep_state(struct hydra_sdio_card *card, enum hydra_sdio_sleep_state state)
{
	int             r;
	CsrSdioFunction *function = curator_func_from_card(card)->function;

	/* When the host writes the chip state as WAKING, it will wake the chip
	 * from deep sleep (if it's not already awake). This will cause a host interrupt
	 * on the Curator SDIO function to confirm that it is awake and MMU
	 * clocks are running, at which point it is safe to do a CMD53 access.
	 *
	 * Typically if an SDIO function has raised an interrupt due to pending data,
	 * the chip will be awake. However this may not be the case for the Curator,
	 * which will return to deep sleep if the interrupt is not serviced within a
	 * timeout. Therefore the wakeup protocol must be run in response to chip-induced
	 * wakeup as well as a host-induced wakeup. This differs from previous CSR
	 * implementations.
	 *
	 * When the host write WAKING to the chip, this will switch the source
	 * of the Curator SDIO (f1) interrupt from the Curator to the digits. Therefore the
	 * pending data interrupt from the Curator should be considered handled, and
	 * must be acknowledged. When the subsequent f1 interrupt arrives due to chip
	 * wakeup, the act of writing AWAKE to the chip restores the Curator interrupt
	 * source, so the data-ready interrupt will occur again and not get lost.
	 * We must take care with the timing of the ack in that case.
	 */
	static const char * const state_names[] = {
		"AWAKE",    "WAKING",   "TORPID"
	};
	static const uint8_t      state_csr_host_wakeup[] = {
		/* Stay      Wake       May
		 * awake     request    sleep
		 */
		1,           3,         0
	};

	card_event_log(CARD_EVENT_DEEP_SLEEP, state_names[state][0]);
	hydra_ds_trace("hydra sdio: *** setting f0 deep sleep state %s", state_names[state]);

	/* Write the deep sleep control register in function 0. Access during wakeup
	 * might time out, so allow a number of retries
	 */
	r = retrying_f0_write8(function,
			       SDIO_CSR_HOST_WAKEUP,
			       (CsrUint8)((function->sdioId.sdioFunction << 4) | state_csr_host_wakeup[state]));
	if (r) {
		os_trace_err("hydra sdio: failed to write deep sleep state %s (%d)", state_names[state], r);
		return r;
	}

	card->sleep_state = state;
	return 0;
}

/*
 * Poll the card to see if it has woken from deep sleep.
 * This is indicated by a pending Curator interrupt.
 */
static int is_card_awake(struct hydra_sdio_card *card)
{
	int             r;
	uint8_t         val;
	CsrSdioFunction *function = curator_func_from_card(card)->function;

	/* The card must be in the WAKING state (i.e. the wake-up value
	 * written to SDIO_CSR_HOST_WAKEUP) for the interrupt to indicate
	 * that the card has woken from deep sleep. We assume that the
	 * caller of the function has already done this.
	 */
	r = retrying_f0_read8(function, SDIO_CCCR_INT_PENDING, &val);
	if (r) {
		os_trace_err("hydra sdio: failed to read int_pending (%d)", r);
		return r;
	}

	return is_curator_interrupt(card, val) ? 1 : 0;
}

/*
 * Wake the chip from deep sleep, and return when it's awake
 */
static int __hydra_sdio_card_wake(struct hydra_sdio_card *card)
{
	int r = 0;
	int rr;
	int tries;
	uint8_t int_enables;

	if (!card)
		return -EINVAL;

	os_mutex_lock(&card->state_lock);

	/* If the card's already awake, nothing to do */
	if (card->sleep_state == HYDRA_SDIO_AWAKE)
		goto done;

	hydra_ds_trace("hydra sdio: *** waking chip");

	/* Disable card interrupts while we wake the chip */
	r = mask_card_interrupts(card, &int_enables);
	if (r)
		goto done;

	/* Write the WAKEUP value */
	for (tries = 0, r = -1;
	     (tries < 3 && r != 0);
	     tries++) {
		/* Force the chip to start waking, and assert an interrupt */
		r = hydra_write_chip_sleep_state(card, HYDRA_SDIO_WAKING);
		if (r == -ENODEV)
			goto done;
	}

	if (r) {
		os_trace_err("hydra sdio: failed to write chip awake %d", r);
		goto done;
	}

	/* Poll for card woken up, rather than wait for interrupt */
	for (tries = 0; tries < 100; tries++) {
		/* Wake-up is indicated by a pending Curator interrupt */
		r = is_card_awake(card);
		if (r == -ENODEV)
			goto done;
		else if (r == 1)
			break; /* Awake */
		/* Failed, try again */
		os_sleep_ms(1);
	}

	/* If the card indicated it woke up, lock it awake */
	if (r == 1) {
		r = hydra_write_chip_sleep_state(card, HYDRA_SDIO_AWAKE);
		if (r == -ENODEV)
			goto done;
		if (tries > 20)
			os_trace_warn("hydra sdio: Unexpectedly long delay for the card wakeup - tries = %d", tries);
	} else
		os_trace_err("hydra sdio: card did not wake %d", r);

	/* Re-enable card interrupt now the chip is awake */
	rr = unmask_card_interrupts(card, &int_enables);
	if (rr) {
		os_trace_err("hydra sdio: failed to re-enable card interrupt %d", rr);
		r = rr;
	}
done:
	os_mutex_unlock(&card->state_lock);

	return r;
}

/*
 * Wake the chip from deep sleep, and return when it's awake
 */
#define HYDRA_SDIO_POLL_WAKE_TRIES 3

int hydra_sdio_card_wake(struct hydra_sdio_card *card)
{
	int i;
	int r;

	for (i = 0; i < HYDRA_SDIO_POLL_WAKE_TRIES; i++) {
		r = __hydra_sdio_card_wake(card);
		if (r == 0 || r == -ENODEV)
			break;
		os_sleep_ms(1);
	}

	return r;
}

static int hydra_sdio_reset(struct hydra_sdio_card *card)
{
	int      result = 0;
	CsrUint8 io_ready = 0;
	int      ret = 0;

	card_event_log(CARD_EVENT_RESET);

	/* First, see if the chip reset itself due to Curator watchdog */
	result = CsrSdioF0Read8(card->func[1]->function, SDIO_CCCR_IO_READY, &io_ready);
	if (result == CSR_SDIO_RESULT_NO_DEVICE)
		return -ENODEV;
	if (result == CSR_RESULT_SUCCESS && io_ready == 0)
		os_trace_info("Chip watchdog reset detected. Reinitialise.");
	else {
		/* Don't reset, unless watchdog already reset */
		if (hydra_chip_read_configkey(HYDRA_CRASH_RECOVERY)) {
			os_trace_info("hydra_sdio: %s, crash recovery is disabled.",  __func__);
			return -EINVAL;
		}
#if 0	/* If CsrSdioHardReset is implemented, perform a hard reset */
		/* No, so try a hardware reset */
		os_trace_info("Card hardware reset");
		result = CsrSdioHardReset(card->func[1]->function);
		if (result != CSR_RESULT_SUCCESS) {
			os_trace_err("CsrSdioHardReset failed %d", result);
			return -EIO;
		} else
			os_trace_info("Hard reset complete. Reinitialise.");
#endif
	}

	/* Spawn the recovery thread. Even if hard reset is not implemented,
	 * this should cause the Curator to reset by disabling and enabling the
	 * SDIO function.
	 */
	ret = os_thread_create(&card->reset_thread, "reset_thread", reset_thread, card);
	if (ret < 0) {
		os_trace_err("os_thread_create failed");
		return -EIO;
	}
	return 0;
}

static bool is_poll_wake(void)
{
	int polled = hydra_chip_read_configkey(HYDRA_POLL_WAKE);

	/* Special case for Windows registry */
	if (polled == (int)0xFFFFFFFF)
		polled = 0;

	return polled ? true : false;
}

static void io_thread(void *arg)
{
	struct hydra_sdio_card *card = arg;
	uint16_t               saved_events = 0;
	uint16_t               awake_count = 0;
	uint16_t               run_map = 0;
	int                    status = 0;
	uint8_t                int_enables = 0;
	uint32_t               events = 0;
	uint8_t                wake_lock_taken = 1;
	bool                   retry = false;
	bool                   state_locked = false;
	bool                   poll_wake;

	hydra_wake_lock_init(&card->io_thread_wl, "wlan_io");
	hydra_wake_lock(&card->io_thread_wl);
	card->wakeup_retries = 0;

	poll_wake = is_poll_wake();
	if (poll_wake)
		os_trace_info("hydra sdio: polled wake");

	os_mutex_lock(&card->io_lock);

	for (;; ) {
		int      r;
		bool     pending = false;
		uint16_t ctrl_events = 0;
		bool     may_sleep = card->sleep_enabled && (awake_count == 0);
		struct hydra_chip *chip = card->hif->chip;

		os_mutex_unlock(&card->io_lock);

		/*
		 * We prefer to service the interrupt (reading the status
		 * buffer).  We try to do at least one I/O request to avoid a
		 * service that is interrupting a lot from blocking all I/O
		 * requests.
		 *
		 * I/O requests are simply processed in fifo order. In
		 * the future, a more complex scheduler that considers both
		 * to-host and from-host requests in a fair manner may be
		 * required.
		 */

		events = os_event32_wait_timed(&card->event, 0); /* poll first */
		if (card->sleep_state != HYDRA_SDIO_WAKING)
			pending = hydra_sdio_request_pending(card);
		if (retry) {
			/* Repeating the wakeup protocol after previous timeout */
			pending = true;
			retry = false;
		}
		if (!events && !pending) {
			if ((card->sleep_state == HYDRA_SDIO_AWAKE) && may_sleep)
				/* Wait for the idle timeout, after which we signal deep sleep */
				events = os_event32_wait_timed(&card->event, card->sleep_timeout);
			else {
				if (wake_lock_taken && card->sleep_state != HYDRA_SDIO_WAKING) {
					hydra_wake_unlock(&card->io_thread_wl);
					wake_lock_taken = 0;
				}

				events = os_event32_wait_interruptible(&card->event);

				if (NULL!=card->hif->chip)
				{
					chip = card->hif->chip;
					if((chip->power_state != CHIP_POWER_STATE_SUSPENDING) && !wake_lock_taken)
					{
						hydra_wake_lock(&card->io_thread_wl);
						wake_lock_taken = 1;
					}
				}
			}
		}
		os_mutex_lock(&card->io_lock);

		/* Thread termination requested? */
		if (events & HYDRA_SDIO_EVENT_EXIT)
			break;

		/* If no events are signalled it's an idle timeout. Go to sleep */
		if (!events && !pending) {
			if (may_sleep) {
				r = hydra_write_chip_sleep_state(card, HYDRA_SDIO_SLEEP);
				if (r == -ENODEV)
					break;
			}
			hydra_sdio_card_idle(card);
			/* Drop out and wait for the next event */
			continue;
		}

		hydra_sdio_card_active(card);

		card_event_log(CARD_EVENT_IO_EVENT, events, saved_events, run_map, pending);
		hydra_ds_trace("hydra_sdio: io_thread events=0x%0x, saved=0x%0x, pending=%d", events, saved_events, pending);

		ctrl_events = (events & HYDRA_SDIO_EVENT_RUN_MASK) >> 16;
		/* Process request from an external function to run */
		if (ctrl_events) {
			/* If chip is currently awake, call the run handler immediately */
			if (card->sleep_state == HYDRA_SDIO_AWAKE) {
				r = handle_run_requests(card, ctrl_events);
				if (r)
					break; /* fatal error */
			} else {
				/* Otherwise store the request for running once the chip wakes */
				run_map |= ctrl_events;
			}

			/* Consume the run ctrl event */
			events &= ~HYDRA_SDIO_EVENT_RUN_MASK;

			/* Drop out if there are no more events, and we don't need to
			 * wake the chip.
			 */
			if (!events && !run_map)
				continue;
		}

		/* Process request from an external function to forbid sleep */
		if (events & HYDRA_SDIO_EVENT_WAKE_CTRL) {
			/* A function requests that the chip be woken */
			awake_count++;
			card_event_log(CARD_EVENT_WAKE, 1, awake_count);
			os_trace_dbg("hydra_sdio: func sleep forbid due to events 0x%x, %d active", events, awake_count);

			/* Consume the sleep ctrl event */
			events &= ~HYDRA_SDIO_EVENT_WAKE_CTRL;

			/* Drop out if there are no more events, and we don't need to
			 * wake the chip.
			 */
			if (!events && (card->sleep_state == HYDRA_SDIO_AWAKE))
				continue;
		}

		/* Process request from an external function to allow sleep */
		if (events & HYDRA_SDIO_EVENT_SLEEP_CTRL) {
			/* A function indicates that it no longer needs the chip awake */
			if (awake_count)
				awake_count--;

			card_event_log(CARD_EVENT_WAKE, 0, awake_count);
			os_trace_dbg("hydra_sdio: func sleep permit due to events 0x%x, %d active", events, awake_count);

			if (!awake_count)
				os_trace_dbg("hydra_sdio: all functions permit sleep");

			/* Consume the sleep ctrl event */
			events &= ~HYDRA_SDIO_EVENT_SLEEP_CTRL;

			/* Drop out if there are no more events */
			if (!events)
				continue;
		}

		/* There is from-host data, or a to-host data interrupt is pending.
		 * Ask the sleeping chip to wake up.
		 */
		if (card->sleep_state == HYDRA_SDIO_SLEEP) {
			if (is_curator_interrupt(card, events & HYDRA_SDIO_EVENT_INT_MASK))
				os_trace_dbg("hydra_sdio: waking due to f1 interrupt");
			else if (events)
				os_trace_dbg("hydra_sdio: waking due to events 0x%x", events); /* events=1 is an fh sdio i/o request */
			else if (pending)
				os_trace_dbg("hydra_sdio: waking due to request pending");
			else if (!ctrl_events && awake_count)
				os_trace_dbg("hydra_sdio: waking due to awake_count %d", awake_count);
			else if (!ctrl_events)
				os_trace_err("hydra_sdio: waking due to reasons unknown");
			if (poll_wake) {
				r = hydra_sdio_card_wake(card);
				if (r == -ENODEV)
					break;
				else if (r) {
					uint8_t val = 0xff;
					(void)retrying_f0_read8(curator_func_from_card(card)->function, SDIO_CCCR_INT_PENDING, &val);
					os_trace_err("hydra_sdio: poll wake failed %d - reset (INT_PENDING=0x%x)", r, val);
					hydra_sdio_reset(card);
					break;
				} else
					goto awake; /* Chip is awake, so process events */
			} else {
				/* Lock to prevent the blocking hydra_sdio_card_wake()
				 * from running until the chip has woken
				 */
				if (!state_locked) {
					/* Prevent a self-deadlock */
					os_mutex_lock(&card->state_lock);
					state_locked = true;
				}

				/* Check whether the blocking API woke the chip
				 * while we waited for the lock
				 */
				if (card->sleep_state == HYDRA_SDIO_AWAKE) {
					goto awake;
				}
			}
#if 0
			/* If we can say that a non-Curator data interrupt guarantees that
			 * the chip is locked awake, we can skip the WAKEUP state
			 */
			if ((events & HYDRA_SDIO_EVENT_INT_MASK) &&
			    !is_curator_interrupt(card, events & HYDRA_SDIO_EVENT_INT_MASK)) {
				/* Go straight to awake */
				r = hydra_write_chip_sleep_state(card, HYDRA_SDIO_AWAKE);
				if (r == -ENODEV)
					break;

				goto awake;
			}
#endif
			/* While we wait for the f1 wakeup interrupt, it's possible that
			 * a data interrupt might occur on another function. Setting the chip
			 * to WAKING doesn't mask these interrupts. Therefore we must mask them
			 * via INT_ENABLE until the chip is awake. Similarly, if we have
			 * arrived here because a to-host data interrupt is pending, it must be
			 * masked or it may interrupt the chip again immediately, before
			 * the f1 awake interrupt.
			 */
			r = mask_any_data_interrupts(card, &int_enables);
			if (r == -ENODEV)
				break;

			r = hydra_write_chip_sleep_state(card, HYDRA_SDIO_WAKING);
			if (r == -ENODEV)
				break;

			/* Start a timer in case the chip doesn't wake up in time */
			os_timer_set(&card->wakeup_timer, HYDRA_SDIO_WAKEUP_TIMEOUT_MS);

			/* Setting the chip to WAKING reroutes the f1 interrupt source
			 * to signal that the chip is awake, instead of data pending. We must
			 * ack all pending interrupts in order to receive another (CSR SDIO).
			 */
			ack_any_data_interrupts(card, events & HYDRA_SDIO_EVENT_INT_MASK);

#ifdef HYDRA_SDIO_EDGE_TRIGGER
			/* Cope with edge-triggered SDIO controllers */
			r = mask_unmask_data_interrupts(card);
			if (r == -ENODEV)
				break;
#endif
			/* Save pending non-interrupt events for when we're awake */
			events &= ~HYDRA_SDIO_EVENT_INT_MASK; /* consume the data interrupt events */
			saved_events |= events;

			/* Drop out and wait for an(other) interrupt on the Curator function
			 * to indicate that the chip is awake and ready for data transfer.
			 */
			continue;
		} /* SLEEP */

		/* Are we waking from deep sleep, and expecting the confirmation interrupt? */
		if (card->sleep_state == HYDRA_SDIO_WAKING) {
			if (!is_curator_interrupt(card, events & HYDRA_SDIO_EVENT_INT_MASK)) {
				/* Must have been another function's interrupt or another request during wakeup.
				 * Another interrupt probably means that function woke the chip, but drop out and wait for
				 * the Curator wakeup interrupt, saving these events, too.
				 */
				os_trace_dbg("hydra_sdio: still waiting for wakeup interrupt (events 0x%x, saved 0x%x)", events, saved_events);

				/* Timed out waiting for hardware to wake up? */
				if (events & HYDRA_SDIO_EVENT_WAKEUP_TIMEOUT) {
					os_trace_err("hydra_sdio: timeout waiting for wakeup interrupt (events 0x%x, saved 0x%x)", events, saved_events);
					card_event_log(CARD_EVENT_WAKEUP_TIMEOUT, events, saved_events, card->wakeup_retries);

					if (++card->wakeup_retries > HYDRA_WAKEUP_RETRIES) {
						uint8_t val = 0xff;
						(void)retrying_f0_read8(curator_func_from_card(card)->function, SDIO_CCCR_INT_PENDING, &val);
						os_trace_err("hydra_sdio: too many wakeup retries - reset (INT_PENDING=0x%x)", val);
						hydra_sdio_reset(card);
						break;
					}

					/* Return to the SLEEP state. The retry flag will
					 * cause the wakeup protocol to repeat.
					 */
					r = hydra_write_chip_sleep_state(card, HYDRA_SDIO_SLEEP);
					if (r == -ENODEV)
						break;

					events &= ~HYDRA_SDIO_EVENT_WAKEUP_TIMEOUT; /* Consume the timeout event */
					retry = true;

					os_mutex_unlock(&card->state_lock);
					state_locked = false;
				}

				/* Setting the chip to WAKING reroutes the f1 interrupt source
				 * to signal that the chip is awake, instead of data pending. We must
				 * ack all pending interrupts in order to receive another (CSR SDIO).
				 */
				ack_any_data_interrupts(card, events & HYDRA_SDIO_EVENT_INT_MASK);
#ifdef HYDRA_SDIO_EDGE_TRIGGER
				/* Cope with edge-triggered SDIO controllers */
				r = mask_unmask_data_interrupts(card);
				if (r == -ENODEV)
					break;
#endif
				/* Save pending non-interrupt events for when we're awake */
				events &= ~HYDRA_SDIO_EVENT_INT_MASK; /* consume the data interrupt events */
				saved_events |= events;

				continue;
			} else {
				/* Now awake */
				os_timer_cancel(&card->wakeup_timer);
				card->wakeup_retries = 0;

				r = hydra_write_chip_sleep_state(card, HYDRA_SDIO_AWAKE);
				if (r == -ENODEV)
					break;

				/* A f1 interrupt in the WAKING state must be the wake-up interrupt.
				 *
				 * If no Curator data interrupt was pending before the wakeup, ack
				 * this wakeup interrupt and consume the event bit.
				 *
				 * If a Curator data interrupt was pending, we call the
				 * f1 interrupt handler which will service the data and then ack.
				 *
				 * Note the test of saved_events, not events.
				 */
				if (!is_curator_interrupt(card, saved_events & HYDRA_SDIO_EVENT_INT_MASK)) {
					ack_any_curator_interrupt(card, events);
					events &= ~HYDRA_SDIO_EVENT_CUR_INT;
				}

				/* Now the chip is awake, we can allow non-Curator interrupts */
				r = unmask_any_data_interrupts(card, &int_enables);
				if (r == -ENODEV)
					break;

				/* Interrupts, etc which occurred on other functions while chip wasn't
				 * awake can now be processed
				 */
				events |= saved_events;
				saved_events = 0;
			}
		} /* WAKING */

awake:
		if (state_locked) {
			os_mutex_unlock(&card->state_lock);
			state_locked = false;
		}
		os_mutex_lock(&card->hif->mutex);

		/* Awake. Handle interrupts */
		if (events & HYDRA_SDIO_EVENT_INT_MASK)
			/* Call the interrupt callbacks of all registered function drivers */
			handle_all_interrupts(card, events & HYDRA_SDIO_EVENT_INT_MASK);

		if (events & HYDRA_SDIO_EVENT_REQUEST_TIMEOUT)
			handle_request_timeout(card);

		/*
		 * If a request is currently in progress (e.g., if we're
		 * rewinding a buffer) we need to wait for it to be completed
		 * before doing any more I/O requests.
		 *
		 * Could consider doing I/O requests for other service while
		 * a rewind is in progress.
		 */
		if (!card->in_progress_request)
			status = try_one_io_request(card);

		if (status != 0) {
			if (status == -ENODEV) {
				os_trace_err("hydra sdio: try_one_io_request failed with -ENODEV");
				os_mutex_unlock(&card->hif->mutex);
				break;
			}

			/* If the failed request is rewindable try again, else request reset */
			if (status != -EAGAIN) {
				if (hydra_sdio_reset(card))
					os_trace_err("hydra sdio: reset attempt failed");
				else {
					/* Break the thread while recovery happens */
					os_trace_info("hydra sdio: reset breaks IO thread");
					os_mutex_unlock(&card->hif->mutex);
					break;
				}
			}
		}
		os_mutex_unlock(&card->hif->mutex);

		/* Handle synchronous I/O run requests */
		if (run_map) {
			r = handle_run_requests(card, run_map);
			if (r)
				break; /* fatal */
			run_map = 0;
		}
	}

	os_mutex_unlock(&card->io_lock);
	if (state_locked) {
		os_mutex_unlock(&card->state_lock);
		state_locked = false;
	}

	hydra_sdio_card_idle(card);

	/* If we broke the loop due to a error/reset, wait for exit event */
	os_trace_info("hydra_sdio: IO thread waits for cleanup");

	while (!(events & HYDRA_SDIO_EVENT_EXIT))
		events = os_event32_wait_interruptible(&card->event);

	if (wake_lock_taken)
		hydra_wake_unlock(&card->io_thread_wl);

	hydra_wake_lock_exit(&card->io_thread_wl);

	os_trace_info("hydra_sdio: IO thread exit");
}

/**
 * Start the SDIO card's I/O thread.
 *
 * @param card The SDIO card.
 *
 * @return 0 on succes; -ve error code on failure.
 */
int hydra_sdio_card_start_io_thread(struct hydra_sdio_card *card)
{
	int ret;

	ret = os_thread_create(&card->io_thread, "hydra-sdio-io", io_thread, card);
	if (ret < 0)
		os_trace_err("sdio: I/O thread create failed (%d)", ret);
	return ret;
}

/**
 * Stop the SDIO card's I/O thread.
 *
 * @note card->hif->mutex must be unlocked or a deadlock may occur.
 *
 * @param card The SDIO card.
 *
 * @return 0 on succes; -ve error code on failure.
 */
void hydra_sdio_card_stop_io_thread(struct hydra_sdio_card *card)
{
	/* Use an event bit to request thread exit. In the case where
	 * the IO thread breaks due to detecting an error, using
	 * os_thread_stop() to signal the event would leave all event
	 * bits set upon recovery.
	 */
	os_event32_raise(&card->event, HYDRA_SDIO_EVENT_EXIT);
	os_thread_stop(&card->io_thread, NULL);
}

void hydra_sdio_card_request_timeout(void *arg)
{
	struct hydra_sdio_card *card = arg;

	os_event32_raise(&card->event, HYDRA_SDIO_EVENT_REQUEST_TIMEOUT);
}

void hydra_sdio_card_wakeup_timeout(void *arg)
{
	struct hydra_sdio_card *card = arg;

	os_event32_raise(&card->event, HYDRA_SDIO_EVENT_WAKEUP_TIMEOUT);
}
