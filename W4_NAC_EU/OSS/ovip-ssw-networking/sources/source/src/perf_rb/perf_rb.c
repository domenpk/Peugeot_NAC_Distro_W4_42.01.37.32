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
 *  28.10.2014		Marian Postevca			Creation
 */
#define KMOD_TRACING_ON 1
#include <linux/circ_buf.h>
#include <linux/kmod_tracing.h>
#include <linux/types.h>
#include <inc/perf_rb.h>
#include <linux/module.h>

#define BUF_SZ 					2048													/* The size of the circular buffer */
#define MAX_DATA_SIZE 			1024													/* Maximum size of data that can be added in one entry */
#define MAX_ENTRY_SIZE 			(MAX_DATA_SIZE + sizeof(timestamp_rb_perf_entry))		/* Total data occupied by one entry in the circular buffer */


#define circ_count(head, tail) \
          (CIRC_CNT((head), (tail), BUF_SZ))
#define circ_count_to_end(head,tail) \
          (CIRC_CNT_TO_END((head), (tail), BUF_SZ))
  /* space available: */
#define circ_space(head,tail) \
          (CIRC_SPACE((head), (tail), BUF_SZ))

#define circ_space_to_end(head,tail) \
         (CIRC_SPACE_TO_END((head), (tail), BUF_SZ))

#define PERF_RB_W        KERN_WARNING"perf_rb: "
#define PERF_RB_I        KERN_INFO"perf_rb: "
#define PERF_RB_E		 KERN_ERR"perf_rb: "

static char* g_stepStringMap[_MAX_STEP] =
{
	"ISR_PRE_ADD_STEP          ",
	"ISR_POST_ADD_STEP         ",
	"PROT_PARSER_STEP          ",
	"PQMGR_RECEIVE_WRITE_STEP  ",
	"PQMGR_RECEIVE_READ_STEP   ",
	"RECEIVED_BY_CLIENT        "
};

static struct circ_buf         g_data_timestamps;					/* Structure which will hold the circular buffer */
static spinlock_t 			   g_reader_lock;						/* Lock used to synchronize the readers of the circular buffer */
static spinlock_t 			   g_writer_lock;						/* Lock used to synchronize the writers of the circular buffer */
static u8 					   g_extract_buffer[MAX_ENTRY_SIZE];	/* Buffer to hold the biggest possible entry in the circular buffer */

static void timestamp_rb_make_space( struct circ_buf *circ, int size_to_free );
static int timestamp_rb_extract_data(int head, int tail, u8 *data_buffer, u16 data_len);

/*! \fn static void timestamp_rb_make_space( struct circ_buf *circ, int size_to_free )
    \brief Clears data from the circular buffer(starts from the oldest entries) until there is at least size_to_free bytes free
    \param[in] circ - The circular buffer
    \param[in] size_to_free - Number of bytes to free from the circular buffer
    \retval None
*/
static void timestamp_rb_make_space( struct circ_buf *circ, int size_to_free )
{
	/* Need to iterate over the circ_buf and dispose of entries until there is enough free space */
	timestamp_rb_perf_entry perf_entry;
	u8 *data_buffer = NULL;
	int head = 0;
	int tail = 0;
	int count_left = 0;
	int space_freed = 0;

	data_buffer = (u8*)&perf_entry;
	head = g_data_timestamps.head;
	do
	{
		tail = g_data_timestamps.tail;
		count_left = circ_count_to_end(head,tail);
		if( count_left >= sizeof(timestamp_rb_perf_entry))
		{
			memcpy(data_buffer,
					g_data_timestamps.buf + tail,
					sizeof(timestamp_rb_perf_entry) );
		}
		else
		{
			memcpy( data_buffer,
					g_data_timestamps.buf + tail,
					count_left );

			memcpy( data_buffer + count_left,
					g_data_timestamps.buf,
					sizeof(timestamp_rb_perf_entry) - count_left );
		}
		if( perf_entry.data_len > MAX_DATA_SIZE )
		{
			/* something is wrong, the entry size is bigger than the max data size, reset the buffer, break and return an error */
			g_data_timestamps.head = g_data_timestamps.tail = 0;
			kmod_trace(PERF_RB_E"we have parsed more bytes than MAX_DATA_SIZE,resetting buffer\n");
			kmod_trace(PERF_RB_E"Entry size = %d, MAX_DATA_SIZE = %d, head = %d, tail = %d, space to free = %d, space freed = %d\n",
					perf_entry.data_len,
					MAX_DATA_SIZE,
					head,
					tail,
					size_to_free,
					space_freed);
			break;
		}
		g_data_timestamps.tail = (tail + perf_entry.data_len + sizeof(timestamp_rb_perf_entry)) & (BUF_SZ-1);
		space_freed += perf_entry.data_len + sizeof(timestamp_rb_perf_entry);
	}while(space_freed<size_to_free);
}

