/******************************************************************************
 *
 *  Filename    :    trbscheduler.c
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *  Description :    This file contains the Mux scheduler Thread.This thread
 *                   goes to sleep when there is no scheduling activity to be done.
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
#ifdef USER_SPACE
#ifndef linux
#include <windows.h>
#include <tchar.h>
#include <strsafe.h>
#endif //linux
#endif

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

extern void schedule_device(void *);

bool invoke_scheduler(struct dev_ctxt *dev_contxt)
{
	int             status = 0;
	os_int_status_t intr_status = 0;

	bool            result = false;

	// Create the thread to begin execution on its own.
	if (dev_contxt->sch_thread) {
		status = os_thread_create(dev_contxt->sch_thread, SCHED_THREAD_NAME, schedule_device, (void *)dev_contxt);
		if (!status) {
			//thread  creation successful
			os_spinlock_lock_intsave(dev_contxt->thread_state_lock, &intr_status);
			dev_contxt->thread_state = SCH_THREAD_CREATED;
			os_spinlock_unlock_intrestore(dev_contxt->thread_state_lock, &intr_status);

			result = true;
		} else
			//thread  creation failed
			result = false;
	}
	return result;
}

void schthread_malloc(struct dev_ctxt *dev_contxt)
{
	os_int_status_t intr_status = 0;

	dev_contxt->thread_state_lock = (os_spinlock_t *)os_alloc(sizeof(os_spinlock_t));
	if (dev_contxt->thread_state_lock) {
		os_spinlock_init(dev_contxt->thread_state_lock);
		dev_contxt->sch_thread = (os_thread_t *)os_alloc(sizeof(os_thread_t));
		if (dev_contxt->sch_thread) {
			os_spinlock_lock_intsave(dev_contxt->thread_state_lock, &intr_status);
			dev_contxt->thread_state = SCH_THREAD_NOT_CREATED;
			os_spinlock_unlock_intrestore(dev_contxt->thread_state_lock, &intr_status);
		}
	}
}

HYD_STATUS terminate_sch_thread(struct dev_ctxt *dev_contxt)
{
	HYD_STATUS status = TRB_STATUS_GEN_FAILURE;

	if (dev_contxt)
		if (dev_contxt->sch_thread) {
			if ((SCH_THREAD_RUNNING == dev_contxt->thread_state) || (SCH_THREAD_SUSPEND_TRB_EVENT == dev_contxt->thread_state)) {
				os_event_raise(dev_contxt->dev_newconn, DONT_WAIT_FOR_NEW_CONN);
				os_thread_stop(dev_contxt->sch_thread, dev_contxt->dev_disconnect); //Make sure thread is stopped
			}
			os_free((void *)dev_contxt->sch_thread);                                    //free space allocated for os_thread_t
			dev_contxt->sch_thread = NULL;
			os_spinlock_destroy(dev_contxt->thread_state_lock);                         //destroy spinlock
			os_free((void *)dev_contxt->thread_state_lock);                             //free space allocated for spinlock
			dev_contxt->thread_state_lock = NULL;
			status = TRB_STATUS_SUCCESS;
		}
	return status;
}
