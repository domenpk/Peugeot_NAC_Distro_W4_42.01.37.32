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

#if defined(LINUX_TEST) || defined(WINDOWS_TEST)
#include <inc/stubs.h>
#else
#include <linux/kmod_tracing.h>
#include <linux/bitmap.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <inc/perf_rb.h>
#endif

#include <linux/kfifo.h>
#include <linux/wait.h>
#include <inc/sharedpool.h>
#include <inc/pqmgr.h>
#include <inc/conti_config.h>
#include <inc/latency_rb.h>

#define PQMGR_BIG_POOL_MSG_COUNT		64							/* Number of messages that can be saved in the big pool*/
#define PQMGR_SMALL_POOL_MSG_COUNT		32							/* Number of messages that can be saved in the small pools*/

#define PQ_TAG                          "pqmgr: "
#define PQ_D                            KERN_DEBUG PQ_TAG
#define PQ_I							KERN_INFO PQ_TAG
#define PQ_E							KERN_ERR PQ_TAG
#define PQ_W							KERN_WARNING PQ_TAG

#ifdef LATENCY_RB
#define PQMGR_TX_NODE_NAME		"PQMGR_TX"
#define PQMGR_TX_EVENT_COUNT 18
static char *g_pqmgr_tx_event_table[PQMGR_TX_EVENT_COUNT] =
{
	"PQMGR_TX_START_READ",
	"PQMGR_TX_START_WAIT",
	"PQMGR_TX_WOKEUP",
	"PQMGR_TX_EXIT_FLAG",
	"PQMGR_TX_READ_NOSLEEP",
	"PQMGR_TX_READ_NOSLEEP_FINISHED",
	"PQMGR_TX_EXIT",
	"PQMGR_TX_START_WRITE_NO_SLEEP",
	"PQMGR_TX_FINISHED_WRITE_NO_SLEEP",
	"PQMGR_TX_WAKEUP_NO_SLEEP",
	"PQMGR_TX_START_WRITE_SLEEP",
	"PQMGR_TX_FINISHED_WRITE_SLEEP",
	"PQMGR_TX_WAIT_FS",
	"PQMGR_TX_WOKEUP_FS",
	"PQMGR_TX_FS_EXIT_FLAG",
	"PQMGR_TX_FS_QUEUE_DISAPPEARED",
	"PQMGR_TX_FS_WRITE_OK",
	"PQMGR_TX_FS_WRITE_NOK"
};

typedef enum
{
	PQMGR_TX_START_READ = 0,
	PQMGR_TX_START_WAIT,
	PQMGR_TX_WOKEUP,
	PQMGR_TX_EXIT_FLAG,
	PQMGR_TX_READ_NOSLEEP,
	PQMGR_TX_READ_NOSLEEP_FINISHED,
	PQMGR_TX_EXIT,
	PQMGR_TX_START_WRITE_NO_SLEEP,
	PQMGR_TX_FINISHED_WRITE_NO_SLEEP,
	PQMGR_TX_WAKEUP_NO_SLEEP,
	PQMGR_TX_START_WRITE_SLEEP,
	PQMGR_TX_FINISHED_WRITE_SLEEP,
	PQMGR_TX_WAIT_FS,
	PQMGR_TX_WOKEUP_FS,
	PQMGR_TX_FS_EXIT_FLAG,
	PQMGR_TX_FS_QUEUE_DISAPPEARED,
	PQMGR_TX_FS_WRITE_OK,
	PQMGR_TX_FS_WRITE_NOK
}PQMGR_TX_EVENT;

static int g_pqmgr_tx_event_node = -1;
#endif

inline static int pqmgr_flush_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue );
static struct pqmgr_queue *pqmgr_get_queue( struct pqmgr_group *pq_group, int priority );
static void pqmgr_delete_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue );
static int pqmgr_add_queue_sort( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue );
static unsigned int pqmgr_check_group_length( struct pqmgr_group *pq_group );
static int pqmgr_read_from_group( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio );
static int pqmgr_read_from_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned char *buffer, unsigned int buffer_size );
static int pqmgr_write_to_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned char *buffer, unsigned int msg_size );
static int pqmgr_read_msg_no_sleep( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio );
static int pqmgr_check_free_space( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned int msg_size );
static bool pqmgr_check_exit_flag( struct pqmgr_group *pq_group );
static int pqmgr_write_sleep( struct pqmgr_group *pq_group,
				 	 	 	  unsigned int priority,
				 	 	 	  unsigned char *buffer,
				 	 	 	  unsigned int msg_size );
static inline bool pqmgr_is_rtp_tx_group( struct pqmgr_group *pq_group );
static void pqmgr_update_statistic_length( struct pqmgr_group *pq_group, int new_value );

#ifdef LATENCY_RB
static void pqmgr_init_latency_tracking( void );
#endif
/*! \fn inline static int pqmgr_flush_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue )
    \brief Empties the queue of all messages
    \param[in] pq_group - The group to which the queue belongs to
    \param[in] pq_queue - The queue to be emptied
    \retval >=0 If the queue was emptied successfully, otherwise error
*/
inline static int pqmgr_flush_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue )
{
	int ret = -1;
	ret = shpFlushChannel(&pq_group->pool_map, &pq_queue->msg_queue);
	if( ret >= 0 )
	{
		kmod_traceL(PQ_D"flushed queue = %d\n", pq_queue->priority );
		pq_queue->length = 0U;
	}
	else
	{
		kmod_traceL(PQ_E"can't flush queue = %d\n", pq_queue->priority );
	}
	return ret;
}

