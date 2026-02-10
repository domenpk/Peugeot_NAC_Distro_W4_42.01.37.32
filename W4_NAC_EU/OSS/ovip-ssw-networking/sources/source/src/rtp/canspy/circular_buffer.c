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

#include <linux/kmod_tracing.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <asm/uaccess.h>
#include <inc/circular_buffer.h>

//Initializes the circular buffer
#define INIT_CIRC_BUFFER(circBuf) \
	({circBuf->isCircularBufferWrappedAround = 0; \
	  circBuf->head = circBuf->tail = 0; \
	  circBuf->entriesCount = 0; \
	  circBuf->onGoingRead = 0;})

//Writes an entry to the circular buffer from the supplied buffer
#define WRITE_CIRC_ENTRY(circBuf,buffer, length) \
	({memcpy( circBuf->buf + ( circBuf->head * circBuf->maxEntrySize ), buffer, length);})

static inline unsigned long COPY_CIRC_ENTRY(struct circ_buf * const circBuf, char * const buffer, const char isUserBuffer );

/*! \fn static inline unsigned long COPY_CIRC_ENTRY(struct circ_buf * const circBuf,
 												    char * const buffer, const char isUserBuffer )
    \brief 	Copies an entry from the circular buffer to the supplied buffer
    \param[in] circBuf The struct holding the circular buffer
    \param[out] buffer The buffer in which to copy the data
    \param[in] isUserBuffer Flag to determine if to use copy_to_user or memcpy
    \retval -1 in case of error, >0 in case of success
*/
static inline unsigned long COPY_CIRC_ENTRY(struct circ_buf * const circBuf, char * const buffer, const char isUserBuffer )
{
	unsigned long ret = 1;

	if( false == isUserBuffer )
	{
		memcpy(buffer,circBuf->buf + ( circBuf->tail * circBuf->maxEntrySize ), circBuf->maxEntrySize);
	}
	else
	{
		ret = copy_to_user(buffer,circBuf->buf + ( circBuf->tail * circBuf->maxEntrySize ), circBuf->maxEntrySize);
		if( ret > 0 )
		{
			//Not all bytes were copied, return error
		    kmod_trace(KERN_ERR"circ_buf: copy to user returned bigger than zero: %lu\n", ret );
			ret = -1;
		}
	}
	return ret;
}

/*! \fn int circ_buffer_init_use_heap_buffer(struct circ_buf * const circBuf, const int maxEntries, const int maxEntrySize )
    \brief 	Initializes the circular buffer using a dynamically allocated buffer
    \param[in] circBuf The struct holding the circular buffer
    \param[in] maxEntries The maximum number of entries the circular buffer can hold
    \param[in] maxEntrySize The maximum size in bytes of an entry in the circular buffer
    \retval -1 in case of error, >0 in case of success
*/
int circ_buffer_init_use_heap_buffer(struct circ_buf * const circBuf, const int maxEntries, const int maxEntrySize )
{
	int ret = 1;

	kmod_trace(KERN_DEBUG"circ: Max entry size = %d\n", maxEntrySize);
	kmod_trace(KERN_DEBUG"circ: Total memory = %d\n", maxEntries * maxEntrySize);
	kmod_trace(KERN_DEBUG"circ: Using memory from the heap\n");
    printk(KERN_INFO"circ: Max entry size = %d\n", maxEntrySize);
	printk(KERN_INFO"circ: Total memory = %d\n", maxEntries * maxEntrySize);
	printk(KERN_INFO"circ: Using memory from the heap\n");
	circBuf->buf = kmalloc(maxEntries * maxEntrySize, GFP_KERNEL);
	if(NULL == circBuf->buf)
	{
	    kmod_trace(KERN_ERR"circ: Cannot allocate,circular buffer is disabled\n");
        printk(KERN_ERR"circ: Cannot allocate,circular buffer is disabled\n");
		ret = -ENOMEM;
	}
	else
	{
	    kmod_trace(KERN_DEBUG"circ: Allocated memory\n");
        printk(KERN_INFO"circ: Allocated memory\n");
		INIT_CIRC_BUFFER(circBuf);
		circBuf->maxEntries = maxEntries;
		circBuf->maxEntrySize = maxEntrySize;
		circBuf->usesStaticBuffer = 0;
	}
	return ret;
}

/*! \fn int circ_buffer_init_use_static_buffer(struct circ_buf * const circBuf,
   	   	   	   	   	   	   	   	   	   	   	   const int maxEntries, const int maxEntrySize, const char * const staticBuffer )
    \brief 	Initializes the circular buffer using a dynamically allocated buffer
    \param[in] circBuf The struct holding the circular buffer
    \param[in] maxEntries The maximum number of entries the circular buffer can hold
    \param[in] maxEntrySize The maximum size in bytes of an entry in the circular buffer
    \param[in] staticBuffer A pointer to a buffer that will hold the circular buffer(must be allocated)
    \retval -1 in case of error, >0 in case of success
*/
int circ_buffer_init_use_static_buffer( struct circ_buf * const circBuf,
										const int maxEntries,
										const int maxEntrySize,
										const char * const staticBuffer )
{
	int ret = 1;

	kmod_trace(KERN_DEBUG"circ: Max entry size = %d\n", maxEntrySize);
	kmod_trace(KERN_DEBUG"circ: Total memory = %d\n", maxEntries * maxEntrySize);
	kmod_trace(KERN_DEBUG"circ: Using static memory\n");
    printk(KERN_INFO"circ: Max entry size = %d\n", maxEntrySize);
	printk(KERN_INFO"circ: Total memory = %d\n", maxEntries * maxEntrySize);
	printk(KERN_INFO"circ: Using static memory\n");
	circBuf->buf = (char*) staticBuffer;

	INIT_CIRC_BUFFER(circBuf);
	circBuf->maxEntries = maxEntries;
	circBuf->maxEntrySize = maxEntrySize;
	circBuf->usesStaticBuffer = 1;

	return ret;
}

