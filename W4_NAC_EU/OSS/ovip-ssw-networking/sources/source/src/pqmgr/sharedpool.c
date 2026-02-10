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

/**
 *  History:
 *  Date         	Author           		Reason
 *  24.11.2016      Sergiu Leu              (MRNEVSgp#32955) 1.1.15: /dev/vuc_can encrease rx fifo
 *  29.05.2014		Marian Postevca			Initial Version
 */
 
#include <linux/types.h>
#include <linux/kfifo.h>
#if defined(LINUX_TEST) || defined(WINDOWS_TEST)
#include <inc/stubs.h>
#else
#include <linux/kmod_tracing.h>
#include <linux/module.h>
#include <linux/bitmap.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#endif

#include <inc/sharedpool.h>
#include <inc/rtp_mon.h>
#include <inc/rtp.h>

#define POOL1_MAX_MESSAGE_SIZE			1024								/* The maximum message size that can be saved in pool 1 */
#define POOL2_MAX_MESSAGE_SIZE			(POOL1_MAX_MESSAGE_SIZE >> 1)		/* The maximum message size that can be saved in pool 2 */
#define POOL3_MAX_MESSAGE_SIZE			(POOL2_MAX_MESSAGE_SIZE >> 1)		/* The maximum message size that can be saved in pool 3 */
#define POOL4_MAX_MESSAGE_SIZE			(POOL3_MAX_MESSAGE_SIZE >> 1)		/* The maximum message size that can be saved in pool 4 */

#define MSG_LENGTH_SIZE					sizeof(u16)							/* The size of the message in the pool is written in the first 2 bytes */

#define CHANNEL_RB_ENTRY_SIZE			sizeof(u8)							/* The size of an entry in the kfifo(1 byte) */

#define POOL_ID_LOCATION				6			/* The index in the kfifo is saved as a 8 bit value, the pool id is saved on 2 bits, 6 and 7 bit */
#define POOL_ID_MASK					0xC0
#define INDEX_MASK						0x3F		/* The index in the pool uses the remaining bits(6 bits) */

#define SHP_TAG                         "shp:"
#define SHP_D                           KERN_DEBUG SHP_TAG
#define SHP_I							KERN_INFO SHP_TAG
#define SHP_E							KERN_ERR SHP_TAG
#define SHP_W							KERN_WARNING SHP_TAG

#if defined(KMOD_TRACING_ON)
	static unsigned char g_temp_buffer[256];	/* Buffer used to print the contents of the kfifo, without actually emptying the kfifo */
#endif

#ifndef RTP_MON_REMOVED
    #define POOL_ARR_LEN 20
	static DEFINE_MUTEX(g_pool_arr_lock);
	static int g_pool_arr_num_elem = 0;
	static const SHARED_POOL_MAP *g_pool_arr_trace[POOL_ARR_LEN]; /* array of pointers */

	static int addPoolMapToTraceArray(const SHARED_POOL_MAP *new_pool_map);
	static int removePoolMapFromTraceArray(const SHARED_POOL_MAP *pool_map_to_delete);
    #define INDEX_NOT_FOUND  -1
	static int getPoolMapArrayIndex(const SHARED_POOL_MAP *pool_map);
#endif /* RTP_MON_REMOVED */


static bool shFreeSpaceAvailInChannelMsgRb( const struct kfifo * const channel_kfifo );
static bool shpUpdateChannelMsgRb( struct kfifo * channel_kfifo, const u8 msgIndex );
static u8 shpCreateIndex( const u8 pool_id, const u8 index_in_pool );
static void shpGetAddress( const u8 index, u8 *pool_id, u8 *index_in_pool );
static SHARED_POOL* shpFindPool(SHARED_POOL * const shared_pools, unsigned int lengthOfMessage );
static int shpGetFreeSpace( SHARED_POOL * const shared_pools, u16 lengthOfMessage, unsigned int *free_bit, SHARED_POOL **pool_to_write );
static int shpGetMessageFromPool( SHARED_POOL * const shared_pools,
								  unsigned char * const buffer,
								  const unsigned int buffer_size,
								  struct kfifo * const channel_kfifo,
								  bool user_mode );