/*! \fn static struct pqmgr_queue * pqmgr_get_queue( struct pqmgr_group *pq_group, int priority )
    \brief Returns the queue with the given priority
    \param[in] pq_group - The group in which to search for the queue with the specified priority
    \param[in] priority - The priority of the searched queue
    \retval The address of the found queue, NULL if the queue was not found
*/
static struct pqmgr_queue * pqmgr_get_queue( struct pqmgr_group *pq_group, int priority )
{
	struct pqmgr_queue *pq_queue = NULL;
	bool found_queue = false;

	kmod_traceL(PQ_D"looking for queue = %d\n", priority );
	list_for_each_entry (pq_queue, &pq_group->queue_list, queue_link)
	{
		if( pq_queue->priority == priority )
		{
			kmod_traceL(PQ_D"found queue = %d\n", pq_queue->priority );
			found_queue = true;
			break;
		}
	}

	if( false == found_queue )
	{
		kmod_traceL(PQ_E"did not find queue = %d\n", priority );
		pq_queue = NULL;
	}
	return pq_queue;
}

/*! \fn static void pqmgr_delete_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue )
    \brief Deletes the passed queue from the group
    \param[in] pq_group - The group to which the queue belongs to
    \param[in] pq_queue - The queue to be deleted
    \retval None
*/
static void pqmgr_delete_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue )
{
	kmod_traceL(PQ_D"deleting queue = %d\n", pq_queue->priority );
	list_del(&pq_queue->queue_link);
	pqmgr_flush_queue( pq_group, pq_queue );
	kfree(pq_queue);
}

/*! \fn static int pqmgr_add_queue_sort( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue )
    \brief Adds the queue to the group's queue list, in ascending order based on priority
    \param[in] pq_group - The group to which the queue belongs to
    \param[in] pq_queue - The queue to be added
    \retval >=0 If the queue was added successfully, otherwise error
*/
static int pqmgr_add_queue_sort( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue )
{
        struct list_head *item, *insert_before;
        struct pqmgr_queue *rover = NULL;
        int ret = 0;

        insert_before = &pq_group->queue_list;
        kmod_traceL(PQ_D"sorting queues, trying to insert = %d\n", pq_queue->priority );
        /* Insert in ascending order by 'priority', so find position */
        list_for_each(item, &pq_group->queue_list)
        {
        	rover = list_entry(item, struct pqmgr_queue, queue_link);
        	kmod_traceL(PQ_D"looking at queue = %d\n", rover->priority );
        	if( rover->priority >= pq_queue->priority )
        	{
        		if( rover->priority == pq_queue->priority )
        		{
        			kmod_traceL(PQ_E"queue to be inserted has the same priority as an existing queue\n" );
        			ret = -1;
        		}
        		else
        		{
        			kmod_traceL(PQ_D"inserting before = %d\n", rover->priority );
        			insert_before = item;
        		}
        		break;
        	}
        }
        list_add_tail(&pq_queue->queue_link, insert_before);
        kmod_traceL(PQ_D"inserted queue = %d\n", pq_queue->priority );
        return ret;
}

/*! \fn static unsigned int pqmgr_check_group_length( struct pqmgr_group *pq_group )
    \brief Checks if the exit flag is set
    \param[in] pq_group - The group which needs to be checked
    \retval The number of entries in the group
*/
static unsigned int pqmgr_check_group_length( struct pqmgr_group *pq_group )
{
	unsigned int ret_value = 0U;

	mutex_lock(&pq_group->group_lock);
	ret_value = pq_group->length;
	mutex_unlock(&pq_group->group_lock);

	return ret_value;
}

/*! \fn static int pqmgr_read_from_group( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio )
    \brief Reads a message from the group, will sleep if there are no messages
    \param[in] pq_group - The group from which to read message
    \param[in] buffer - The buffer in which to write the message
    \param[in] buffer_size - The size of the passed buffer
    \param[out] prio - The priority of the read message
    \retval The size of the read message, if zero or negative error, if -PQMGR_NEED_TO_EXIT then the caller must stop using the group
*/
static int pqmgr_read_from_group( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio )
{
	int ret = 0;
	unsigned int group_length = 0U;
	bool is_rtp_tx_group = pqmgr_is_rtp_tx_group(pq_group);

#ifdef LATENCY_RB
	if( is_rtp_tx_group == true )
	{
		latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_START_READ );
	}
