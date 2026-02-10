#ifndef _CIRCULAR_BUFFER_H_
#define _CIRCULAR_BUFFER_H_ 1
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

struct circ_buf
{
	char *buf;									/* The buffer in which the entries are located */
	int head;									/* Index to the first entry that can be written to */
	int tail;									/* Index to the first entry that can be read from */
	int entriesCount;							/* Number of all entries currently inside the circular buffer */
	int maxEntries;								/* The maximum number of entries that can be fit inside the circular buffer */
	int maxEntrySize;							/* The maximum size of a single entry that can be fit inside the circular buffer */
	char onGoingRead;							/* Flag used to determine if there is an ongoing read during a write */
	char isCircularBufferWrappedAround;			/* Flag to determine if the buffer couldn't hold anymore frames and a new entry was written over the oldest one */
	char usesStaticBuffer;						/* Is the circular buffer using a static buffer or a dynamically allocated one */
};

extern int circ_buffer_init_use_static_buffer( struct circ_buf * const circBuf,
											   const int maxEntries,
											   const int maxEntrySize,
											   const char * const staticBuffer );

extern int circ_buffer_init_use_heap_buffer(struct circ_buf * const circBuf, const int maxEntries, const int maxEntrySize );
extern int circ_buffer_push_message( struct circ_buf * const circBuf, const char * const data, const int length );
extern int circ_buffer_pop_message( struct circ_buf * const circBuf, char * const buffer, const int lengthOfBuffer,const bool isUserBuffer );
extern void circ_buffer_deinit( struct circ_buf * const circBuf );

#endif /* _CIRCULAR_BUFFER_H_  */
