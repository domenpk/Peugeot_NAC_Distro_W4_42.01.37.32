/*
 * TrB API -- TrB Mux API definitions.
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
#include <platformcfg.h>
#include <oska/types.h>
#include <oska/alloc.h>
#include <oska/mutex.h>
#include <oska/trace.h>
#include <hydra/trbapi.h>
#include <oska/list.h>
#include <oska/event.h>
#include <oska/thread.h>
#include <oska/spinlock.h>
#include "muxscheduler.h"
#include "muxqueue.h"
#ifndef USER_SPACE
#ifdef OS_TRACE_INCLUDE_TMH
/*This file is included for WPP trace*/
/*This is a generated file. For more info, MSDN WPP*/
#include "trbapi.tmh"
#endif
#endif //USER_SPACE
#if defined(linux) && defined(__KERNEL__)
#include <linux/module.h>
#endif

/*******************************************************************************
 * The share data segment will be replaced with shmem after writin an abstraction
 * layer common to windows and linux
 *******************************************************************************/
/*shared data segment starts.Available across all proc's using the .so .dll .win specific.will replace soon*/
#ifndef linux
#pragma data_seg(".MUXSHARED")
uint32_t unique_dev_handle = 0;    //dummy
#pragma data_seg()
/*shared data segment ends*/
#else
uint32_t            unique_dev_handle = 0;
#endif //#ifndef linux

extern struct sch_q *g_schq_root;
struct sch_q        *obtain_schq_shmem_root(void);
/*
 * device context for this instance of shared object library/dll mapped to a
 * bridge driver instance.
 */
#ifdef USER_SPACE
extern uint32_t get_dev_handle(void);
#endif

extern bool invoke_scheduler(struct dev_ctxt *dev_ctxt);
extern struct dev_ctxt *get_devnode_schq(struct trb_device *dev_to_destroy);
extern HYD_STATUS terminate_sch_thread(struct dev_ctxt *dev_ctxt);
extern void schthread_malloc(struct dev_ctxt *dev_contxt);
void os_free_stub(void *ptr);
static void  cleanup_devctxt(struct dev_ctxt *device_ctxt, bool is_dev_in_schqq);

HYD_STATUS trb_open(OUT trb_user_id id_conn_handle, IN struct trb_device *trb_device)
{
	HYD_STATUS       status = TRB_STATUS_GEN_FAILURE;
	struct conn_node *dev_conn = NULL;
	size_t           *connhdl = NULL;
	os_int_status_t  intr_status = 0;

#ifndef USER_SPACE
	os_trace_dbg("Entry trb_open \n");
#endif     //USER_SPACE
	if (id_conn_handle && trb_device) {
		connhdl = id_conn_handle;
		{
			dev_conn = (struct conn_node *)os_alloc(sizeof(struct conn_node));
			if (dev_conn) {
				dev_conn->connq_handle = (size_t)dev_conn;
				dev_conn->conn_state = SCH_NODE_STATE_GOOD;
				//dev_conn->dev_context is filled during call to add_new_conn_to_trbdev
				*connhdl = dev_conn->connq_handle;
				//memset((void *)dev_conn,0,sizeof(struct conn_node));
				if (TRB_STATUS_SUCCESS == add_new_conn_to_trbdev(dev_conn, trb_device)) {
					status = TRB_STATUS_SUCCESS;
					os_spinlock_lock_intsave(dev_conn->dev_context->thread_state_lock, &intr_status);
					if (SCH_THREAD_NOT_CREATED == dev_conn->dev_context->thread_state) {
						os_spinlock_unlock_intrestore(dev_conn->dev_context->thread_state_lock, &intr_status);
						if (false == invoke_scheduler(dev_conn->dev_context))
							status = TRB_STATUS_GEN_FAILURE;
					} else
						os_spinlock_unlock_intrestore(dev_conn->dev_context->thread_state_lock, &intr_status);
				}
			}
		}
	}
#ifndef USER_SPACE
	os_trace_dbg("Exit trb_open \n");
#endif
	return status;
}



HYD_STATUS trb_close(IN trb_user_id id_handle)
{
	HYD_STATUS       status = TRB_STATUS_GEN_FAILURE;
	struct conn_node *dev_conn = NULL;
	struct dev_ctxt  *this_device_ctxt = NULL; //=this_dev;

	if (id_handle) {
		dev_conn = (struct conn_node *)*id_handle;
		if (dev_conn) {
#ifdef USER_SPACE
			printf("trb_close request for conn 0x%x \n", dev_conn->connq_handle);
#else
			//KdPrint(("trb_close request for connection %x \n",dev_conn->connq_handle));
#endif
			this_device_ctxt = dev_conn->dev_context;
			status = close_connection(*id_handle, this_device_ctxt);
		}
	}
	return status;
}