#endif
	do
	{
		kmod_traceL(PQ_D"waiting for messages...\n" );
		do
		{
#ifdef LATENCY_RB
			if( is_rtp_tx_group == true )
			{
				latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_START_WAIT );
			}
#endif
			ret = wait_event_interruptible_timeout( pq_group->wait_data,
												    ( pqmgr_check_exit_flag(pq_group) == true) || ( pqmgr_check_group_length(pq_group) > 0U ),
												    msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
#ifdef LATENCY_RB
			if( is_rtp_tx_group == true )
			{
				latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_WOKEUP );
			}
#endif
		}while( ret <= 0 );

		if( ret > 0 )
		{
			mutex_lock(&pq_group->group_lock);
			if( pq_group->exit_flag == true )
			{
#ifdef LATENCY_RB
				if( is_rtp_tx_group == true )
				{
					latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_EXIT_FLAG );
				}
#endif
				kmod_traceL(PQ_D"need to exit...\n" );
				ret = -PQMGR_NEED_TO_EXIT;
			}
			else
			{
				group_length = pq_group->length;
				if(group_length > 0U )
				{
#ifdef LATENCY_RB
					if( is_rtp_tx_group == true )
					{
						latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_READ_NOSLEEP );
					}
#endif
					ret = pqmgr_read_msg_no_sleep(pq_group,buffer,buffer_size, prio);
#ifdef LATENCY_RB
					if( is_rtp_tx_group == true )
					{
						latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_READ_NOSLEEP_FINISHED );
					}
#endif
					kmod_traceL(PQ_D"read message with size = %d\n", ret );
				}
				else
				{
					ret = 0;
					kmod_traceL(PQ_D"thought there are messages, but there are none, back to sleep...\n" );
				}
			}
			mutex_unlock(&pq_group->group_lock);
		}
	}
	while( ( group_length == 0U ) && ( ret != -PQMGR_NEED_TO_EXIT ) );
#ifdef LATENCY_RB
	if( is_rtp_tx_group == true )
	{
		latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_EXIT );
	}
#endif
	return ret;
}

/*! \fn static int pqmgr_read_from_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned char *buffer, unsigned int buffer_size )
    \brief Reads a message from the passed queue
    \param[in] pq_group - The group from which to read message
    \param[in] pq_queue - The queue from which to read the message
    \param[in] buffer - The buffer in which to write the message
    \param[in] buffer_size - The size of the passed buffer
    \retval The size of the read message, if zero or negative error
*/
static int pqmgr_read_from_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned char *buffer, unsigned int buffer_size )
{
	int ret = 0;

	ret = shpReadMessage( &pq_group->pool_map, buffer, buffer_size, &pq_queue->msg_queue, false );
	if( ret > 0 )
	{
		kmod_traceL(PQ_D"read from shared pool = %d\n", ret );
		pq_queue->length--;
		pq_group->length--;
		pqmgr_update_statistic_length(pq_group, pq_group->length);
		wake_up_interruptible( &pq_group->wait_free_space );
	}
	else
	{
		kmod_traceL(PQ_E"cannot read from shared pool = %d\n", ret );
	}
	return ret;
}


/*! \fn static int pqmgr_write_to_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned char *buffer, unsigned int msg_size )
    \brief Writes a message to the specified queue
    \param[in] pq_group - The group in which to write the message
    \param[in] pq_queue - The queue in which to write the message
    \param[in] buffer - The buffer which holds the message
    \param[in] msg_size - The size of message
    \retval The number of bytes written, if zero or negative error
*/
static int pqmgr_write_to_queue( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned char *buffer, unsigned int msg_size )
{
	int ret = 0;

	ret = shpWriteMessage( &pq_group->pool_map, buffer, msg_size, &pq_queue->msg_queue );
	if( ret == msg_size )
	{
		kmod_traceL(PQ_D"wrote in shared pool = %d\n", ret );
		pq_queue->length++;
	}
	else
	{
		kmod_traceL(PQ_E"error writing in shared pool, ret = %d\n", ret );
	}
	return ret;
}

/*! \fn static int pqmgr_read_msg_no_sleep( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio  )
    \brief Reads a message without sleeping
    \param[in] pq_group - The group from which to read the message
    \param[in] buffer - The buffer in which to write the message
    \param[in] buffer_size - The size of the passed buffer
    \param[out] prio - The priority of the read message
    \retval The size of the read message, if zero or negative error
*/
static int pqmgr_read_msg_no_sleep( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio  )
{
	int ret = -1;
	struct pqmgr_queue *pq_queue = NULL;

	list_for_each_entry (pq_queue, &pq_group->queue_list, queue_link)
	{
		if( pq_queue->length > 0 )
		{
			kmod_traceL(PQ_D"searching queue = %d\n", pq_queue->priority);
			ret = pqmgr_read_from_queue( pq_group, pq_queue, buffer, buffer_size );
			if( ret > 0 )
			{
				kmod_traceL(PQ_D"read from queue = %d\n", pq_queue->priority);
				if( prio != NULL )
				{
					*prio = pq_queue->priority;
				}
				break;
			}
		}
	}
	kmod_traceL(PQ_D"done reading\n" );
	return ret;
}