/*! \fn void circ_buffer_deinit( struct circ_buf * const circBuf )
    \brief 	De-Initializes the circular buffer
    \param[in] circBuf The struct holding the circular buffer
    \retval NONE
*/
void circ_buffer_deinit( struct circ_buf * const circBuf )
{
	if( NULL != circBuf )
	{
		if( ( NULL != circBuf->buf ) && ( 0 == circBuf->usesStaticBuffer ) )
		{
			kfree(circBuf->buf);
		}

		INIT_CIRC_BUFFER(circBuf);
		circBuf->maxEntries = 0;
		circBuf->maxEntrySize = 0;
		circBuf->usesStaticBuffer = 0;
		circBuf->buf = NULL;
	}
}

/*! \fn int circ_buffer_push_message( struct circ_buf * const circBuf, const char * const data, const int length )
    \brief 	Writes an entry in the circular buffer,will overwrite the oldest message if there is no space
    \param[in] circBuf The struct holding the circular buffer
    \param[in] data The buffer which will be copied inside the circular buffer
    \param[in] length The size in bytes of the entry that will be copied in the circular buffer
    \retval -1 in case of error, >0 in case of success
*/
int circ_buffer_push_message( struct circ_buf * const circBuf, const char * const data, const int length )
{
	int ret = 1;

	if( NULL == circBuf )
	{
		ret = -EINVAL;
	}
	else if( ( NULL == data ) || ( length <= 0 ) || ( length > circBuf->maxEntrySize ) )
	{
		ret = -EINVAL;
	}
	else
	{
		if( circBuf->head == ( circBuf->maxEntries - 1) )
		{
			//We don't have any space left,wrap around
			circBuf->isCircularBufferWrappedAround = 1;
			circBuf->head = 0;
			circBuf->tail = 1 & (circBuf->maxEntries - 1); //advance the tail so we are always reading first the oldest message

			WRITE_CIRC_ENTRY(circBuf,data,length);
			circBuf->head = (circBuf->head + 1) & (circBuf->maxEntries - 1);
		}
		else
		{
			//We have space in the circular buffer write at head
			WRITE_CIRC_ENTRY(circBuf,data, length);
			circBuf->head = (circBuf->head + 1) & (circBuf->maxEntries - 1);
			if( 1 == circBuf->isCircularBufferWrappedAround )
			{
				//there was a write which overwrote older messages
				//this means that we must move the tail after the head
				//so as to point always to the oldest message
				circBuf->tail = circBuf->head & (circBuf->maxEntries - 1);
			}
		}
		if( circBuf->entriesCount != circBuf->maxEntries -1 )
		{
			circBuf->entriesCount++;
		}
	}
	return ret;
}

/*! \fn int circ_buffer_pop_message( struct circ_buf * const circBuf,char * const buffer, const int lengthOfBuffer,const bool isUserBuffer )
    \brief 	Writes an entry in the caller supplied buffer
    \param[in] circBuf The struct holding the circular buffer
    \param[out] data The buffer which will hold all the entries in the circular buffer
    \param[in] lengthOfBuffer The size in bytes of caller supplied buffer(maxEntrySize)
    \param[in] isUserBuffer Flag to determine if to use copy_to_user or memcpy
    \retval -1 in case of error, >0 in case of success
*/
int circ_buffer_pop_message( struct circ_buf * const circBuf, char * const buffer, const int lengthOfBuffer,const bool isUserBuffer )
{
	int ret = 1;

	if( NULL == circBuf || lengthOfBuffer < circBuf->maxEntrySize )
	{
		ret = -EINVAL;
	}
	else
	{
		circBuf->onGoingRead = 1;
		if( circBuf->entriesCount > 0 )
		{
			//There are entries that can be read
			if( circBuf->tail == ( circBuf->maxEntries - 1) )
			{
				//we reached the end of the circular buffer
				//start from first element
				circBuf->tail = 0;
			}
			if( -1 == COPY_CIRC_ENTRY( circBuf, buffer, isUserBuffer ) )
			{
				ret = -1;
			}
			else
			{
				circBuf->tail = (circBuf->tail + 1) & (circBuf->maxEntries - 1);
				circBuf->entriesCount--;
			}
		}
		else
		{
			//There are no more entries
			INIT_CIRC_BUFFER(circBuf);
			ret = -ENOENT;
		}
	}
	return ret;
}
