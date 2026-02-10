/*
 *       Copyright (c) Continental AG and subsidiaries 2013.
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
#ifndef _SHARED_POOL_H
#define _SHARED_POOL_H
#include <linux/kfifo.h>
#include <linux/types.h>
#include <inc/rtp_mon.h>

#if defined(LINUX_TEST) || defined(WINDOWS_TEST)
#include <inc/stubs.h>
#else
#include <linux/mutex.h>
#include <linux/bitmap.h>
#endif

#define SHP_MAX_NUMBER_OF_POOLS			4U		/* WARNING if you change the number of pools, the message number in each pool must be reevaluated */
#define SHP_MAX_MESSAGES_IN_POOL		64      /* the maximum number of messages in the biggest pool*/ /* WARNING if you change the pool size, the message number in each pool must be reevaluated */
#define SHP_MAX_MESSAGES				256 	/* Must be a multiple of 2 */
#define	SHP_NO_SPACE					13

#define SHP_POOL_NAME_LENGTH            30      /* pool name used for tracing maximum number of chars */

typedef struct
{
	DECLARE_BITMAP(free_msg_bitmap, SHP_MAX_MESSAGES_IN_POOL);
	u8 max_number_of_msgs;
#ifndef RTP_MON_REMOVED
	u8 msgs_available;
	u8 min_msgs_avail_traced;
#endif /* RTP_MON_REMOVED */
	u8 pool_id;
	u16 max_size_pool_entry;
	unsigned char *buffer;
}SHARED_POOL;

typedef struct
{
	SHARED_POOL pools[SHP_MAX_NUMBER_OF_POOLS];
	struct mutex pool_lock;
#ifndef RTP_MON_REMOVED
	char pool_name[SHP_POOL_NAME_LENGTH];
#endif /* RTP_MON_REMOVED */
}SHARED_POOL_MAP;

int shpReadMessage( SHARED_POOL_MAP *const pool_map,
					unsigned char *buffer,
					const unsigned int buffer_size,
					struct kfifo * const channel_kfifo,
					bool user_mode );

bool shpSpaceAvailForMsg( SHARED_POOL_MAP * const pool_map,
					 	  const u16 msg_length,
					 	  struct kfifo * const channel_kfifo );

int shpWriteMessage( SHARED_POOL_MAP * const pool_map,
					 const unsigned char * const message,
					 const u16 msg_length,
					 struct kfifo * channel_kfifo );

int shpInit( SHARED_POOL_MAP * const pool_map,
			  unsigned char * const pool_buffer,
			  const int max_pool_message_count,
			  const int min_pool_message_count,
			  const char * pool_name);
void shpDeInit( SHARED_POOL_MAP * const pool_map);
int shpCheckMessageAvailable( const struct kfifo * const channel_kfifo );
int shpFlushChannel( SHARED_POOL_MAP *const pool_map, struct kfifo * const channel_kfifo );

typedef struct
{
    char pool_name[SHP_POOL_NAME_LENGTH];
    int pool_msg_avail[SHP_MAX_NUMBER_OF_POOLS];
} SHARED_POOL_MAP_USAGE;

int shpGetUsage(SHARED_POOL_MAP_USAGE *pool_map_usage_arr, int arr_len);
#endif
