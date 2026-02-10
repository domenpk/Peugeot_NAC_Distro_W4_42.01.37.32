/*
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
#include <oska/event.h>
#include <oska/thread.h>
#include <oska/list.h>
#include <oska/spinlock.h>
#include <hydra/trbapi.h>
#include "muxscheduler.h"
#include "muxqueue.h"
#include "muxdebug.h"

#ifdef USER_SPACE
void set_curr_dev(IN struct trb_device *trb_dev)
{
	//this_dev = get_devnode_schq(trb_dev);
}
uint32_t get_num_conn_4m_mux(struct trb_device *trbdevice)
{
	struct dev_ctxt *devctxt_node = NULL;
	struct os_list  *devctxt_root = NULL;
	struct sch_q    *schq_root_ptr = NULL;
	uint32_t        ret_val = -1;

	schq_root_ptr = (struct sch_q *)trbdevice->mux_ctxt_root;
	devctxt_root = &schq_root_ptr->devctxt_root;

	if (false == os_list_empty((struct os_list *)devctxt_root)) { //device exists
		devctxt_node = (struct dev_ctxt *)os_list_find(devctxt_root, &match_arg_in_trbdev_node, (void *)trbdevice);
		if (devctxt_node)
			ret_val = get_conn_count(devctxt_node);
	}
	return ret_val;
}
uint32_t get_num_trb_4m_mux(struct trb_device *trbdevice, IN trb_user_id id_handle)
{
	struct dev_ctxt *devctxt_node = NULL;
	struct os_list  *devctxt_root = NULL;
	struct sch_q    *schq_root_ptr = NULL;
	uint32_t        ret_val = -1;

	schq_root_ptr = (struct sch_q *)trbdevice->mux_ctxt_root;
	devctxt_root = &schq_root_ptr->devctxt_root;
	if (false == os_list_empty((struct os_list *)devctxt_root)) { //device exists
		devctxt_node = (struct dev_ctxt *)os_list_find(devctxt_root, &match_arg_in_trbdev_node, (void *)trbdevice);
		if (devctxt_node)
			ret_val = get_conn_trb_count(devctxt_node, *((uint32_t *)id_handle));
	}
	return ret_val;
}

#endif //USER_SPACE
