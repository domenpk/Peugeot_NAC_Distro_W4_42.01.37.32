/*
 * Manage a log of SDIO events (commands and interrupts etc.).
 *
 * Copyright (c) 2007-2015 The Linux Foundation. All rights reserved.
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
#include <stdarg.h>

#include <sdioemb/cspi.h>
#include "sdio_internal.h"

#ifdef OS_TRACE_INCLUDE_TMH
#include "sdio_event_log.tmh"
#endif

#ifdef SDIOEMB_DEBUG_EVENT_LOG

#if SDIOEMB_DEBUG_DATA_BUFFER_LEN > 0

unsigned sdioemb_debug_event_log_data_len = 64;

static void init_data_list(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    slotp->event_log.data_buffer = os_alloc_big(SDIOEMB_DEBUG_DATA_BUFFER_LEN);
    if (slotp->event_log.data_buffer == NULL)
        os_trace_warn("%s: event log data buffer unavailable", slot->name);

    slotp->event_log.data_total = slotp->event_log.data_start = 0;
    slotp->event_log.data_head = slotp->event_log.data_tail = NULL;
}

static void deinit_data_list(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    os_free_big(slotp->event_log.data_buffer);
}

uint8_t sdio_event_log_get_data(struct sdio_event_entry *e, unsigned i)
{
    unsigned off;

    if (i >= e->cmd.data.length)
        return 0;
    off = (e->cmd.data.start + i) % SDIOEMB_DEBUG_DATA_BUFFER_LEN;
    return e->cmd.data.buffer[off];
}

/*
 * Remove the data element from the head of the data list. i.e.,
 * remove the oldest data entry.
 */
static void shrink_data_list(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    slotp->event_log.data_total -= slotp->event_log.data_head->cmd.data.length;
    slotp->event_log.data_head->cmd.data.total_length = 0;
    slotp->event_log.data_head = slotp->event_log.data_head->cmd.data.next;
}

static void add_data(struct sdioemb_slot *slot,  struct sdio_event_entry *entry,
                     const uint8_t *data, unsigned total_length)
{
    unsigned length, l1, l2;
    struct sdioemb_slot_priv *slotp = slot->priv;
    unsigned start = slotp->event_log.data_start;

    if (slotp->event_log.data_buffer == NULL)
        return;

    length = total_length;
    if (length > SDIOEMB_DEBUG_DATA_BUFFER_LEN)
        length = SDIOEMB_DEBUG_DATA_BUFFER_LEN;
    if (length > sdioemb_debug_event_log_data_len)
        length = sdioemb_debug_event_log_data_len;

    l1 = min(length, SDIOEMB_DEBUG_DATA_BUFFER_LEN - start);
    l2 = length - l1;

    memcpy(slotp->event_log.data_buffer + start, data, l1);
    if (l2 != 0)
        memcpy(slotp->event_log.data_buffer, data + l1, l2);

    entry->cmd.data.buffer = slotp->event_log.data_buffer;
    entry->cmd.data.start = start;
    entry->cmd.data.total_length = total_length;
    entry->cmd.data.length = length;
    entry->cmd.data.next = NULL;

    if (slotp->event_log.data_head == NULL)
        slotp->event_log.data_head = entry;
    else
        slotp->event_log.data_tail->cmd.data.next = entry;
    slotp->event_log.data_tail = entry;

    slotp->event_log.data_total += length;
    slotp->event_log.data_start =
        (start + length) % SDIOEMB_DEBUG_DATA_BUFFER_LEN;

    while (slotp->event_log.data_total > SDIOEMB_DEBUG_DATA_BUFFER_LEN)
          shrink_data_list(slot);
}

#else  /* SDIOEMB_DEBUG_DATA_BUFFER_LEN == 0 */
#  define init_data_list(s)
#  define deinit_data_list(s)
#  define shrink_data_list(s)
#  define add_data(s, e, d, l)
#endif

void sdio_event_log_init(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    os_spinlock_init(&slotp->event_log.lock);

    slotp->event_log.entries = os_alloc_big(sizeof(struct sdio_event_entry)
                                            * SDIOEMB_DEBUG_EVENT_LOG_LEN);
    if (slotp->event_log.entries == NULL) {
        os_trace_warn("%s: event log unavailable", slot->name);
        return;
    }

    slotp->event_log.head = slotp->event_log.tail = 0;
    slotp->event_log.seq_num = 0;

    init_data_list(slot);
    sdio_os_event_log_init(slot);
}

void sdio_event_log_deinit(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    sdio_os_event_log_deinit(slot);
    deinit_data_list(slot);

    os_free_big(slotp->event_log.entries);
    os_spinlock_destroy(&slotp->event_log.lock);
}

static void add_event(struct sdioemb_slot *slot, enum sdio_event_type type)
{
    struct sdioemb_slot_priv *slotp = slot->priv;
    struct sdio_event_entry *e;

    e = slotp->event_log.entries + slotp->event_log.head;

    e->time_ms = os_current_time_ms();
    e->seq_num = slotp->event_log.seq_num++;
    e->type = type;

    slotp->event_log.head = (slotp->event_log.head + 1) % SDIOEMB_DEBUG_EVENT_LOG_LEN;
	if (slotp->event_log.head == slotp->event_log.tail)
        slotp->event_log.tail = (slotp->event_log.tail + 1) % SDIOEMB_DEBUG_EVENT_LOG_LEN;
}

