/*
 *       Copyright (c) Continental AG and subsidiaries 2015.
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
 *  16.06.2015		Marian Postevca			Creation
 */
#define KMOD_TRACING_ON 1
#include <linux/circ_buf.h>
#include <linux/kmod_tracing.h>
#include <linux/types.h>
#include <inc/latency_rb.h>
#include <linux/module.h>
#include <linux/slab.h>

typedef struct
{
	unsigned long long  timestamp;					/* The timestamp of the event in microseconds */
	u8 				    event_id;					/* The id of the event */
}latency_rb_entry;

typedef struct
{
	struct list_head 		latency_node_link;		/* Pointer to the next member of the list */
	int 					node_id;				/* The id(unique) of the node */
	struct circ_buf         rb;						/* Structure to hold the head,tail and buffer of the ring buffer */
	u8 					    *buffer;				/* The buffer which will hold the data of the ring buffer */
	unsigned int 		    max_number_of_events;	/* The maximum number of events this node will have */
	unsigned int			rb_size;				/* The size of the ring buffer(must be a power of 2) */
	char					**text_representation;	/* A char * table of strings that identify each event */
	char 					*name;					/* The name of the node */
}latency_node;

#define MAX_EVENT_NUMBER				32U								/* Maximum number of events that a node can have */
#define ENTRY_SIZE 						sizeof(latency_rb_entry)		/* Total data occupied by one entry in the circular buffer */
#define LATENCY_HISTORY_SIZE			5U								/* How many full snapshots of the node can be remembered at one time */
#define EVENT_ID_MAX_VALUE				255U							/* The maximum event id value */

#define LAT_RB_I        KERN_INFO"latency_rb: "							/* Print header for info messages */
#define LAT_RB_W        KERN_WARNING"latency_rb: "						/* Print header for warning messages */
#define LAT_RB_E		KERN_ERR"latency_rb: "							/* Print header for error messages */

static LIST_HEAD(g_latency_node_list);									/* A list that will hold all the nodes */
static int      g_current_node_id = 0;									/* The current free id for nodes */

static spinlock_t 			   g_list_lock;								/* Lock used to synchronize the access to the global node list */

static int latency_rb_remove_entry( latency_node *node, latency_rb_entry  *entry );
static void latency_rb_add_entry( latency_node *node, latency_rb_entry  *entry );
static void latency_print_node( latency_node *node );
static char *latency_rb_get_timestamp( unsigned long long *timestamp );
static void latency_rb_take_timestamp(unsigned long long *timestamp);

/*! \fn static int latency_rb_remove_entry( latency_node *node, latency_rb_entry  *entry )
    \brief Removes the oldest entry from the ring_buffer
    \param[in] node - The node from which to extract the entry
    \param[out] entry - A pointer to entry to which to copy the data
    \retval == 0 If the data was extracted successfully, otherwise error
*/
static int latency_rb_remove_entry( latency_node *node, latency_rb_entry  *entry )
{
	int count_left = 0;
	int ret = 0;
	u8 *data_buffer = (u8*)entry;

	if(CIRC_CNT(node->rb.head,node->rb.tail, node->rb_size) < ENTRY_SIZE )
	{
		ret = -1;
	}
	else
	{
		count_left = CIRC_CNT_TO_END( node->rb.head, node->rb.tail, node->rb_size );
		if( count_left >= ENTRY_SIZE )
		{
			/* we can take the data in one go */
			memcpy(data_buffer, node->buffer + node->rb.tail, ENTRY_SIZE);
		}
		else
		{
			memcpy(data_buffer, node->buffer + node->rb.tail, count_left);
			memcpy(data_buffer + count_left, node->buffer, ENTRY_SIZE - count_left);
		}
		node->rb.tail = (node->rb.tail + ENTRY_SIZE) & (node->rb_size-1);
	}
	return ret;
}

