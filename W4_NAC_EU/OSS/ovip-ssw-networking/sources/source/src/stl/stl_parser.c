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
 *  14.02.2014		Marian Postevca			Creation
 */
#include <linux/kfifo.h>
#include <linux/wait.h>
#include "inc/stl_public.h"
#include "stl_private.h"
#include "stl_parser.h"
#include "inc/rtp_mon.h"
#include <linux/kmod_tracing.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>
#if defined(LINUX_TEST) || defined(WINDOWS_TEST)
#include <inc/stubs.h>
#endif

#define STL_PARSE_TAG      "stlparser:"
#define STL_PARSE_D        KERN_DEBUG STL_PARSE_TAG
#define STL_PARSE_I        KERN_INFO STL_PARSE_TAG
#define STL_PARSE_W        KERN_WARNING STL_PARSE_TAG
#define STL_PARSE_E        KERN_ERR STL_PARSE_TAG

#define STL_SOF_VALUE				0xAAAAU							/* SOF value */
#define STL_SOF_SIZE				2U								/* The size of the SOF field */
#define STL_LENGTH_SIZE				2U								/* The size of the length field */
#define STL_PARS_CRC_SIZE			1U								/* The size of the CRC field */
#define STL_MAX_MESSAGE_SIZE 		1024U							/* The maximum size (including header and CRC) for STL */
#define STL_MAX_PAYLOAD_SIZE		(STL_MAX_MESSAGE_SIZE - STL_SOF_SIZE - STL_LENGTH_SIZE - STL_PARS_CRC_SIZE)	/* The maximum size for the payload in a STL message */
#define STL_WORK_BUFFER_SIZE		(STL_MAX_MESSAGE_SIZE * 2U )		/* The maximum size of the work buffer, must hold at least 2 STL messages(1024*2) */

typedef enum
{
	STL_SOF_NOT_FOUND = 0U,
	STL_SOF_FOUND,
	STL_LENGTH_FOUND,
	STL_MESSAGE_FOUND
}STL_PARSER_STATE;	/* All the states in which the parser can be */

static unsigned char g_stl_frame_buffer[STL_WORK_BUFFER_SIZE];		/* Buffer which will hold the data read from the kfifo */

static unsigned char g_stl_receive_buffer[STL_MAX_MESSAGE_SIZE];	/* Buffer associated with the kfifo */

static STL_PARSER_STATE g_stl_parser_state = STL_SOF_NOT_FOUND;		/* The parser starts in STL_SOF_NOT_FOUND state */

static unsigned int g_stl_needed_bytes = 0U;						/* How many bytes are still needed in order to continue the validation of the message */

static unsigned int g_stl_payload_size = 0U;						/* The size of the payload that was identified during parsing */

static struct kfifo g_stl_receive_fifo;								/* The receive fifo */

static DECLARE_WAIT_QUEUE_HEAD(g_stl_read_queue);					/* The wait queue on which the parser waits for more data */

static DECLARE_WAIT_QUEUE_HEAD(g_stl_write_queue);					/* The wait queue on which the writer waits for free space in the kfifo */

struct task_struct *g_stl_parser_ts = NULL;							/* The task structure for the parser thread */


static inline unsigned int stl_be_to_le16( unsigned int be16 );

static inline STL_PARSER_STATE stl_get_parser_state( void );

static inline void stl_set_parser_state( STL_PARSER_STATE state );

static inline unsigned int stl_get_needed_bytes_count( void );

static inline void stl_set_needed_bytes_count( unsigned int needed_bytes );

static inline void stl_set_payload_size( unsigned int payload_size );

static inline unsigned int stl_get_payload_size( void );

static unsigned int stl_find_sof( unsigned char *data_buffer, unsigned int bytes_avail );

static unsigned int stl_find_length( unsigned char *data_buffer, unsigned int bytes_avail );

static unsigned char stl_validate_payload( unsigned char *temp_buffer, unsigned int payload_size );

static unsigned int stl_find_payload( unsigned char *data_buffer, unsigned int bytes_avail, unsigned int payload_size );

