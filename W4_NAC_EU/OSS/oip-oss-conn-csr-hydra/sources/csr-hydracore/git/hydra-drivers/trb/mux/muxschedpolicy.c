/******************************************************************************
 *
 *  Filename    :    muxschedpolicy.c
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *  Description :   This file contains the scheduling algorithm used by MUX to
 *                  Schedule the TRB's across different connections to a device.
 *                  Round robin scheduling will be used.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 ******************************************************************************/
#include <platformcfg.h>
#include <oska/types.h>
#include <hydra/trbapi.h>
#include <oska/mutex.h>
#include <oska/list.h>
#include <oska/event.h>
#include <oska/thread.h>
#include <oska/spinlock.h>
#include "muxscheduler.h"
#include "muxqueue.h"

#ifdef USER_SPACE
#ifndef linux
extern HANDLE connq_mutex;
#else
extern void   *connq_mutex;
#endif //linux

#endif

void schedule_device(void *arg)
{
	struct curr_conn_ref conn_ref;
	struct conn_node     *temp_conn_next  = NULL;
	struct os_list       *conn_root = NULL;
	struct trb_node      *trbnode = NULL;
	struct dev_ctxt      *this_dev = NULL;
	HYD_STATUS           status = TRB_STATUS_GEN_FAILURE;
	uint16_t             event_type = 0;

	os_int_status_t      intr_status = 0;

	this_dev = (struct dev_ctxt *)arg;
	conn_root = &this_dev->dev_conn_root;
#ifdef USER_SPACE
	printf("& & & & & & & & & & & &Sch Thread Started \n");
#endif
	os_spinlock_lock_intsave(this_dev->thread_state_lock, &intr_status);
	this_dev->thread_state = SCH_THREAD_RUNNING;
	os_spinlock_unlock_intrestore(this_dev->thread_state_lock, &intr_status);

	while (!os_thread_should_stop(this_dev->sch_thread)) {
		os_mutex_lock(this_dev->connq_mutex);
		if (!all_connections_empty(conn_root, this_dev)) { //check if there is a GOOD non-empty connection and remove bad(closed) connections
			conn_ref.curr_conexion = (struct conn_node *)get_first_node(conn_root);
			conn_ref.conncount = this_dev->conn_count; //after sch reads conn_count,a new conn may get opened and conn_count++ will happen.
			// but the new conn will be scheduled in the next itertion
			while (conn_ref.conncount) {
				temp_conn_next = (struct conn_node *)conn_ref.curr_conexion->conn_peer.next; //get the next conn
				//if(SCH_NODE_STATE_GOOD == conn_ref.curr_conexion->conn_state) //opti: This check is redundant as all_connections_empty checks this
				{
					if (false == is_list_empty((void *)conn_ref.curr_conexion)) { //there are trb's to process
						trbnode = (struct trb_node *)os_list_head(&conn_ref.curr_conexion->conn_trbq_root);
						if (SCH_NODE_STATE_GOOD == trbnode->trb_state) {
							trbnode->trb_state = SCH_NODE_STATE_PROCESSING;                                                                          //while sch is processing TRB .No one should change its state
							os_mutex_unlock(this_dev->connq_mutex);                                                                                  //release the mutex here before calling bridge driver callback
#ifndef USER_SPACE
							status  = this_dev->trb_dev_ref->send_transactions(this_dev->trb_dev_ref, trbnode->trb_packet, NUM_FRAMES_2_BRIDGE_DRV); //dispatch trb to bridge driver
#else
							status = TRB_STATUS_SUCCESS;
#endif
						} else {
							status = TRB_STATUS_CANCELLED;
							os_mutex_unlock(this_dev->connq_mutex); //release the mutex here before calling bridge driver callback.
							                                        //if not released the irq level will raise during call to user if
						}
						//notify trb status to user if or HIF driver
						trbnode->trb_write_status_notify(trbnode->brdgdrv_ctxt, trbnode->trb_packet, status); //notify the user IF or HIF abt trb status.
						os_mutex_lock(this_dev->connq_mutex);                                                 //acquire the mutex after callback
						--conn_ref.curr_conexion->trb_count;
						remove_single_node_from_q((struct os_list_node *)trbnode, NODE_TYPE_TRB);
						//At this point a trb in  a connection has been dispatched.
					}
					--conn_ref.conncount;
				}
				conn_ref.curr_conexion = temp_conn_next; //move to next conn and schedule it
				if (is_list_done((struct os_list_node *)conn_ref.curr_conexion, conn_root))
					//finished the complete conn q.start from conn 1
					break;
			}
			os_mutex_unlock(this_dev->connq_mutex);
		} else { //no conn's exist for the tdb device
			this_dev->thread_state = SCH_THREAD_SUSPEND_TRB_EVENT;
			os_mutex_unlock(this_dev->connq_mutex);
			//All conexions are empty.block on an new trb add event
			event_type = os_event_wait(this_dev->dev_newconn); //we reached this point bcos all connections are empty(no trb's to process) for the device
			//we will wait till a new trb is added to any of the connections and the event is signalled
			if (event_type & DONT_WAIT_FOR_NEW_CONN)
				break;
			event_type = 0;
		}
	}
#ifdef USER_SPACE
	printf("& & & & & & & & & & & &Sch Thread Dying \n");
#else
	//DbgPrint("\n& & & & & & & & & & & &Sch Thread Dying \n");
#endif
	os_spinlock_lock_intsave(this_dev->thread_state_lock, &intr_status);
	this_dev->thread_state = SCH_THREAD_TERMINATED;
	os_spinlock_unlock_intrestore(this_dev->thread_state_lock, &intr_status);
}