/*! \fn static bool pqmgr_check_free_space( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned int msg_size )
    \brief Checks if there is space for a message of the specified size
    \param[in] pq_group - The group from which to read the message
    \param[in] pq_queue - The queue in which to check for free space
    \param[in] msg_size - The size of the message
    \retval 0 in case the pq_queue has disappeared, 1 there is space, -1 no space available
*/
static int pqmgr_check_free_space( struct pqmgr_group *pq_group, struct pqmgr_queue *pq_queue, unsigned int msg_size )
{
	int ret_value = 0; /* This ret value means that the pq_queue structure is not valid*/

	mutex_lock(&pq_group->group_lock);
	if( pq_queue != NULL )
	{
		if( shpSpaceAvailForMsg(&pq_group->pool_map, msg_size, &pq_queue->msg_queue ) == true )
		{
			/* there is space available */
			kmod_traceL(PQ_D"space available in queue = %d\n",pq_queue->priority);
			ret_value = 1;
		}
		else
		{
			/* No space available */
			kmod_traceL(PQ_D"no space available in queue = %d\n",pq_queue->priority);
			ret_value = -1;
		}
	}
	else
	{
		kmod_traceL(PQ_E"pq_queue is NULL\n");
	}
	mutex_unlock(&pq_group->group_lock);
	return ret_value;
}

/*! \fn static bool pqmgr_check_exit_flag( struct pqmgr_group *pq_group )
    \brief Checks if the exit flag is set
    \param[in] pq_group - The group which needs to be checked
    \retval true if the flag is set, false otherwise
*/
static bool pqmgr_check_exit_flag( struct pqmgr_group *pq_group )
{
	bool ret_value = false;

	mutex_lock(&pq_group->group_lock);
	ret_value = pq_group->exit_flag;
	mutex_unlock(&pq_group->group_lock);

	return ret_value;
}

/*! \fn static int pqmgr_write_sleep( struct pqmgr_group *pq_group,
				 	 	 	  unsigned int priority,
				 	 	 	  unsigned char *buffer,
				 	 	 	  unsigned int msg_size )
    \brief Writes a message with the specified priority to the group, in case there is no space the function sleeps
    \param[in] pq_group - The group from which to read the message
    \param[in] priority - The priority of the message
    \param[in] buffer - The buffer which holds the message
    \param[in] msg_size - The size of the message
    \retval The number of bytes written, if zero or negative error, if -PQMGR_NEED_TO_EXIT then the caller must stop using the group
*/
static int pqmgr_write_sleep( struct pqmgr_group *pq_group,
				 	 	 	  unsigned int priority,
				 	 	 	  unsigned char *buffer,
				 	 	 	  unsigned int msg_size )
{
	int ret = -SHP_NO_SPACE;
	struct pqmgr_queue *pq_queue = NULL;
	int wait_ret = 0;
	int shp_ret = 0;
	bool is_rtp_tx_group = pqmgr_is_rtp_tx_group(pq_group);

	pq_queue = pqmgr_get_queue(pq_group, priority);
	if( pq_queue != NULL )
	{
		do
		{
			kmod_traceL(PQ_D"waiting for free space in queue[%d]\n", priority );
			do
			{
#ifdef LATENCY_RB
				if( is_rtp_tx_group == true )
				{
					latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_WAIT_FS );
				}
#endif
				wait_ret = wait_event_interruptible_timeout( pq_group->wait_free_space,
									( pqmgr_check_exit_flag(pq_group) == true) || ( ( shp_ret = pqmgr_check_free_space(pq_group,pq_queue,msg_size) ) >= 0 ),
									 msecs_to_jiffies(WAIT_EVENT_TIMEOUT));
#ifdef LATENCY_RB
				if( is_rtp_tx_group == true )
				{
					latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_WOKEUP_FS );
				}
#endif
			}while( wait_ret <= 0 );

			if( wait_ret > 0 )
			{
				mutex_lock(&pq_group->group_lock);
				kmod_traceL(PQ_D"queue has free space\n");
				if( pq_group->exit_flag == true )
				{
#ifdef LATENCY_RB
					if( is_rtp_tx_group == true )
					{
						latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_FS_EXIT_FLAG );
					}
#endif
					kmod_traceL(PQ_D"need to exit function\n");
					ret = -PQMGR_NEED_TO_EXIT;
				}
				else
				{
					if( 0 == shp_ret )
					{
						/* pq_queue disappeared */
#ifdef LATENCY_RB
						if( is_rtp_tx_group == true )
						{
							latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_FS_QUEUE_DISAPPEARED );
						}
#endif
						kmod_traceL(PQ_D"pq_queue has disappeared\n");
						ret = -1;
					}
					else
					{
						kmod_traceL(PQ_D"writing to queue = %d\n", pq_queue->priority);
						ret = pqmgr_write_to_queue(pq_group, pq_queue, buffer, msg_size);
						if( ret == msg_size )
						{
#ifdef LATENCY_RB
							if( is_rtp_tx_group == true )
							{
								latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_FS_WRITE_OK );
							}
#endif
							kmod_traceL(PQ_D"wrote to queue = %d \n", ret );
							pq_group->length++;
							pqmgr_update_statistic_length(pq_group, pq_group->length);
							wake_up_interruptible(&pq_group->wait_data);
						}
						else
						{
#ifdef LATENCY_RB
							if( is_rtp_tx_group == true )
							{
								latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_FS_WRITE_NOK );
							}
#endif
							kmod_traceL(PQ_E"couldn't write, ret = %d\n", ret);
						}
					}
				}
				mutex_unlock(&pq_group->group_lock);
			}
			else
			{
				kmod_traceL(PQ_E"unexpected wait_ret = %d, for group = %s\n",wait_ret, pq_group->group_name);
			}
		}while( -SHP_NO_SPACE == ret );
	}
	else
	{
		kmod_traceL(PQ_E"cannot find queue = %d\n", priority );
	}
	return ret;
}

