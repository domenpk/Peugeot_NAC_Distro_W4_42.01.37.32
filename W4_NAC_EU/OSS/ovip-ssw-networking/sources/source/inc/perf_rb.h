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
#ifndef PERF_RB_H_
#define PERF_RB_H_

typedef enum
{
	_ISR_PRE_ADD_STEP = 0,
	_ISR_POST_ADD_STEP,
	_PROT_PARSER_STEP,
	_PQMGR_RECEIVE_WRITE_STEP,
	_PQMGR_RECEIVE_READ_STEP,
	_RECEIVED_BY_CLIENT,
	_MAX_STEP
}timestamp_step;
#ifdef _LATENCY_TEST_
typedef struct
{
	unsigned long long entered_wait;
	unsigned long long exit_wait;
	unsigned long long wakeup_other_thread;
}wakeup_entry;
#define WAKEUP_TM_I        KERN_INFO"wakeup_tm: "
#define WAKEUP_TM_E        KERN_ERR"wakeup_tm: "
#endif

typedef struct
{
	u16 data_len;									/* The size in bytes of the data member */
	unsigned long long data_timestamp[_MAX_STEP];	/* An array of timestamps for the data, when it passes checkpoints */
	u8  data[];										/* The data that is passing through ntw layers */
}timestamp_rb_perf_entry;

void timestamp_rb_init( void );
int timestamp_rb_add( const u8 *data, u16 data_len, timestamp_step step_to_update );
int timestamp_rb_update( const u8 *data_to_search, u16 data_len, timestamp_step step_to_update);
int timestamp_rb_consume_entry( u8 *data_buffer, int data_buffer_len );
void timestamp_dump_all_entries( char *spy_message, int buffer_size );
#ifdef _LATENCY_TEST_
void wtm_print_timestamp( char* message, unsigned long long *timestamp );
void wtm_take_timestamp(unsigned long long *timestamp);
#endif
#endif /* PERF_RB_H_ */