static inline bool stl_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait );

static void stl_wait_for_data( wait_queue_head_t *queue, struct kfifo *fifo, unsigned int size_to_wait);

static unsigned int stl_transfer_data( struct kfifo *src_fifo, unsigned char *temp_buffer, unsigned int bytes_free );

static unsigned int stl_fill_with_data( struct kfifo *src_fifo,
						   	   	   	    unsigned char *temp_buffer,
						   	   	   	    unsigned int bytes_taken,
						   	   	   	    unsigned int *offset,
						   	   	   	    unsigned int total_size,
						   	   	   	    wait_queue_head_t *read_queue,
						   	   	   	    wait_queue_head_t *write_queue );

static void stl_reset_parser( void );

static void stl_copy_msg_to_client( unsigned char *msg_buffer, unsigned int msg_size );

#if defined(NTW_QUICK_PARSING)
static unsigned int stl_quick_msg_search( unsigned char *temp_buffer, unsigned int bytes_avail );
#endif

static inline bool stl_free_space_avail( struct kfifo *fifo, unsigned int size_to_wait);

static int stl_start_parser( void *data );

#define MAX_BYTES_TO_PRINT 1024
#define DATA_BUF_SIZE 1200

/*! \fn void util_print_array(const char *hdr_str, unsigned char *msg, unsigned int bytes_to_print )
    \brief Prints the contents of the buffer passed as a parameter
    \param[in] hdr_str - Message header including severity.
    \param[in] msg - The buffer to print
    \param[in] bytes_to_print - Number of bytes to print
    \retval None
*/
void util_print_array(const char *hdr_str, unsigned char *msg, unsigned int bytes_to_print )
{
	unsigned int i = 0U;
	unsigned int bytes_actually_printed = bytes_to_print;
	static char data_buf[DATA_BUF_SIZE];

	int position = 0;

	if (bytes_actually_printed > MAX_BYTES_TO_PRINT) {
	    bytes_actually_printed = MAX_BYTES_TO_PRINT;
	}
	strncpy(data_buf, hdr_str, DATA_BUF_SIZE - 1);
	data_buf[DATA_BUF_SIZE - 1] = '\0';

	position = strlen(data_buf);

	for( i = 0U; (i < bytes_actually_printed) && (position < DATA_BUF_SIZE - 2); i++ )  /* Subtract -2 to allow for '\n' later on */
	{
	    position += snprintf(data_buf + position, DATA_BUF_SIZE - position - 1, "%02x ", msg[i]);
	}

	position = strlen(data_buf);
	if(position >= DATA_BUF_SIZE - 1)
	{
	    position = DATA_BUF_SIZE - 2; /* Klocwork: Should never happen (see above): Cut one character to allow for '\n' */
	}

	data_buf[position] = '\n';
	data_buf[position + 1] = '\0';

	kmod_trace(data_buf);
}

/*! \fn int stl_init_parser( void )
    \brief Must be called before passing messages to the parser(initializes the kfifo)
    \retval >=0 - in case of success, negative in case of error
*/
int stl_init_parser( void )
{
	int errValue = 0U;
	struct sched_param 		param = { .sched_priority = MAX_RT_PRIO - 2 };

	kfifo_init(&g_stl_receive_fifo,g_stl_receive_buffer,STL_MAX_MESSAGE_SIZE);
	g_stl_parser_ts = kthread_run( stl_start_parser, NULL, "stl_parser_thread" );
	if(IS_ERR(g_stl_parser_ts))
	{
		kmod_trace(STL_PARSE_E"cannot start stl parser thread = 0x%x\n", g_stl_parser_ts);
		errValue = -1;
	}
	else
	{
		if( sched_setscheduler(g_stl_parser_ts, SCHED_FIFO, &param) )
		{
			kmod_trace(STL_PARSE_E"cannot set stl_parser_thread scheduling policy\n");
		}
	}
	return errValue;
}