#ifndef RTP_MON_REMOVED
    /*! \fn static int getPoolMapArrayIndex(const SHARED_POOL_MAP *pool_map)
        \brief get index of a shared pool in the global array of pools
            NOTE: global mutex should be locked before doing any operations on the pool
        \param[in] pool_map - Pool map pointer to search in the array.
        \retval INDEX_NOT_FOUND on not found or index if found
    */
    static int getPoolMapArrayIndex(const SHARED_POOL_MAP *pool_map)
    {
        int i, found_idx = INDEX_NOT_FOUND;
        for (i = 0; (i < g_pool_arr_num_elem) && (found_idx == -1); i++)
        {
            if (pool_map == g_pool_arr_trace[i])
            {
                found_idx = i;
            }
        }
        return found_idx;
    }
    /*! \fn static int addPoolMapToTraceArray(const SHARED_POOL_MAP *new_pool_map)
        \brief adds pool map to the array of pool maps registered.
        \param[in] new_pool_map - Pool map pointer to be added.
        \retval -ENOMEM if no more space in array, -EINVAL if already added or NULL
                and 0 is success.
    */
    static int addPoolMapToTraceArray(const SHARED_POOL_MAP *new_pool_map)
    {
        int index;
        int ret_val = -EINVAL;

        mutex_lock(&g_pool_arr_lock);
        index = getPoolMapArrayIndex(new_pool_map);
        if ((INDEX_NOT_FOUND == index) && (NULL != new_pool_map))
        {
            if (g_pool_arr_num_elem < POOL_ARR_LEN)
            {
                g_pool_arr_trace[g_pool_arr_num_elem] = new_pool_map;
                g_pool_arr_num_elem++;
                ret_val = 0;
            }
            else
            {
                ret_val = -ENOMEM;
            }
        }
        mutex_unlock(&g_pool_arr_lock);
        return ret_val;
    }
    /*! \fn static int removePoolMapFromTraceArray(const SHARED_POOL_MAP *new_pool_map)
        \brief removes pool map to the array of pool maps registered.
        \param[in] new_pool_map - Pool map pointer to be removed.
        \retval -EINVAL if pool was not registered in the array or already removed,
                and 0 is success.
    */
    static int removePoolMapFromTraceArray(const SHARED_POOL_MAP *new_pool_map)
    {
        int index;
        int ret_val = -EINVAL;
        int i;

        mutex_lock(&g_pool_arr_lock);
        index = getPoolMapArrayIndex(new_pool_map);
        if ((index >= 0) && (index < g_pool_arr_num_elem))
        {
            g_pool_arr_num_elem--;
            for (i = index; i < g_pool_arr_num_elem; i++)
            {
                g_pool_arr_trace[i] = g_pool_arr_trace[i + 1];
            }
            g_pool_arr_trace[g_pool_arr_num_elem] = NULL;
            ret_val = 0;
        }
        mutex_unlock(&g_pool_arr_lock);
        return ret_val;
    }
#endif /* RTP_MON_REMOVED */

/*! \fn static bool shFreeSpaceAvailInChannelMsgRb( const struct kfifo * const channel_kfifo )
    \brief Checks if there is space in the message index kfifo, for a new index
    \param[in] channel_kfifo - The kfifo in which to write the index
    \retval true in case there is space, false otherwise
*/
static bool shFreeSpaceAvailInChannelMsgRb( const struct kfifo * const channel_kfifo )
{
	bool retVal = false;
	int room = 0;

	room = kfifo_avail( channel_kfifo );
	if( room >= CHANNEL_RB_ENTRY_SIZE )
	{
		retVal = true;
	}
	kmod_traceL(SHP_D"kfifo avail = %d\n", room );
	return retVal;
}

/*! \fn static bool shpUpdateChannelMsgRb( struct kfifo * channel_kfifo, const u8 msgIndex )
    \brief Writes in the kfifo the message index
    \param[in] channel_kfifo - The kfifo in which to write the index
	\param[in] msgIndex - The index that must be written
    \retval true in case the index was written, false otherwise
*/
static bool shpUpdateChannelMsgRb( struct kfifo * channel_kfifo, const u8 msgIndex )
{
	bool retVal = false;
	int bytes_wrote = 0;
#if defined(KMOD_TRACING_ON)
	unsigned int i = 0;
	unsigned int peek_len;
#endif

	kmod_traceL(SHP_D"writing to kfifo = %d\n", msgIndex );
	bytes_wrote = kfifo_in( channel_kfifo, &msgIndex, CHANNEL_RB_ENTRY_SIZE );
	if( bytes_wrote > 0 )
	{
#if defined(KMOD_TRACING_ON)
		peek_len = kfifo_out_peek(channel_kfifo,g_temp_buffer,kfifo_len(channel_kfifo));
		kmod_traceL(SHP_D"wr kfifo contents, len[%d]: ", peek_len );
		for( i = 0; i < peek_len; i++ )
		{
			kmod_trace(SHP_D"%d ", g_temp_buffer[i] );
		}
#endif
		retVal = true;
	}

	return retVal;
}