/*! \fn static int timestamp_rb_extract_data(int head, int tail, u8 *data_buffer, u16 data_len)
    \brief Copies an entry from the circular buffer to the caller supplied data buffer
    \param[in] head - The current head index in the circular buffer
    \param[in] tail - The current tail index in the circular buffer
    \param[out] data_buffer - The data_buffer in which to copy the entry
    \param[in] data_len - The size of the data we must extract
    \retval >=0 If the data was extracted successfully, otherwise error
*/
static int timestamp_rb_extract_data(int head, int tail, u8 *data_buffer, u16 data_len)
{
	int count_left = 0;
	int ret = 0;
	if(circ_count(head,tail) < data_len + sizeof(timestamp_rb_perf_entry) )
	{
		ret = -1;
		kmod_trace(PERF_RB_E"Error when extracting data, circ_count = %d, entry size = %d\n",
				   circ_count(head,tail),
				   data_len + sizeof(timestamp_rb_perf_entry) );
	}
	else
	{
		tail = (tail + sizeof(timestamp_rb_perf_entry)) & (BUF_SZ-1);
		count_left = circ_count_to_end(head,tail);
		if( count_left >= data_len )
		{
			/* we can take the data in one go */
			memcpy(data_buffer, g_data_timestamps.buf + tail, data_len);
		}
		else
		{
			memcpy(data_buffer, g_data_timestamps.buf + tail, count_left);
			memcpy(data_buffer + count_left, g_data_timestamps.buf, data_len - count_left);
		}
	}
	return ret;
}

/*! \fn void timestamp_rb_init( void )
    \brief Initializes the circular buffer, must be called only once
    \retval None
*/
void timestamp_rb_init( void )
{
    static char *g_rb_buffer[BUF_SZ];                 /* Buffer for the circular buffer */

	memset(&g_data_timestamps,0, sizeof(g_data_timestamps));
	g_data_timestamps.buf = (char*)g_rb_buffer;
	spin_lock_init(&g_reader_lock);
	spin_lock_init(&g_writer_lock);
	mb();

	kmod_trace(PERF_RB_I"done init, MAX_DATA_SIZE = %d, BUF_SZ = %d\n",
			   MAX_DATA_SIZE,
			   BUF_SZ);
}