/*! \fn static inline unsigned int stl_be_to_le16( unsigned int be16 )
    \brief Converts a 16bit value from big-endian to little-endian
    \param[in] be16 - The big endian value to be converted
    \retval The little-endian value
*/
static inline unsigned int stl_be_to_le16( unsigned int be16 )
{
	unsigned int le16 = 0U;

	 le16 = ((be16 & 0x00ffU) << 8U) |
			 ((be16 & 0xff00U) >> 8U);
	return le16;
}

/*! \fn static inline STL_PARSER_STATE stl_get_parser_state( void )
    \brief Returns the current state of the parser(what part of the messages it has identified)
    \retval STL_PARSER_STATE - The stage of message detection
*/
static inline STL_PARSER_STATE stl_get_parser_state( void )
{
	return g_stl_parser_state;
}

/*! \fn static inline void stl_set_parser_state( STL_PARSER_STATE state )
    \brief Sets the current state of the parser(what part of the messages it has identified)
    \param[in] state - The current state of the parser
    \retval None
*/
static inline void stl_set_parser_state( STL_PARSER_STATE state )
{
	g_stl_parser_state = state;
}

/*! \fn static inline void stl_set_needed_bytes_count( unsigned int needed_bytes )
    \brief Sets the number of bytes that are needed to continue the message parsing
    \param[in] needed_bytes - The number of bytes that are needed
    \retval None
*/
static inline void stl_set_needed_bytes_count( unsigned int needed_bytes )
{
	g_stl_needed_bytes = needed_bytes;
}

/*! \fn static inline unsigned int stl_get_needed_bytes_count( void )
    \brief Returns the number of bytes that are needed to continue the message parsing
    \retval The number of bytes that are needed to continue the parsing
*/
static inline unsigned int stl_get_needed_bytes_count( void )
{
	return g_stl_needed_bytes;
}

/*! \fn static inline void stl_set_payload_size( unsigned int payload_size )
    \brief Sets the payload size that was identified during the parsing of the message(including CRC)
    \param[in] payload_size - The size of the payload
    \retval None
*/
static inline void stl_set_payload_size( unsigned int payload_size )
{
	g_stl_payload_size = payload_size;
}

/*! \fn static inline unsigned int stl_get_payload_size( void )
    \brief Returns the size of the payload that was identified during message parsing(including CRC)
    \retval The size of the payload
*/
static inline unsigned int stl_get_payload_size( void )
{
	return g_stl_payload_size;
}