/*! \fn static void latency_rb_add_entry( latency_node *node, latency_rb_entry  *entry )
    \brief Adds an entry to the ring buffer in the specified node
    \param[in] node - The node to which to add the entry
    \param[in] entry - A pointer to the entry from which to copy the data to the ring buffer
    \retval None
*/
static void latency_rb_add_entry( latency_node *node, latency_rb_entry  *entry )
{
	int space_left = 0;

	space_left = CIRC_SPACE(node->rb.head, node->rb.tail, node->rb_size);
	if( space_left < ENTRY_SIZE)
	{
		/* can't fit an entire entry, so consume one entry */
		node->rb.tail = (node->rb.tail + ENTRY_SIZE) & (node->rb_size-1);
	}

	space_left = CIRC_SPACE_TO_END(node->rb.head, node->rb.tail, node->rb_size);
	if( space_left <  ENTRY_SIZE )
	{
		u8 *data = (u8*)entry;
		/* need to copy in two steps */
		memcpy(node->buffer + node->rb.head, data, space_left);
		memcpy(node->buffer, data + space_left, ENTRY_SIZE - space_left);
	}
	else
	{
		memcpy(node->buffer + node->rb.head, entry, ENTRY_SIZE);
	}
	node->rb.head = (node->rb.head +  ENTRY_SIZE) & (node->rb_size-1);
}

/*! \fn static void latency_print_node( latency_node *node )
    \brief Prints all the events of a single node
    \param[in] node - The node from which to print all events
    \retval None
*/
static void latency_print_node( latency_node *node )
{
	latency_rb_entry  entry;

	kmod_trace(LAT_RB_E"Printing %s node events\n", node->name);
	kmod_trace(LAT_RB_E"-----------------------------------------------------------------------------------------\n");

	while( latency_rb_remove_entry( node, &entry ) == 0 )
	{
		char *timestamp = latency_rb_get_timestamp(&entry.timestamp);
		if( entry.event_id < node->max_number_of_events )
		{
			kmod_trace(LAT_RB_E"%s | %s\n", node->text_representation[entry.event_id], timestamp);
		}
	}
	kmod_trace(LAT_RB_E"-----------------------------------------------------------------------------------------\n");
	kmod_trace(LAT_RB_I"\n");
}

#define US_IN_MS 1000LU
#define US_IN_SEC 1000000LU
#define MS_IN_SEC 1000LU
#define SEC_IN_MIN 60
#define MS_IN_MIN (SEC_IN_MIN * MS_IN_SEC)
#define MIN_IN_HOUR 60
#define US_IN_MIN (SEC_IN_MIN * US_IN_SEC)
#define US_IN_HOUR (MIN_IN_HOUR * US_IN_MIN)

/*! \fn static char *latency_rb_get_timestamp( unsigned long long *timestamp )
    \brief Creates a string that is in "HH:MM:SEC:MS.USEC" format
    \param[in] timestamp - The timestamp in microseconds that must be transformed
    \retval NULL in case of error, the string otherwise
*/
static char *latency_rb_get_timestamp( unsigned long long *timestamp )
{
	static char timestamp_message[1024];
	unsigned long long hour = *timestamp;
	unsigned long long min = *timestamp;
	unsigned long long sec = *timestamp;
	unsigned long long msec = *timestamp;
	unsigned long long usec = *timestamp;

	do_div(hour,US_IN_HOUR);

	do_div(min,US_IN_MIN);
	min = do_div(min,MIN_IN_HOUR);

	do_div(sec,US_IN_SEC);
	sec = do_div(sec,SEC_IN_MIN);

	do_div(msec,US_IN_MS);
	msec = do_div(msec,MS_IN_SEC);

	usec = do_div(usec,US_IN_MS);
	snprintf(timestamp_message,
			1024,
			"%02llu:%02llu:%02llu:%03llu.%03llu",
			hour,
			min,
			sec,
			msec,
			usec);

	return timestamp_message;
}

/*! \fn static void latency_rb_take_timestamp(unsigned long long *timestamp)
    \brief Writes in the supplied parameter the current timestamp
    \param[out] timestamp - The timestamp that will hold the current time in microseconds
    \retval None
*/
static void latency_rb_take_timestamp(unsigned long long *timestamp)
{
	struct timespec now;

	getrawmonotonic(&now);
	*timestamp = (unsigned long long)(now.tv_sec * 1000000U) + (unsigned long long)(now.tv_nsec/1000U);
}

/*! \fn void latency_rb_init(void)
    \brief Initialises the latency rb module
    \retval None
*/
void latency_rb_init(void)
{
	spin_lock_init(&g_list_lock);
	g_current_node_id = 0;
}