/*! \fn int timestamp_rb_add( const u8 *data, u16 data_len, timestamp_step step_to_update )
    \brief Adds entry to the circular buffer
    \param[in] data - The data to be added to the circular buffer
    \param[in] data_len - Size of the data to be added
    \param[in] step_to_update - The current checkpoint of this data
    \retval >=0 If the entry was added successfully, otherwise error
*/
int timestamp_rb_add( const u8 *data, u16 data_len, timestamp_step step_to_update )
{
	int head = 0;
	int tail = 0;
	int space_left = 0;
	timestamp_rb_perf_entry perf_entry;
	int total_size = sizeof(timestamp_rb_perf_entry) + data_len;
	int ret = 0;
	unsigned long flags;

	spin_lock_irqsave(&g_writer_lock, flags);

	head = g_data_timestamps.head;
	tail = g_data_timestamps.tail;

	if( (data_len == 0) || (total_size > BUF_SZ - 1) )
	{
		/* we can't even fit a single entry, return an error */
		ret = -1;
		kmod_trace(PERF_RB_E"Error when adding data, data_len = %d, total_size = %d, BUF_SZ = %d\n",
				   data_len,
				   total_size,
				   BUF_SZ);
	}
	else
	{
		struct timespec now;
		getrawmonotonic(&now);
		perf_entry.data_len = data_len;
		memset(perf_entry.data_timestamp, 0, _MAX_STEP * sizeof(perf_entry.data_timestamp[0]));
		perf_entry.data_timestamp[step_to_update] = (unsigned long long)(now.tv_sec * 1000000U) + (unsigned long long)(now.tv_nsec/1000U);

		space_left = circ_space( head, tail );
		if( total_size > space_left )
		{
			unsigned long flags_reader;
			/* we don't have enough space left, let's free some space, and start overwriting old data */

			spin_lock_irqsave(&g_reader_lock, flags_reader);

			/* The buffer could have been emptied until we took the spinlock, check again */
			head = g_data_timestamps.head;
			tail = g_data_timestamps.tail;
			space_left = circ_space( head,tail );
			if( space_left < total_size )
			{
				timestamp_rb_make_space(&g_data_timestamps, total_size-space_left);
			}
			spin_unlock_irqrestore(&g_reader_lock, flags_reader);
		}

		/*At this point we are sure that we have enough space to fit this entry, either in one part or in two parts */
		head = g_data_timestamps.head;
		tail = g_data_timestamps.tail;

		space_left = circ_space_to_end(head,tail);

		if(space_left >= sizeof(timestamp_rb_perf_entry) + data_len )
		{
			memcpy( g_data_timestamps.buf + head, &perf_entry, sizeof(timestamp_rb_perf_entry));
			memcpy( g_data_timestamps.buf + head + sizeof(timestamp_rb_perf_entry),
					data, data_len );
		}
		else
		{
			/* the circular buffer will wrap, let's copy first space_left bytes, and then the remaining */
			/* let's check if we can fit at least the header */
			if( space_left >= sizeof(timestamp_rb_perf_entry) )
			{
				/* Obama: yes we can */
				memcpy( g_data_timestamps.buf + head, &perf_entry, sizeof(timestamp_rb_perf_entry));
				if( space_left - sizeof(timestamp_rb_perf_entry) > 0 )
				{
					/* we wrote the header and we have some space for the data */
					memcpy( g_data_timestamps.buf + head + sizeof(timestamp_rb_perf_entry),
							data,
							space_left - sizeof(timestamp_rb_perf_entry));

					/* now write the remaining of the data */
					memcpy( g_data_timestamps.buf,
							data + (space_left - sizeof(timestamp_rb_perf_entry)),
							data_len - (space_left - sizeof(timestamp_rb_perf_entry)));
				}
				else
				{
					/* we wrote the header but we don't have space for the data, start from buf[0]*/
					memcpy( g_data_timestamps.buf,
							data,
							data_len);
				}
			}
			else
			{
				/* we can't copy all the bytes from the header in one go, copy as much as we can fit */
				int remaining_header_size = sizeof(timestamp_rb_perf_entry) - space_left;
				u8 *temp_buffer = (u8*)&perf_entry;
				memcpy( g_data_timestamps.buf + head, temp_buffer, space_left);
				memcpy( g_data_timestamps.buf, temp_buffer + space_left, remaining_header_size );
				memcpy( g_data_timestamps.buf + remaining_header_size, data, data_len);
			}
		}

		g_data_timestamps.head = (head + sizeof(timestamp_rb_perf_entry) + data_len) & (BUF_SZ-1);
	}
	spin_unlock_irqrestore(&g_writer_lock, flags);
	return ret;
}