/*! \fn static u8 shpCreateIndex( const u8 pool_id, const u8 index_in_pool )
    \brief Creates an index to save in the kfifo, based on the pool id and the index in the pool
    \param[in] pool_id - The pool which holds the message
	\param[in] index_in_pool - The specific index in the pool which holds the message
    \retval The index that must be saved in the kfifo
*/
static u8 shpCreateIndex( const u8 pool_id, const u8 index_in_pool )
{
	u8 index = 0;
	index = ( pool_id << POOL_ID_LOCATION ) | index_in_pool;
	return index;
}

/*! \fn static void shpGetAddress( const u8 index, u8 *pool_id, u8 *index_in_pool )
    \brief Returns the address of the message based on the index
    \param[in] index - Array of shared pools
    \param[out] pool_id - The pool which holds the message
	\param[out] index_in_pool - The specific index in the pool which holds the message
    \retval None
*/
static void shpGetAddress( const u8 index, u8 *pool_id, u8 *index_in_pool )
{
	*pool_id = ( index & POOL_ID_MASK ) >> POOL_ID_LOCATION;
	*index_in_pool = index & INDEX_MASK;
}

/*! \fn static SHARED_POOL* shpFindPool( SHARED_POOL * const shared_pools, const unsigned int lengthOfMessage )
    \brief Returns a pool that has theoretically hold a message of the specified size
    \param[in] shared_pools - Array of shared pools
    \param[in] lengthOfMessage - The size of the message
    \retval Non null in case of success, null otherwise
*/
static SHARED_POOL* shpFindPool( SHARED_POOL * const shared_pools, const unsigned int lengthOfMessage )
{
	SHARED_POOL   	*pool_to_search = NULL;

	if( lengthOfMessage <= POOL4_MAX_MESSAGE_SIZE )
	{
		pool_to_search = &shared_pools[3];
	}
	else if( lengthOfMessage <= POOL3_MAX_MESSAGE_SIZE )
	{
		pool_to_search = &shared_pools[2];
	}
	else if( lengthOfMessage <= POOL2_MAX_MESSAGE_SIZE )
	{
		pool_to_search = &shared_pools[1];
	}
	else if(  lengthOfMessage <= POOL1_MAX_MESSAGE_SIZE )
	{
		pool_to_search = &shared_pools[0];
	}
	else
	{
		pool_to_search = NULL; /*Nothing to do, for klocwork*/
		kmod_traceL(SHP_W"no more pools, for msg with size = %d\n", lengthOfMessage );
	}
	return pool_to_search;
}

/*! \fn static int shpGetFreeSpace( SHARED_POOL * const shared_pools, const u16 lengthOfMessage, unsigned int *free_bit, SHARED_POOL **pool_to_write )
    \brief Searches for a pool that can hold a message of specified length
    \param[in] shared_pools - Array of shared pools
    \param[in] lengthOfMessage - The size of the message
    \param[out] free_bit - The index in the bitmap which is free
    \param[out] pool_to_write - The pool in which we can write the message
    \retval  >=0 In case of success, otherwise error
*/
static int shpGetFreeSpace( SHARED_POOL * const shared_pools, const u16 lengthOfMessage, unsigned int *free_bit, SHARED_POOL **pool_to_write )
{
	SHARED_POOL   	*pool_to_search = NULL;
	int 			retVal = -1;
	u16				tmpLength = lengthOfMessage;
	bool			goToNextPool = false;

	kmod_traceL(SHP_D"searching for %d bytes free space\n", lengthOfMessage );
	do
	{
		pool_to_search = shpFindPool( shared_pools, tmpLength );
		if( NULL != pool_to_search )
		{
			*free_bit = find_first_zero_bit(pool_to_search->free_msg_bitmap, pool_to_search->max_number_of_msgs );
			if( *free_bit < pool_to_search->max_number_of_msgs )
			{
				kmod_traceL(SHP_D"free bit is valid, free index = %d, pool = %d\n", *free_bit, pool_to_search->pool_id );
				retVal = 0;
				*pool_to_write = pool_to_search;
				goToNextPool = false;
			}
			else
			{
				kmod_traceL(SHP_D"free bit found is too big, free index = %d, going to next pool\n", *free_bit );
				tmpLength = lengthOfMessage + pool_to_search->max_size_pool_entry; /* we couldn't find any messages in this pool, go to the next pool */
				/* no problem with overflow because at maximum we could add 1024 + 1024
				 * lower than 65535
				 */
				goToNextPool = true;
			}
		}
	}while( ( pool_to_search != NULL ) && ( true == goToNextPool ) );
	return retVal;
}

