/******************************************************************************
 *
 *  Filename    :    muxqueue.h
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *  Description :    This file contains all the structures and function
 *                   prototypes required to perform operations on
 *                   connection queue and trb queue.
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

#ifndef MUX_QUEUE_H
#define MUX_QUEUE_H
/*****************************Data type definitions***************************/

/*****************************Structure definitions***************************/

struct trb_node {
	struct os_list_node trb_element; //link to next trb node
	TRB_FRAME_RW        *trb_packet; // pointer to the TRB sent by user IF or HIF driver
	SCH_NODE_STATE      trb_state;
	trb_write_status_cb trb_write_status_notify;
	void                *brdgdrv_ctxt; // used by user i/f to retrieve its context
};

struct conn_node {
	struct os_list_node conn_peer;      //link to next connection opened for this device
	size_t              connq_handle;   //Unique connection handle assigned to identify this connection
	SCH_NODE_STATE      conn_state;
	struct os_list      conn_trbq_root; //list of trb's Q'd for this conn to be scheduled
	size_t              trb_count;      //num of trb's Q'd
	struct dev_ctxt     *dev_context;
};

/*
 * when a new device is connected to PC.the Bridge instance for that device
 * gives info about itself to MUX by calling trb_device_create api
 */
struct dev_ctxt {
	struct os_list_node trb_dev_peer;  //link to next device registered with MUX
	struct trb_device   *trb_dev_ref;  //trb_device struct provided by Bridge driver
	struct os_list      dev_conn_root; //list of connections for this device
	size_t              conn_count;    //no. of open connections for this device
	os_event_t          *dev_disconnect;
	os_event_t          *dev_newconn;
	os_thread_t         *sch_thread;
	os_mutex_t          *connq_mutex;
	os_spinlock_t       *thread_state_lock;
	SCH_THREAD_STATE    thread_state;
};

struct sch_q {
	struct os_list devctxt_root;     //list of devices registered with MUX
	size_t         trbdev_cnt;       //no. of active devices
};


#define NODE_TYPE uint32_t
#define NODE_TYPE_CONN (NODE_TYPE)0x00000001L
#define NODE_TYPE_TRB  (NODE_TYPE)0x00000002L

/*****************************Function declarations***************************/
HYD_STATUS add_new_trbdevice_schq(struct dev_ctxt *);

HYD_STATUS add_new_conn_to_trbdev(struct conn_node *new_conn, struct trb_device *trbdevice);

HYD_STATUS add_new_trb_to_conn(size_t conn_id_handle, struct dev_ctxt *this_device_ctxt, void *ptr_trb);

struct trb_node *remove_trb_from_conn(size_t conn_id_handle, struct dev_ctxt *this_device_ctxt, void *ptr_trb);

bool match_arg_in_trbdev_node(struct os_list_node *node, void *trbdevice);

bool match_arg_in_conn_node(struct os_list_node *node, void *conn_id_handle);

bool match_arg_in_trb_node(struct os_list_node *node, void *ptr_trb);

void remove_trbdev_from_schq(struct dev_ctxt *trb_device, HYD_STATUS status);

void remove_conn_to_trbdev(struct os_list_node *node, void *status);

void report_trb_write_status(struct os_list_node *node, void *status);

bool is_list_done(struct os_list_node *node, struct os_list *root);

struct os_list_node *get_first_node(struct os_list *root);

void remove_single_node_from_q(struct os_list_node *node_to_remove, NODE_TYPE node_type);

bool is_list_done(struct os_list_node *node, struct os_list *root);

struct os_list_node *get_first_node(struct os_list *root);

bool is_list_empty(void *node_ref);

bool all_connections_empty(struct os_list *conn_root, struct dev_ctxt *this_dev);

void count_empty_conn(struct os_list_node *node, void *arg);

HYD_STATUS close_connection(size_t conn_id_handle, struct dev_ctxt *this_device_ctxt);

#ifdef USER_SPACE
uint32_t get_conn_count(struct dev_ctxt *this_device_ctxt);
uint32_t get_conn_trb_count(struct dev_ctxt *this_device_ctxt, size_t conn_id_handle);
#endif

#endif //MUX_QUEUE_H
