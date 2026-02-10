/******************************************************************************
 *
 *  Filename    :    muxqueue.c
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *  Description :    This file contains all the trb Queue fucntion definitions
 *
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
#include <oska/alloc.h>
#include <hydra/trbapi.h>
#include <oska/list.h>
#include <oska/mutex.h>
#include <oska/event.h>
#include <oska/thread.h>
#include <oska/spinlock.h>
#include "muxscheduler.h"
#include "muxqueue.h"

#if defined(linux) && defined(__KERNEL__)
#include <linux/module.h>
#endif

#ifdef USER_SPACE
#ifndef linux
HANDLE connq_mutex;
#else
void   *connq_mutex;
#endif //linux
#endif
/*shared data segment starts.Available across all proc's using the .so/DLL*/
struct sch_q *g_schq_root;
/*shared data segment ends*/

extern void os_free_stub(void *ptr);  //this stub is here bcos i want all alloc,free in trbapi.c


HYD_STATUS add_new_trbdevice_schq(struct dev_ctxt *new_trbdevice)
{
	struct sch_q *schq_root = NULL;

	schq_root = (struct sch_q *)new_trbdevice->trb_dev_ref->mux_ctxt_root;
	//lock schq_root TBD
	if (0 == schq_root->trbdev_cnt) //if(0 == g_schq_root->trbdev_cnt)

		os_list_init(&schq_root->devctxt_root);
	++schq_root->trbdev_cnt;

	os_list_init(&new_trbdevice->dev_conn_root); //init the connq list for this device
	os_list_add_tail((struct os_list *)&schq_root->devctxt_root, (struct os_list_node *)new_trbdevice);
	//unlock schq_root TBD
	return TRB_STATUS_SUCCESS;
}

HYD_STATUS add_new_conn_to_trbdev(struct conn_node *new_conn, struct trb_device *trbdevice)
{
	struct sch_q    *schq_root = NULL;
	struct dev_ctxt *devctxt_node = NULL;
	HYD_STATUS      status = TRB_STATUS_GEN_FAILURE;
	struct os_list  *devctxt_root = NULL; //&g_schq_root->devctxt_root;

	schq_root = (struct sch_q *)trbdevice->mux_ctxt_root;
	devctxt_root = &schq_root->devctxt_root;
	if (false == os_list_empty((struct os_list *)devctxt_root)) { //device exists
		devctxt_node = (struct dev_ctxt *)os_list_find(devctxt_root, &match_arg_in_trbdev_node, (void *)trbdevice);
		if (devctxt_node) {
			new_conn->dev_context = devctxt_node;
			os_list_init(&new_conn->conn_trbq_root);           //init the trb's in this connq list
			os_mutex_lock(new_conn->dev_context->connq_mutex); //acquire connq mutex..before adding a new conn.This will b acquired by schq when it looks in to new conn and
			// released when a trb is scheduled
			os_list_add_tail(&devctxt_node->dev_conn_root, (struct os_list_node *)new_conn);
			++devctxt_node->conn_count;           //no of conn to the device
			os_mutex_unlock(new_conn->dev_context->connq_mutex);
			new_conn->dev_context = devctxt_node; //add device info to the connection
			status = TRB_STATUS_SUCCESS;
		}
	}
	return status;
}

HYD_STATUS add_new_trb_to_conn(size_t conn_id_handle, struct dev_ctxt *this_device_ctxt, void *ptr_trb)
{
	struct os_list   *conn_root = &this_device_ctxt->dev_conn_root;
	struct conn_node *conexion_node = NULL;
	HYD_STATUS       status = TRB_STATUS_GEN_FAILURE;

	if (false == os_list_empty((struct os_list *)conn_root)) { //device has atlease one connection
		//Remove searching for conexion node as id_handle itself will have the address of it
		conexion_node = (struct conn_node *)os_list_find(conn_root, &match_arg_in_conn_node, (void *)&conn_id_handle);
		if (conexion_node) {
			os_mutex_lock(conexion_node->dev_context->connq_mutex);
			os_list_add_tail(&conexion_node->conn_trbq_root, (struct os_list_node *)ptr_trb);
			++conexion_node->trb_count;                                  //num of trb in connq
			if (SCH_THREAD_SUSPEND_TRB_EVENT == this_device_ctxt->thread_state) {
				this_device_ctxt->thread_state = SCH_THREAD_RUNNING; //the thread is sleepin now. so i can change the value of thread state without worry about race cond.
				os_event_raise(this_device_ctxt->dev_newconn, NEW_CONN_REQUEST_TO_DEV);
			}
			os_mutex_unlock(conexion_node->dev_context->connq_mutex);
			status = TRB_STATUS_SUCCESS;
		}
	}
	return status;
}
bool match_arg_in_trbdev_node(struct os_list_node *node, void *trbdevice)
{
	struct dev_ctxt *trbdevctxt = (struct dev_ctxt *)node;

	return (trbdevctxt->trb_dev_ref == ((struct trb_device *)trbdevice)) ? true : false;
}
bool match_arg_in_conn_node(struct os_list_node *node, void *conn_id_handle)
{
	struct conn_node *conexion_node = (struct conn_node *)node;

	return (conexion_node->connq_handle == *((size_t *)conn_id_handle)) ? true : false;
}