/*! \fn bool static int shpGetMessageFromPool( SHARED_POOL * const shared_pools,
								  unsigned char * const buffer,
								  const unsigned int buffer_size,
								  struct kfifo * const channel_kfifo,
								  bool user_mode )
    \brief Reads a message from the pool, if the message is bigger than buffer_size, the function will read as much as the buffer can fit
    \param[in] shared_pools - Array of shared pools
    \param[in] buffer - The buffer in which the read message will be written
    \param[in] buffer_size - The size of the passed buffer
    \param[in] channel_kfifo - The kfifo which holds the address of the messages
    \param[in] user_mode - If true then the function will use copy_to_user, otherwise it will use memcpy
    \retval  Number of bytes read, negative or zero in case of error
*/
static int shpGetMessageFromPool( SHARED_POOL * const shared_pools,
								  unsigned char * const buffer,
								  const unsigned int buffer_size,
								  struct kfifo * const channel_kfifo,
								  bool user_mode )
{
	int			length = 0;
	u8			index;
	u8 			pool_id = 0;
	u8			index_in_pool = 0;
	u16			msgSize = 0;
	int 		retVal = -EFAULT;
	unsigned 	int 	i = 0;

#if defined(KMOD_TRACING_ON)
	unsigned 	int peek_len;
#endif

	/* We have data to read. Find out its location */

	/* Peek at the message index from fifo */
	length = kfifo_out_peek( channel_kfifo, &index, CHANNEL_RB_ENTRY_SIZE ); /* just get one element(u8) */
	if( length >= CHANNEL_RB_ENTRY_SIZE )
	{
		kmod_traceL(SHP_D"reading kfifo = %d\n", index );

#if defined(KMOD_TRACING_ON)
		peek_len = kfifo_out_peek(channel_kfifo, g_temp_buffer, kfifo_len(channel_kfifo) );
		kmod_traceL(SHP_D"rd kfifo contents, len[%d]: ", peek_len );
		for( i = 0; i < peek_len; i++ )
		{
			kmod_trace(SHP_D"%d ", g_temp_buffer[i] );
		}
#endif

		shpGetAddress( index, &pool_id, &index_in_pool );
		memcpy(&msgSize, shared_pools[pool_id].buffer + (index_in_pool * shared_pools[pool_id].max_size_pool_entry) , MSG_LENGTH_SIZE );
		if( msgSize > buffer_size )
		{
			kmod_traceL(SHP_E"User buffer too small!. msg_size = %d, buffer can fit = %d\n", msgSize, buffer_size );
			retVal = -EINVAL;
		}
		else
		{
            if( msgSize <= shared_pools[pool_id].max_size_pool_entry )
            {
                if( true == user_mode )
                {
                    if( copy_to_user( buffer,
                            shared_pools[pool_id].buffer + (index_in_pool * shared_pools[pool_id].max_size_pool_entry) + MSG_LENGTH_SIZE,
                            msgSize ) )
                    {
                        kmod_traceL(SHP_E"cannot copy all data to user buffer\n" );
                        retVal = -EFAULT;
                    }
                    else
                    {
                        retVal = msgSize;
                    }
                }
                else
                {
                    kmod_traceL(SHP_D"reading from pool_id = %d, index = %d\n",pool_id, index_in_pool );
                    memcpy( buffer,
                            shared_pools[pool_id].buffer + (index_in_pool * shared_pools[pool_id].max_size_pool_entry) + MSG_LENGTH_SIZE,
                            msgSize );
                    retVal = msgSize;
                }
            }
            else
            {
                kmod_traceL(SHP_E"cannot copy message to user, msg_length = %d, but should be <= %d\n",msgSize, shared_pools[pool_id].max_size_pool_entry );
            }

            if(retVal > 0)
            {
                /* Consume the fifo entry. */
                for(i = 0; i < CHANNEL_RB_ENTRY_SIZE; i++)
                {
                    kfifo_skip(channel_kfifo);
                }

                /* Consume the read message from pool */
                clear_bit( index_in_pool, shared_pools[pool_id].free_msg_bitmap );

#ifndef RTP_MON_REMOVED
                if (shared_pools[pool_id].msgs_available < shared_pools[pool_id].max_number_of_msgs)
                {
                    shared_pools[pool_id].msgs_available++;
                }
#endif /* RTP_MON_REMOVED */

            }
		}
	}
	return retVal;
}