/*! \fn int timestamp_rb_update( const u8 *data_to_search, u16 data_len, timestamp_step step_to_update )
    \brief Tries to find the data supplied by the caller in the circular buffer,
     	 	 if the data cannot be found it is added to the circular buffer
    \param[in] data_to_search - The data to be updated
    \param[in] data_len - The size of the data to update
    \param[int] step_to_update - The checkpoint which needs to be updated
    \retval >=0 If the data was updated or added successfully, otherwise error
*/
int timestamp_rb_update( const u8 *data_to_search, u16 data_len, timestamp_step step_to_update )
{
	timestamp_rb_perf_entry perf_entry;
	u8 *data_buffer = NULL;
	int head = 0;
	int tail = 0;
	int count_left = 0;
	u8 found_entry = 0;
	int ret = -1;
	unsigned long flags_writer;
	unsigned long flags;
	int bytes_parsed = 0;

	data_buffer = (u8*)&perf_entry;
	spin_lock_irqsave(&g_writer_lock, flags_writer);
	spin_lock_irqsave(&g_reader_lock, flags);
	head = g_data_timestamps.head;
	tail = g_data_timestamps.tail;

	while( ( circ_count(head,tail) > 0 ) && ( found_entry == 0 ) )
	{
		count_left = circ_count_to_end(head,tail);
		if( count_left >= sizeof(timestamp_rb_perf_entry))
		{
			memcpy(data_buffer,
					g_data_timestamps.buf + tail,
					sizeof(timestamp_rb_perf_entry) );
		}
		else
		{
			memcpy( data_buffer,
					g_data_timestamps.buf + tail,
					count_left );

			memcpy( data_buffer + count_left,
					g_data_timestamps.buf,
					sizeof(timestamp_rb_perf_entry) - count_left );
		}


		if( perf_entry.data_len == 0 )
		{
			/* something is wrong, we have an entry with zero size, reset the buffer, break and return an error */
			g_data_timestamps.head = g_data_timestamps.tail = 0;
			kmod_trace(PERF_RB_E"Error when trying to update entry, entry size is zero, resetting rb\n");
			kmod_trace(PERF_RB_E"head = %d, tail = %d\n",
					   head,
					   tail);
			break;
		}
		if( perf_entry.data_len == data_len )
		{
			if( perf_entry.data_timestamp[step_to_update] == 0 )
			{
				if( perf_entry.data_len <= MAX_ENTRY_SIZE )
				{
					if( 0 == timestamp_rb_extract_data(head,tail,g_extract_buffer,perf_entry.data_len) )
					{
						if( memcmp(data_to_search,g_extract_buffer, perf_entry.data_len) == 0 )
						{
							/* found the entry we need to update */
							struct timespec now;
							getrawmonotonic(&now);
							perf_entry.data_timestamp[step_to_update] = (unsigned long long)(now.tv_sec * 1000000U) + (unsigned long long)(now.tv_nsec/1000U);
							found_entry = 1;
							break;
						}
					}
				}
			}
		}
		tail = (tail + perf_entry.data_len + sizeof(timestamp_rb_perf_entry)) & (BUF_SZ-1);
		bytes_parsed += perf_entry.data_len + sizeof(timestamp_rb_perf_entry);
		if( bytes_parsed > BUF_SZ )
		{
			/* something is wrong, we have parsed more bytes than the buffer contains, reset the buffer, break and return an error */
			g_data_timestamps.head = g_data_timestamps.tail = 0;
			kmod_trace(PERF_RB_E"we have parsed more bytes than the buffer can contain,resetting buffer\n");
			kmod_trace(PERF_RB_E"Bytes parsed = %d, buffer size = %d, head = %d, tail = %d, last size = %d\n",
					   bytes_parsed,
					   BUF_SZ,
					   head,
					   tail,
					   perf_entry.data_len);
			break;
		}
	}

	if( found_entry == 1 )
	{
		ret = 0;
		data_buffer = (u8*)&perf_entry;
		if( count_left >= sizeof(timestamp_rb_perf_entry))
		{
			memcpy( g_data_timestamps.buf + tail,
					data_buffer,
					sizeof(timestamp_rb_perf_entry) );
		}
		else
		{
			memcpy( g_data_timestamps.buf + tail,
					data_buffer,
					count_left );

			memcpy( g_data_timestamps.buf,
					data_buffer + count_left,
					sizeof(timestamp_rb_perf_entry) - count_left );
		}
		spin_unlock_irqrestore(&g_reader_lock, flags);
		spin_unlock_irqrestore(&g_writer_lock, flags_writer);
	}
	else
	{
		/* Couldn't find an entry to match this buffer, let's add it in the rb */
		spin_unlock_irqrestore(&g_reader_lock, flags);
		spin_unlock_irqrestore(&g_writer_lock, flags_writer);
		ret = timestamp_rb_add( data_to_search, data_len, step_to_update );
	}

	return ret;
}