HYD_STATUS trb_write_request(IN trb_user_id id_handle, IN PTRB_FRAME_RW ps_trb_write, trb_write_status_cb fp)
{
	struct dev_ctxt  *this_device_ctxt = NULL; //=this_dev;
	struct conn_node *dev_conn = NULL;
	struct trb_node  *trbnode = NULL;
	HYD_STATUS       status = TRB_STATUS_INSUFFICENT_RESOURCE;

	if ((NULL != id_handle) && (NULL != ps_trb_write) && (NULL != fp)) {
		dev_conn = (struct conn_node *)*id_handle;
		if (dev_conn) {
			this_device_ctxt = dev_conn->dev_context;
			trbnode = (struct trb_node *)os_alloc(sizeof(struct trb_node));
			if (trbnode) {
				//memset((void *)trbnode,0,sizeof(struct trb_node));
				trbnode->trb_packet = ps_trb_write;
				trbnode->trb_write_status_notify = fp;
				trbnode->trb_state = SCH_NODE_STATE_GOOD;
				trbnode->brdgdrv_ctxt = this_device_ctxt->trb_dev_ref->brdgdrv_ctxt; //doin this as user i/f needs the device context.this makes it clumsy as two things are pointing to trbdevice structure.
				if (TRB_STATUS_SUCCESS == add_new_trb_to_conn(*((size_t *)id_handle), this_device_ctxt, (void *)trbnode))
					status = TRB_STATUS_SUCCESS;
			}
		}
	}
	return status;
}



HYD_STATUS trb_read_request(IN trb_user_id id_handle, IN_OUT PTRB_FRAME_RW ps_trb_read, trb_read_status_cb fp)
{
	return TRB_STATUS_SUCCESS;
}


HYD_STATUS trb_cancel_request(IN trb_user_id id_handle, bool is_read, IN PTRB_FRAME_RW ps_trb_write)
{
	struct conn_node *dev_conn = NULL;
	struct dev_ctxt  *this_device_ctxt = NULL;
	struct trb_node  *trb_to_del = NULL;

	dev_conn = (struct conn_node *)*id_handle;
	this_device_ctxt = dev_conn->dev_context;
	trb_to_del = remove_trb_from_conn(*id_handle, this_device_ctxt, (void *)ps_trb_write);
	os_free(trb_to_del);
	return TRB_STATUS_SUCCESS;
}


HYD_STATUS trb_device_create(IN struct trb_device *trb_dev)
{
	struct dev_ctxt *mydevcontext = NULL;
	struct sch_q    *schq_root_ptr = NULL;
	bool            is_dev_added = false;
	HYD_STATUS      status = TRB_STATUS_GEN_FAILURE;

#ifndef USER_SPACE
	os_trace_dbg("Entry trb_device_create \n");
#endif     //USER_SPACE
	if (NULL != trb_dev) {
		mydevcontext = (struct dev_ctxt *)os_alloc(sizeof(struct dev_ctxt));
		if (mydevcontext) {
			mydevcontext->dev_newconn = ((os_event_t *)os_alloc(sizeof(os_event_t)));
			if (mydevcontext->dev_newconn) {
				os_event_init(mydevcontext->dev_newconn);
				mydevcontext->dev_disconnect = ((os_event_t *)os_alloc(sizeof(os_event_t)));
				if (mydevcontext->dev_disconnect) {
					os_event_init(mydevcontext->dev_disconnect);
					mydevcontext->trb_dev_ref = trb_dev;
					mydevcontext->trb_dev_ref->mux_dev_index = alloc_unique_dev_handle();
					if (mydevcontext->trb_dev_ref->mux_dev_index) {
						schq_root_ptr = obtain_schq_shmem_root(); //obtain the schq root pointer in shmem.created during Init
						if (schq_root_ptr) {
							mydevcontext->trb_dev_ref->mux_ctxt_root = schq_root_ptr;
							if (TRB_STATUS_SUCCESS == add_new_trbdevice_schq(mydevcontext)) {
								is_dev_added = true;
								/*Create Sync Object used by primary trb thread and scheduler thread*/
								mydevcontext->connq_mutex = (os_mutex_t *)os_alloc(sizeof(os_mutex_t)); //free in trb_device_destroy
								if (mydevcontext->connq_mutex) {
									os_mutex_init(mydevcontext->connq_mutex);
									schthread_malloc(mydevcontext);
									if (mydevcontext->sch_thread && (SCH_THREAD_NOT_CREATED == mydevcontext->thread_state)) {
										status = TRB_STATUS_SUCCESS;
#ifndef USER_SPACE
										os_trace_dbg("trb_device_create  thread malloc PASS \n");
#endif                                                                          //USER_SPACE
									} else {
#ifndef USER_SPACE
										os_trace_err("trb_device_create  sch_thread malloc failed \n");
#endif                                                                          //USER_SPACE
									}
								} else {
#ifndef USER_SPACE
									os_trace_err("trb_device_create  connq_mutex malloc failed \n");
#endif                                                                  //USER_SPACE
								}
							} else {
#ifndef USER_SPACE
								os_trace_err("trb_device_create  add_new_trbdevice_schq failed \n");
#endif                                                          //USER_SPACE
							}
						} else {
#ifndef USER_SPACE
							os_trace_err("trb_device_create  obtain_schq_shmem_root failed \n");
#endif                                                  //USER_SPACE
						}
					} else {
#ifndef USER_SPACE
						os_trace_err("trb_device_create  mux_dev_index alloc failed \n");
#endif                                          //USER_SPACE
					}
				} else {
#ifndef USER_SPACE
					os_trace_err("trb_device_create dev_disconnect event alloc failed \n");
#endif                                  //USER_SPACE
				}
			} else {
#ifndef USER_SPACE
				os_trace_err("trb_device_create dev_newconn event alloc failed \n");
#endif                          //USER_SPACE
			}
		} else {
#ifndef USER_SPACE
			os_trace_err("trb_device_create device ctxt  alloc failed \n");
#endif                  //USER_SPACE
		}
	}

	if (TRB_STATUS_SUCCESS != status)
		cleanup_devctxt(mydevcontext, is_dev_added);

#ifndef USER_SPACE
	os_trace_dbg("Exit trb_device_create \n");
#endif     //USER_SPACE
	return status;
}

