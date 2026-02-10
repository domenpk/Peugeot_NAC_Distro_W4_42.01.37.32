#ifndef _PQMGR_H_
#define _PQMGR_H_
/*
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
 */

#if defined(LINUX_TEST) || defined(WINDOWS_TEST)
#include <inc/stubs.h>
#endif
#include <linux/list.h>
#include <inc/sharedpool.h>

#define PQMGR_SHARED_POOL_BUFFER_SIZE	(64 * 1024)
#define PQMGR_NEED_TO_EXIT				3
#define PQMGR_GROUP_NAME				20

struct pqmgr_queue
{
	struct list_head 	queue_link;
	struct kfifo 	 	msg_queue;
	unsigned int 		priority;
	unsigned char	 	queue_buffer[SHP_MAX_MESSAGES];
	unsigned int		max_length;
	unsigned int		length;
};

struct pqmgr_group
{
	bool				exit_flag;
	bool				dynamic_buffer;
	struct list_head 	queue_list;
	struct mutex 		group_lock;
	wait_queue_head_t 	wait_data;
	wait_queue_head_t 	wait_free_space;
	unsigned int		length;
	unsigned char	 	*pool_buffer;
	unsigned int		queue_count;
	char				group_name[PQMGR_GROUP_NAME];
	SHARED_POOL_MAP 	pool_map;
};

struct pqmgr_group *pqmgr_create_group_dynamic( unsigned int buffer_size, const char * pool_name, const char *group_name );
struct pqmgr_group *pqmgr_create_group_static( unsigned char *pool_buffer, unsigned int buffer_size, const char * pool_name, const char *group_name );
int pqmgr_add_queue_to_group( struct pqmgr_group *pq_group, unsigned int priority, unsigned int max_length );
int pqmgr_remove_queue_from_group( struct pqmgr_group *pq_group, unsigned int priority );
int pqmgr_remove_group( struct pqmgr_group **pq_group );
int pqmgr_write( struct pqmgr_group *pq_group,
				 unsigned int priority,
				 unsigned char *buffer,
				 unsigned int msg_size,
				 bool block_for_write );
int pqmgr_read( struct pqmgr_group *pq_group, unsigned char *buffer, unsigned int buffer_size, unsigned int *prio );
int pqmgr_flush_group( struct pqmgr_group *pq_group );
#endif




