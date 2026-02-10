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
#ifndef LATENCY_RB_H_
#define LATENCY_RB_H_

void latency_rb_init(void);
int latency_rb_add_node( unsigned int max_number_of_events, char *name, char **text_representation );
void latency_rb_mark_event( int node_id, u8 event_id );
void latency_print_all_nodes( void );
#endif /* LATENCY_RB_H_ */