/*! \fn bool shpSpaceAvailForMsg( SHARED_POOL_MAP * const pool_map,
					 	  const u16 msg_length,
					 	  struct kfifo * const channel_kfifo )
    \brief Checks if there is space in the shared pool for a message of specified size
    \param[in] pool_map - The pool map that describes the shared pool
    \param[in] msg_length - The size of the message
    \param[in] channel_kfifo - The kfifo which will hold the address of the written message
    \retval  true if there is space, false otherwise
*/
bool shpSpaceAvailForMsg( SHARED_POOL_MAP * const pool_map,
					 	  const u16 msg_length,
					 	  struct kfifo * const channel_kfifo )
{
	bool ret_value = false;
	unsigned int 	free_index = 0;
	SHARED_POOL   	*pool_to_write = NULL;

	if( ( NULL != pool_map ) && (  msg_length > 0 ) && ( NULL != channel_kfifo ) )
	{
		mutex_lock(&pool_map->pool_lock);
		kmod_traceL(SHP_D"looking for %d bytes free space\n", msg_length );
		if( true == shFreeSpaceAvailInChannelMsgRb( channel_kfifo ) )
		{
			kmod_traceL(SHP_D"found free space in kfifo\n" );
			if( shpGetFreeSpace( pool_map->pools, msg_length + MSG_LENGTH_SIZE, &free_index, &pool_to_write ) == 0 )
			{
				kmod_traceL(SHP_D"found free space in bitmap\n" );
				ret_value = true;
			}
			else
			{
				kmod_traceL(SHP_D"no free space in bitmap\n" );
			}
		}
		else
		{
			kmod_traceL(SHP_D"no free in kfifo\n" );
		}
		mutex_unlock(&pool_map->pool_lock);
	}
	else
	{
		kmod_traceL(SHP_E"pool_map = 0x%x or channel_kfifo = 0x%x or msg_length = %d is invalid\n",
				(unsigned int)pool_map,
				(unsigned int)channel_kfifo,
				msg_length);
	}
	return ret_value;
}

/*! \fn int shpWriteMessage( SHARED_POOL_MAP * const pool_map,
					 const unsigned char * const message,
					 const u16 msg_length,
					 struct kfifo *channel_kfifo )
    \brief Writes a message to the pool
    \param[in] pool_map - The pool map that describes the shared pool
    \param[in] message - The buffer which holds the message to be written
    \param[in] msg_length - The size of the message
    \param[in] channel_kfifo - The kfifo which will hold the address of the written message
    \retval  Number of bytes wrote, negative or zero in case of error
*/
int shpWriteMessage( SHARED_POOL_MAP * const pool_map,
					 const unsigned char * const message,
					 const u16 msg_length,
					 struct kfifo *channel_kfifo )
{
	int 			retVal = -1;
	bool 			bCanContinue = true;
	unsigned int 	free_index = 0;
	SHARED_POOL   	*pool_to_write = NULL;

	if( ( NULL == pool_map ) || ( NULL == message ) || (  0 == msg_length ) || ( NULL == channel_kfifo ) )
	{
		kmod_traceL(SHP_W"pool_map = 0x%x or message = 0x%x or channel_kfifo = 0x%x or msg_length = %d is invalid\n",
			  (unsigned int)pool_map,
			  (unsigned int)message,
			  (unsigned int)channel_kfifo,
			   msg_length);
		bCanContinue = false;
	}