bool match_arg_in_trb_node(struct os_list_node *node, void *ptr_trb)
{
	struct trb_node *trbnode = (struct trb_node *)node;

	return (trbnode->trb_packet == (TRB_FRAME_RW *)ptr_trb) ? true : false;
}

struct dev_ctxt *get_devnode_schq(struct trb_device *dev_to_destroy)
{
	struct sch_q   *schq_root;
	struct os_list *devctxt_root; //&g_schq_root->devctxt_root;

	schq_root = (struct sch_q *)dev_to_destroy->mux_ctxt_root;
	devctxt_root = &schq_root->devctxt_root;
	return (struct dev_ctxt *)os_list_find((struct os_list *)devctxt_root, match_arg_in_trbdev_node, (void *)dev_to_destroy);
}

void remove_trbdev_from_schq(struct dev_ctxt *trb_device, HYD_STATUS status)
{
	struct os_list *conexion_root = &trb_device->dev_conn_root;

	if (false == os_list_empty(conexion_root))
		os_list_for_each(conexion_root, &remove_conn_to_trbdev, &status);
	os_list_del((struct os_list_node *)trb_device);
}

void flush_all_trb_in_connq(struct os_list *trbq_root, void *status)
{
	if (false == os_list_empty(trbq_root))
		os_list_for_each(trbq_root, &report_trb_write_status, &status);
}
//if trb_write_status_cb and trb_read_status_cb have the same signature then this function can be reused
void report_trb_write_status(struct os_list_node *node, void *status)
{
	struct trb_node *curr_trb = (struct trb_node *)node;

	curr_trb->trb_write_status_notify(curr_trb->brdgdrv_ctxt, curr_trb->trb_packet, *((HYD_STATUS *)status)); //notify the user IF or HIF abt trb status.
	os_list_del((struct os_list_node *)curr_trb);                                                             //delete the trb
	os_free_stub((void *)curr_trb);
}

void remove_conn_to_trbdev(struct os_list_node *node, void *status)
{
	struct conn_node *conn_to_remove = (struct conn_node *)node;

	flush_all_trb_in_connq(&conn_to_remove->conn_trbq_root, status);
	os_list_del(node);
	os_free_stub((void *)conn_to_remove);
}

struct trb_node *remove_trb_from_conn(size_t conn_id_handle, struct dev_ctxt *this_device_ctxt, void *ptr_trb)
{
	struct os_list   *conn_root = &this_device_ctxt->dev_conn_root;
	struct conn_node *conexion_node = NULL;
	struct trb_node  *trbnode = NULL;

	if (false == os_list_empty((struct os_list *)conn_root)) { //conn with the conn_id_handle exists
		conexion_node = (struct conn_node *)os_list_find(conn_root, &match_arg_in_conn_node, (void *)&conn_id_handle);
		if (conexion_node) {
			trbnode = (struct trb_node *)os_list_find(&conexion_node->conn_trbq_root, &match_arg_in_trb_node, (void *)ptr_trb);
			if (trbnode) {
				os_list_del((struct os_list_node *)trbnode);
				--conexion_node->trb_count; //no of trb in connq
			}
		}
	}
	return trbnode;
}
#define NO_CONNECTIONS_EXIST 0
bool all_connections_empty(struct os_list *conn_root, struct dev_ctxt *this_dev)
{
	size_t no_of_empty_conn = 0;

	if (this_dev->conn_count == NO_CONNECTIONS_EXIST)
		return true;
	os_list_for_each(conn_root, &count_empty_conn, (void *)&no_of_empty_conn);
	if ((no_of_empty_conn == this_dev->conn_count))
		return true;
	return false;
}
void count_empty_conn(struct os_list_node *node, void *arg)
{
	struct dev_ctxt  *this_dev = NULL;
	struct conn_node *conn = (struct conn_node *)node;
	size_t           *ptr = (size_t *)arg;

	this_dev = (struct dev_ctxt *)conn->dev_context;
	if (SCH_NODE_STATE_BAD == conn->conn_state) {
		HYD_STATUS status = TRB_STATUS_DEVICE_DISCONNECT;
#ifdef USER_SPACE
		printf("X - X - X - X Sch removed conn %x\n", conn->connq_handle);
#else
		//KdPrint(("X - X - X - X Sch removed conn %x,this_dev->conn_count after removal %x\n",conn->connq_handle,this_dev->conn_count));
#endif
		//notify trb fail status to user if or HIF. remove and free all trb's,curr conn
		remove_conn_to_trbdev((struct os_list_node *)conn, (void *)&status);
		--this_dev->conn_count;
	} else if (SCH_NODE_STATE_GOOD == conn->conn_state)
		if (conn->trb_count == 0)
			*ptr += 1;
}

