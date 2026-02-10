/*
 *       Copyright (c) Continental AG and subsidiaries 2014.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#ifndef _RTP_MON_H
#define _RTP_MON_H

#include "pub/IRtpMonitor.h"
#include <linux/device.h>
#include <linux/jiffies.h>

#define RTP_MON_WATERMARK

#ifdef RTP_MON_WATERMARK
    #undef RTP_MON_REMOVED
#else
    #define RTP_MON_REMOVED
#endif

typedef struct {
    atomic_t indicator[RTP_CHAN_IND_LAST];
} CHANNEL_PROF_DATA;

typedef struct {
    atomic_t event_cnt;
    atomic_t event_ts;
} RTP_BUFFER_PROF_EVENT;

typedef enum {
    TAG_UNINITIALIZED,
    TAG_START_TRANSFER,
    TAG_FILL_START_TRANSFER,
    TAG_CONTINUE_TRANSFER,
    TAG_STOP_TRANSFER,
} RTP_EVENT_TAG_E;

typedef struct {
    RTP_EVENT_TAG_E event_tag;
    unsigned int event_ti;
    unsigned int event_ts;
} RTP_PROF_EVENT_TAG;

/* start - restart stopwatch and save data if restart */
void rtp_mon_start_stopwatch(RTP_EVENT_TAG_E event_tag);
/* stop stopwatch and save data */
void rtp_mon_stop_stopwatch(void);

void rtp_mon_atomic_update_space_avail(RTP_BUF_INDICATOR_AVAIL indicator_inst, int value);
void rtp_mon_atomic_inc_messages_lost(RTP_BUF_INDICATOR_AVAIL indicator_inst);
int rtp_mon_atomic_inc_channel_messages_lost(char channel_id_inst);

void rtp_mon_trigger_read(void);

void rtp_mon_increment_indicator(RTP_INDICATOR indicator);
void rtp_mon_increment_channel_indicator(RTP_CHANNEL_INDICATOR indicator, int channel);
int rtp_mon_init(struct class *vuc_class, dev_t vuc_region, int minor_base, int *p_minor);

int rtp_mon_get_tx_length(void);
void rtp_mon_set_length( int value );
#endif
