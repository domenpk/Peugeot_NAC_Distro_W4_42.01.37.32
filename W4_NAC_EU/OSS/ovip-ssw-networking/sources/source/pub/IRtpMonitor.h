/* ************************************************************************
 * Copyright (c) Continental AG and subsidiaries 2015.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
* ************************************************************************/


/**
@file     IRtpMonitor.h
@brief    This file is an interface file to the rtp_error end rtp_trace linux devices.
@par      Project: PSA OVIP
@par      SW Component: Networking
@par      SW Package: Kernelmodules
@author   George Nechifor
@par      Configuration Management:
@verbatim
    %derived_by: uids2159 %
    %full_filespec: IRtpMonitor.h-1:incl:OvipIas#4 %
    %version: 1 %
    %date_created: Tue Mar  6 12:19:41 2018 %
@endverbatim

@todo     none
*/

#ifndef __IRTP_MONITOR_H__
#define __IRTP_MONITOR_H__

/**
@addtogroup RTP_Monitor
*   @{
*/


/**** MACROS *************************************************************/

/**
@brief  maximum number of rtp-stl channels
*/
#define MAX_NUM_CHANNELS 30

/**
@brief  index of the pseudochannel that summarizes all data
*/
#define CHANNEL_TOTAL_IDX MAX_NUM_CHANNELS

/**
@brief  maximum number of rtp-stl channels
*/
#define RTP_DEVICE_NUMBER MAX_NUM_CHANNELS

/**
@brief  macro that returns the number of messages lost on a buffer.
        messages lost are recorded in negative values
*/
#define  RTP_MON_LOST_MESSAGES(value) ((value)<0?-(value):0)

/**
@brief  macro that returns the minimum bytes of free space recorded in a buffer
        bytes of free space are recorded in positive numbers.
*/
#define  RTP_MON_FREE_SPACE(value)    ((value)>=0?(value):0)

/**
@brief  initial value for the bytes of free space
        bytes of free space are recorded in positive numbers.
*/
#define  RTP_MON_MAX_FREE_SPACE 0xFFFF

/**
@brief  channel id key value to report that channel data is not relevant for current buffer
*/
#define CHANNEL_DATA_NOT_RELEVANT 257

/**
@brief  channel id key value to report that channel data is not valid for current buffer
*/
#define CHANNEL_DATA_NOT_VALID 258

/**
@brief  rtp error monitor device name
*/
#define RTP_MON_DEV_NAME                "rtp_error"

/**
@brief  rtp error monitor device full path
*/
#define RTP_ERROR_FILE_PATH_AND_NAME    "/dev/"RTP_MON_DEV_NAME

/**
@brief  rtp trace device name
*/
#define RTP_TRA_DEV_NAME                "rtp_trace"

/**
@brief  rtp trace device full path
*/
#define RTP_TRACE_FILE_PATH_AND_NAME    "/dev/"RTP_TRA_DEV_NAME


/**** TYPEDEFS ***********************************************************/

/**
@brief      rtp error indicators used for simulating events on the rtp_error device.
@warning    keep RTP_INDICATOR_LAST at the last position
*/
typedef enum {
    RTP_INDICATOR_CRC_ERR,           /*!< crc error indication on a rtp message */
    RTP_INDICATOR_CRC_OK,            /*!< crc ok indication on a rtp message */
    RTP_INDICATOR_STL_CRC_ERR,       /*!< crc error indication on a stl message */
    RTP_INDICATOR_STL_CRC_OK,        /*!< crc ok indication on a stl message */
    RTP_INDICATOR_RESYNC_TRIGGERED,  /*!< resync indication on the rtp communication */
    RTP_INDICATOR_SYNC_TIMEOUT,      /*!< sync simeout indication on the rtp communication */
    RTP_INDICATOR_STL_ACM_DISCONNECT,/*!< stl acm usb driver disconnect indication */
    RTP_INDICATOR_STL_ACM_TIMEOUT,   /*!< stl usb acm driver has timed-out when connecting to RAP USB */
    RTP_INDICATOR_LAST
} RTP_INDICATOR;