/*! \fn static inline bool pqmgr_is_rtp_tx_group( struct pqmgr_group *pq_group )
    \brief Checks if the group passed as parameter is the rtp_transmit_group
    \param[in] pq_group - The group that must be checked
    \retval true if the group is rtp_transmit_group, false otherwise
*/
static inline bool pqmgr_is_rtp_tx_group( struct pqmgr_group *pq_group )
{
	bool retValue = false;

	if( memcmp(pq_group->group_name, "rtp_transmit",sizeof("rtp_transmit") - 1) == 0 )
	{
		retValue = true;
	}
	return retValue;
}

/*! \fn static void pqmgr_update_statistic_length( struct pqmgr_group *pq_group, int new_value )
    \brief Updates the global counter that keeps track of the current unread messages in rtp_transmit_group
    \param[in] pq_group - The group that had an update on the length member
    \retval None
*/
static void pqmgr_update_statistic_length( struct pqmgr_group *pq_group, int new_value )
{
	if( pqmgr_is_rtp_tx_group(pq_group) == true )
	{
		rtp_mon_set_length(new_value);
	}
}

#ifdef LATENCY_RB
/*! \fn static void pqmgr_init_latency_tracking( void )
    \brief Inits the latency tracker for the rtp_transmit_group
    \retval None
*/
static void pqmgr_init_latency_tracking( void )
{
	g_pqmgr_tx_event_node = latency_rb_add_node(PQMGR_TX_EVENT_COUNT,PQMGR_TX_NODE_NAME,g_pqmgr_tx_event_table);
}
#endif

/*! \fn struct pqmgr_group *pqmgr_create_group_dynamic( unsigned int buffer_size, const char * pool_name, const char *group_name )
    \brief Creates a group, with the specified pool buffer size
    \param[in] buffer_size - The size of the shared pool
    \param[in] pool_name - Name of pool used for debugging output.
    \param[in] group_name - Name of the group for debugging purposes.
    \retval The address of the newly created group, NULL if there is an error
*/
struct pqmgr_group *pqmgr_create_group_dynamic( unsigned int buffer_size, const char * pool_name, const char *group_name )
{
	struct pqmgr_group *pq_group = NULL;
	static int count = 0;

	if( group_name != NULL )
	{
		if( buffer_size == PQMGR_SHARED_POOL_BUFFER_SIZE )
		{
			pq_group = kzalloc( sizeof(struct pqmgr_group), GFP_KERNEL );
			if( pq_group != NULL )
			{
				mutex_init(&pq_group->group_lock);
				mutex_lock(&pq_group->group_lock);
				strncpy(pq_group->group_name, group_name, PQMGR_GROUP_NAME - 1);
				pq_group->group_name[PQMGR_GROUP_NAME - 1] = '\0';
				pq_group->pool_buffer = kmalloc( buffer_size, GFP_KERNEL );
				if( pq_group->pool_buffer != NULL )
				{
					if( shpInit( &pq_group->pool_map,
							pq_group->pool_buffer,
							PQMGR_BIG_POOL_MSG_COUNT,
							PQMGR_SMALL_POOL_MSG_COUNT,
							pool_name) >= 0 )
					{
						kmod_traceL(PQ_D"inited shared pool\n" );
						INIT_LIST_HEAD(&pq_group->queue_list);
						init_waitqueue_head(&pq_group->wait_data);
						init_waitqueue_head(&pq_group->wait_free_space);
						pq_group->dynamic_buffer = true;
						pq_group->exit_flag = false;
#ifdef LATENCY_RB
						if( pqmgr_is_rtp_tx_group(pq_group) == true )
						{
							pqmgr_init_latency_tracking();
						}
#endif
						mutex_unlock(&pq_group->group_lock);
					}
					else
					{
						kmod_traceL(PQ_E"cannot init shared zone\n" );
						mutex_unlock(&pq_group->group_lock);
						shpDeInit(&(pq_group->pool_map));
						kfree(pq_group->pool_buffer);
						kfree(pq_group);
						pq_group = NULL;
						mb();
					}
				}
				else
				{
					kmod_traceL(PQ_E"cannot allocate pool buffer\n" );
					mutex_unlock(&pq_group->group_lock);
					kfree(pq_group);
					pq_group = NULL;
					mb();
				}
			}
			else
			{
				kmod_traceL(PQ_E"cannot allocate pq_group\n" );
			}
		}
		else
		{
			kmod_traceL(PQ_E"buffer_size = %d is invalid\n", buffer_size );
		}
		count++;
	}
	else
	{
		kmod_traceL(PQ_E"group_name is NULL\n" );
	}
	return pq_group;
}

