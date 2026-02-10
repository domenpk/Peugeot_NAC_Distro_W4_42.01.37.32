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

/**
 *  History:
 *  Date         	Author           		Reason
 *  11.08.2016      Sergiu Leu              (MRNEVSgp#27649) change device creation order to: cdev_add, create_device
 *  12.04.2016      Sergiu Leu				(MRNEVSgp#18980) check f_pos to be not NULL at line 242
 *  13.11.2015      Ariel Ibayan            (OvipRbt#43828) Trigger restart only in case of SYNC_TIMEOUT and ACM_TIMEOUT
 *  05.11.2015      Alin Liteanu            (OvipRbt#43828) Trigger restart only in case of SYNC_TIMEOUT and ACM_TIMEOUT
 *  08.07.2015      Vishal Dhotre           Fix in rtp_tra_read(PR:MRNEVSgp#4846). 
 *  13.11.2014      Dan Dulman              Merged parallel versions
 *  25.09.2014      George Nechifor         added handling of stl error cases
 *  22.07.2014      George Nechifor         check device_create return with IS_ERR and fix variable typo
 *  29.05.2014		Marian Postevca			ntw_traceL should be using internal printing functions and not printk
 */
#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/ctype.h>

#include <linux/kmod_tracing.h>
#include "inc/rtp_mon.h"
#include "inc/conti_config.h"

#include <linux/sched.h>
#include <linux/wait.h>
#include <asm/uaccess.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/spinlock.h>
#include <inc/conti_dbg.h>
#include <asm/atomic.h>
#include <inc/rtp.h>
#include <src/rtp/rtp_parser.h>

#define RMON_TAG      "rtpmon:"
#define RMON_D        KERN_DEBUG RMON_TAG
#define RMON_I        KERN_INFO RMON_TAG
#define RMON_W        KERN_WARNING RMON_TAG
#define RMON_E        KERN_ERR RMON_TAG

#define MOD_TAG     "RTPMON"

#define DBG_TIME_TO_TRIGGER_MAX 1000

static DECLARE_WAIT_QUEUE_HEAD(wait_queue);
static DECLARE_WAIT_QUEUE_HEAD(trace_read_wait_queue);

#define RTP_MON_TRACE_DEFAULT_MESSAGE_INTERVAL 1000
#define RTP_MON_TRACE_DEFAULT_TIME_INTERVAL 60 * HZ /* seconds */

static atomic_t trace_message_interval = ATOMIC_INIT(RTP_MON_TRACE_DEFAULT_MESSAGE_INTERVAL);
static atomic_t trace_time_interval = ATOMIC_INIT(RTP_MON_TRACE_DEFAULT_TIME_INTERVAL);

static atomic_t current_msg_length_transmit_group = ATOMIC_INIT(0);

#define TRACE_FORMAT_BINARY 0
#define TRACE_FORMAT_TEXT   1
static atomic_t trace_format = ATOMIC_INIT(TRACE_FORMAT_BINARY);

static volatile RESTART_REASON restart_reason = RTP_MON_REASON_NO_RESTART;

RTP_BUFFER_PROF_EVENT buffer_space_available[RTP_BUF_IND_AVAIL_LAST];

static DEFINE_SPINLOCK(indicator_lock);

static void rtp_mon_add_stopwatch_value(unsigned int jiffy_interval, unsigned int jiffies_start, RTP_EVENT_TAG_E event_tag, atomic_t *min_time);

void rtp_mon_atomic_update_space_avail(RTP_BUF_INDICATOR_AVAIL indicator_inst, int value)
{
    if (atomic_read(&(buffer_space_available[indicator_inst].event_cnt)) >= value) {
        atomic_set(&(buffer_space_available[indicator_inst].event_cnt), value);
        atomic_set(&(buffer_space_available[indicator_inst].event_ts), jiffies);
    }
}
void rtp_mon_atomic_inc_messages_lost(RTP_BUF_INDICATOR_AVAIL indicator_inst)
{
    if (atomic_read(&(buffer_space_available[indicator_inst].event_cnt)) > 0) {
        atomic_set(&(buffer_space_available[indicator_inst].event_cnt), 0);
    }
    atomic_dec(&(buffer_space_available[indicator_inst].event_cnt));
    atomic_set(&(buffer_space_available[indicator_inst].event_ts), jiffies);
}
static atomic_t stopwatch_start_time = ATOMIC_INIT(INITIAL_JIFFIES);
static atomic_t stopwatch_tag        = ATOMIC_INIT(TAG_UNINITIALIZED);
static atomic_t stopwatch_min_time = ATOMIC_INIT(0);
void rtp_mon_start_stopwatch(RTP_EVENT_TAG_E event_tag)
{
    rtp_mon_stop_stopwatch();

    atomic_set(&stopwatch_tag, event_tag);
    atomic_set(&stopwatch_start_time, jiffies);
}

void rtp_mon_stop_stopwatch(void)
{
    unsigned int jiffy_interval;
    unsigned int saved_value = atomic_read(&stopwatch_start_time);
    unsigned int min_saved_value = atomic_read(&stopwatch_min_time);
    /* if timer is started */
    if (INITIAL_JIFFIES != saved_value) {
        jiffy_interval = jiffies - saved_value;
        if (jiffy_interval > min_saved_value) {
            rtp_mon_add_stopwatch_value(jiffy_interval, saved_value, (RTP_EVENT_TAG_E)atomic_read(&stopwatch_tag), &stopwatch_min_time);
        }
    }
    atomic_set(&stopwatch_start_time, INITIAL_JIFFIES);
}
#define SPI_PROF_SIZE 10
static RTP_PROF_EVENT_TAG spi_int_prof_array[SPI_PROF_SIZE];