void sdio_event_log(struct sdioemb_slot *slot, enum sdio_event_type type, ...)
{
    struct sdioemb_slot_priv *slotp = slot->priv;
    va_list args;
    os_int_status_t istate;
    const struct sdioemb_cmd *cmd;
    struct sdio_event_entry *e;

    va_start(args, type);

    if (slotp->event_log.entries == NULL)
    {
       va_end(args);
        return;
    }

    os_spinlock_lock_intsave(&slotp->event_log.lock, &istate);

    e = slotp->event_log.entries + slotp->event_log.head;

#if SDIOEMB_DEBUG_DATA_BUFFER_LEN > 0
    /* If we're about to overwrite an log entry for an event that has
     * data, remove the data for the entry from the data list. */
    if (slotp->event_log.data_head == e)
        shrink_data_list(slot);

#endif

    switch (type) {
    case SDIOEMB_EVENT_CMD:
        cmd = va_arg(args, const struct sdioemb_cmd *);
        e->cmd.flags = cmd->flags;
        if (cmd->flags & SDIOEMB_CMD_FLAG_CSPI) {
            e->cmd.cspi.cmd  = cmd->cspi.cmd;
            e->cmd.cspi.addr = cmd->cspi.addr;
            if (cmd->cspi.cmd & CSPI_BURST)
                e->cmd.cspi.val = (uint16_t)cmd->len;
            else
                e->cmd.cspi.val = cmd->cspi.val;
        } else {
            e->cmd.sdio.cmd = cmd->sdio.cmd;
            e->cmd.sdio.arg = cmd->sdio.arg;
        }
        e->cmd.status = 0xff;
#if SDIOEMB_DEBUG_DATA_BUFFER_LEN > 0
        e->cmd.data.total_length = 0;
#endif
        break;
    case SDIOEMB_EVENT_CARD_INT:
    case SDIOEMB_EVENT_INT_ACKED:
        e->functions = va_arg(args, unsigned);
        break;
    case SDIOEMB_EVENT_POWER_ON:
    case SDIOEMB_EVENT_POWER_OFF:
    case SDIOEMB_EVENT_RESET:
        break;
    case SDIOEMB_EVENT_CLOCK_FREQ:
    case SDIOEMB_EVENT_CLOCK_FREQ_SET:
        e->val = va_arg(args, int);
        break;
    case SDIOEMB_EVENT_EXECUTE_TUNING_REQ:
        e->val = va_arg(args, int);
        break;
    }
    add_event(slot, type);

    os_spinlock_unlock_intrestore(&slotp->event_log.lock, &istate);

    va_end(args);
}

void sdio_event_log_set_response(struct sdioemb_slot *slot, const struct sdioemb_cmd *cmd)
{
    struct sdioemb_slot_priv *slotp = slot->priv;
    os_int_status_t istate;
    unsigned evt;
    struct sdio_event_entry *e;

    if (slotp->event_log.entries == NULL)
        return;

    os_spinlock_lock_intsave(&slotp->event_log.lock, &istate);

    /* Find latest cmd event without a response. */
    evt = slotp->event_log.head;
    do {
        evt = (evt + (SDIOEMB_DEBUG_EVENT_LOG_LEN - 1)) % SDIOEMB_DEBUG_EVENT_LOG_LEN;
    } while (slotp->event_log.entries[evt].type != SDIOEMB_EVENT_CMD);

    e = slotp->event_log.entries + evt;

    e->cmd.status = cmd->status;
    if (cmd->flags & SDIOEMB_CMD_FLAG_CSPI) {
        if (!(cmd->cspi.cmd & CSPI_BURST))
            e->cmd.cspi.val = cmd->cspi.val;
        e->cmd.cspi.response = cmd->cspi.response;
    } else
        e->cmd.sdio.response = cmd->sdio.response;

    if (cmd->data)
        add_data(slot, e, cmd->data, cmd->len);

    os_spinlock_unlock_intrestore(&slotp->event_log.lock, &istate);
}

static unsigned event_log_len(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    return ((slotp->event_log.head - slotp->event_log.tail) + SDIOEMB_DEBUG_EVENT_LOG_LEN)
        % SDIOEMB_DEBUG_EVENT_LOG_LEN;
}

struct sdio_event_entry *sdio_event_log_get_entry(struct sdioemb_slot *slot, unsigned n)
{
    struct sdioemb_slot_priv *slotp = slot->priv;
    os_int_status_t istate;
    struct sdio_event_entry *e = NULL;

    os_spinlock_lock_intsave(&slotp->event_log.lock, &istate);

    if (n < event_log_len(slot))
        e = slotp->event_log.entries + (slotp->event_log.tail + n) % SDIOEMB_DEBUG_EVENT_LOG_LEN;

    os_spinlock_unlock_intrestore(&slotp->event_log.lock, &istate);

    return e;
}

#endif /* #ifdef SDIOEMB_DEBUG_EVENT_LOG */