/*! \fn struct pqmgr_group *pqmgr_create_group_static( unsigned char *pool_buffer, unsigned int buffer_size, const char * pool_name, const char *group_name )
    \brief Creates a group, with the specified pool buffer
    \param[in] pool_buffer - Caller allocated buffer for the shared pool
    \param[in] buffer_size - The size of the passed shared pool buffer
    \param[in] pool_name - Name of pool used for debugging output.
    \param[in] group_name - Name of the group for debugging purposes.
    \retval The address of the newly created group, NULL if there is an error
*/
struct pqmgr_group *pqmgr_create_group_static( unsigned char *pool_buffer, unsigned int buffer_size, const char * pool_name, const char *group_name )
{
	struct pqmgr_group *pq_group = NULL;

	if( ( pool_buffer != NULL ) && ( buffer_size == PQMGR_SHARED_POOL_BUFFER_SIZE ) )
	{
		if( group_name != NULL )
		{
			pq_group = kzalloc( sizeof(struct pqmgr_group), GFP_KERNEL );
			if( pq_group != NULL )
			{
				mutex_init(&pq_group->group_lock);
				mutex_lock(&pq_group->group_lock);
				strncpy(pq_group->group_name, group_name, PQMGR_GROUP_NAME - 1);
				pq_group->group_name[PQMGR_GROUP_NAME - 1] = '\0';
				if( shpInit( &pq_group->pool_map,
						pool_buffer,
						PQMGR_BIG_POOL_MSG_COUNT,
						PQMGR_SMALL_POOL_MSG_COUNT,
						pool_name) >= 0 )
				{
					kmod_traceL(PQ_D"inited shared pool\n" );
					INIT_LIST_HEAD(&pq_group->queue_list);
					init_waitqueue_head(&pq_group->wait_data);
					init_waitqueue_head(&pq_group->wait_free_space);
					pq_group->dynamic_buffer = false;
					pq_group->exit_flag = false;
#ifdef LATENCY_RB
					if( pqmgr_is_rtp_tx_group(pq_group) == true )
					{
						pqmgr_init_latency_tracking();
					}
#endif
					mutex_unlock(&pq_group->group_lock);
				}
				else
				{
					kmod_traceL(PQ_E"cannot initialise shared pool\n" );
					mutex_unlock(&pq_group->group_lock);
					kfree(pq_group);
					pq_group = NULL;
					mb();
				}
			}
			else
			{
				kmod_traceL(PQ_E"cannot allocate pq_group\n" );
			}
		}
		else
		{
			kmod_traceL(PQ_E"group_name is NULL\n" );
		}
	}
	else
	{
		kmod_traceL(PQ_E"pool_buffer = 0x%p or buffer_size = %d is invalid\n", pool_buffer, buffer_size );
	}
	return pq_group;
}

/*! \fn int pqmgr_add_queue_to_group( struct pqmgr_group *pq_group, unsigned int priority, unsigned int max_length )
    \brief Adds a queue to the group
    \param[in] pq_group - The group to which to add the queue
    \param[in] priority - The priority of the new queue
    \param[in] max_length - The maximum number of messages the queue can hold(must be a power of 2)
    \retval >=0 In case of success,  otherwise error
*/
int pqmgr_add_queue_to_group( struct pqmgr_group *pq_group, unsigned int priority, unsigned int max_length )
{
	int ret = 0;
	bool is_power_of_2 = max_length && (!(max_length & (max_length - 1)));

	if( NULL == pq_group )
	{
		ret = -1;
		kmod_traceL(PQ_E"pq_group is NULL\n" );
	}
	else if( ( max_length > SHP_MAX_MESSAGES ) || ( false == is_power_of_2 ) )
	{
		ret = -1;
		kmod_traceL(PQ_E"max_length = %d is invalid\n", max_length );
	}
	else
	{
		struct pqmgr_queue *pq_queue = kzalloc( sizeof(struct pqmgr_queue), GFP_KERNEL );
		if( pq_queue != NULL )
		{
			mutex_lock(&pq_group->group_lock);
			pq_queue->priority = priority;
			pq_queue->max_length = max_length;
			kfifo_init( &pq_queue->msg_queue, pq_queue->queue_buffer, max_length );
			ret = pqmgr_add_queue_sort(pq_group,pq_queue);
			if( ret < 0 )
			{
				kmod_traceL(PQ_E"cannot sort queue = %d\n", priority );
				kfree(pq_queue);
				pq_queue = NULL;
				ret = -1;
			}
			else
			{
				kmod_traceL(PQ_D"added queue = %d\n", priority );
				pq_group->queue_count++;
			}
			mutex_unlock( &pq_group->group_lock );
		}
		else
		{
			kmod_traceL(PQ_E"cannot allocate queue = %d\n", priority );
			ret = -1;
		}
	}

	return ret;
}

