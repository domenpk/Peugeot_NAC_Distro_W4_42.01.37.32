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

#include <linux/kernel.h>
#include <linux/kmod_tracing.h>
#include <linux/kfifo.h>
#include <linux/wait.h>
#include "rtp_prot_parser.h"
#include "spi_dispatcher.h"
#include <inc/stl_public.h>
#include <inc/rtp_mon.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>
#include <inc/perf_rb.h>
#include <inc/latency_rb.h>

#if defined(LINUX_TEST) || defined(WINDOWS_TEST)
#include <inc/stubs.h>
#endif

#define RTP_SOF_VALUE				0xAAAAU		/* SOF value */
#define RTP_SOF_SIZE				2U			/* The size of the SOF field */
#define RTP_LENGTH_SIZE				1U			/* The size of the length field */
#define RTP_FC_SIZE 				1U			/* The size of the frame control field */
#define RTP_MAX_FC_VALUE			3U			/* The maximum value of the frame control field */
#define RTP_MAX_MESSAGE_SIZE 		256U		/* The maximum size (including header and CRC) for RTP */
#define RTP_MAX_PAYLOAD_SIZE		(RTP_MAX_MESSAGE_SIZE - RTP_SOF_SIZE - RTP_FC_SIZE - RTP_LENGTH_SIZE - RTP_CRC_SIZE)
									/* The maximum size for the payload in a RTP message */

#define RTP_WORK_BUFFER_SIZE		(RTP_MAX_MESSAGE_SIZE * 2U)		/* The maximum size of the work buffer, must hold at least 2 RTP messages(256*2) */

#define	RTP_FRAME_TIMEOUT			50U								/* The data for the frame must come in under 50 ms */

#define RTP_PARSER_TAG          "rtppars:"
#define RTP_PARSER_D            KERN_DEBUG RTP_PARSER_TAG
#define RTP_PARSER_I			KERN_INFO RTP_PARSER_TAG
#define RTP_PARSER_W            KERN_WARNING RTP_PARSER_TAG
#define RTP_PARSER_E            KERN_ERR RTP_PARSER_TAG

typedef enum
{
	RTP_SOF_NOT_FOUND = 0U,
	RTP_SOF_FOUND,
	RTP_FC_FOUND,
	RTP_LENGTH_FOUND,
	RTP_MESSAGE_FOUND
}RTP_PARSER_STATE;	/* All the states in which the parser can be */

static unsigned char g_rtp_frame_buffer[RTP_WORK_BUFFER_SIZE];			/* Buffer which will hold the data read from the kfifo */

static unsigned char g_rtp_receive_buffer[RTP_MAX_MESSAGE_SIZE];		/* Buffer associated with the kfifo */

static RTP_PARSER_STATE g_rtp_parser_state = RTP_SOF_NOT_FOUND;			/* The parser starts in RTP_SOF_NOT_FOUND state */

static unsigned int g_rtp_needed_bytes = 0U;							/* How many bytes are still needed in order to continue the validation of the message */

static unsigned int g_rtp_payload_size = 0U;							/* The size of the payload that was identified during parsing */

static struct kfifo g_rtp_receive_fifo;									/* The receive fifo */

static DECLARE_WAIT_QUEUE_HEAD(g_rtp_read_queue);						/* The wait queue on which the parser waits for more data */

static DECLARE_WAIT_QUEUE_HEAD(g_rtp_write_queue);						/* The wait queue on which the writer waits for free space in the kfifo */

struct task_struct *g_rtp_parser_ts = NULL;								/* The task structure for the parser thread */

static unsigned long g_last_data_transmission_jf = 0UL;

#if !defined(LINUX_TEST) && !defined(WINDOWS_TEST)
unsigned long ntw_get_jiffies(void);
#endif

static inline unsigned int rtp_be_to_le16( unsigned int be16 );

static inline RTP_PARSER_STATE rtp_get_parser_state( void );

static inline void rtp_set_parser_state( RTP_PARSER_STATE state );

static inline unsigned int rtp_get_needed_bytes_count( void );

static inline void rtp_set_needed_bytes_count( unsigned int needed_bytes );

static inline void rtp_set_payload_size( unsigned int payload_size );

static inline unsigned int rtp_get_payload_size( void );

static unsigned int rtp_find_sof( unsigned char *data_buffer, unsigned int bytes_avail );

static unsigned int rtp_find_fc( unsigned char *data_buffer, unsigned int bytes_avail );

static unsigned int rtp_find_length( unsigned char *data_buffer, unsigned int bytes_avail );

static unsigned int rtp_find_payload( unsigned char *data_buffer, unsigned int bytes_avail, unsigned int payload_size );

static void rtp_mark_sof_found( void );

static unsigned int rtp_get_elapsed_time( void );