/**
@brief      indexes in the array of channel data to indicate different types of messages on a channel.
@warning    keep RTP_CHAN_IND_LAST at the last position
*/
typedef enum {
    RTP_CHAN_IND_FRAME_SENT,  /*!< frames sent */
    RTP_CHAN_IND_RETRY_SENT,  /*!< repeated frames sent */
    RTP_CHAN_IND_NACK_SENT,   /*!< NACK frames sent */
    RTP_CHAN_IND_ACK_SENT,    /*!< ACK frames sent */
    RTP_CHAN_IND_FRAME_RCVD,  /*!< frames received */
    RTP_CHAN_IND_RETRY_RCVD,  /*!< frames received with same SN */
    RTP_CHAN_IND_NACK_RCVD,   /*!< NACK frames received */
    RTP_CHAN_IND_ACK_RCVD,    /*!< ACK frames received */
    RTP_CHAN_IND_LAST,
} RTP_CHANNEL_INDICATOR;

/**
@brief      commands that can be sent to the rtp_error device.
@warning    keep RTP_MON_COMMAND_LAST at the last position
*/
typedef enum {
    RTP_MON_COMMAND_TRIGGER_ERROR, /*!< simulates an indicator */
    RTP_MON_COMMAND_IGNORE,        /*!< command is ignored */
    RTP_MON_COMMAND_LAST,
} RTP_MONITOR_COMMAND;

/**
@brief      restart reasons that can be reported by rtp_error device
@warning    keep RTP_MON_REASON_LAST at the last position
*/
typedef enum {
    RTP_MON_REASON_NO_RESTART,          /*!< no restart reason */
    RTP_MON_REASON_STL_CRC_ERROR,       /*!< stl crc errors exceed threshold */
    RTP_MON_REASON_RTP_CRC_ERROR,       /*!< rtp crc errors exceed threshold */
    RTP_MON_REASON_RTP_RESYNC_TRIGGERED,/*!< rtp resync was triggered */
    RTP_MON_REASON_RTP_SYNC_TIMEOUT,    /*!< rtp sync was not completed in the predefined time-frame */
    RTP_MON_REASON_STL_ACM_DISCONNECT,  /*!< stl usb acm driver detected an usb disconnect. */
    RTP_MON_REASON_STL_ACM_TIMEOUT,     /*!< stl usb acm driver has timed-out when connecting to RAP USB */
    RTP_MON_REASON_LAST,
} RESTART_REASON;

/**
@brief      buffer indicator indexes in the array of reported buffer levels.
            if indicator supports also lost messages it will report negative values
@warning    keep RTP_BUF_IND_AVAIL_LAST at the last position
@warning    keep RTP_BUF_IND_DEVICE_FREE_SPACE_LAST at MAX_NUM_CHANNELS distance from RTP_BUF_IND_DEVICE_FREE_SPACE.
*/
typedef enum {
    RTP_BUF_IND_ISR_FIFO_MIN_BYTES_AVAIL         = 0,  /*!< fifo of the isr from spi (rtp driver) */
    RTP_BUF_IND_RECEIVE_FIFO_MIN_BYTES_AVAIL     = 1,  /*!< fifo of the rx task (rtp driver) */
    RTP_BUF_IND_DEVICE_FREE_SPACE                = 2,  /*!< fifo of the devices used to dispatch messages to clients (rtp and stl) */
    RTP_BUF_IND_DEVICE_FREE_SPACE_LAST           = 31, /*!< last element of devices array, please allocate MAX_NUM_CHANNELS (rtp and stl) */
    RTP_BUF_IND_STL_RX_KFIFO_MIN_BYTES_AVAIL     = 32, /*!< fifo of the rx task (stl driver) */
    RTP_BUF_IND_STL_PARSER_FIFO_MIN_BYTES_AVAIL  = 33, /*!< fifo of the stl parser (stl driver) */
    RTP_BUF_IND_PQMGR_RECEIVE_MESSAGES_LOST      = 34, /*!< indicates if messages were lost in the receive pqmgr (rtp driver) */
    RTP_BUF_IND_PQMGR_PRETRANS_MESSAGES_LOST     = 35, /*!< indicates if messages were lost in the pretransmit pqmgr (rtp driver) */
    RTP_BUF_IND_PQMGR_TRANS_MESSAGES_LOST        = 36, /*!< indicates if messages were lost in the transmit pqmgr (rtp driver) */
    RTP_BUF_IND_PQMGR_STL_PRETRANS_MESSAGES_LOST = 37, /*!< indicates if messages were lost in the pretransmit pqmgr (stl driver) */
    RTP_BUF_IND_USB_ACM_MESSAGES_LOST            = 38, /*!< indicates if messages were lost in the USB ACM driver at transmission (stl driver) */
    RTP_BUF_IND_AVAIL_LAST                       = 39,
} RTP_BUF_INDICATOR_AVAIL;