static void rtp_mon_add_stopwatch_value(unsigned int jiffy_interval, unsigned int jiffies_start, RTP_EVENT_TAG_E event_tag, atomic_t *min_time)
{
    RTP_PROF_EVENT_TAG tmp_s;
    int tgt_idx;
    /* lock */
    if (jiffy_interval > spi_int_prof_array[SPI_PROF_SIZE - 1].event_ti) {
        spi_int_prof_array[SPI_PROF_SIZE - 1].event_ti = jiffy_interval;
        spi_int_prof_array[SPI_PROF_SIZE - 1].event_ts = jiffies_start;
        spi_int_prof_array[SPI_PROF_SIZE - 1].event_tag = event_tag;
    }
    tgt_idx = SPI_PROF_SIZE - 1;
    while ((tgt_idx > 0) && (spi_int_prof_array[tgt_idx].event_ti > spi_int_prof_array[tgt_idx - 1].event_ti)) {
        memcpy(&tmp_s, &(spi_int_prof_array[tgt_idx]), sizeof(RTP_PROF_EVENT_TAG));
        memcpy(&(spi_int_prof_array[tgt_idx]), &(spi_int_prof_array[tgt_idx - 1]), sizeof(RTP_PROF_EVENT_TAG));
        memcpy(&(spi_int_prof_array[tgt_idx - 1]), &tmp_s, sizeof(RTP_PROF_EVENT_TAG));
        tgt_idx--;
    }
    atomic_set(min_time, spi_int_prof_array[SPI_PROF_SIZE - 1].event_ti);
    /* unlock */
}

int rtp_mon_atomic_inc_channel_messages_lost(char channel_id_inst)
{
    int channel_idx = rtp_get_device_index(channel_id_inst);
    int ret_val = -EINVAL;
    if ((channel_idx >= 0) &&
        (channel_idx < MAX_NUM_CHANNELS)
       ){
        rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_DEVICE_FREE_SPACE + channel_idx);
        ret_val = 0;
    }
    return ret_val;
}

void rtp_mon_increment_indicator(RTP_INDICATOR indicator)
{
    static int consecutive_crc_errors_rtp = 0;
    static int consecutive_crc_errors_stl = 0;
    unsigned long spinlock_flags;

    if ((indicator != RTP_INDICATOR_CRC_OK) && (indicator != RTP_INDICATOR_STL_CRC_OK)) {
        kmod_trace(RMON_W"rtp_mon_increment_indicator %d.\n", indicator);
    }

    spin_lock_irqsave(&indicator_lock, spinlock_flags);
    switch(indicator) {
        case RTP_INDICATOR_CRC_ERR:
            consecutive_crc_errors_rtp ++;
            break;
        case RTP_INDICATOR_CRC_OK:
            consecutive_crc_errors_rtp = 0;
            break;
        case RTP_INDICATOR_STL_CRC_ERR:
            consecutive_crc_errors_stl ++;
            break;
        case RTP_INDICATOR_STL_CRC_OK:
            consecutive_crc_errors_stl = 0;
            break;
        case RTP_INDICATOR_RESYNC_TRIGGERED:
            break;
        case RTP_INDICATOR_SYNC_TIMEOUT:
            restart_reason = RTP_MON_REASON_RTP_SYNC_TIMEOUT;
            wake_up_interruptible(&wait_queue);
            break;
        case RTP_INDICATOR_STL_ACM_TIMEOUT:
            restart_reason = RTP_MON_REASON_STL_ACM_TIMEOUT;
            wake_up_interruptible(&wait_queue);
            break;
        case RTP_INDICATOR_STL_ACM_DISCONNECT:  /* fall through */
        case RTP_INDICATOR_LAST:
            break;
    }
    spin_unlock_irqrestore(&indicator_lock, spinlock_flags);
}

CHANNEL_PROF_DATA channel_indicators[MAX_NUM_CHANNELS + 1]; /* we use last one for the grand total */

void rtp_mon_increment_channel_indicator(RTP_CHANNEL_INDICATOR indicator, int channel)
{
    int channel_idx;

    channel_idx = rtp_get_device_index(channel);

    if (indicator < RTP_CHAN_IND_LAST) {
        /* if channel is valid increment channel specific counter */
        if ((channel_idx >= 0) &&
            (channel_idx < MAX_NUM_CHANNELS)
            ) {
            atomic_inc(&(channel_indicators[channel_idx].indicator[indicator]));
        }
        /* even if channel was not valid increment total counter */
        atomic_inc(&(channel_indicators[CHANNEL_TOTAL_IDX].indicator[indicator]));
    }
    else {
        kmod_trace(RMON_W"rtp_mon_inc_chan_ind indicator inval %d -> %d for %d\n", channel, channel_idx, indicator);
    }
}

static int rtp_mon_open(struct inode *i,struct file *f)
{
    return 0; /* success */
}

static int rtp_mon_close(struct inode *i,struct file *f)
{
    return 0; /* success */
}