static void rtp_wait_for_data( wait_queue_head_t *queue,
							   struct kfifo *fifo, 
							   unsigned int size_to_wait);

static inline bool rtp_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait );

static unsigned int rtp_transfer_data( struct kfifo *src_fifo, unsigned char *temp_buffer, unsigned int bytes_free );

static void rtp_fill_with_data( struct kfifo *src_fifo,
						   	    unsigned char *temp_buffer,
						   	    unsigned int *bytes_taken,
						   	    unsigned int *offset,
						   	    unsigned int total_size,
						   	    wait_queue_head_t *read_queue,
						   	    wait_queue_head_t *write_queue );

static void rtp_reset_parser( void );

static void rtp_copy_msg_to_client( unsigned char *msg_buffer, unsigned int msg_size );
#if defined(NTW_QUICK_PARSING)
static unsigned int rtp_quick_msg_search( unsigned char *temp_buffer, unsigned int bytes_avail );
#endif

#ifdef LATENCY_RB
#define RTP_PROT_NODE_NAME		"RTP_PROT_PARSER"
#define RTP_PROT_EVENT_COUNT 10
static char *g_rtp_prot_event_table[RTP_PROT_EVENT_COUNT] =
{
	"RTP_PROT_SLEEP",
	"RTP_PROT_WOKEUP",
	"RTP_PROT_RESET_PARSER",
	"RTP_PROT_FILL_START",
	"RTP_PROT_FILL_END",
	"RTP_PROT_SOF",
	"RTP_PROT_FC",
	"RTP_PROT_LEN",
	"RTP_PROT_PAYLOAD",
	"RTP_PROT_COPY_MESSAGE"
};

typedef enum
{
	RTP_PROT_SLEEP = 0,
	RTP_PROT_WOKEUP,
	RTP_PROT_RESET_PARSER,
	RTP_PROT_FILL_START,
	RTP_PROT_FILL_END,
	RTP_PROT_SOF,
	RTP_PROT_FC,
	RTP_PROT_LEN,
	RTP_PROT_PAYLOAD,
	RTP_PROT_COPY_MESSAGE
}RTP_PROT_EVENT;

static int g_rtp_prot_event_node = -1;
#endif

static inline bool rtp_free_space_avail( struct kfifo *fifo, unsigned int size_to_wait);

#if !defined(LINUX_TEST) && !defined(WINDOWS_TEST)
/*! \fn unsigned long ntw_get_jiffies(void)
    \brief Returns the current value of the global variable jiffies
    \retval Jiffies
*/
unsigned long ntw_get_jiffies(void)
{
	return jiffies;
}
#endif

static int rtp_start_parser( void *data );

/*! \fn int rtp_init_parser( void )
    \brief Must be called before passing messages to the parser(initializes the kfifo)
    \retval >=0 - in case of success, negative in case of error
*/
int rtp_init_parser( void )
{
	int errValue = 0U;
	struct sched_param 		param = { .sched_priority = MAX_RT_PRIO - 3 };

#ifdef LATENCY_RB
	g_rtp_prot_event_node = latency_rb_add_node(RTP_PROT_EVENT_COUNT,RTP_PROT_NODE_NAME,g_rtp_prot_event_table);
#endif

	kfifo_init(&g_rtp_receive_fifo,g_rtp_receive_buffer,RTP_MAX_MESSAGE_SIZE);
	g_rtp_parser_ts = kthread_run( rtp_start_parser, NULL, "rtp_parser_thread" );
	if(IS_ERR(g_rtp_parser_ts))
	{
		errValue = -1;
		kmod_trace(RTP_PARSER_E"cannot start rtp parser thread = 0x%x\n", g_rtp_parser_ts);
	}
	else
	{
		if( sched_setscheduler(g_rtp_parser_ts, SCHED_FIFO, &param) )
		{
			kmod_trace(RTP_PARSER_E"cannot set rtp_parser_thread scheduling policy\n");
		}
	}
	return errValue;
}

/*! \fn static inline unsigned int rtp_be_to_le16( unsigned int be16 )
    \brief Converts a 16bit value from big-endian to little-endian
    \param[in] be16 - The big endian value to be converted
    \retval The little-endian value
*/
static inline unsigned int rtp_be_to_le16( unsigned int be16 )
{
	unsigned int le16 = 0U;

	 le16 = ((be16 & 0x00ffU) << 8U) |
			 ((be16 & 0xff00U) >> 8U);
	return le16;
}

/*! \fn static inline RTP_PARSER_STATE rtp_get_parser_state( void )
    \brief Returns the current state of the parser(what part of the messages it has identified)
    \retval RTP_PARSER_STATE - The stage of message detection
*/
static inline RTP_PARSER_STATE rtp_get_parser_state( void )
{
	return g_rtp_parser_state;
}

