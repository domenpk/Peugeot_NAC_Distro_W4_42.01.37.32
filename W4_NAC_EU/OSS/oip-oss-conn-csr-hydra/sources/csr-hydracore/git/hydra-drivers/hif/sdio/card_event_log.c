/*
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.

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
/*
 * Manage a log of events
 */

#include <stdarg.h>


#include "card_event_log.h"
#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "card_event_log.tmh"
#endif

#ifdef HYDRA_CARD_DEBUG_EVENT_LOG

struct card_event_log event_log;


void card_event_log_init(void)
{
	os_spinlock_init(&event_log.lock);

	event_log.entries = os_alloc_big(sizeof(struct card_event_entry)
					 * HYDRA_CARD_DEBUG_EVENT_LOG_LEN);
	if (event_log.entries == NULL) {
		os_trace_warn("event log unavailable");
		return;
	}

	event_log.head = event_log.tail = 0;
	event_log.seq_num = 0;
	event_log.buf = NULL;

#ifdef HYDRA_CARD_DEBUG_EVENT_LOG_DATA_LEN
	event_log.current_cycle = 0;
	event_log.current_offset = 0;
	event_log.buflen = HYDRA_CARD_DEBUG_EVENT_LOG_DATA_LEN;
	event_log.buf = os_alloc_big(event_log.buflen);
	if (event_log.buf == NULL) {
		event_log.buflen = 0;
		os_trace_warn("event log payload data unavailable");
	}
#endif

	card_os_event_log_init();
}

void card_event_log_deinit(void)
{
	card_os_event_log_deinit();
	os_free_big(event_log.entries);
	os_free_big(event_log.buf);
	os_spinlock_destroy(&event_log.lock);
}

bool card_event_log_has_data(struct card_event_entry *e)
{
	/* Determine whether the event log entry has data recorded in the
	 * payload circular buffer, and if so, whether it is still valid
	 */
	if (e->data_length == 0)
		return false;
	if (event_log.current_cycle == e->data_cycle)
		return true;
	if ((event_log.current_cycle == e->data_cycle + 1) && (e->data_offset > event_log.current_offset))
		return true;

	/* The data has been overwritten since it was stored */
	return false;
}

uint8_t card_event_log_get_data(struct card_event_entry *e, unsigned i)
{
	unsigned off;

	if (i >= e->data_length)
		return 0;
	off = (e->data_offset + i) % event_log.buflen;
	return event_log.buf[off];
}

static void add_event(enum card_event_type type)
{
	struct card_event_entry *e;

	e = event_log.entries + event_log.head;

	e->time_ms = os_current_time_ms();
	e->seq_num = event_log.seq_num++;
	e->type = type;

	event_log.head = (event_log.head + 1) % HYDRA_CARD_DEBUG_EVENT_LOG_LEN;
	if (event_log.head == event_log.tail)
		event_log.tail = (event_log.tail + 1) % HYDRA_CARD_DEBUG_EVENT_LOG_LEN;
}

static void add_data(struct card_event_entry *e, void *buf, size_t length)
{
	uint8_t *chunk = (uint8_t *)buf;
	size_t chunk_size;
	size_t dest_space;

	if (event_log.buf == NULL)
		return;

	e->real_length = length;

	/* Limit the saved buffer to the amount we wish to record */
	if (length > HYDRA_CARD_DEBUG_EVENT_LOG_DATA_BUF_LEN)
		length = HYDRA_CARD_DEBUG_EVENT_LOG_DATA_BUF_LEN;

	/* Record the offset and current cycle of the data circular buffer */
	e->data_offset = event_log.current_offset;
	e->data_cycle = event_log.current_cycle;
	e->data_length = length;

	/* First chunk */
	chunk_size = length;
	dest_space = event_log.buflen - event_log.current_offset;
	if (dest_space < length)
		chunk_size = dest_space;
	if (chunk_size) {
		memcpy(event_log.buf + event_log.current_offset, chunk, chunk_size);
		event_log.current_offset += chunk_size;
	}

	/* Buffer wrap */
	if (event_log.current_offset == event_log.buflen) {
		event_log.current_offset = 0;
		event_log.current_cycle++;
	}

	/* Second chunk */
	length -= chunk_size;
	if (length) {
		chunk += chunk_size;
		memcpy(event_log.buf + event_log.current_offset, chunk, length);
		event_log.current_offset += length;
	}
}