static ssize_t rtp_mon_read(struct file *f,char *buf,size_t count,loff_t *f_pos)
{
    ssize_t retval;
    RESTART_REASON restart_reason_read;
    unsigned long spinlock_flags;

    kmod_trace(RMON_D"rtp_mon_read %d %lld.\n", count, ((NULL == f_pos) ? ((loff_t)-1) : (*f_pos)));

    do
    {
    	retval = wait_event_interruptible_timeout(wait_queue, restart_reason != RTP_MON_REASON_NO_RESTART, msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
    }while( retval <= 0 );

    if (retval > 0) {
        spin_lock_irqsave(&indicator_lock, spinlock_flags);
        restart_reason_read = restart_reason;
        spin_unlock_irqrestore(&indicator_lock, spinlock_flags);

        if (restart_reason_read != RTP_MON_REASON_NO_RESTART) {
            if ((NULL != f_pos) && (*f_pos == 0)) {
                if (0 != copy_to_user(buf, (void *)&restart_reason_read, sizeof(restart_reason_read))) {
                    retval = 0; /* there are bytes that were not copied */
                }
                else {
                    retval = sizeof(restart_reason_read);
                    *f_pos = sizeof(restart_reason_read); /* change the file pointer */
                    kmod_trace(RMON_W"rtp_mon_read reason %d.\n", restart_reason_read);
                }
            }
            else {
                retval = 0; /* data already read */
            }

        }
        else {
            retval = 0;
        }
    }
    kmod_traceL(RMON_D"rtp_mon_read returning %d.\n", retval);
    return retval;
}

static ssize_t rtp_mon_write( struct file *f, const char *buf, size_t count, loff_t *f_pos)
{
    RTP_MONITOR_COMMAND_BLOCK cr_command;
    char *command_raw_access = (char*)&cr_command;
    int i;
    size_t retVal = count;
    kmod_trace(RMON_D"rtp_mon_write %d.\n", count);
    while (count >= sizeof(RTP_MONITOR_COMMAND_BLOCK)) {
        kmod_trace(RMON_D"rtp_mon_write looping for %d.\n", count);
        /* we have enough for a command */
        if (0 == copy_from_user((void *)&cr_command, buf, sizeof(cr_command))) {
            if (cr_command.command > RTP_MON_COMMAND_LAST) {
                kmod_trace(RMON_D"rtp_mon_write converting\n");
                /* try to convert from string expecting: 12 byte long string*/
                for (i = 0; i < sizeof(cr_command); i++) {
                    cdbg_info(MOD_TAG, "rtp_mon_write converting %d %c\n", i, command_raw_access[i]);
                    if (command_raw_access[i] == ' ') {
                        command_raw_access[i] = '\0';
                    }
                    else if (isdigit(command_raw_access[i])) {
                        command_raw_access[i] -= '0';
                    }
                    else {
                        cr_command.command = RTP_MON_COMMAND_IGNORE;
                        kmod_trace(RMON_W"rtp_mon_write converting breakin %d %c\n", i, command_raw_access[i]);
                        /* ignore command because we failed to convert it */
                        break;
                    }
                }
            }
            kmod_trace(RMON_D"rtp_mon_write executing %d %d %d\n", cr_command.command, cr_command.data.error_type, cr_command.data.times_to_trigger);
            if (cr_command.command == RTP_MON_COMMAND_TRIGGER_ERROR) {
                if ((cr_command.data.error_type < RTP_INDICATOR_LAST) &&
                    (cr_command.data.times_to_trigger < DBG_TIME_TO_TRIGGER_MAX)) {

                    for (i = 0; i < cr_command.data.times_to_trigger; i++) {
                        rtp_mon_increment_indicator(cr_command.data.error_type);
                    }
                }
                else {
                    kmod_trace(RMON_W"rtp_mon_write sanity checking failed\n");
                }
            }
        }
        else {
            kmod_trace(RMON_W"rtp_mon_write cfo ret !0\n");
        }
        buf += sizeof(RTP_MONITOR_COMMAND_BLOCK);
        count -= sizeof(RTP_MONITOR_COMMAND_BLOCK);
    }
    if (count > 0) {
        /* we have leftover bytes which are discarded */
    }
    kmod_trace(RMON_D"rtp_mon_write done %d\n", retVal);
    return retVal;
}

typedef struct {
    int last_messages_sent;
    int last_messages_rcvd;
    unsigned long last_jiffies;
    char *read_buffer;
    int read_buffer_data_size;
} rtp_trace_file_data;

#define READ_BUFFER_SIZE 6000

static int rtp_tra_open(struct inode *i,struct file *f)
{
    int ret_val = 0;
    if (NULL != f) {
        rtp_trace_file_data *p_file_ts;
        p_file_ts = (rtp_trace_file_data*)kzalloc(sizeof(rtp_trace_file_data), GFP_KERNEL);
        if (NULL != p_file_ts) {
            p_file_ts->read_buffer = (char *)kmalloc(READ_BUFFER_SIZE, GFP_KERNEL);
            if (NULL == p_file_ts->read_buffer) {
                kfree(p_file_ts);
                p_file_ts = NULL;
                ret_val = -ENOMEM;
            }
        }
        else {
            ret_val = -ENOMEM;
        }
        f->private_data = (void*)p_file_ts;
    }
    else {
        ret_val = -EINVAL;
    }
    return ret_val; /* success */
}

static int rtp_tra_close(struct inode *i,struct file *f)
{
    int ret_val = 0;
    if (NULL != f) {
        rtp_trace_file_data *p_file_data = (rtp_trace_file_data*)(f->private_data);
        if (NULL != p_file_data->read_buffer) {
            kfree(p_file_data->read_buffer);
        }
        kfree(f->private_data);
    }
    else {
        ret_val = -EINVAL;
    }
    return ret_val; /* success */
}

#define RTP_DEV_NAME_MAX 20
#define TRACE_TEXT_MAX_LINE_SIZE 120
#define TRACE_ITEM_MAX_SIZE 40

static void str_rtrim(char *str)
{
    int str_len;
    char *last_char;
    if (NULL != str) {
        str_len = strlen(str);
        if (str_len > 0) {
            last_char = str + str_len - 1;
            while (isspace(*last_char) && (last_char >= str)) {
                *last_char = '\0';
                last_char--;
            }
        }
    }
}

typedef struct {
    RTP_BUF_INDICATOR_AVAIL indicator;
    int is_min_space_recorded;
    const char *name;
} RTP_BUF_IND_INFO;

RTP_BUF_IND_INFO buffer_info[] = {
    {RTP_BUF_IND_ISR_FIFO_MIN_BYTES_AVAIL,         1, "ISR_FIFO_MIN_BYTES_AVAIL"},
    {RTP_BUF_IND_RECEIVE_FIFO_MIN_BYTES_AVAIL,     1, "RECEIVE_FIFO_MIN_BYTES_AVAIL"},
    {RTP_BUF_IND_DEVICE_FREE_SPACE,                1, "DEVICE_FREE_SPACE"},
    {RTP_BUF_IND_STL_RX_KFIFO_MIN_BYTES_AVAIL,     1, "STL_RX_KFIFO_MIN_BYTES_AVAIL"},
    {RTP_BUF_IND_STL_PARSER_FIFO_MIN_BYTES_AVAIL,  1, "STL_PARSER_FIFO_MIN_BYTES_AVAIL"},
    {RTP_BUF_IND_PQMGR_RECEIVE_MESSAGES_LOST,      0, "PQMGR_RECEIVE_MESSAGES_LOST"},
    {RTP_BUF_IND_PQMGR_PRETRANS_MESSAGES_LOST,     0, "PQMGR_PRETRANS_MESSAGES_LOST"},
    {RTP_BUF_IND_PQMGR_TRANS_MESSAGES_LOST,        0, "PQMGR_TRANS_MESSAGES_LOST"},
    {RTP_BUF_IND_PQMGR_STL_PRETRANS_MESSAGES_LOST, 0, "PQMGR_STL_PRETRANS_MESSAGES_LOST"},
    {RTP_BUF_IND_USB_ACM_MESSAGES_LOST,            0, "USB_ACM_MESSAGES_LOST"}
};

static int get_buffer_info(RTP_BUF_INDICATOR_AVAIL indicator, int *is_min_space, char *name, size_t buffer_size)
{
    int i;
    int ret_val = -EINVAL;
    char channel_id;
    size_t static_text_size;

    if ((indicator >= RTP_BUF_IND_DEVICE_FREE_SPACE) &&
        (indicator <= RTP_BUF_IND_DEVICE_FREE_SPACE_LAST)) {
        strncpy(name, "DEVICE_FREE_SPACE-", buffer_size - 1);
        name[buffer_size - 1] = '\0';
        static_text_size = strlen(name);
        ret_val = rtp_get_device_info(indicator - RTP_BUF_IND_DEVICE_FREE_SPACE, &channel_id, name + static_text_size, buffer_size - static_text_size);
        *is_min_space = 1;
    }
    /* if buffer info was not found */
    if (ret_val != 0) {
        for (i = 0; i < sizeof(buffer_info)/sizeof(buffer_info[0]); i++) {
            if (indicator == buffer_info[i].indicator) {
                *is_min_space = buffer_info[i].is_min_space_recorded;
                strncpy(name, buffer_info[i].name, buffer_size);
                name[buffer_size - 1] = '\0';
                ret_val = 0;
                break;
            }
        }
    }
    return ret_val;
}
static void add_to_internal_buffer(rtp_trace_file_data* file_data, const char *string_line) {
    size_t line_length = strlen(string_line);
    if (READ_BUFFER_SIZE - file_data->read_buffer_data_size >= line_length + 1) { /* add newline */
        memcpy(file_data->read_buffer + file_data->read_buffer_data_size, string_line, line_length);
        file_data->read_buffer_data_size += line_length;
        file_data->read_buffer[file_data->read_buffer_data_size] = '\n';
        file_data->read_buffer_data_size++;
        /* no /0 at the end since read is based on size */
    }
    else {
        kmod_trace(RMON_W"Add string out of space N=%d A=%d",line_length + 1, READ_BUFFER_SIZE - file_data->read_buffer_data_size);
    }
}

void print_jiffies(char *jiffies_str, size_t str_len, unsigned long jiffies_val)
{
    struct timeval time_val;
    if (0 == jiffies_val) {
        strncpy(jiffies_str, "N/A", str_len - 1);
        jiffies_str[str_len - 1] = '\0';
    }
    else {
        jiffies_to_timeval(jiffies_val - INITIAL_JIFFIES, &time_val);
        snprintf(jiffies_str, str_len, "%ld.%06ld", time_val.tv_sec, time_val.tv_usec);
    }
}
void print_space_avail(char *space_avail_str, size_t str_len, int space_avail)
{
    if (RTP_MON_LOST_MESSAGES(space_avail) > 0) {
        /* if we have lost messages print them instead of buffer free space */
        snprintf(space_avail_str, str_len, "OWF:%d", RTP_MON_LOST_MESSAGES(space_avail));
    }
    else {
        if (RTP_MON_MAX_FREE_SPACE == space_avail) {
            strncpy(space_avail_str,"No Msg", str_len - 1);
            space_avail_str[str_len - 1] = '\0';
        }
        else {
            snprintf(space_avail_str, str_len, "%d", RTP_MON_FREE_SPACE(space_avail));
        }
    }
}

static ssize_t rtp_tra_read(struct file *f,char *buf,size_t count,loff_t *f_pos)
{
    atomic_t *p_total_sent = &(channel_indicators[CHANNEL_TOTAL_IDX].indicator[RTP_CHAN_IND_FRAME_SENT]);
    atomic_t *p_total_rcvd = &(channel_indicators[CHANNEL_TOTAL_IDX].indicator[RTP_CHAN_IND_FRAME_RCVD]);
    rtp_trace_file_data *p_file_ts = (rtp_trace_file_data*)f->private_data;
    int retval = 0;

    kmod_trace(RMON_D"rtp_tra_read");
    if (0 == *f_pos) { /* reading all data so first generate it */
    	do
    	    {
    			retval = wait_event_interruptible_timeout(trace_read_wait_queue,
    					(atomic_read(p_total_sent) - p_file_ts->last_messages_sent >= atomic_read(&trace_message_interval)) ||
    		            (atomic_read(p_total_rcvd) - p_file_ts->last_messages_rcvd >= atomic_read(&trace_message_interval)) ||
    		            (jiffies - p_file_ts->last_jiffies >= atomic_read(&trace_time_interval)),
    		            msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
    	    }while( retval <= 0 );


        kmod_trace(RMON_D"waitevent returned %d because S=%d>%d R=%d>%d J=%lu>%d ", retval, atomic_read(p_total_sent) - p_file_ts->last_messages_sent, atomic_read(&trace_message_interval), atomic_read(p_total_rcvd) - p_file_ts->last_messages_rcvd, atomic_read(&trace_message_interval), jiffies - p_file_ts->last_jiffies, atomic_read(&trace_time_interval));

        p_file_ts->last_messages_sent = atomic_read(p_total_sent);
        p_file_ts->last_messages_rcvd = atomic_read(p_total_rcvd);
        p_file_ts->last_jiffies = jiffies;

        if (retval > 0) {
            int output_mode = atomic_read(&trace_format);
            int i,j;
            int desired_type;
            int info_ret;
            char channel_id;

	        retval = 0; /* so that it enters the if that is lower */
	    
            if (TRACE_FORMAT_BINARY == output_mode) {
                RTP_TRACE_BIN_DATA *bin_out_data = (RTP_TRACE_BIN_DATA *)(p_file_ts->read_buffer);

                kmod_traceL(RMON_D"printing binary");
                bin_out_data->is_sync_finished      = rtp_admin_get_sync_state();
                bin_out_data->seconds_since_startup = get_time_since_boot();
                bin_out_data->frames_sent           = get_frames_sent();
                bin_out_data->retries_sent          = get_retries_sent();
                bin_out_data->nacks_sent            = get_nacks_sent();
                bin_out_data->resyncs               = get_resyncs();
                bin_out_data->frames_rcvd           = get_frames_received();
                bin_out_data->retries_rcvd          = get_retries_received();
                bin_out_data->nacks_rcvd            = get_nacks_received();

                i = 0;
                do {
                    info_ret = rtp_get_device_info(i, &channel_id, NULL, 0);
                    if (0 == info_ret) { /* got device info */
                        bin_out_data->channel_data[i].id = channel_id;
                        for (j = 0; j < RTP_CHAN_IND_LAST; j++) {
                            bin_out_data->channel_data[i].indicators.indicator[j] = atomic_read(&(channel_indicators[i].indicator[j]));
                        }
                        i++;
                    }
                } while (0 == info_ret); /* no more devices */
                bin_out_data->num_channels = i;
                for (j = 0; j < RTP_CHAN_IND_LAST; j++) {
                    bin_out_data->channel_data[CHANNEL_TOTAL_IDX].indicators.indicator[j] = atomic_read(&(channel_indicators[CHANNEL_TOTAL_IDX].indicator[j]));
                }
                for (i = 0; i < RTP_BUF_IND_AVAIL_LAST; i++) {
                    if ((i >= RTP_BUF_IND_DEVICE_FREE_SPACE) && (i <= RTP_BUF_IND_DEVICE_FREE_SPACE_LAST)) {
                        if ((i - RTP_BUF_IND_DEVICE_FREE_SPACE) < bin_out_data->num_channels) {
                            bin_out_data->buffer_prof_data[i].channel_id = bin_out_data->channel_data[i - RTP_BUF_IND_DEVICE_FREE_SPACE].id;
                        }
                        else {
                            bin_out_data->buffer_prof_data[i].channel_id = CHANNEL_DATA_NOT_VALID;
                        }
                    } else {
                        bin_out_data->buffer_prof_data[i].channel_id = CHANNEL_DATA_NOT_RELEVANT;
                    }
                    bin_out_data->buffer_prof_data[i].event_cnt = atomic_read(&(buffer_space_available[i].event_cnt));
                    bin_out_data->buffer_prof_data[i].event_ts = atomic_read(&(buffer_space_available[i].event_ts));
                }

                p_file_ts->read_buffer_data_size = sizeof(RTP_TRACE_BIN_DATA);
            }
            if (TRACE_FORMAT_TEXT == output_mode) {
                /* text output format */
                /* first message statistics followed by buffer statistics */
                /* Channel TxFrames TxRetries TxAck TxNack RxFrames RxRetries RxAck RxNack
                 * vuc_can 10       10        10    10     10       10        10    10
                 * ...
                 * TOTAL   100      100       100   100    100      100       100   100
                 *
                 * BufferName              MininumFree   MinimumFreeTimestamp
                 * isr_kfifo_rtp           100           jiffies
                 * ...
                 * BufferName              MessagesLost  LastMessageLostTimestamp
                 * isr_kfifo_rtp           0             jiffies
                 * ...
                 */
                /*                                              000000000011111111112222222222333333333344444444445555555555666666666677777777778
                 *                                              012345678901234567890123456789012345678901234567890123456789012345678901234567890 */
                int column_index[] =                           {0,                18,      27,       37,    44,   50,      59,       69,    76,   -1};
                static const char *message_statistics_header = "Channel           TxFrames TxRetries TxNack TxAck RxFrames RxRetries RxNack RxAck";
                static const char *buffer_tracing_header     = "BufferName                 MininumFree      MinimumFreeTimestamp";
                static const char *buffer_lost_header        = "BufferName                 MessagesLost     LastMessageLostTimestamp";
                static const char *shared_pool_header        = "SharedPoolName             1k_Avail  512b_Avail   256b_Avail         128b_Avail";
                static const char *spi_int_header            = "Duration          Timestamp          Type";
                char device_name[RTP_DEV_NAME_MAX];
                char trace_line[TRACE_TEXT_MAX_LINE_SIZE];
                char trace_item[TRACE_ITEM_MAX_SIZE];
                int indicator_value;
                unsigned long indicator_timestamp;
                SHARED_POOL_MAP_USAGE pool_map_usage_arr[10];
                int pool_map_count;

                kmod_trace(RMON_D"printing text in a %d byte buf", count);

                add_to_internal_buffer(p_file_ts, message_statistics_header);
                i = 0;
                do {
                    info_ret = rtp_get_device_info(i, &channel_id, device_name, sizeof(device_name));
                    if (0 == info_ret) { /* got device info */
                        memset(trace_line, ' ', sizeof(trace_line));
                        trace_line[sizeof(trace_line) - 1] = '\0';
                        snprintf(trace_item, TRACE_ITEM_MAX_SIZE, "0x%02x - %s ", channel_id, device_name);
                        memcpy(trace_line + column_index[0], trace_item, strlen(trace_item));
                        for (j = 0; j < RTP_CHAN_IND_LAST; j++) {
                            int indicator_value = atomic_read(&(channel_indicators[i].indicator[j]));
                            snprintf(trace_item, TRACE_ITEM_MAX_SIZE, "%4d", indicator_value);
                            if (column_index[1 + j] < TRACE_TEXT_MAX_LINE_SIZE) {
                                memcpy(trace_line + column_index[1 + j], trace_item, strlen(trace_item));
                            }
                        }
                        trace_line[sizeof(trace_line) - 1] = '\0'; /* in case someone overflowed it */
                        str_rtrim(trace_line);
                        add_to_internal_buffer(p_file_ts, trace_line);
                        i++;
                    }
                } while (0 == info_ret); /* no more devices */
                memset(trace_line, ' ', sizeof(trace_line));
                trace_line[sizeof(trace_line) - 1] = '\0';
                strncpy(trace_item, "TOTAL", TRACE_ITEM_MAX_SIZE);
                memcpy(trace_line + column_index[0], trace_item, strlen(trace_item));
                for (j = 0; j < RTP_CHAN_IND_LAST; j++) {
                    indicator_value = atomic_read(&(channel_indicators[CHANNEL_TOTAL_IDX].indicator[j]));
                    snprintf(trace_item, TRACE_ITEM_MAX_SIZE, "%4d", indicator_value);
                    if (column_index[1 + j] < TRACE_TEXT_MAX_LINE_SIZE) {
                        memcpy(trace_line + column_index[1 + j], trace_item, strlen(trace_item));
                    }
                }
                trace_line[sizeof(trace_line) - 1] = '\0'; /* in case someone overflowed it */
                str_rtrim(trace_line);
                add_to_internal_buffer(p_file_ts, trace_line);
                for (desired_type = 0; desired_type <= 1; desired_type++) {
                    if (0 == desired_type) {
                        add_to_internal_buffer(p_file_ts, buffer_lost_header);
                    }
                    else {
                        add_to_internal_buffer(p_file_ts, buffer_tracing_header);
                    }
                    for (i = 0; i < RTP_BUF_IND_AVAIL_LAST; i++) {
                        int indicator_is_min_space = 0;
                        info_ret = get_buffer_info(i, &indicator_is_min_space, trace_item, TRACE_ITEM_MAX_SIZE);
                        if ((0 == info_ret) && (desired_type == indicator_is_min_space)) {
                            memset(trace_line, ' ', sizeof(trace_line));
                            trace_line[sizeof(trace_line) - 1] = '\0';
                            indicator_value = atomic_read(&(buffer_space_available[i].event_cnt));
                            indicator_timestamp = atomic_read(&(buffer_space_available[i].event_ts));
                            memcpy(trace_line + column_index[0], trace_item, strlen(trace_item));
                            print_space_avail(trace_item, TRACE_ITEM_MAX_SIZE, indicator_value);
                            memcpy(trace_line + column_index[3], trace_item, strlen(trace_item));
                            print_jiffies(trace_item, TRACE_ITEM_MAX_SIZE, indicator_timestamp);

                            memcpy(trace_line + column_index[5], trace_item, strlen(trace_item));
                            trace_line[sizeof(trace_line) - 1] = '\0'; /* in case someone overflowed it */
                            str_rtrim(trace_line);
                            add_to_internal_buffer(p_file_ts, trace_line);
                        }
                    }
                }
                add_to_internal_buffer(p_file_ts, shared_pool_header);
                pool_map_count = shpGetUsage(pool_map_usage_arr, 10);
                if (pool_map_count > 0) {
                    for (i = 0; i < pool_map_count; i++) {
                        snprintf(trace_line, TRACE_TEXT_MAX_LINE_SIZE, "%-30s%2d%10c%2d%10c%2d%10c%2d",pool_map_usage_arr[i].pool_name, pool_map_usage_arr[i].pool_msg_avail[0], ' ',
                                pool_map_usage_arr[i].pool_msg_avail[1], ' ', pool_map_usage_arr[i].pool_msg_avail[2], ' ', pool_map_usage_arr[i].pool_msg_avail[3]);
                        add_to_internal_buffer(p_file_ts, trace_line);
                    }
                }
                add_to_internal_buffer(p_file_ts, spi_int_header);
                for (i = 0; i < SPI_PROF_SIZE; i++) {
                    struct timeval time_interval;
                    struct timeval time_stamp;
                    jiffies_to_timeval(spi_int_prof_array[i].event_ti, &time_interval);
                    jiffies_to_timeval(spi_int_prof_array[i].event_ts - INITIAL_JIFFIES, &time_stamp);
                    snprintf(trace_line, TRACE_TEXT_MAX_LINE_SIZE, "%3ld.%06ld%10c%3ld.%06ld%10c%2d",time_interval.tv_sec,time_interval.tv_usec, ' ', time_stamp.tv_sec, time_stamp.tv_usec, ' ', spi_int_prof_array[i].event_tag);
                    add_to_internal_buffer(p_file_ts, trace_line);
                }
                snprintf(trace_line, TRACE_TEXT_MAX_LINE_SIZE, "RTP_Connected-%d RTP_Running_for-%lus RTP_Tx-%lu, RTP_RETx-%lu RTP_NACKs-%lu", rtp_admin_get_sync_state(), get_time_since_boot(), get_frames_sent(), get_retries_sent(), get_nacks_sent());
                add_to_internal_buffer(p_file_ts, trace_line);

                snprintf(trace_line, TRACE_TEXT_MAX_LINE_SIZE, "RTP_Resyncs-%lu RTP_Rx-%lu RTP_RETRx-%lu, RTP_RxNACKs-%lu", get_resyncs(), get_frames_received(), get_retries_received(), get_nacks_received());
                add_to_internal_buffer(p_file_ts, trace_line);
            }
        }
        kmod_trace(RMON_D"rtp_tra_read fbuf has %d bytes\n", p_file_ts->read_buffer_data_size);
    }
    /* now we should have all the data in the internal buffer */

    if (0 == retval) {
        int data_amount = count;
        if (data_amount > p_file_ts->read_buffer_data_size - (*f_pos)) {
            data_amount = p_file_ts->read_buffer_data_size - (*f_pos);
        }
        retval = copy_to_user(buf, p_file_ts->read_buffer + (*f_pos), data_amount);
        kmod_trace(RMON_D"rtp_tra_read copy_to_user(%p,%p+%lld,%d) returned %d\n",buf, p_file_ts->read_buffer, *f_pos, data_amount, retval);
        if (0 != retval) {
            retval = -EFAULT;
        }
        else {
            retval = data_amount;
            (*f_pos) += data_amount;
            if (p_file_ts->read_buffer_data_size == *f_pos) {
                (*f_pos) = 0;
                p_file_ts->read_buffer_data_size = 0;
                /* done reading current, buffer, next time regenerate data */
            }
        }
    }

    kmod_trace(RMON_D"rtp_tra_read returning %d bytes\n", retval);
    return retval;
}

#define MAX_TRA_CMD_SIZE 40

static int iscommand(char *command, char *long_name, char *short_name)
{
    int ret_val = 0;
    if ((strcmp(command, long_name) == 0) || (strcmp(command, short_name) == 0)) {
        ret_val = 1;
    }
    return ret_val;
}

void rtp_mon_trigger_read(void)
{
    wake_up_interruptible(&trace_read_wait_queue);
}

static ssize_t rtp_tra_write( struct file *f, const char *buf, size_t count, loff_t *f_pos)
{
    char command[MAX_TRA_CMD_SIZE];
    unsigned long copy_ret;
    char *value;
    long time_interval_sec;
    long message_interval;
    ssize_t ret_val = 0;

    kmod_trace(RMON_D"rtp_tra_write %d bytes\n", count);
    if (count > MAX_TRA_CMD_SIZE) {
        count = MAX_TRA_CMD_SIZE;
    }
    copy_ret = copy_from_user(command, buf, count);
    if (count < MAX_TRA_CMD_SIZE) {
        command[count] = '\0';
    }
    command[MAX_TRA_CMD_SIZE - 1] = '\0';
    str_rtrim(command);

    value = strchr(command,'=');
    if (NULL != value) {
        kmod_trace(RMON_D"checking pointers %p = %p \n", command, value);
        (*value) = '\0';
        value++; /* go to next character */

        kmod_trace(RMON_D"checking for %s = %s command\n", command, value);
        ret_val = -EINVAL;
        if (iscommand(command, "output", "o")) {
            if (iscommand(value, "binary", "b")) {
                atomic_set(&trace_format, TRACE_FORMAT_BINARY);
                kmod_trace(RMON_D"rtp_tra_write selecting out=bin\n");
                ret_val = 0;
            }
            if (iscommand(value, "text", "t")) {
                atomic_set(&trace_format, TRACE_FORMAT_TEXT);
                kmod_trace(RMON_D"rtp_tra_write selecting out=text\n");
                ret_val = 0;
            }
        }
        if (iscommand(command, "timeinterval", "t")) {
            ret_val = kstrtol(value, 10, &time_interval_sec);
            atomic_set(&trace_time_interval, time_interval_sec * HZ);
            kmod_trace(RMON_D"rtp_tra_write selecting timeint=%ld\n", time_interval_sec);
            wake_up_interruptible(&trace_read_wait_queue);
        }
        if (iscommand(command, "messageinterval", "m")) {
            ret_val = kstrtol(value, 10, &message_interval);
            atomic_set(&trace_message_interval, message_interval);
            kmod_trace(RMON_D"rtp_tra_write selecting msgint=%ld\n", message_interval);
            wake_up_interruptible(&trace_read_wait_queue);
        }
        if (0 == ret_val) {
            ret_val = count;
        }
        /* *f_pos += count; */
        /* use f_pos only for reading, writing is only for config */
    }
    else {
        kmod_trace(RMON_W"no \"=\" found in the command\n");
    }
    kmod_trace(RMON_D"rtp_tra_write returning %d bytes\n", ret_val);
    return ret_val;
}

static struct cdev c_dev_err;
static struct cdev c_dev_tra;

static struct file_operations rtp_mon_fops = {
    .owner = THIS_MODULE,
    .open = rtp_mon_open,
    .release = rtp_mon_close,
    .read = rtp_mon_read,
    .write = rtp_mon_write,
};

static struct file_operations rtp_tra_fops = {
    .owner = THIS_MODULE,
    .open = rtp_tra_open,
    .release = rtp_tra_close,
    .read = rtp_tra_read,
    .write = rtp_tra_write,
};

int rtp_mon_init(struct class *vuc_class, dev_t vuc_region, int minor_base, int *p_minor)
{
    int vuc_major;
    dev_t rtp_error_dev, rtp_trace_dev;
    int i, j;

    kmod_trace(RMON_D"Initializing rtp monitor module");

    for (i = 0; i < RTP_BUF_IND_AVAIL_LAST; i++)
    {
        atomic_set(&(buffer_space_available[i].event_cnt), RTP_MON_MAX_FREE_SPACE);
        atomic_set(&(buffer_space_available[i].event_ts), 0);
    }

    for (i = 0; i < MAX_NUM_CHANNELS + 1; i++)
    {
        for (j = 0; j < RTP_CHAN_IND_LAST; j++)
        {
            atomic_set(&(channel_indicators[i].indicator[j]), 0);
        }
    }

    vuc_major = MAJOR(vuc_region);
    rtp_error_dev = MKDEV(vuc_major, minor_base + *p_minor);

    cdev_init( &c_dev_err, &rtp_mon_fops );
    if( cdev_add( &c_dev_err, rtp_error_dev, 1 ) == -1)
    {
        kmod_trace(RMON_W"Error device addition failed\n" );
        device_destroy( vuc_class, rtp_error_dev );
        return -1;
    }

    if( IS_ERR(device_create( vuc_class, NULL, rtp_error_dev, NULL, RTP_MON_DEV_NAME )))
	{
		kmod_trace(RMON_W"Error device creation failed\n" );
		return -1;
	}

    (*p_minor)++;
    rtp_trace_dev = MKDEV(vuc_major, minor_base + *p_minor);

    cdev_init( &c_dev_tra, &rtp_tra_fops );
    if( cdev_add( &c_dev_tra, rtp_trace_dev, 1 ) == -1)
    {
        kmod_trace(RMON_W"Trace device addition failed\n" );
        device_destroy( vuc_class, rtp_trace_dev );
        return 0;
    }

    if( IS_ERR(device_create( vuc_class, NULL, rtp_trace_dev, NULL, RTP_TRA_DEV_NAME )))
	{
		kmod_trace(RMON_W"Trace device creation failed\n" );
		return 0; /* error device initializtion is successfully finished */
		/* error device is more important than trace device */
	}

    (*p_minor)++;

    return 0;
}

void rtp_mon_set_length( int value )
{
	atomic_set(&current_msg_length_transmit_group,value);
}

int rtp_mon_get_tx_length(void)
{
	return atomic_read(&current_msg_length_transmit_group);
}