/*! \fn static inline void rtp_set_parser_state( RTP_PARSER_STATE state )
    \brief Sets the current state of the parser(what part of the messages it has identified)
    \param[in] state - The current state of the parser
    \retval None
*/
static inline void rtp_set_parser_state( RTP_PARSER_STATE state )
{
	g_rtp_parser_state = state;
}

/*! \fn static inline void rtp_set_needed_bytes_count( unsigned int needed_bytes )
    \brief Sets the number of bytes that are needed to continue the message parsing
    \param[in] needed_bytes - The number of bytes that are needed
    \retval None
*/
static inline void rtp_set_needed_bytes_count( unsigned int needed_bytes )
{
	g_rtp_needed_bytes = needed_bytes;
}

/*! \fn static inline unsigned int rtp_get_needed_bytes_count( void )
    \brief Returns the number of bytes that are needed to continue the message parsing
    \retval The number of bytes that are needed to continue the parsing
*/
static inline unsigned int rtp_get_needed_bytes_count( void )
{
	return g_rtp_needed_bytes;
}

/*! \fn static inline void rtp_set_payload_size( unsigned int payload_size )
    \brief Sets the payload size that was identified during the parsing of the message(including CRC)
    \param[in] payload_size - The size of the payload
    \retval None
*/
static inline void rtp_set_payload_size( unsigned int payload_size )
{
	g_rtp_payload_size = payload_size;
}

/*! \fn static inline unsigned int rtp_get_payload_size( void )
    \brief Returns the size of the payload that was identified during message parsing(including CRC)
    \retval The size of the payload
*/
static inline unsigned int rtp_get_payload_size( void )
{
	return g_rtp_payload_size;
}

/*! \fn static unsigned int rtp_find_sof( unsigned char *data_buffer, unsigned int bytes_avail )
    \brief Searches in the buffer passed if any of the starting bytes are equal to the SOF value
    \param[in] data_buffer - The buffer in which to search
    \param[in] bytes_avail - The number of bytes that can be parsed in data_buffer
    \retval Returns the number of bytes to skip in the buffer(RTP_SOF_SIZE in case no bytes are found to match the RTP_SOF_VALUE, 0 in case the RTP_SOF_VALUE was found)
*/
static unsigned int rtp_find_sof( unsigned char *data_buffer, unsigned int bytes_avail )
{
	unsigned int sof = 0U;
	unsigned char sof_lower_nibble = 0U;
	unsigned int bytes_to_skip = 0U;
	unsigned int sof_value = RTP_SOF_VALUE;

	if( bytes_avail < RTP_SOF_SIZE )
	{
		rtp_set_needed_bytes_count(RTP_SOF_SIZE-bytes_avail);
		kmod_trace(RTP_PARSER_D"sof needed bytes = %d\n", RTP_SOF_SIZE-bytes_avail);
	}
	else
	{
		/* we are at starting point, get the calculated bytes */
		memcpy(&sof, data_buffer, RTP_SOF_SIZE);
		sof = rtp_be_to_le16(sof);
		kmod_trace(RTP_PARSER_D"sof value = 0x%x\n", sof);
		if( memcmp(&sof, &sof_value, RTP_SOF_SIZE ) == 0 )
		{
			/* found a start of frame */
			rtp_set_parser_state(RTP_SOF_FOUND);
		}
		else
		{
			/* first byte is not a SOF */
			bytes_to_skip++;
			sof_lower_nibble = (unsigned char)(sof & 0x00FFU);
			if( 0xAAU != sof_lower_nibble )
			{
				/* skip this byte also, not a SOF */
				bytes_to_skip++;
			}
		}
	}
	return bytes_to_skip;
}

/*! \fn static unsigned int rtp_find_fc( unsigned char *data_buffer, unsigned int bytes_avail )
    \brief Reads the frame control value of the message from the buffer
    \param[in] data_buffer - The buffer in which to search
    \param[in] bytes_avail - The number of bytes that can be parsed in data_buffer
    \retval Returns the number of bytes to skip in the buffer(1 in case the frame control is not valid, 0 in case the frame control is valid)
*/
static unsigned int rtp_find_fc( unsigned char *data_buffer, unsigned int bytes_avail )
{
	unsigned int fc = 0U;
	unsigned int bytes_to_skip = 0U;

	if( bytes_avail < ( RTP_SOF_SIZE + RTP_FC_SIZE ) )
	{
		rtp_set_needed_bytes_count( ( RTP_SOF_SIZE + RTP_FC_SIZE ) - bytes_avail );
		kmod_trace(RTP_PARSER_D"length needed bytes = %d\n", ( RTP_SOF_SIZE + RTP_FC_SIZE ) - bytes_avail);
	}
	else
	{
		/* get the frame control */
		memcpy(&fc, data_buffer, RTP_FC_SIZE);
		rtp_set_parser_state( RTP_FC_FOUND );
		kmod_trace(RTP_PARSER_D"fc value = 0x%x\n", fc);
	}
	return bytes_to_skip;
}