#ifdef USER_SPACE
uint32_t get_conn_count(struct dev_ctxt *this_device_ctxt)
{
	size_t conncnt = 0;

	os_mutex_lock(this_device_ctxt->connq_mutex);
	conncnt = this_device_ctxt->conn_count;
	os_mutex_unlock(this_device_ctxt->connq_mutex);
	return conncnt;
}

uint32_t get_conn_trb_count(struct dev_ctxt *this_device_ctxt, size_t conn_id_handle)
{
	size_t           trbcnt = 0;
	struct os_list   *conn_root;
	struct conn_node *conexion_node = NULL;

	os_mutex_lock(this_device_ctxt->connq_mutex);
	conn_root = &this_device_ctxt->dev_conn_root;
	if (false == os_list_empty((struct os_list *)conn_root)) //conn with the conn_id_handle exists

		conexion_node = (struct conn_node *)os_list_find(conn_root, &match_arg_in_conn_node, (void *)&conn_id_handle);
	trbcnt = conexion_node->trb_count;
	os_mutex_unlock(this_device_ctxt->connq_mutex);
	return trbcnt;
}
#endif
void remove_single_node_from_q(struct os_list_node *node_to_remove, NODE_TYPE node_type)
{
	//use NODE_TYPE when needed to do operations specific to that type .
	os_list_del(node_to_remove);
	os_free_stub((void *)node_to_remove);
}

HYD_STATUS close_connection(size_t conn_id_handle, struct dev_ctxt *this_device_ctxt)
{
	HYD_STATUS       status = TRB_STATUS_GEN_FAILURE;
	struct os_list   *conn_root = &this_device_ctxt->dev_conn_root;
	struct conn_node *conexion_node = NULL;

	if (false == os_list_empty((struct os_list *)conn_root)) { //connq not empty
		conexion_node = (struct conn_node *)os_list_find(conn_root, &match_arg_in_conn_node, (void *)&conn_id_handle);
		if (conexion_node) {                               //if a node exists then it means that conn is active
			os_mutex_lock(this_device_ctxt->connq_mutex);
			if (SCH_NODE_STATE_GOOD == conexion_node->conn_state) {
				conexion_node->conn_state = SCH_NODE_STATE_BAD; //mark it bad for scheduler to discard and delete,free the conn
				status = TRB_STATUS_SUCCESS;
			}
#if 0                   //not reqd...this is reqd only if i have a mutex for trb's.as i acuqired conn_mutex the sched is not doin anything
			else if (SCH_NODE_STATE_PROCESSING == conexion_node->conn_state) {
				//release lock for device

				//if sch is processing then we notify it abt a conn to b closed and pass the conn details
				//the sch will return from dispatch_cb and then check if has any notification and will mark the
				//conn as bad and remove it and free it
			}
#endif
			os_mutex_unlock(this_device_ctxt->connq_mutex);
		}
	}
	return status;
}

bool is_list_done(struct os_list_node *node, struct os_list *root)
{
	return (struct os_list *)node == root;
}

struct os_list_node *get_first_node(struct os_list *root)
{
	return os_list_head(root);
}
bool is_list_empty(void *node_ref)
{
	struct conn_node *node = (struct conn_node *)node_ref;

	return (bool)os_list_empty((struct os_list *)&node->conn_trbq_root); //there are trb's in this conn
}

void muxinit(void)
{
	//check if there is a shmem already if not then allocate a shmem for schq
	// !!!!! Make sure that the shmem is zeroed when it is created
	/*Create a scheduler Q root only once.*/
	if (NULL == g_schq_root) {
		/*Allocate memory for the scheduler Q and init it*/
		g_schq_root = (struct sch_q *)os_alloc(sizeof(struct sch_q)); //replace os_alloc
		if (g_schq_root)
			g_schq_root->trbdev_cnt = 0;
	}
}

void muxdeinit(void)
{
	/*Free memory for scheduler Q root*/
	if (NULL != g_schq_root) {
		/*Allocate memory for the scheduler Q and init it*/
		os_free((void *)g_schq_root);
		g_schq_root = NULL;
	}
}

/* Exposing following API's to usb trb driver */
#ifdef linux
#define HYDRA_MUX_EXPORT_SYM EXPORT_SYMBOL
HYDRA_MUX_EXPORT_SYM(muxinit);
HYDRA_MUX_EXPORT_SYM(muxdeinit);
#endif