	if( true == bCanContinue  )
	{
		mutex_lock(&pool_map->pool_lock);
		if( true == shFreeSpaceAvailInChannelMsgRb( channel_kfifo ) )
		{
			if( msg_length > ( POOL1_MAX_MESSAGE_SIZE - MSG_LENGTH_SIZE ) )
			{
				kmod_traceL(SHP_E"wrong msg size, received = %d\n", msg_length );
				bCanContinue = false;
			}

			if( true == bCanContinue )
			{
				if( shpGetFreeSpace( pool_map->pools, msg_length + MSG_LENGTH_SIZE, &free_index, &pool_to_write ) == 0 )
				{
					kmod_traceL(SHP_D"writing to pool = %d, index = %d\n", pool_to_write->pool_id, free_index );
					/* found an empty cell */
					memcpy( pool_to_write->buffer + ( free_index * pool_to_write->max_size_pool_entry ),
							&msg_length,
							MSG_LENGTH_SIZE );

					memcpy( pool_to_write->buffer + ( free_index * pool_to_write->max_size_pool_entry ) + MSG_LENGTH_SIZE,
							message,
							msg_length );

					if( true == shpUpdateChannelMsgRb( channel_kfifo, shpCreateIndex( pool_to_write->pool_id, (u8)free_index ) ) )
					{
						kmod_traceL(SHP_D"updated kfifo with index index = %d\n", free_index );
						set_bit( free_index, pool_to_write->free_msg_bitmap );
#ifndef RTP_MON_REMOVED
						if (pool_to_write->msgs_available > 0) {
						    pool_to_write->msgs_available--;
						    if (pool_to_write->msgs_available < pool_to_write->min_msgs_avail_traced) {
						        pool_to_write->min_msgs_avail_traced = pool_to_write->msgs_available;
						    }
						}
						else {
						    kmod_traceL(SHP_W"pool writing to full pool %d of %s\n", pool_to_write->pool_id, pool_map->pool_name);
						}
#endif /* RTP_MON_REMOVED */
						retVal = msg_length;
					}
					else
					{
						kmod_traceL(SHP_E"cannot update kfifo\n" );
					}
				}
				else
				{
				    retVal = -SHP_NO_SPACE;
					kmod_traceL(SHP_W"No space in bitmap\n" );
				}
			}
		}
		else
		{
			int fifo_len = 0;
			retVal = -SHP_NO_SPACE;
			fifo_len = kfifo_len(channel_kfifo);
			kmod_traceL(SHP_W"no space in kfifo with length: %d\n", fifo_len );
		}
		mutex_unlock(&pool_map->pool_lock);
	}

	return retVal;
}

/*! \fn int shpReadMessage( SHARED_POOL_MAP *const pool_map,
					unsigned char *buffer,
					const unsigned int buffer_size,
					struct kfifo * const channel_kfifo,
					bool user_mode )
    \brief Reads a message from the pool, if the message is bigger than buffer_size, the function will read as much as the buffer can fit
    \param[in] pool_map - The pool map that describes the shared pool
    \param[in] buffer - The buffer in which the read message will be written
    \param[in] buffer_size - The size of the passed buffer
    \param[in] channel_kfifo - The kfifo which holds the address of the messages
    \param[in] user_mode - If true then the function will use copy_to_user, otherwise it will use memcpy
    \retval  Number of bytes read, negative or zero in case of error
*/
int shpReadMessage( SHARED_POOL_MAP *const pool_map,
					unsigned char *buffer,
					const unsigned int buffer_size,
					struct kfifo * const channel_kfifo,
					bool user_mode )
{
	int 	retVal = -1;
	int		length = 0;

	if( ( pool_map != NULL ) && ( buffer != NULL ) && ( channel_kfifo != NULL ) && ( buffer_size > 0 ) )
	{
		mb();
		length = kfifo_len( channel_kfifo );
		if( length >= CHANNEL_RB_ENTRY_SIZE )
		{
			/* we have data to read
			 * find out its location
			 * */
			mutex_lock(&pool_map->pool_lock);
			kmod_traceL(SHP_D"reading message\n" );
			retVal = shpGetMessageFromPool( pool_map->pools,
											buffer,
											buffer_size,
											channel_kfifo,
											user_mode );
			mutex_unlock(&pool_map->pool_lock);
		}
		else
		{
			kmod_traceL(SHP_W"no messages to read\n" );
		}
	}
	else
	{
		kmod_traceL( SHP_E"pool_map = 0x%x or buffer = 0x%x or channel_kfifo = 0x%x or buffer_size = %d is invalid\n",
				(unsigned int)pool_map,
				(unsigned int)buffer,
				(unsigned int)channel_kfifo,
				(unsigned int)buffer_size );
	}

	return retVal;
}