/*! \fn static unsigned int rtp_find_length( unsigned char *data_buffer, unsigned int bytes_avail )
    \brief Reads the length value of the message from the buffer
    \param[in] data_buffer - The buffer in which to search
    \param[in] bytes_avail - The number of bytes that can be parsed in data_buffer
    \retval Returns the number of bytes to skip in the buffer(1 in case the length is not valid, 0 in case the length is valid)
*/
static unsigned int rtp_find_length( unsigned char *data_buffer, unsigned int bytes_avail )
{
	unsigned int length = 0U;
	unsigned int bytes_to_skip = 0U;

	if( bytes_avail < ( RTP_SOF_SIZE + RTP_FC_SIZE + RTP_LENGTH_SIZE ) )
	{
		rtp_set_needed_bytes_count( ( RTP_SOF_SIZE + RTP_FC_SIZE + RTP_LENGTH_SIZE ) - bytes_avail );
		kmod_trace(RTP_PARSER_D"length needed bytes = %d\n", ( RTP_SOF_SIZE + RTP_FC_SIZE + RTP_LENGTH_SIZE ) - bytes_avail);
	}
	else
	{
		/* get the length */
		memcpy(&length, data_buffer, RTP_LENGTH_SIZE);

		kmod_trace(RTP_PARSER_D"length value = 0x%x\n", length);
		if( length > RTP_MAX_PAYLOAD_SIZE )
		{
			/* we haven't found the start of frame, so discard the first byte */
			bytes_to_skip++;
			rtp_set_parser_state( RTP_SOF_NOT_FOUND );
		}
		else
		{
			/* found a valid length */
			rtp_set_parser_state( RTP_LENGTH_FOUND );
			rtp_set_payload_size( length + RTP_CRC_SIZE );
		}
	}
	return bytes_to_skip;
}

/*! \fn static unsigned int rtp_find_payload( unsigned char *data_buffer, unsigned int bytes_avail, unsigned int payload_size )
    \brief Identifies the payload part of the message
    \param[in] data_buffer - The buffer which holds the data that must be validated
    \param[in] bytes_avail - The number of bytes that can be parsed in data_buffer
    \param[in] payload_size - The size of the payload that was identified
    \retval In case the payload is not valid returns the number of bytes that must be skipped, 0 in case the payload is valid
*/
static unsigned int rtp_find_payload( unsigned char *data_buffer, unsigned int bytes_avail, unsigned int payload_size )
{
	unsigned int bytes_to_skip = 0U;

	if( bytes_avail < ( RTP_SOF_SIZE + RTP_FC_SIZE + RTP_LENGTH_SIZE + payload_size ) )
	{
		rtp_set_needed_bytes_count( ( RTP_SOF_SIZE + RTP_FC_SIZE + RTP_LENGTH_SIZE + payload_size ) - bytes_avail );
		kmod_trace(RTP_PARSER_D"payload needed bytes = %d\n", ( RTP_SOF_SIZE + RTP_FC_SIZE + RTP_LENGTH_SIZE + payload_size ) - bytes_avail);
	}
	else
	{
		/* found a valid payload */
		kmod_trace(RTP_PARSER_D"payload valid\n");
		rtp_set_parser_state(RTP_MESSAGE_FOUND);
	}
	return bytes_to_skip;
}

/*! \fn static void rtp_mark_sof_found( void )
    \brief The function will save the time when the sof packet was found
    \retval None
*/
static void rtp_mark_sof_found( void )
{
	g_last_data_transmission_jf = ntw_get_jiffies();
}

/*! \fn static unsigned int rtp_get_elapsed_time( void )
    \brief The function will return the time that has elapsed since the finding of the sof
    \retval The elapsed time in ms
*/
static unsigned int rtp_get_elapsed_time( void )
{
	return jiffies_to_msecs(ntw_get_jiffies() - g_last_data_transmission_jf);
}

/*! \fn static void rtp_wait_for_data( wait_queue_head_t *queue,
							   struct kfifo *fifo, 
							   unsigned int size_to_wait)
    \brief The function will block until either the number of bytes requested are available or the wait is interrupted
    \param[in] queue - The queue on which to wait for data
    \param[in] fifo - The fifo in which the bytes must be waited
    \param[in] size_to_wait - The number of bytes that must be waited
    \retval None
*/

