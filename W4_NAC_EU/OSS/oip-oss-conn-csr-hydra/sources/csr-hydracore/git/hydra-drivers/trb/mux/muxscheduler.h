/*
 * TRB drivers -- TRB MUX scheduler (internal header).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
 */
#ifndef HYDRA_MUXSCHEDULER_H
#define HYDRA_MUXSCHEDULER_H

#ifndef SCH_NODE_STATE
#define SCH_NODE_STATE uint32_t
#endif

#define SCH_NODE_STATE_GOOD               ((SCH_NODE_STATE)0x11111111L)  //a node is ready to be processed
#define SCH_NODE_STATE_BAD                ((SCH_NODE_STATE)0xBADFFBADL)  //node should be discarded,deleted from q and freed by scheduler
#define SCH_NODE_STATE_PROCESSING         ((SCH_NODE_STATE)0xD0D0D0D0L)  //scheduler is processing this node now.Do not disturb.

#ifndef SCH_THREAD_STATE
#define SCH_THREAD_STATE uint32_t
#endif
#define SCH_THREAD_NOT_CREATED  ((SCH_THREAD_STATE)0xAAAAAAAAL)
#define SCH_THREAD_RUNNING      ((SCH_THREAD_STATE)0xBBBBBBBBL)
#define SCH_THREAD_TERMINATED   ((SCH_THREAD_STATE)0xCCCCCCCCL)
#define SCH_THREAD_CREATED      ((SCH_THREAD_STATE)0xDDDDDDDDL)
#define SCH_THREAD_SUSPEND_TRB_EVENT      ((SCH_THREAD_STATE)0xEEEEEEEEL)

#ifndef SET_CONN_QUANTUM
#define SET_CONN_QUANTUM
#define COMMON_QUANTUM_VALUE 1 //no of trb's to b dispatched
#endif

#define NUM_FRAMES_2_BRIDGE_DRV 1
#define SCHED_THREAD_NAME "muxsched_thread"
#define DONT_WAIT_FOR_NEW_CONN (uint16_t)0x2 //This bit in this event is to signal the sch thread not to wait for new conn after the device is disconnected.
#define NEW_CONN_REQUEST_TO_DEV (uint16_t)0x1

struct curr_conn_ref {
	size_t           conncount;
	struct conn_node *curr_conexion;
	//conn_node curr_trb;
	//uint32_t quantum;
};


void schedule_device(void *);

#endif /* #ifndef HYDRA_MUXSCHEDULER_H */