/*! \fn int shpFlushChannel( SHARED_POOL_MAP *const pool_map, struct kfifo * const channel_kfifo )
    \brief Empties a kfifo of all the messages it holds
    \param[in] pool_map - The pool map that describes the shared pool
    \param[in] channel_kfifo - The kfifo which holds the address of the messages
    \retval  >=0 In case of success, otherwise error
*/
int shpFlushChannel( SHARED_POOL_MAP *const pool_map, struct kfifo * const channel_kfifo )
{
	int 	retVal = -1;
	int		length = 0;
	int		i = 0;
	unsigned int bytes_read = 0U;

	if( ( pool_map != NULL ) && ( channel_kfifo != NULL ) )
	{
		mb();

		length = kfifo_len( channel_kfifo );
		if( length >= CHANNEL_RB_ENTRY_SIZE )
		{
			u8		index;
			u8 		pool_id = 0;
			u8		index_in_pool = 0;

			mutex_lock(&pool_map->pool_lock);
			kmod_traceL(SHP_D"flushing channel\n" );
			for( i = 0; i < length; i++ )
			{
				bytes_read = kfifo_out( channel_kfifo, &index, CHANNEL_RB_ENTRY_SIZE );
				if( bytes_read == CHANNEL_RB_ENTRY_SIZE )
				{
					shpGetAddress( index, &pool_id, &index_in_pool );
					clear_bit( index_in_pool, pool_map->pools[pool_id].free_msg_bitmap );
#ifndef RTP_MON_REMOVED
                    if (pool_map->pools[pool_id].msgs_available < pool_map->pools[pool_id].max_number_of_msgs) {
                        pool_map->pools[pool_id].msgs_available++;
                    }
#endif /* RTP_MON_REMOVED */
				}
			}
			retVal = 0;
			mutex_unlock(&pool_map->pool_lock);
		}
		else
		{
			kmod_traceL(SHP_D"channel is empty\n" );
		}
	}
	else
	{
		kmod_traceL(SHP_E"pool_map = 0x%x or channel_kfifo = 0x%x is invalid\n", (unsigned int)pool_map, (unsigned int)channel_kfifo );
	}
	return retVal;
}

/*! \fn int shpCheckMessageAvailable( const struct kfifo * const channel_kfifo )
    \brief Checks if there are messages in the pool
    \param[in] channel_kfifo - The kfifo which holds the address of the messages
    \retval  >=0 In case of success, otherwise error
*/
int shpCheckMessageAvailable( const struct kfifo * const channel_kfifo )
{
	int 	retVal = -1;
	int		length = 0;

	if( channel_kfifo != NULL )
	{
		mb();
		length = kfifo_len( channel_kfifo );
		if( length >= CHANNEL_RB_ENTRY_SIZE )
		{
			/* we have data to read
			 * return
			 * */
			kmod_traceL(SHP_D"kfifo has messages = %d\n", length );
			retVal = 0;
		}
	}
	else
	{
		kmod_traceL(SHP_E"channel_kfifo is NULL\n" );
	}
	return retVal;
}