static void rtp_wait_for_data( wait_queue_head_t *queue,
							   struct kfifo *fifo, 
							   unsigned int size_to_wait )
{
	int ret = 0;

	do
	{
		ret = wait_event_interruptible_timeout( (*queue), rtp_is_data_avail( fifo, size_to_wait ) == true,  msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
	}while( ret <= 0 );
}

/*! \fn static inline bool rtp_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait )
    \brief This function checks if there is enough data in the kfifo for the parser to continue
    \param[in] fifo - The fifo in which the bytes must be waited
    \param[in] size_to_wait - The number of bytes that must be waited
    \retval true if there is enough data in the fifo, false otherwise
*/
static inline bool rtp_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait )
{
	bool is_data_avail = false;

	mb();
	if( kfifo_len( fifo ) >= size_to_wait )
	{
		is_data_avail = true;	
	}
	return is_data_avail;
}



/*! \fn static unsigned int rtp_transfer_data( struct kfifo *src_fifo, unsigned char *temp_buffer, unsigned int bytes_free )
    \brief Copies the data from the kfifo to the buffer passed as a parameter
    \param[in] src_fifo - The kfifo from which the bytes must be copied
    \param[in] temp_buffer - The destination buffer in which the kfifo data will be written
    \param[in] bytes_free - The number of bytes that are available in temp_buffer to write
    \retval The number of bytes actually copied
*/
static unsigned int rtp_transfer_data( struct kfifo *src_fifo, unsigned char *temp_buffer, unsigned int bytes_free )
{
	unsigned int bytes_avail = 0U;

	bytes_avail = kfifo_len( src_fifo );

	if( bytes_avail > bytes_free )
	{
		/* transfer as much as we can fit */
		bytes_avail = bytes_free;
	}

	if( bytes_avail > 0 )
	{
		/* transfer only as much as we can fit */
		bytes_avail = kfifo_out( src_fifo, temp_buffer, bytes_avail );
		kmod_trace(RTP_PARSER_D"Bytes avail = %d\n",bytes_avail);
	}

	/* return how many bytes we actually copied */
	return bytes_avail;
}

/*! \fn static void rtp_fill_with_data( struct kfifo *src_fifo,
						   	     	 	unsigned char *temp_buffer,
						   	     	 	unsigned int *bytes_taken,
						   	     	 	unsigned int *offset,
						   	     	 	unsigned int total_size,
						   	     	 	wait_queue_head_t *read_queue,
						   	     	 	wait_queue_head_t *write_queue )
    \brief Fills the temporary buffer with more data from the kfifo
    \param[in] src_fifo - The kfifo from which the bytes must be copied
    \param[in] temp_buffer - The destination buffer in which the kfifo data will be written
    \param[in/out] bytes_taken - The number of bytes that are already written in the buffer, on return it will hold the total number of bytes in the temp buffer
    \param[in/out] offset - The offset in the buffer where the already written bytes are located, on return it will hold the new offset form where to start parsing again
    \param[in] total_size - The maximum size of the buffer
    \param[in] read_queue - The queue on which to wait for data
    \param[in] write_queue - The queue on which the writer thread waits for the kfifo to get empty
    \retval The number of bytes actually copied
*/
static void rtp_fill_with_data( struct kfifo *src_fifo,
						   	    unsigned char *temp_buffer,
						   	    unsigned int *bytes_taken,
						   	    unsigned int *offset,
						   	    unsigned int total_size,
						   	    wait_queue_head_t *read_queue,
						   	    wait_queue_head_t *write_queue )
{
	if( rtp_get_needed_bytes_count() > 0U )
	{
		unsigned int bytes_avail = 0U;

		/* we don't have enough bytes to continue the parsing so wait for more */
		memmove(temp_buffer, temp_buffer + *offset, *bytes_taken);
		rtp_wait_for_data( read_queue, src_fifo, rtp_get_needed_bytes_count() );

		if( rtp_get_parser_state() != RTP_SOF_NOT_FOUND )
		{
			/* let's check how much time has passed since the sof reception,
			 * if more than 50 ms we need to drop the received bytes, and consider the new data as
			 * the start of a new frame
			 */
			if( rtp_get_elapsed_time() >= RTP_FRAME_TIMEOUT )
			{
				kmod_trace(RTP_PARSER_D"message timeout\n");
				rtp_reset_parser();
				/* force the code below to copy the new data at the start of the buffer */
				*bytes_taken = 0U;
			}
		}

		bytes_avail = rtp_transfer_data( src_fifo, temp_buffer + *bytes_taken, total_size - *bytes_taken );
		rtp_set_needed_bytes_count(0U);
		mb();
		wake_up_interruptible(write_queue);
		*offset = 0U;

		util_print_array(RTP_PARSER_D"added:", temp_buffer,bytes_avail + *bytes_taken);

		/* add all the bytes we just received */
		*bytes_taken += bytes_avail;
	}
}

