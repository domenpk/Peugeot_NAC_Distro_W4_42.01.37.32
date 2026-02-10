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
 * Manage a log of the most recent events
 *
 * Enable the log by #define'ing HYDRA_CARD_DEBUG_EVENT_LOG_LEN to the
 * maximum number of events to keep in the log.
 */

#ifndef _CARD_EVENT_LOG_H
#define _CARD_EVENT_LOG_H

#include <oska/all.h>

#ifdef __linux
#  define HYDRA_CARD_DEBUG_HAVE_EVENT_LOG
#endif

#ifndef HYDRA_CARD_DEBUG_EVENT_LOG_LEN
#  define HYDRA_CARD_DEBUG_EVENT_LOG_LEN 0
#endif

/*#define HYDRA_CARD_DEBUG_EVENT_LOG_DATA_LEN    (65536*2) */ /* Size of circular buffer for data */
#ifndef HYDRA_CARD_DEBUG_EVENT_LOG_DATA_BUF_LEN
#define HYDRA_CARD_DEBUG_EVENT_LOG_DATA_BUF_LEN  (256)     /* Amount to record for one entry */
#endif


#if HYDRA_CARD_DEBUG_EVENT_LOG_LEN > 0 && defined(HYDRA_CARD_DEBUG_HAVE_EVENT_LOG)

#define HYDRA_CARD_DEBUG_EVENT_LOG

enum card_event_type {
	CARD_EVENT_INIT,		/* Started */
	CARD_EVENT_TEST1,		/* Spare for debug */
	CARD_EVENT_IO_EVENT,		/* IO thread woken */
	CARD_EVENT_DEEP_SLEEP,		/* Deep sleep state set */
	CARD_EVENT_INT_CALL,		/* Interrupt callback */
	CARD_EVENT_INT_ACK,		/* Interrupt acknowledge */
	CARD_EVENT_INT_MASK,		/* Interrupt mask */
	CARD_EVENT_INT_DSR,		/* Interrupt DSR */
	CARD_EVENT_RUN_CALL,		/* Run callback */
	CARD_EVENT_STATUS_BUF,		/* HSP status buffer read */
	CARD_EVENT_STATUS_ENTRY,	/* HSP status entry read */
	CARD_EVENT_PANIC_INFO,		/* HSP panic info */
	CARD_EVENT_IO_REQ,		/* IO request handler */
	CARD_EVENT_IO_BUF,		/* IO request buffer */
	CARD_EVENT_REWIND,		/* IO rewind */
	CARD_EVENT_FREQ,		/* Bus frequencey set */
	CARD_EVENT_ACTIVE,		/* Bus active/idle */
	CARD_EVENT_WAKE,		/* Forbid/permit deep sleep */
	CARD_EVENT_RESET,		/* Chip reset */
	CARD_EVENT_SETUP,		/* HIF setup/shutdown */
	CARD_EVENT_WAKEUP_TIMEOUT,	/* Timeout on deep sleep wakeup */
};

struct card_event_entry {
	unsigned seq_num;
	unsigned long time_ms;
	enum card_event_type type;
	int value;
	int data[4];

	/* Payload data, used when HYDRA_CARD_DEBUG_EVENT_LOG_DATA_LEN is defined
	 * The stored payload will be limited to HYDRA_CARD_DEBUG_EVENT_LOG_DATA_BUF_LEN
	 */
	size_t data_length;    /* Length of stored payload (limited) */
	size_t data_offset;    /* Offset of stored payload within circular buffer */
	uint32_t data_cycle;   /* Circular buffer cycle when payload was stored */
	size_t real_length;    /* Length of data before limiting */
};

/* A ring buffer of events. */
struct card_event_log {
	struct card_event_entry *entries;
	unsigned head;
	unsigned tail;
	unsigned seq_num;
	os_spinlock_t lock;

	/* Another ring buffer for logging payload */
	uint8_t *buf;             /* Buffer for event payload data */
	size_t buflen;            /* Payload buffer length */
	size_t current_offset;    /* Offset of next entry in payload buffer */
	uint32_t current_cycle;   /* Current cycle of circular payload buffer */
};


void card_event_log_init(void);
void card_event_log_deinit(void);
void card_event_log(enum card_event_type type, ...);
struct card_event_entry *card_event_log_get_entry(unsigned n);
bool card_event_log_has_data(struct card_event_entry *e);
uint8_t card_event_log_get_data(struct card_event_entry *e, unsigned i);

void card_os_event_log_init(void);
void card_os_event_log_deinit(void);

#else

#undef HYDRA_CARD_DEBUG_EVENT_LOG

#define card_event_log_init()
#define card_event_log_deinit()
#define card_event_log(t, ...)

#endif

#endif /* #ifndef _CARD_EVENT_LOG_H */