/*! \fn int shpInit( SHARED_POOL_MAP * const pool_map,
			  unsigned char * const pool_buffer,
			  const int max_pool_message_count,
			  const int min_pool_message_count,
              const char * pool_name)
    \brief Initialises the shared pool
    \param[in] pool_map - The pool map that describes the shared pool
    \param[in] pool_buffer - The buffer which holds the shared pool
    \param[in] max_pool_message_count - The maximum number of messages that can be saved in the smallest pool
    \param[in] min_pool_message_count - The maximum number of messages that can be saved in the other pools
    \param[in] pool_name - The name of the shared pool used for debugging output
    \retval  >=0 In case of success, otherwise error
*/
int shpInit( SHARED_POOL_MAP * const pool_map,
			  unsigned char * const pool_buffer,
			  const int max_pool_message_count,
			  const int min_pool_message_count,
			  const char * pool_name)
{
	int retValue = 0;

	if( NULL == pool_map )
	{
		retValue = -1;
		kmod_traceL(SHP_E"pool_map is NULL\n");
	}

	if( NULL == pool_buffer )
	{
		retValue = -1;
		kmod_traceL(SHP_E"pool_buffer is NULL\n");
	}

	if( 0 == retValue )
	{
		int offset = 0;

#ifndef RTP_MON_REMOVED
		addPoolMapToTraceArray(pool_map);
#endif /* RTP_MON_REMOVED */

		memset(pool_map, 0, sizeof(SHARED_POOL_MAP));

		mutex_init(&pool_map->pool_lock);
		mutex_lock(&pool_map->pool_lock);
		strncpy(pool_map->pool_name, pool_name, SHP_POOL_NAME_LENGTH - 1);
		pool_map->pool_name[SHP_POOL_NAME_LENGTH - 1] = '\0';

		kmod_traceL(SHP_D"init_pool for name %s", pool_map->pool_name);

		pool_map->pools[0].max_number_of_msgs = min_pool_message_count;
#ifndef RTP_MON_REMOVED
		pool_map->pools[0].msgs_available = min_pool_message_count;
		pool_map->pools[0].min_msgs_avail_traced = min_pool_message_count;
#endif /* RTP_MON_REMOVED */
		pool_map->pools[0].max_size_pool_entry = POOL1_MAX_MESSAGE_SIZE;
		pool_map->pools[0].buffer = pool_buffer;
		pool_map->pools[0].pool_id = 0;
		offset += min_pool_message_count * POOL1_MAX_MESSAGE_SIZE;


		pool_map->pools[1].max_number_of_msgs = min_pool_message_count;
#ifndef RTP_MON_REMOVED
        pool_map->pools[1].msgs_available = min_pool_message_count;
        pool_map->pools[1].min_msgs_avail_traced = min_pool_message_count;
#endif /* RTP_MON_REMOVED */
		pool_map->pools[1].max_size_pool_entry = POOL2_MAX_MESSAGE_SIZE;
		pool_map->pools[1].buffer = pool_buffer + offset;
		pool_map->pools[1].pool_id = 1;
		offset += min_pool_message_count * POOL2_MAX_MESSAGE_SIZE;


		pool_map->pools[2].max_number_of_msgs = min_pool_message_count;
#ifndef RTP_MON_REMOVED
        pool_map->pools[2].msgs_available = min_pool_message_count;
        pool_map->pools[2].min_msgs_avail_traced = min_pool_message_count;
#endif /* RTP_MON_REMOVED */
		pool_map->pools[2].max_size_pool_entry = POOL3_MAX_MESSAGE_SIZE;
		pool_map->pools[2].buffer = pool_buffer + offset;
		pool_map->pools[2].pool_id = 2;
		offset += min_pool_message_count * POOL3_MAX_MESSAGE_SIZE;

		pool_map->pools[3].max_number_of_msgs = max_pool_message_count;
#ifndef RTP_MON_REMOVED
        pool_map->pools[3].msgs_available = max_pool_message_count;
        pool_map->pools[3].min_msgs_avail_traced = max_pool_message_count;
#endif /* RTP_MON_REMOVED */
		pool_map->pools[3].max_size_pool_entry = POOL4_MAX_MESSAGE_SIZE;
		pool_map->pools[3].buffer = pool_buffer + offset;
		pool_map->pools[3].pool_id = 3;

		kmod_traceL(SHP_D"inited pool with max_pool_count = %d and min_pool_count = %d\n", max_pool_message_count, min_pool_message_count );

		mutex_unlock(&pool_map->pool_lock);

	}
	return retValue;
}
/*! \fn void shpDeInit( SHARED_POOL_MAP * const pool_map )
    \brief remove shared pool from internal monitoring queue
    \param[in] pool_map - The pool map pointer that should be
                          removed from the monitoring queue
    \retval void
*/
void shpDeInit( SHARED_POOL_MAP * const pool_map )
{
#ifndef RTP_MON_REMOVED
    removePoolMapFromTraceArray(pool_map);
#endif /* RTP_MON_REMOVED */
}

/*! \fn int shpGetUsage(SHARED_POOL_MAP_USAGE *pool_map_usage_arr, int arr_len)
    \brief retrieves shared pool usage in an array. This is available for all shared pools registered.
    \param[out] pool_map_usage_arr - Array of structures filled with usage data.
    \param[in] arr_len - Length of pool_map_usage_arr array in elements
    \retval int - number of elements filled with usage data, or arr_len if the array was too small.
*/
int shpGetUsage(SHARED_POOL_MAP_USAGE *pool_map_usage_arr, int arr_len)
{
    int ret_val = -EPERM;
    int i, j;

    if (NULL != pool_map_usage_arr)
    {
#ifndef RTP_MON_REMOVED
        mutex_lock(&g_pool_arr_lock);
        if (arr_len > g_pool_arr_num_elem) {
            arr_len = g_pool_arr_num_elem;
        }
        for (i = 0; i < arr_len; i++)
        {
            strncpy(pool_map_usage_arr[i].pool_name, g_pool_arr_trace[i]->pool_name, SHP_POOL_NAME_LENGTH-1);
            pool_map_usage_arr[i].pool_name[SHP_POOL_NAME_LENGTH - 1] = '\0';
            for (j = 0; j < SHP_MAX_NUMBER_OF_POOLS; j++)
            {
                pool_map_usage_arr[i].pool_msg_avail[j] = g_pool_arr_trace[i]->pools[j].min_msgs_avail_traced;
            }
        }
        ret_val = arr_len;
        mutex_unlock(&g_pool_arr_lock);
#else
        ret_val = 0;
#endif /* RTP_MON_REMOVED */
    }
    return ret_val;
}