/*! \fn static void rtp_reset_parser( void )
    \brief Resets the parser to start looking for sof again
    \retval None
*/
static void rtp_reset_parser( void )
{
	kmod_trace(RTP_PARSER_D"resetting parser\n");
	rtp_set_parser_state(RTP_SOF_NOT_FOUND);
	rtp_set_payload_size( 0U );
	rtp_set_needed_bytes_count(0U);
}

/*! \fn static void rtp_copy_msg_to_client( unsigned char *msg_buffer, unsigned int msg_size )
    \brief Copies the identified message to parser's client
    \param[in] msg_buffer - The buffer which contains the message
    \param[in] msg_size - The size of the message
    \retval None
*/
static void rtp_copy_msg_to_client( unsigned char *msg_buffer, unsigned int msg_size )
{
	rtp_dispatch_data(msg_buffer, msg_size);
}

#if defined(NTW_QUICK_PARSING)
/*! \fn static unsigned int rtp_quick_msg_search( unsigned char *temp_buffer, unsigned int bytes_avail )
    \brief Searches the buffer supplied as a parameter for a message that can be assembled without waiting for more data.
		The main idea is that in case we received a message with a corrupted length(too big)
		we could wait a long time for the remaining bytes and the smaller messages are not parsed.
		This function searches for messages that can be formed from the bytes already available in the buffer, if it finds such a message,
		and previously it found an incomplete message, then it drops the bytes that were identified for the incomplete frame(it is highly improbable that by chance
		we have a valid message inside a bigger message), and sends the newly identified message to the client.
		If the function cannot find a full message, the parser will wait for the needed bytes.
    \param[in] temp_buffer - The buffer which contains the message
    \param[in] bytes_avail - The size of the message
    \retval The offset in the temp buffer where the parser that waits for data, must continue the search for new messages
*/
static unsigned int rtp_quick_msg_search( unsigned char *temp_buffer, unsigned int bytes_avail )
{
	unsigned int bytes_to_skip = 0U;
	unsigned int offset = 0U;
	unsigned char identified_partial_frame = 0U;
	unsigned int last_frame_starting_offset = 0U;

	rtp_reset_parser();

	while( bytes_avail > 0 )
	{
		/* check to see if we don't have enough bytes to complete the frame */
		if( rtp_get_needed_bytes_count() > 0U )
		{
			/* did we find at least a start of frame */
			if( rtp_get_parser_state() != RTP_SOF_NOT_FOUND )
			{
				/* it seems we identified a frame but don't have enough bytes to validate it,
				 * let's continue the search looking for a new frame
				 */
				kmod_trace(RTP_PARSER_D"[q]found partial frame\n");
				identified_partial_frame = 1U;
			}

			bytes_avail--;
			if( 0U != bytes_avail )
			{
				/* we still have some bytes to parse so we can increment the offset
				 * if there are no more bytes available then we can't increment the offset because we would lose the last byte*/
				offset++;
				kmod_trace(RTP_PARSER_D"[q]increment offset\n");
			}

			rtp_reset_parser();
		}
		/* we have some bytes in the work fifo, maybe we can find a frame in there */
		if( rtp_get_parser_state() == RTP_SOF_NOT_FOUND )
		{
			/* let's try to find the SOF */
			kmod_trace(RTP_PARSER_D"[q]searching sof\n");
			bytes_to_skip = rtp_find_sof( temp_buffer + offset, bytes_avail );
		}
		else if( rtp_get_parser_state() == RTP_SOF_FOUND )
		{
			/* save the time when we detected the sof */
			rtp_mark_sof_found();

			/* let's try to find the fc */
			kmod_trace(RTP_PARSER_D"[q]searching fc\n");
			bytes_to_skip = rtp_find_fc( temp_buffer + offset + RTP_SOF_SIZE, bytes_avail );
		}
		else if( rtp_get_parser_state() == RTP_FC_FOUND )
		{
			/* let's try to find the length */
			kmod_trace(RTP_PARSER_D"[q]searching length\n");
			bytes_to_skip = rtp_find_length( temp_buffer + offset + RTP_SOF_SIZE + RTP_FC_SIZE, bytes_avail );
		}
		else if( rtp_get_parser_state() == RTP_LENGTH_FOUND )
		{
			/* let's try to find the payload */
			kmod_trace(RTP_PARSER_D"[q]searching payload\n");
			bytes_to_skip = rtp_find_payload( temp_buffer + offset + RTP_SOF_SIZE, bytes_avail, rtp_get_payload_size() );
		}
		else if( rtp_get_parser_state() == RTP_MESSAGE_FOUND )
		{
			if( 1U == identified_partial_frame )
			{
				/* we have found a valid frame, but previously we also identified a potential frame
				 * it is very unlikely that the previous one was valid, so we can ignore those bytes
				 */
				kmod_trace(RTP_PARSER_D"[q]unsetting identified frame\n");
				identified_partial_frame = 0U;
			}

			kmod_trace(RTP_PARSER_D"[q]msg found\n");
			rtp_copy_msg_to_client(temp_buffer + offset, rtp_get_payload_size() + RTP_SOF_SIZE + RTP_LENGTH_SIZE + RTP_FC_SIZE);
			offset += rtp_get_payload_size() + RTP_SOF_SIZE + RTP_LENGTH_SIZE + RTP_FC_SIZE;
			last_frame_starting_offset = offset;
			bytes_avail -= rtp_get_payload_size() + RTP_SOF_SIZE + RTP_LENGTH_SIZE + RTP_FC_SIZE;

			rtp_reset_parser();
		}
		bytes_avail -= bytes_to_skip;
		offset += bytes_to_skip;
	}

	if( 1U == identified_partial_frame )
	{
		/* we have identified a partial frame but we couldn't find a full frame so we
		 * must wait for more bytes */
		kmod_trace(RTP_PARSER_D"[q]setting  last frame offset\n");
		offset = last_frame_starting_offset;

		rtp_reset_parser();
	}

	rtp_reset_parser();

	return offset;
}
#endif
/*! \fn static int rtp_start_parser( void *data )
    \brief Iterates until is signaled, looking for RTP messages in the receive kfifo
    \param[in] data - Pointer to user supplied data to the thread
    \retval 0
*/
static int rtp_start_parser( void *data )
{
	unsigned int bytes_avail = 0U;
	unsigned int bytes_to_skip = 0U;
	unsigned int offset = 0U;
	do
	{
		if( 0U == bytes_avail )
		{
			/* there is nothing in the working fifo, so we are waiting for a SOF */
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_SLEEP);
#endif
			offset = 0U;
			rtp_wait_for_data( &g_rtp_read_queue, &g_rtp_receive_fifo, RTP_SOF_SIZE );
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_WOKEUP);
#endif
			bytes_avail = rtp_transfer_data( &g_rtp_receive_fifo, g_rtp_frame_buffer, RTP_WORK_BUFFER_SIZE );
			mb();
			wake_up_interruptible(&g_rtp_write_queue);

			if( rtp_get_parser_state() != RTP_SOF_NOT_FOUND )
			{
				/* let's check how much time has passed since the sof reception,
				 * if more than 50 ms we need to drop the received bytes, and consider the new data as
				 * the start of a new frame
				 */
				if( rtp_get_elapsed_time() > RTP_FRAME_TIMEOUT )
				{
					kmod_trace(RTP_PARSER_W"message timeout\n");
					rtp_reset_parser();
				}
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_RESET_PARSER);
#endif
			}
			util_print_array(RTP_PARSER_D"copied:", g_rtp_frame_buffer,bytes_avail);