/*! \fn int latency_rb_add_node( unsigned int max_number_of_events, char *name, char **text_representation )
    \brief Adds a new node to node list
    \param[in] max_number_of_events - The maximum number of events this node will have
    \param[in] name - The name of the node
    \param[in] text_representation - A char * table of strings that identify each event
    \retval >= 0 If the node was added successfully(it returns the node_id), otherwise error
*/
int latency_rb_add_node( unsigned int max_number_of_events, char *name, char **text_representation )
{
	int rc = -1;

	if( max_number_of_events == 0U || text_representation == NULL || name == NULL )
	{
		kmod_trace(LAT_RB_E"max_number_of_events = %d or text_representation = 0x%08X is invalid, or name = 0x%08X\n",
				max_number_of_events,
				text_representation,
				name);
	}
	else if( max_number_of_events > MAX_EVENT_NUMBER )
	{
		kmod_trace(LAT_RB_E"[%s]max_number_of_events = %d is bigger than MAX_EVENT_NUMBER = %d\n",name, max_number_of_events, MAX_EVENT_NUMBER);
	}
	else
	{
		latency_node *new_node = NULL;

		new_node = kmalloc(sizeof(latency_node), GFP_KERNEL);
		if( new_node != NULL )
		{
			unsigned int rb_size = roundup_pow_of_two((unsigned int)(ENTRY_SIZE * max_number_of_events * LATENCY_HISTORY_SIZE));
			kmod_trace(LAT_RB_I"[%s]Allocating a ring_buffer of %u bytes, sufficient bytes = %d\n",
					name,
					rb_size,
					ENTRY_SIZE * max_number_of_events * LATENCY_HISTORY_SIZE);
			new_node->buffer =  kmalloc(rb_size, GFP_KERNEL);
			if( new_node->buffer != NULL )
			{
				unsigned long flags;

				memset(new_node->buffer, 0, rb_size);
				new_node->rb.buf = (char*)new_node->buffer;
				new_node->node_id = g_current_node_id;
				new_node->max_number_of_events = max_number_of_events;
				new_node->rb_size = rb_size;
				new_node->text_representation = text_representation;
				new_node->name = name;
				new_node->rb.head = new_node->rb.tail = 0;
				rc = g_current_node_id;

				spin_lock_irqsave(&g_list_lock, flags);
				list_add_tail(&new_node->latency_node_link, &g_latency_node_list);
				g_current_node_id++;
				spin_unlock_irqrestore(&g_list_lock, flags);
				kmod_trace(LAT_RB_I"Added a new node[%s] with id = %d\n",name,rc);
			}
			else
			{
				kfree(new_node);
				kmod_trace(LAT_RB_E"Cannot allocate %d bytes for rb[%s]\n",rb_size,name);
			}
		}
		else
		{
			kmod_trace(LAT_RB_E"Cannot allocate %d bytes for latency_node[%s]\n",sizeof(latency_node),name);
		}
	}
	return rc;
}

/*! \fn void latency_rb_mark_event( int node_id, u8 event_id )
    \brief Marks an event in a node specified by the node_id
    \param[in] node_id - The id of the node in which to mark the event
    \param[in] event_id - The id of the event that must be marked
    \retval None
*/
void latency_rb_mark_event( int node_id, u8 event_id )
{
	latency_rb_entry  entry;
	unsigned long flags;
	latency_node *node = NULL;

	if( node_id >= 0 )
	{
		latency_rb_take_timestamp(&entry.timestamp);
		entry.event_id = event_id;

		spin_lock_irqsave(&g_list_lock, flags);
		list_for_each_entry (node, &g_latency_node_list, latency_node_link)
		{
			if( node != NULL )
			{
				if( node->node_id == node_id )
				{
					latency_rb_add_entry(node, &entry);
					break;
				}
			}
		}
		spin_unlock_irqrestore(&g_list_lock, flags);
	}
	else
	{
		kmod_trace(LAT_RB_E"Supplied node_id is invalid = %d\n",node_id);
	}
}

/*! \fn latency_print_all_nodes( void )
    \brief Prints all the events from all the nodes in the node list
    \retval None
*/
void latency_print_all_nodes( void )
{
	unsigned long flags;
	latency_node *node = NULL;

	spin_lock_irqsave(&g_list_lock, flags);
	list_for_each_entry (node, &g_latency_node_list, latency_node_link)
	{
		if( node != NULL )
		{
			latency_print_node(node);
		}
	}
	spin_unlock_irqrestore(&g_list_lock, flags);
}