/*! \fn int timestamp_rb_consume_entry( u8 *data_buffer, int data_buffer_len )
    \brief Removes an entry from the circular buffer and copies it into data_buffer
    \param[out] data_buffer - The buffer in which to copy the entry
    \param[in] data_buffer_len - The size of the buffer
    \retval >=0 If the data was consumed successfully, otherwise error
*/
int timestamp_rb_consume_entry( u8 *data_buffer, int data_buffer_len )
{
	timestamp_rb_perf_entry *perf_entry = NULL;
	int head = 0;
	int tail = 0;
	int count_left = 0;
	int size_to_copy = 0;
	int ret = 0;

	head = g_data_timestamps.head;
	tail = g_data_timestamps.tail;

	if( data_buffer_len < sizeof(timestamp_rb_perf_entry) )
	{
		kmod_trace(PERF_RB_E"Error when trying to consume buffer, buffer len = %d\n",
				   data_buffer_len,
				   circ_count( head,tail ) );
		ret = -1;
	}
	else if( circ_count(head,tail) == 0 )
	{
		ret = -1;
	}
	else
	{
		count_left = circ_count_to_end(head,tail);
		if( count_left >= sizeof(timestamp_rb_perf_entry))
		{
			memcpy(data_buffer,
					g_data_timestamps.buf + tail,
					sizeof(timestamp_rb_perf_entry) );
		}
		else
		{
			memcpy( data_buffer,
					g_data_timestamps.buf + tail,
					count_left );

			memcpy( data_buffer + count_left,
					g_data_timestamps.buf,
					sizeof(timestamp_rb_perf_entry) - count_left );
		}
		/* Now we have the full struct */
		perf_entry = (timestamp_rb_perf_entry*)data_buffer;
		size_to_copy = perf_entry->data_len;
		if( size_to_copy > MAX_DATA_SIZE )
		{
			/* we are trying to copy an entry which has a size bigger than MAX_DATA_SIZE, reset the buffer then return error */
			g_data_timestamps.head = g_data_timestamps.tail = 0;
			kmod_trace(PERF_RB_E"Consuming entry that has more bytes than MAX_DATA_SIZE,resetting buffer\n");
			kmod_trace(PERF_RB_E"Bytes to copy = %d, MAX_DATA_SIZE = %d, head = %d, tail = %d\n",
					   size_to_copy,
					   MAX_DATA_SIZE,
					   head,
					   tail);
			ret = -1;
		}
		else if( data_buffer_len < size_to_copy + sizeof(timestamp_rb_perf_entry) )
		{
			kmod_trace( PERF_RB_E"data_buffer_len = %d too small to fit one entry = %d\n",
					    data_buffer_len,
					    size_to_copy + sizeof(timestamp_rb_perf_entry));

			ret = -1;
		}
		else
		{
			if( count_left >= sizeof(timestamp_rb_perf_entry) + size_to_copy )
			{
				/* we can read everything in one go, no wrapping */
				memcpy(data_buffer + sizeof(timestamp_rb_perf_entry),
						g_data_timestamps.buf + tail + sizeof(timestamp_rb_perf_entry),
						size_to_copy );
			}
			else
			{
				/* we need to read in several steps */
				if( count_left > sizeof(timestamp_rb_perf_entry) )
				{
					/* we can read some data after the header without wrapping */
					memcpy( data_buffer + sizeof(timestamp_rb_perf_entry),
							g_data_timestamps.buf + tail + sizeof(timestamp_rb_perf_entry),
							count_left - sizeof(timestamp_rb_perf_entry) );

					memcpy( data_buffer + sizeof(timestamp_rb_perf_entry) + (count_left - sizeof(timestamp_rb_perf_entry)),
							g_data_timestamps.buf,
							size_to_copy - ( count_left - sizeof(timestamp_rb_perf_entry) ));
				}
				else
				{
					/* all the data starts after the wrapping */
					int offset = sizeof(timestamp_rb_perf_entry) - count_left;
					memcpy( data_buffer + sizeof(timestamp_rb_perf_entry),
							g_data_timestamps.buf + offset,
							size_to_copy);
				}
			}

			g_data_timestamps.tail = (tail + size_to_copy + sizeof(timestamp_rb_perf_entry)) & (BUF_SZ-1);

		}
	}

	return ret;
}