#if defined(NTW_QUICK_PARSING)
			kmod_trace(RTP_PARSER_D"p1: searching quick message\n");
			offset = rtp_quick_msg_search(g_rtp_frame_buffer, bytes_avail);
			bytes_avail -= offset;
#endif
		}
		else
		{
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_FILL_START);
#endif
			rtp_fill_with_data(  &g_rtp_receive_fifo,
								 g_rtp_frame_buffer,
								 &bytes_avail,
								 &offset,
								 RTP_WORK_BUFFER_SIZE,
								 &g_rtp_read_queue,
								 &g_rtp_write_queue );
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_FILL_END);
#endif
				/* we have some bytes in the work fifo, maybe we can find a frame in there */
			if( rtp_get_parser_state() == RTP_SOF_NOT_FOUND )
			{
#if defined(NTW_QUICK_PARSING)
				unsigned int bytes_parsed = 0U;
				kmod_trace(RTP_PARSER_D"p2: searching quick message\n");
				/* maybe we can find a quick message, let's search */
				bytes_parsed = rtp_quick_msg_search(g_rtp_frame_buffer + offset, bytes_avail);
				bytes_avail -= bytes_parsed;
				offset += bytes_parsed;
#endif

				kmod_trace(RTP_PARSER_D"[p]searching sof\n");
				/* let's try to find the SOF */
				bytes_to_skip = rtp_find_sof( g_rtp_frame_buffer + offset, bytes_avail );
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_SOF);
#endif
			}
			else if( rtp_get_parser_state() == RTP_SOF_FOUND )
			{
				/* save the time when we detected the sof */
				rtp_mark_sof_found();

				/* let's try to find the frame control */
				bytes_to_skip = rtp_find_fc( g_rtp_frame_buffer + offset + RTP_SOF_SIZE, bytes_avail );
				kmod_trace(RTP_PARSER_D"[p]searching fc\n");
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_FC);
#endif
			}
			else if( rtp_get_parser_state() == RTP_FC_FOUND )
			{
				/* let's try to find the length */
				bytes_to_skip = rtp_find_length( g_rtp_frame_buffer + offset + RTP_SOF_SIZE + RTP_FC_SIZE, bytes_avail );
				kmod_trace(RTP_PARSER_D"[p]searching length\n");
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_LEN);
#endif
			}
			else if( rtp_get_parser_state() == RTP_LENGTH_FOUND )
			{
				/* let's try to find the payload */
				bytes_to_skip = rtp_find_payload( g_rtp_frame_buffer + offset + RTP_SOF_SIZE, bytes_avail, rtp_get_payload_size() );
				kmod_trace(RTP_PARSER_D"[p]searching payload\n");
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_PAYLOAD);
#endif
			}
			else if( rtp_get_parser_state() == RTP_MESSAGE_FOUND )
			{
				/* we have found a valid frame, let's send it to a client, and flush the work fifo */
				kmod_trace(RTP_PARSER_D"[p]msg found\n");
				rtp_copy_msg_to_client(g_rtp_frame_buffer + offset, rtp_get_payload_size() + RTP_SOF_SIZE + RTP_LENGTH_SIZE + RTP_FC_SIZE);
				offset += rtp_get_payload_size() + RTP_SOF_SIZE + RTP_LENGTH_SIZE + RTP_FC_SIZE;
				bytes_avail -= rtp_get_payload_size() + RTP_SOF_SIZE + RTP_LENGTH_SIZE + RTP_FC_SIZE;

				rtp_reset_parser();
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_prot_event_node, RTP_PROT_COPY_MESSAGE);
#endif
			}
			bytes_avail -= bytes_to_skip;
			offset += bytes_to_skip;
		}
	}while(!kthread_should_stop());

	return 0U;
}