/*! \fn int pqmgr_remove_queue_from_group( struct pqmgr_group *pq_group, unsigned int priority )
    \brief Removes the queue from the group
    \param[in] pq_group - The group from which to remove the queue
    \param[in] priority - The priority of the queue to be removed
    \retval >=0 In case of success,  otherwise error
*/
int pqmgr_remove_queue_from_group( struct pqmgr_group *pq_group, unsigned int priority )
{
	int ret = -1;
	struct pqmgr_queue *pq_queue = NULL;

	if( NULL == pq_group )
	{
		ret = -1;
		kmod_traceL(PQ_E"pq_group is NULL\n" );
	}
	else
	{
		unsigned int length = 0U;

		mutex_lock(&pq_group->group_lock);
		pq_queue = pqmgr_get_queue(pq_group, priority);
		if( pq_queue != NULL )
		{
			kmod_traceL(PQ_D"removing queue[%d]\n", priority );
			length = pq_queue->length;
			pqmgr_delete_queue(pq_group, pq_queue);
			pq_group->length -= length;
			pqmgr_update_statistic_length(pq_group,pq_group->length);
			pq_group->queue_count--;
			ret = 0;
		}
		else
		{
			kmod_traceL(PQ_E"queue[%d] not present\n", priority );
		}
		mutex_unlock(&pq_group->group_lock);
	}

	return ret;
}

/*! \fn int pqmgr_remove_group( struct pqmgr_group **pq_group )
    \brief Removes the group
    \param[in/out] pq_group - The group to remove(if successfull the pq_group will be set to NULL)
    \retval >=0 In case of success,  otherwise error
*/
int pqmgr_remove_group( struct pqmgr_group **pq_group )
{
	int ret = -1;
	struct pqmgr_queue *pq_queue = NULL;
	struct pqmgr_queue *next = NULL;

	if( NULL != *pq_group )
	{
		mutex_lock(&((*pq_group)->group_lock));
		kmod_traceL(PQ_D"removing group\n" );
		list_for_each_entry_safe(pq_queue, next, &((*pq_group)->queue_list), queue_link)
		{
			unsigned int length = 0U;
			kmod_traceL(PQ_D"removing queue[%d]\n", pq_queue->priority );
			length = pq_queue->length;

			pqmgr_delete_queue( *pq_group, pq_queue );
			(*pq_group)->length -= length;
			(*pq_group)->queue_count--;
		}

		if( ( true == (*pq_group)->dynamic_buffer ) && ( NULL != (*pq_group)->pool_buffer ) )
		{
			kmod_traceL(PQ_D"deallocating dynamic buffer\n" );
			kfree((*pq_group)->pool_buffer);
		}
		/* always call deinit, even if memory is static */
		shpDeInit(&((*pq_group)->pool_map));

		ret = 0;
		pqmgr_update_statistic_length(*pq_group,(*pq_group)->length);
		kmod_traceL(PQ_D"done deleting group\n" );
		mutex_unlock(&((*pq_group)->group_lock));
		kfree(*pq_group);
		*pq_group = NULL;
		mb(); /* these modifications must be seen by all cores */
	}
	else
	{
		kmod_traceL(PQ_E"pq_group is NULL\n" );
	}

	return ret;
}

/*! \fn int pqmgr_write( struct pqmgr_group *pq_group,
				 unsigned int priority,
				 unsigned char *buffer,
				 unsigned int msg_size,
				 bool block_for_write )
    \brief Writes a message with the specified priority
    \param[in] pq_group - The group in which to write message
    \param[in] priority - The priority of the message to be written
    \param[in] buffer - The buffer which holds the message to be written
    \param[in] msg_size - The size of the message to be written
    \param[in] block_for_write - Should the function wait for free space in case there is no space
    \retval  Number of bytes written, if zero or negative error, if -PQMGR_NEED_TO_EXIT then the caller must stop using the group
*/

int pqmgr_write( struct pqmgr_group *pq_group,
				 unsigned int priority,
				 unsigned char *buffer,
				 unsigned int msg_size,
				 bool block_for_write )
{
	int ret = 0;
	struct pqmgr_queue *pq_queue = NULL;
	bool is_rtp_tx_group = false;


	if( NULL == pq_group )
	{
		ret = -1;
		kmod_traceL(PQ_E"pq_group is NULL\n" );
	}
	else if( NULL == buffer )
	{
		ret = -1;
		kmod_traceL(PQ_E"buffer is NULL\n" );
	}
	else
	{
		mutex_lock(&pq_group->group_lock);
		is_rtp_tx_group = pqmgr_is_rtp_tx_group(pq_group);
		pq_queue = pqmgr_get_queue(pq_group, priority);
		if( pq_queue != NULL )
		{
			kmod_traceL(PQ_D"writing to queue = %d\n", pq_queue->priority);
#ifdef LATENCY_RB
			if( is_rtp_tx_group == true )
			{
				latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_START_WRITE_NO_SLEEP );
			}
#endif
			ret = pqmgr_write_to_queue(pq_group, pq_queue, buffer, msg_size);
#ifdef LATENCY_RB
			if( is_rtp_tx_group == true )
			{
				latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_FINISHED_WRITE_NO_SLEEP );
			}
#endif
			if( ret == msg_size )
			{
				kmod_traceL(PQ_D"wrote to queue = %d \n", ret );
				pq_group->length++;
				pqmgr_update_statistic_length(pq_group, pq_group->length);
				wake_up_interruptible(&pq_group->wait_data);
#ifdef LATENCY_RB
				if( is_rtp_tx_group == true )
				{
					latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_WAKEUP_NO_SLEEP );
				}
#endif
				mutex_unlock(&pq_group->group_lock);
			}
			else
			{
				if( ( true == block_for_write ) && ( -SHP_NO_SPACE == ret ) )
				{
					kmod_traceL(PQ_D"waiting for free space...\n" );
					/* No space in the shared pool, let's wait for free space */
					mutex_unlock(&pq_group->group_lock);
#ifdef LATENCY_RB
					if( is_rtp_tx_group == true )
					{
						latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_START_WRITE_SLEEP );
					}
#endif
					ret = pqmgr_write_sleep( pq_group, priority, buffer, msg_size );
#ifdef LATENCY_RB
					if( is_rtp_tx_group == true )
					{
						latency_rb_mark_event(g_pqmgr_tx_event_node, PQMGR_TX_FINISHED_WRITE_SLEEP );
					}
#endif
				}
				else
				{
					kmod_traceL(PQ_D"no free space, and can't wait, exiting\n" );
					ret = -1;
					mutex_unlock(&pq_group->group_lock);
				}
			}
		}
		else
		{
			kmod_traceL(PQ_E"cannot find queue with priority = %d\n", priority );
			mutex_unlock(&pq_group->group_lock);
		}
	}

	return ret;
}