/*! \fn static unsigned int stl_find_sof( unsigned char *data_buffer, unsigned int bytes_avail )
    \brief Searches in the buffer passed if any of the starting bytes are equal to the SOF value
    \param[in] data_buffer - The buffer in which to search
    \param[in] bytes_avail - The number of bytes that can be parsed in data_buffer
    \retval Returns the number of bytes to skip in the buffer(STL_SOF_SIZE in case no bytes are found to match the STL_SOF_VALUE, 0 in case the STL_SOF_VALUE was found)
*/
static unsigned int stl_find_sof( unsigned char *data_buffer, unsigned int bytes_avail )
{
	unsigned int sof = 0U;
	unsigned char sof_lower_nibble = 0U;
	unsigned int bytes_to_skip = 0U;
	unsigned int sof_value = STL_SOF_VALUE;

	if( bytes_avail < STL_SOF_SIZE )
	{
		stl_set_needed_bytes_count(STL_SOF_SIZE-bytes_avail);
		kmod_trace(STL_PARSE_D"sof needed bytes = %d\n", STL_SOF_SIZE-bytes_avail);
	}
	else
	{
		/* we are at starting point, get the calculated bytes */
		memcpy(&sof, data_buffer, STL_SOF_SIZE);
		sof = stl_be_to_le16(sof);
		kmod_trace(STL_PARSE_D"sof value = 0x%x\n", sof);
		if( memcmp(&sof, &sof_value, STL_SOF_SIZE ) == 0 )
		{
			/* found a start of frame */
			stl_set_parser_state(STL_SOF_FOUND);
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

/*! \fn static unsigned int stl_find_length( unsigned char *data_buffer, unsigned int bytes_avail )
    \brief Reads the length value of the message from the buffer
    \param[in] data_buffer - The buffer in which to search
    \param[in] bytes_avail - The number of bytes that can be parsed in data_buffer
    \retval Returns the number of bytes to skip in the buffer(1 in case the length is not valid, 0 in case the length is valid)
*/
static unsigned int stl_find_length( unsigned char *data_buffer, unsigned int bytes_avail )
{
	unsigned int length = 0U;
	unsigned int bytes_to_skip = 0U;

	if( bytes_avail < ( STL_SOF_SIZE + STL_LENGTH_SIZE ) )
	{
		stl_set_needed_bytes_count( ( STL_SOF_SIZE + STL_LENGTH_SIZE ) - bytes_avail );
		kmod_trace(STL_PARSE_D"length needed bytes = %d\n", ( STL_SOF_SIZE + STL_LENGTH_SIZE ) - bytes_avail);
	}
	else
	{
		/* get the length */
		memcpy(&length, data_buffer, STL_LENGTH_SIZE);
		length = stl_be_to_le16(length);
		kmod_trace(STL_PARSE_D"length value = 0x%x\n", length);
		if( length > STL_MAX_PAYLOAD_SIZE )
		{
			/* we haven't found the start of frame, so discard the first byte */
			bytes_to_skip++;
			stl_set_parser_state( STL_SOF_NOT_FOUND );
		}
		else
		{
			/* found a valid length */
			stl_set_parser_state( STL_LENGTH_FOUND );
			stl_set_payload_size( length + STL_PARS_CRC_SIZE );
		}
	}
	return bytes_to_skip;
}

/*! \fn static unsigned char stl_validate_payload( unsigned char *temp_buffer, unsigned int payload_size )
    \brief Calculates the CRC of the payload and checks if it matches the CRC written as the last byte in the message
    \param[in] temp_buffer - The buffer which holds the data that must be validated
    \param[in] payload_size - The size of the payload that must be validated(LENGTH+payload+CRC)
    \retval Returns 0 in case the message is not valid, 1 in case it is valid
*/
static unsigned char stl_validate_payload( unsigned char *temp_buffer, unsigned int payload_size )
{
	unsigned int index = 0;
	unsigned int checksum = 0U;
	unsigned char valid = 0U;

	for( index = 0; index < payload_size - STL_PARS_CRC_SIZE; index++ )
		checksum = checksum ^ temp_buffer[index];

	if( checksum == temp_buffer[payload_size - 1] )
	{
		/* we have a valid payload */
		valid = 1U;
	}
	else
	{
		kmod_trace(STL_PARSE_W"calculated CRC = %02X, received CRC = %02X\n",checksum,temp_buffer[payload_size - 1]);
	}
	return valid;
}

/*! \fn static unsigned int stl_find_payload( unsigned char *data_buffer, unsigned int bytes_avail, unsigned int payload_size )
    \brief Identifies the payload part of the message
    \param[in] data_buffer - The buffer which holds the data that must be validated
    \param[in] bytes_avail - The number of bytes that can be parsed in data_buffer
    \param[in] payload_size - The size of the payload that was identified
    \retval In case the payload is not valid returns the number of bytes that must be skipped, 0 in case the payload is valid
*/
static unsigned int stl_find_payload( unsigned char *data_buffer, unsigned int bytes_avail, unsigned int payload_size )
{
    unsigned char valid = 0U;
    unsigned int bytes_to_skip = 0U;

    if( bytes_avail < ( STL_SOF_SIZE + STL_LENGTH_SIZE + payload_size ) )
    {
        stl_set_needed_bytes_count( ( STL_SOF_SIZE + STL_LENGTH_SIZE + payload_size ) - bytes_avail );
        kmod_trace(STL_PARSE_D"payload needed bytes = %d\n", ( STL_SOF_SIZE + STL_LENGTH_SIZE + payload_size ) - bytes_avail);
    }
    else
    {
        /* check if crc matches */
        valid = stl_validate_payload(data_buffer, payload_size + STL_LENGTH_SIZE );

        if( valid == 0U )
        {
            /* we haven't found a valid frame, so drop the first byte and start from scratch */
            /* mismatch in crc, increment error counter */
            rtp_mon_increment_indicator(RTP_INDICATOR_STL_CRC_ERR);
            kmod_trace(STL_PARSE_W"payload invalid\n");
            bytes_to_skip++;
            stl_reset_parser();
        }
        else
        {
            /* found a valid payload */
            /* crc is ok, reset the crc error counter */
            rtp_mon_increment_indicator(RTP_INDICATOR_STL_CRC_OK);
            kmod_trace(STL_PARSE_D"payload valid\n");
            stl_set_parser_state(STL_MESSAGE_FOUND);
        }
    }
    return bytes_to_skip;
}

/*! \fn static inline bool stl_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait )
    \brief This function checks if there is enough data in the kfifo for the parser to continue
    \param[in] fifo - The fifo in which the bytes must be waited
    \param[in] size_to_wait - The number of bytes that must be waited
    \retval true if there is enough data in the fifo, false otherwise
*/
static inline bool stl_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait )
{
	bool is_data_avail = false;

	mb();
	if( kfifo_len( fifo ) >= size_to_wait )
	{
		is_data_avail = true;
	}
	return is_data_avail;
}

/*! \fn static void stl_wait_for_data( wait_queue_head_t *queue, struct kfifo *fifo, unsigned int size_to_wait)
    \brief The function will block until either the number of bytes requested are available or the wait is interrupted
    \param[in] queue - The queue on which to wait for data
    \param[in] fifo - The fifo in which the bytes must be waited
    \param[in] size_to_wait - The number of bytes that must be waited
    \retval None
*/
static void stl_wait_for_data( wait_queue_head_t *queue, struct kfifo *fifo, unsigned int size_to_wait)
{
	int ret = 0;

	do
	{
		ret = wait_event_interruptible_timeout( (*queue), stl_is_data_avail( fifo, size_to_wait ) == true,  msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
	}while( ret <= 0);
}

/*! \fn static unsigned int stl_transfer_data( struct kfifo *src_fifo, unsigned char *temp_buffer, unsigned int bytes_free )
    \brief Copies the data from the kfifo to the buffer passed as a parameter
    \param[in] src_fifo - The kfifo from which the bytes must be copied
    \param[in] temp_buffer - The destination buffer in which the kfifo data will be written
    \param[in] bytes_free - The number of bytes that are available in temp_buffer to write
    \retval The number of bytes actually copied
*/
static unsigned int stl_transfer_data( struct kfifo *src_fifo, unsigned char *temp_buffer, unsigned int bytes_free )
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
		kmod_trace(STL_PARSE_D"Bytes avail = %d\n",bytes_avail);
	}

	/* return how many bytes we actually copied */
	return bytes_avail;
}


/*! \fn static unsigned int stl_fill_with_data( struct kfifo *src_fifo,
						   	   	   	    		unsigned char *temp_buffer,
						   	   	   	    		unsigned int bytes_taken,
						   	   	   	    		unsigned int *offset,
						   	   	   	    		unsigned int total_size,
						   	   	   	    		wait_queue_head_t *read_queue,
						   	   	   	    		wait_queue_head_t *write_queue )
    \brief Fills the temporary buffer with more data from the kfifo
    \param[in] src_fifo - The kfifo from which the bytes must be copied
    \param[in] temp_buffer - The destination buffer in which the kfifo data will be written
    \param[in] bytes_taken - The number of bytes that are already written in the buffer
    \param[in/out] offset - The offset in the buffer where the already written bytes are located
    \param[in] total_size - The maximum size of the buffer
    \param[in] read_queue - The queue on which to wait for data
    \param[in] write_queue - The queue on which the writer thread waits for the kfifo to get empty
    \retval The number of bytes actually copied
*/
static unsigned int stl_fill_with_data( struct kfifo *src_fifo,
						   	   	   	    unsigned char *temp_buffer,
						   	   	   	    unsigned int bytes_taken,
						   	   	   	    unsigned int *offset,
						   	   	   	    unsigned int total_size,
						   	   	   	    wait_queue_head_t *read_queue,
						   	   	   	    wait_queue_head_t *write_queue )
{
	unsigned int bytes_avail = 0U;

	if( stl_get_needed_bytes_count() > 0U )
	{
		/* we don't have enough bytes to continue the parsing so wait for more */
		memmove(temp_buffer, temp_buffer + *offset, bytes_taken);
		stl_wait_for_data( read_queue, src_fifo, stl_get_needed_bytes_count() );
		bytes_avail = stl_transfer_data( src_fifo, temp_buffer + bytes_taken, total_size - bytes_taken );
		stl_set_needed_bytes_count(0U);
		mb();
		wake_up_interruptible(write_queue);
		*offset = 0U;

		util_print_array(STL_PARSE_D"added:\t", g_stl_frame_buffer,bytes_avail + bytes_taken);
	}
	return bytes_avail;
}

/*! \fn static void stl_reset_parser( void )
    \brief Resets the parser to start looking for sof again
    \retval None
*/
static void stl_reset_parser( void )
{
	kmod_trace(STL_PARSE_D"resetting parser\n");
	stl_set_parser_state(STL_SOF_NOT_FOUND);
	stl_set_payload_size( 0U );
	stl_set_needed_bytes_count(0U);
}

/*! \fn void stl_copy_msg_to_client( unsigned char *msg_buffer, unsigned int msg_size )
    \brief Copies the identified message to parser's client
    \param[in] msg_buffer - The buffer which contains the message
    \param[in] msg_size - The size of the message
    \retval None
*/
static void stl_copy_msg_to_client( unsigned char *msg_buffer, unsigned int msg_size )
{
	stl_dispatch_data(msg_buffer, msg_size);
}

#if defined(NTW_QUICK_PARSING)
/*! \fn static unsigned int stl_quick_msg_search( unsigned char *temp_buffer, unsigned int bytes_avail )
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
static unsigned int stl_quick_msg_search( unsigned char *temp_buffer, unsigned int bytes_avail )
{
	unsigned int bytes_to_skip = 0U;
	unsigned int offset = 0U;
	unsigned char identified_partial_frame = 0U;
	unsigned int last_frame_starting_offset = 0U;

	stl_reset_parser();

	while( bytes_avail > 0 )
	{
		/* check to see if we don't have enough bytes to complete the frame */
		if( stl_get_needed_bytes_count() > 0U )
		{
			/* did we find at least a start of frame */
			if( stl_get_parser_state() != STL_SOF_NOT_FOUND )
			{
				/* it seems we identified a frame but don't have enough bytes to validate it,
				 * let's continue the search looking for a new frame
				 */
				kmod_trace(STL_PARSE_D"[q]found partial frame\n");
				identified_partial_frame = 1U;
			}

			bytes_avail--;
			if( 0U != bytes_avail )
			{
				/* we still have some bytes to parse so we can increment the offset
				 * if there are no more bytes available then we can't increment the offset because we would lose the last byte*/
				offset++;
				kmod_trace(STL_PARSE_D"[q]increment offset\n");
			}

			stl_reset_parser();
		}
		/* we have some bytes in the work fifo, maybe we can find a frame in there */
		if( stl_get_parser_state() == STL_SOF_NOT_FOUND )
		{
			/* let's try to find the SOF */
			kmod_trace(STL_PARSE_D"[q]searching sof\n");
			bytes_to_skip = stl_find_sof( temp_buffer + offset, bytes_avail );
		}
		else if( stl_get_parser_state() == STL_SOF_FOUND )
		{
			/* let's try to find the length */
			kmod_trace(STL_PARSE_D"[q]searching length\n");
			bytes_to_skip = stl_find_length( temp_buffer + offset + STL_SOF_SIZE, bytes_avail );
		}
		else if( stl_get_parser_state() == STL_LENGTH_FOUND )
		{
			/* let's try to find the payload */
			kmod_trace(STL_PARSE_D"[q]searching payload\n");
			bytes_to_skip = stl_find_payload( temp_buffer + offset + STL_SOF_SIZE, bytes_avail, stl_get_payload_size() );
		}
		else if( stl_get_parser_state() == STL_MESSAGE_FOUND )
		{
			if( 1U == identified_partial_frame )
			{
				/* we have found a valid frame, but previously we also identified a potential frame
				 * it is very unlikely that the previous one was valid, so we can ignore those bytes
				 */
				kmod_trace(STL_PARSE_D"[q]unsetting identified frame\n");
				identified_partial_frame = 0U;
			}

			kmod_trace(STL_PARSE_D"[q]msg found\n");
			stl_copy_msg_to_client(temp_buffer + offset, stl_get_payload_size() + STL_SOF_SIZE + STL_LENGTH_SIZE);
			offset += stl_get_payload_size() + STL_SOF_SIZE + STL_LENGTH_SIZE;
			last_frame_starting_offset = offset;
			bytes_avail -= stl_get_payload_size() + STL_SOF_SIZE + STL_LENGTH_SIZE;

			stl_reset_parser();
		}
		bytes_avail -= bytes_to_skip;
		offset += bytes_to_skip;
	}

	if( 1U == identified_partial_frame )
	{
		/* we have identified a partial frame but we couldn't find a full frame so we
		 * must wait for more bytes */
		kmod_trace(STL_PARSE_D"[q]setting  last frame offset\n");
		offset = last_frame_starting_offset;

		stl_reset_parser();
	}

	stl_reset_parser();

	return offset;
}
#endif
/*! \fn static int stl_start_parser( void *data )
    \brief Iterates until is signaled, looking for RTP messages in the receive kfifo
    \param[in] data - Pointer to user supplied data to the thread
    \retval 0
*/
static int stl_start_parser( void *data )
{
	unsigned int bytes_avail = 0U;
	unsigned int bytes_to_skip = 0U;
	unsigned int offset = 0U;

	do
	{
		if( 0U == bytes_avail )
		{
			/* there is nothing in the working fifo, so we are waiting for a SOF */
			offset = 0U;
			stl_wait_for_data( &g_stl_read_queue, &g_stl_receive_fifo, STL_SOF_SIZE );
			bytes_avail = stl_transfer_data( &g_stl_receive_fifo, g_stl_frame_buffer, STL_WORK_BUFFER_SIZE );
			mb();
			wake_up_interruptible(&g_stl_write_queue);

			util_print_array(STL_PARSE_D"copied:\t", g_stl_frame_buffer,bytes_avail);


#if defined(NTW_QUICK_PARSING)
			kmod_trace(STL_PARSE_D"p1: searching quick message\n");
			offset = stl_quick_msg_search(g_stl_frame_buffer, bytes_avail);
			bytes_avail -= offset;
#endif
		}
		else
		{
			bytes_avail += stl_fill_with_data( &g_stl_receive_fifo,
											   g_stl_frame_buffer,
											   bytes_avail,
											   &offset,
											   STL_WORK_BUFFER_SIZE,
											   &g_stl_read_queue,
											   &g_stl_write_queue );

				/* we have some bytes in the work fifo, maybe we can find a frame in there */
			if( stl_get_parser_state() == STL_SOF_NOT_FOUND )
			{
#if defined(NTW_QUICK_PARSING)
				unsigned int bytes_parsed = 0U;
				kmod_trace(STL_PARSE_D"p2: searching quick message\n");
				/* maybe we can find a quick message, let's search */
				bytes_parsed = stl_quick_msg_search(g_stl_frame_buffer + offset, bytes_avail);
				bytes_avail -= bytes_parsed;
				offset += bytes_parsed;
#endif

				kmod_trace(STL_PARSE_D"[p]searching sof\n");

				/* let's try to find the SOF */
				bytes_to_skip = stl_find_sof( g_stl_frame_buffer + offset, bytes_avail );
			}
			else if( stl_get_parser_state() == STL_SOF_FOUND )
			{
				/* let's try to find the length */
				bytes_to_skip = stl_find_length( g_stl_frame_buffer + offset + STL_SOF_SIZE, bytes_avail );
				kmod_trace(STL_PARSE_D"[p]searching length\n");
			}
			else if( stl_get_parser_state() == STL_LENGTH_FOUND )
			{
				/* let's try to find the payload */
				bytes_to_skip = stl_find_payload( g_stl_frame_buffer + offset + STL_SOF_SIZE, bytes_avail, stl_get_payload_size() );
				if( stl_get_parser_state() != STL_MESSAGE_FOUND )
				{
					/* it seems that the message looked ok, but the payload is not ok */
					util_print_array(STL_PARSE_E"Message is invalid:\t", g_stl_frame_buffer,bytes_avail);
				}
				kmod_trace(STL_PARSE_D"[p]searching payload\n");
			}
			else if( stl_get_parser_state() == STL_MESSAGE_FOUND )
			{
				/* we have found a valid frame, let's send it to a client, and flush the work fifo */
				kmod_trace(STL_PARSE_D"[p]msg found\n");
				stl_copy_msg_to_client(g_stl_frame_buffer + offset, stl_get_payload_size() + STL_SOF_SIZE + STL_LENGTH_SIZE);
				offset += stl_get_payload_size() + STL_SOF_SIZE + STL_LENGTH_SIZE;
				bytes_avail -= stl_get_payload_size() + STL_SOF_SIZE + STL_LENGTH_SIZE;

				stl_reset_parser();
			}
			bytes_avail -= bytes_to_skip;
			offset += bytes_to_skip;
		}
	}while(!kthread_should_stop());
	return 0U;
}