#define HEX_BYTE_LEN 4
#define US_IN_MS 1000LU
#define US_IN_SEC 1000000LU
#define MS_IN_SEC 1000LU
#define SEC_IN_MIN 60
#define MS_IN_MIN (SEC_IN_MIN * MS_IN_SEC)
#define MIN_IN_HOUR 60
#define US_IN_MIN (SEC_IN_MIN * US_IN_SEC)
#define US_IN_HOUR (MIN_IN_HOUR * US_IN_MIN)

/*! \fn void timestamp_dump_all_entries( char *spy_message, int buffer_size )
    \brief Removes all entries from the circular buffer and prints them using kmod_tracing
    \param[in] spy_message - The buffer in which to copy strings that are printed in DLT
    \param[in] buffer_size - The size of the spy_message buffer
    \retval None
*/
void timestamp_dump_all_entries( char *spy_message, int buffer_size )
{
	timestamp_rb_perf_entry *perf_entry = (timestamp_rb_perf_entry *)g_extract_buffer;
	int i = 0;
	char hex_byte[HEX_BYTE_LEN];
	int messages_found = 0;
	unsigned long flags;

	if( buffer_size < MAX_DATA_SIZE )
	{
		kmod_trace(PERF_RB_E"buffer size = %d is smaller than MAX_DATA_SIZE = %d\n",buffer_size,MAX_DATA_SIZE);
	}
	else
	{
		kmod_trace(PERF_RB_I"Dumping rb_perf entries");
		spin_lock_irqsave(&g_reader_lock, flags);

		while( timestamp_rb_consume_entry(g_extract_buffer,MAX_ENTRY_SIZE) == 0 )
		{
			if( perf_entry->data_len <= MAX_DATA_SIZE )
			{
				int j = 0;

				kmod_trace(PERF_RB_I"\n");
				kmod_trace(PERF_RB_I"--------------------------------------------------------------");

				for( j = 0; j < _MAX_STEP; j++ )
				{
					unsigned long long hour = perf_entry->data_timestamp[j];
					unsigned long long min = perf_entry->data_timestamp[j];
					unsigned long long sec = perf_entry->data_timestamp[j];
					unsigned long long msec = perf_entry->data_timestamp[j];
					unsigned long long usec = perf_entry->data_timestamp[j];

					do_div(hour,US_IN_HOUR);

					do_div(min,US_IN_MIN);
					min = do_div(min,MIN_IN_HOUR);

					do_div(sec,US_IN_SEC);
					sec = do_div(sec,SEC_IN_MIN);

					do_div(msec,US_IN_MS);
					msec = do_div(msec,MS_IN_SEC);

					usec = do_div(usec,US_IN_MS);
					snprintf(spy_message,
							buffer_size,
							"%02llu:%02llu:%02llu:%03llu.%03llu",
							hour,
							min,
							sec,
							msec,
							usec);

					kmod_trace(PERF_RB_I"%s | %s", g_stepStringMap[j], spy_message);
				}
				spy_message[0] = '\0'; /* Reset the string so that strlcat will append from the start */

				for (i = 0; i < perf_entry->data_len; i++)
				{
					snprintf(hex_byte, HEX_BYTE_LEN, " %02x", perf_entry->data[i]);
					strlcat(spy_message, hex_byte, buffer_size);
				}
				kmod_trace(PERF_RB_I"Data[%d]:\n",perf_entry->data_len);
				kmod_trace(PERF_RB_I"%s\n", spy_message);
				kmod_trace(PERF_RB_I"--------------------------------------------------------------");
			}
			messages_found++;
		}
		spin_unlock_irqrestore(&g_reader_lock, flags);
		if( 0 == messages_found )
		{
			kmod_trace(PERF_RB_W"no rb_perf entries");
		}
		else
		{
			kmod_trace(PERF_RB_I"Dumping rb_perf entries done");
		}
		spy_message[0] = '\0'; /* Reset the string so that strlcat will append from the start */
	}
}