/**
@brief  structure containing indicator values for a channel (number of messages).
        use the value with the corresponding macros for indicator values.
        use for indexing the RTP_CHANNEL_INDICATOR enum.
*/
typedef struct {
    int indicator[RTP_CHAN_IND_LAST]; /*!< array of messages in a certain category */
} CHANNEL_PROF_DATA_USER;

/**
@brief  command structure for the rtp_error device.
        this structure is to be written to the /dev/rtp_error device.
*/
typedef struct {
    RTP_MONITOR_COMMAND command;  /*!< the command */
    struct {
        RTP_INDICATOR error_type; /*!< error type to simulate */
        unsigned int times_to_trigger; /*!< how many types to simulate this error */
    } data; /*!< structure relevant to the RTP_MON_COMMAND_TRIGGER_ERROR command */
} RTP_MONITOR_COMMAND_BLOCK;

/**
@brief  report structure for the buffer statistics data reported by the rtp_trace monitor.
*/
typedef struct {
    int channel_id; /*!< channel id where relevant */
    int event_cnt;  /*!< buffer data to be used with the RTP_MON_LOST_MESSAGES/RTP_MON_FREE_SPACE macros */
    int event_ts;   /* time-stamp in jiffies when the data was recorded */
} RTP_BUFFER_PROF_EVENT_USER;

/**
@brief  report structure read in binary format from the /dev/rtp_trace device.
*/
typedef struct {
    int num_channels; /*!< number of channels in the array */
    struct {
        char id; /*!< channel id */
        CHANNEL_PROF_DATA_USER indicators; /*!< number of messages of each type */
    } channel_data[MAX_NUM_CHANNELS + 1]; /*!< array of channel data */
    RTP_BUFFER_PROF_EVENT_USER buffer_prof_data[RTP_BUF_IND_AVAIL_LAST]; /*!< array of buffer profiling data */
    int is_sync_finished; /*!< is the rtp sync process completed */
    unsigned long seconds_since_startup; /*!< seconds since the rtp driver was started */
    unsigned long frames_sent; /*!< total number of rtp frames sent reported by the tracing component */
    unsigned long retries_sent; /*!< total number of rtp retries sent reported by the tracing component */
    unsigned long nacks_sent; /*!< total number of nacks sent reported by the tracing component */
    unsigned long resyncs; /*!< total number of resyncs sent reported by the tracing component */
    unsigned long frames_rcvd; /*!< total number of rtp frames received reported by the tracing component */
    unsigned long retries_rcvd; /*!< total number of rtp retries received(same IFN) reported by the tracing component */
    unsigned long nacks_rcvd; /*!< total number of nacks received reported by the tracing component */
} RTP_TRACE_BIN_DATA;

#define MAX_SPY_PAYLOAD 150 /* save no more than x bytes of the frame in spy device */
typedef struct s_spy_header {
    char is_rx;
    char is_rtp;
    unsigned long frame_ts;
} ntw_spy_header;
#define SPY_OVERHEAD sizeof(ntw_spy_header)

/**
*   @}
*/

#endif /* __IRTP_MONITOR_H__ */