/*! \fn static inline bool stl_free_space_avail( struct kfifo *fifo, unsigned int size_to_wait )
    \brief This function checks if there is enough free space in the kfifo to write new bytes
    \param[in] fifo - The fifo in which the bytes must be written
    \param[in] size_to_wait - Free space must be bigger that this variable
    \retval true if there is enough free space in the fifo, false otherwise
*/
static inline bool stl_free_space_avail( struct kfifo *fifo, unsigned int size_to_wait )
{
	bool is_data_avail = false;

	mb();
	if( kfifo_avail( fifo ) > size_to_wait )
	{
		is_data_avail = true;
	}
	return is_data_avail;
}

/*! \fn void stl_load_with_data( unsigned char *msg, unsigned int size )
    \brief Writes the data from the supplied buffer to the receive kfifo
    \param[in] msg - The buffer which contains the message
    \param[in] size - The size of the message
    \retval None
*/
void stl_load_with_data( unsigned char *msg, unsigned int size )
{
	unsigned int bytes_to_write = 0U;
	unsigned int avail = 0U;
	unsigned int offset = 0U;
	int ret = 0;

	do
	{
		avail = kfifo_avail( &g_stl_receive_fifo );
		if( 0U == avail )
		{
			do
			{
				ret = wait_event_interruptible_timeout( g_stl_write_queue, stl_free_space_avail( &g_stl_receive_fifo, 0U ) == true, msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
			}while( ret <= 0 );
			avail = kfifo_avail( &g_stl_receive_fifo );
		}

		if( size > avail )
		{
			bytes_to_write = avail;
		}
		else
		{
			bytes_to_write = size;
		}

		bytes_to_write = kfifo_in(&g_stl_receive_fifo, msg + offset, bytes_to_write);
#ifndef RTP_MON_REMOVED
        {
		    unsigned int fifo_bytes_avail = kfifo_avail(&g_stl_receive_fifo);
		    rtp_mon_atomic_update_space_avail(RTP_BUF_IND_STL_PARSER_FIFO_MIN_BYTES_AVAIL, fifo_bytes_avail);
        }
#endif /* RTP_MON_REMOVED */
		offset += bytes_to_write;
		size -= bytes_to_write;
		mb();
		wake_up_interruptible(&g_stl_read_queue);
	}while( size > 0U );
}