/*! \fn int pqmgr_read( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio )
    \brief Reads a message from the group
    \param[in] pq_group - The group from which to read a message
    \param[in] buffer - The buffer in  which to write the message
    \param[in] buffer_size - The size of the buffer
    \param[out] prio - The priority of the read message
    \retval  Number of bytes read, if zero or negative error, if -PQMGR_NEED_TO_EXIT then the caller must stop using the group
*/
int pqmgr_read( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio )
{
	int ret = -1;

	if( ( NULL != pq_group ) && ( NULL != buffer ) && ( buffer_size > 0U ) )
	{
		mutex_lock(&pq_group->group_lock);
		if( pq_group->length > 0U )
		{
			kmod_traceL(PQ_D"group has some data...\n" );
			ret = pqmgr_read_msg_no_sleep( pq_group, buffer, buffer_size, prio );
			mutex_unlock(&pq_group->group_lock);
		}
		else
		{
			kmod_traceL(PQ_D"group has no data,sleeping...\n" );
			mutex_unlock(&pq_group->group_lock);
			/* need to wait for new messages */

			ret = pqmgr_read_from_group(pq_group, buffer, buffer_size, prio );
		}
	}
	return ret;
}

/*! \fn int int pqmgr_flush_group( struct pqmgr_group *pq_group )
    \brief Discards all the messages in the group
    \param[in] pq_group - The group from which to discard all messages
    \retval  >=0 In case of success, error otherwise
*/
int pqmgr_flush_group( struct pqmgr_group *pq_group )
{
	int ret = -1;
	struct pqmgr_queue *pq_queue = NULL;

	if( NULL != pq_group )
	{
		kmod_traceL(PQ_D"flushing group\n" );
		mutex_lock(&pq_group->group_lock);
		if( pq_group->length > 0U )
		{
			kmod_traceL(PQ_D"group length is = %d\n", pq_group->length );
			list_for_each_entry (pq_queue, &pq_group->queue_list, queue_link)
			{
				unsigned int length = pq_queue->length;
				if( length > 0 )
				{
					kmod_traceL(PQ_D"queue[%d] has length = %d\n", pq_queue->priority, pq_group->length );
					ret = pqmgr_flush_queue( pq_group, pq_queue );
					if( ret >= 0U )
					{
						kmod_traceL(PQ_D"queue[%d] flushed\n", pq_queue->priority );
						pq_group->length -= length;
					}
					else
					{
						kmod_traceL(PQ_E"queue[%d] cannot be flushed\n", pq_queue->priority );
					}
				}
			}
			pqmgr_update_statistic_length(pq_group, pq_group->length);
		}
		else
		{
			kmod_traceL(PQ_D"group is empty nothing to be flushed\n" );
		}
		mutex_unlock(&pq_group->group_lock);
	}
	else
	{
		kmod_traceL(PQ_E"group is NULL\n" );
	}
	return ret;
}

/*! \fn void pqmgr_signal_exit( struct pqmgr_group *pq_group )
    \brief Signals all threads waiting on this group to exit
    	   (whenever exit is required, this function must be called,
    		then the threads that are calling these function must be exited,
    		and then the group can be deallocated)
    \param[in] pq_group - The group that must be signaled
    \retval  None
*/
void pqmgr_signal_exit( struct pqmgr_group *pq_group )
{
	if( pq_group != NULL )
	{
		kmod_traceL(PQ_D"signaling pqmgr exit\n" );
		mutex_lock(&pq_group->group_lock);
		pq_group->exit_flag = true;
		wake_up_interruptible(&pq_group->wait_data);
		wake_up_interruptible(&pq_group->wait_free_space);
		mutex_unlock(&pq_group->group_lock);
	}
	else
	{
		kmod_traceL(PQ_E"pq_group is NULL, cannot signal\n" );
	}
}