/*! \fn static inline bool rtp_free_space_avail( struct kfifo *fifo, unsigned int size_to_wait )
    \brief This function checks if there is enough free space in the kfifo to write new bytes
    \param[in] fifo - The fifo in which the bytes must be written
    \param[in] size_to_wait - Free space must be bigger that this variable
    \retval true if there is enough free space in the fifo, false otherwise
*/
static inline bool rtp_free_space_avail( struct kfifo *fifo, unsigned int size_to_wait )
{
	bool is_data_avail = false;

	mb();
	if( kfifo_avail( fifo ) > size_to_wait )
	{
		is_data_avail = true;	
	}
	return is_data_avail;
}

/*! \fn void rtp_load_with_data( unsigned char *msg, unsigned int size )
    \brief Writes the data from the supplied buffer to the receive kfifo
    \param[in] msg - The buffer which contains the message
    \param[in] size - The size of the message
    \retval None
*/
void rtp_load_with_data( unsigned char *msg, unsigned int size )
{
	unsigned int bytes_to_write = 0U;
	unsigned int avail = 0U;
	unsigned int offset = 0U;
	int ret = 0;

	do
	{
		kmod_trace(RTP_PARSER_D"checking bytes avail\n");
		avail = kfifo_avail( &g_rtp_receive_fifo );
		if( 0U == avail )
		{
			kmod_trace(RTP_PARSER_D"waiting for bytes\n");
			do
			{
				ret = wait_event_interruptible_timeout( g_rtp_write_queue, rtp_free_space_avail( &g_rtp_receive_fifo, 0U ) == true,  msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
			}while( ret <= 0 );
			kmod_trace(RTP_PARSER_D"exited wait event with ret = %d\n",ret);

			avail = kfifo_avail( &g_rtp_receive_fifo );
		}

		if( size > avail )
		{
			bytes_to_write = avail;
		}
		else
		{
			bytes_to_write = size;
		}

		bytes_to_write = kfifo_in(&g_rtp_receive_fifo, msg + offset, bytes_to_write);
		kmod_trace(RTP_PARSER_D"wrote %d bytes in fifo\n",bytes_to_write);
#ifndef RTP_MON_REMOVED
		{
		    unsigned int fifo_bytes_avail = kfifo_avail(&g_rtp_receive_fifo);
		    rtp_mon_atomic_update_space_avail(RTP_BUF_IND_RECEIVE_FIFO_MIN_BYTES_AVAIL, fifo_bytes_avail);
		}
#endif /* RTP_MON_REMOVED */
		offset += bytes_to_write;
		size -= bytes_to_write;
		mb();

		wake_up_interruptible(&g_rtp_read_queue);
		kmod_trace(RTP_PARSER_D"woke up parser\n");
	}while( size > 0U );
}