static void  cleanup_devctxt(struct dev_ctxt *device_ctxt, bool is_dev_in_schqq)
{
	if (device_ctxt) {
		if (is_dev_in_schqq)
			remove_trbdev_from_schq(device_ctxt, TRB_STATUS_GEN_FAILURE);
		if (device_ctxt->dev_disconnect)
			os_free((void *)device_ctxt->dev_disconnect);
		if (device_ctxt->dev_newconn)
			os_free((void *)device_ctxt->dev_newconn);
		if (device_ctxt->connq_mutex)
			os_free((void *)device_ctxt->connq_mutex);
		os_free((void *)device_ctxt);
	}
}

void trb_device_destroy(IN struct trb_device *dev_to_destroy)
{
	struct dev_ctxt *dev_node_2_remove = NULL;
	struct sch_q    *schq_root = NULL;

	if (NULL != dev_to_destroy) {
		dev_node_2_remove = get_devnode_schq(dev_to_destroy);
		if (dev_node_2_remove) {
			schq_root = (struct sch_q *)dev_node_2_remove->trb_dev_ref->mux_ctxt_root;
			if (TRB_STATUS_SUCCESS == terminate_sch_thread(dev_node_2_remove)) { //This will Signal the device disconnect event.The thread will exit.
				if (dev_node_2_remove->trb_dev_ref == dev_to_destroy) {
					remove_trbdev_from_schq(dev_node_2_remove, TRB_STATUS_DEVICE_DISCONNECT);
					--schq_root->trbdev_cnt;
				}
				os_mutex_destroy(dev_node_2_remove->connq_mutex);
				os_free((void *)dev_node_2_remove->connq_mutex);
				os_free((void *)dev_node_2_remove->dev_disconnect);
				os_free((void *)dev_node_2_remove->dev_newconn);
				os_free((void *)dev_node_2_remove);
			}
		}
	}
}


size_t trb_hif_query_devices(void)
{
	return (size_t)0;
}


struct trb_device *trb_hif_get_device_info(size_t mux_dev_index)
{
	return (struct trb_device *)NULL;
}


uint32_t alloc_unique_dev_handle(void)
{
#ifndef USER_SPACE
	return ++unique_dev_handle;
#else
	return get_dev_handle();
#endif
}

void os_free_stub(void *ptr)
{
	os_free(ptr);
}

struct sch_q *obtain_schq_shmem_root(void)
{
	return g_schq_root;
}

/* Exposing following API's to usb trb driver */
#ifdef linux
#define HYDRA_MUX_EXPORT_SYM EXPORT_SYMBOL
HYDRA_MUX_EXPORT_SYM(trb_open);
HYDRA_MUX_EXPORT_SYM(trb_close);
HYDRA_MUX_EXPORT_SYM(trb_device_create);
HYDRA_MUX_EXPORT_SYM(trb_device_destroy);
HYDRA_MUX_EXPORT_SYM(trb_write_request);
HYDRA_MUX_EXPORT_SYM(trb_read_request);
HYDRA_MUX_EXPORT_SYM(trb_cancel_request);
HYDRA_MUX_EXPORT_SYM(trb_hif_query_devices);
HYDRA_MUX_EXPORT_SYM(trb_hif_get_device_info);
#endif