void card_event_log(enum card_event_type type, ...)
{
	va_list                 args;
	os_int_status_t         istate;
	struct card_event_entry *e;
	void *buf;
	size_t len;

	va_start(args, type);

	if (event_log.entries == NULL)
	{
		va_end(args);
		return;
	}

	os_spinlock_lock_intsave(&event_log.lock, &istate);

	e = event_log.entries + event_log.head;
	e->data_length = 0;

	switch (type) {
	case CARD_EVENT_STATUS_BUF:
		e->value = va_arg(args, int);
		e->data[0] = va_arg(args, int);
		e->data[1] = va_arg(args, int);
		e->data[2] = va_arg(args, int);
		len = va_arg(args, size_t);
		buf = va_arg(args, void *);
		add_data(e, buf, len);
		break;
	case CARD_EVENT_IO_REQ:
	case CARD_EVENT_WAKEUP_TIMEOUT:
		e->value = va_arg(args, int);
		e->data[0] = va_arg(args, int);
		e->data[1] = va_arg(args, int);
		break;
	case CARD_EVENT_IO_EVENT:
		e->value = va_arg(args, int);
		e->data[0] = va_arg(args, int);
		e->data[1] = va_arg(args, int);
		e->data[2] = va_arg(args, int);
		break;
	case CARD_EVENT_IO_BUF:
		e->value = va_arg(args, int);
		e->data[0] = va_arg(args, int);
		e->data[1] = va_arg(args, int);
		e->data[2] = va_arg(args, size_t);
		e->data[3] = (int)((ptrdiff_t)va_arg(args, void *));
		len = va_arg(args, size_t);
		buf = va_arg(args, void *);
		add_data(e, buf, len);
		break;
	case CARD_EVENT_PANIC_INFO:
	case CARD_EVENT_WAKE:
	case CARD_EVENT_SETUP:
	case CARD_EVENT_STATUS_ENTRY:
		e->value = va_arg(args, int);
		e->data[0] = va_arg(args, int);
		break;
	case CARD_EVENT_TEST1:
	case CARD_EVENT_DEEP_SLEEP:
	case CARD_EVENT_INT_CALL:
	case CARD_EVENT_INT_ACK:
	case CARD_EVENT_INT_MASK:
	case CARD_EVENT_INT_DSR:
	case CARD_EVENT_RUN_CALL:
	case CARD_EVENT_REWIND:
	case CARD_EVENT_FREQ:
	case CARD_EVENT_ACTIVE:
		e->value = va_arg(args, int);
		break;
	case CARD_EVENT_RESET:
	case CARD_EVENT_INIT:
		break;
	}
	add_event(type);

	os_spinlock_unlock_intrestore(&event_log.lock, &istate);

	va_end(args);
}


static unsigned event_log_len(void)
{
	return ((event_log.head - event_log.tail) + HYDRA_CARD_DEBUG_EVENT_LOG_LEN)
		% HYDRA_CARD_DEBUG_EVENT_LOG_LEN;
}

struct card_event_entry *card_event_log_get_entry(unsigned n)
{
	os_int_status_t         istate;
	struct card_event_entry *e = NULL;

	os_spinlock_lock_intsave(&event_log.lock, &istate);

	if (n < event_log_len())
		e = event_log.entries + (event_log.tail + n) % HYDRA_CARD_DEBUG_EVENT_LOG_LEN;

	os_spinlock_unlock_intrestore(&event_log.lock, &istate);

	return e;
}

#endif /* #ifdef HYDRA_CARD_DEBUG_EVENT_LOG */
