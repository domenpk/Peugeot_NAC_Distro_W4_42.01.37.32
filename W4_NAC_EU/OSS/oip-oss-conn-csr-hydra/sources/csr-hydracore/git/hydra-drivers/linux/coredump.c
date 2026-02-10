/*
 * Hydra driver -- Linux coredump launcher
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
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
#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/chip_driver.h>
#include <hydra/ccp.h>
#include <oska/mutex.h>
#include <oska/trace.h>
#include <linux/kmod.h>
#include <linux/time.h>

static struct workqueue_struct *coredump_wq;
static struct work_struct coredump_work;
static struct os_list coredump_list;
static struct os_list coredump_done_list;
static os_mutex_t coredump_mutex;
static os_mutex_t coredump_wq_mutex;

struct hydra_coredump {
	struct os_list_node node;
	struct hydra_service_manager *service_manager;
	uint16_t subsys_id;
	uint8_t flags;
};

#if (LINUX_VERSION_CODE < KERNEL_VERSION(2, 6, 32) || defined(USE_OLD_KERNEL_FOR_USERMODEHELPER))
static void hydra_coredump_cleanup(char **argv, char **envp)
{
	if (!argv) {
		os_trace_err("hydra: hydra_coredump_cleanup: argv is null");
		return;
	}
	os_trace_dbg("hydra: hydra_coredump_cleanup: 0x%p\n", argv);
	argv_free(argv);
}

#else
void hydra_coredump_cleanup(struct subprocess_info *sp_info)
{
	if (!sp_info) {
		os_trace_err("hydra: %s, uf_run_unifihelper_cleanup: sp_info is null", __func__);
		return;
	}
	if (!sp_info->argv) {
		os_trace_err("hydra: %s, uf_run_unifihelper_cleanup: argv is null", __func__);
		return;
	}

	os_trace_dbg("hydra: %s, uf_run_unifihelper_cleanup: 0x%p\n", __func__, sp_info->argv);
	argv_free(sp_info->argv);
}
#endif

int hydra_coredump_helper(void)
{
	struct timeval tv;
	struct tm      datetime;

#ifdef ANDROID_BUILD
	char           *prog = "/system/bin/coredump";
	char	       *out_path = "/sdcard/";
#else
	char           *prog = "/usr/sbin/coredump";
	char	       *out_path = "/var/log/";
#endif
	const int      exec_string_buffer_len = 100;
	const int      filename_string_buffer_len = 100;
	char           *filename = "coredump.xcd";
	const int      exec_string_args = 2;
	char           **argv;
	static char    *envp[] = { "HOME=/", "PATH=/sbin:/bin:/usr/sbin:/usr/bin", NULL };
	char           argv_str[exec_string_buffer_len];
	char           filename_str[filename_string_buffer_len];
	int            argc, result, len;

#if ((LINUX_VERSION_CODE < KERNEL_VERSION(3,5,0))||( LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,0)))
	struct subprocess_info *sp_info;
#endif

	do_gettimeofday(&tv);
	time_to_tm(tv.tv_sec, 0, &datetime);

	/* Kernel returns month field in the range of 0 to 11. We need to add 1 to the month field to get the correct month */
	snprintf(filename_str, filename_string_buffer_len, "%s %s_%d_%d_%ld_%d_%d_%d_%s", prog, out_path, datetime.tm_mday, (datetime.tm_mon + 1),
		 (1900 + datetime.tm_year), datetime.tm_hour, datetime.tm_min, datetime.tm_sec, filename);

	os_trace_dbg("hydra: %s, prog location: %s, coredump file to be dumped: %s", __func__, prog, filename_str);

	len = snprintf(argv_str, exec_string_buffer_len, "%s", filename_str);
	if (len >= exec_string_buffer_len) {
		/* snprintf() returns a value of buffer size of greater if it had to truncate the format string. */
		os_trace_err("hydra: %s, exec string buffer insufficient (buffer size=%d, actual string=%d)\n", __func__, exec_string_buffer_len, len);
		return -1;
	}

	/* Kernel library function argv_split() will allocate memory for argv. */
	argc = 0;
	argv = argv_split(GFP_ATOMIC, argv_str, &argc);
	if (!argv) {
		os_trace_err("hydra: %s, failed to allocate argv for userspace coredump helper\n", __func__);
		return -1;
	}

	os_trace_dbg("hydra: %s, argv allocated 0x%p no of arg=%d\n", __func__, argv,argc);

	/* Check the argument count - should be exec_string_args. */
	if (argc != exec_string_args) {
		os_trace_err("hydra: %s, exec string has the wrong number of arguments (has %d, should be %d\n", __func__, argc, exec_string_args);
		argv_free(argv);
		return -1;
	}


#if LINUX_VERSION_CODE < KERNEL_VERSION(3, 5, 0)
	{

		os_trace_dbg("hydra: %s, Linux Kernel Version is less than 3.5.0 and argv[0]: %s", __func__, argv[0]);

		/* Allocate sp_info and initialise pointers to argv and envp. */
		sp_info = call_usermodehelper_setup(argv[0], argv, envp, GFP_KERNEL);

		if (!sp_info) {
			os_trace_err("hydra: %s, call_usermodehelper_setup() failed\n", __func__);
			argv_free(argv);
			return -1;
		}

		/* Set the cleanup function for the memory allocated for argv. This function
		 * is called according to the UMH flag passed to call_usermodehelper_exec().*/

#if (LINUX_VERSION_CODE < KERNEL_VERSION(2, 6, 32) || defined(USE_OLD_KERNEL_FOR_USERMODEHELPER))
		call_usermodehelper_setcleanup(sp_info, hydra_coredump_cleanup);
#else
		call_usermodehelper_setfns(sp_info, NULL, hydra_coredump_cleanup, NULL);
		os_trace_dbg("hydra: %s, Setting up the cleanup funcs, sp_info-> path: %s, sp_info->argv:0x%p", __func__, sp_info->path, sp_info->argv);
#endif

		/*
		 * Put sp_info into work queue for processing by khelper.
		 * UMH_WAIT_PROC: wait for the process to complete
		 */
		os_trace_dbg("hydra: %s, Exec'ing the usermode Coredump app", __func__);

		result = call_usermodehelper_exec(sp_info, UMH_WAIT_PROC);

		if (result != 0) {
			/*
			 * call_usermodehelper_exec() will free sp_info and call any cleanup function
			 * whether it succeeds or fails, so do not free argv.
			 */
			if (result == -ENOENT)
				os_trace_err("hydra: %s, call_usermodehelper() failed with %d, Coredump executable not present in '/system/bin'", __func__, result);
			else
				os_trace_err("hydra: %s, call_usermodehelper() failed with %d\n", __func__, result);
		} else
			os_trace_dbg("hydra: %s, Sucessfully invoked the User mode coredump app", __func__);
	}
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(3, 5, 0)
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0)
	os_trace_dbg("hydra: %s, Linux Kernel Version is 3.5.0 or higher!", __func__);
	os_trace_dbg("hydra: %s, Setting up the cleanup funcs and invoking coredump usermode App!", __func__);

	result = call_usermodehelper_fns(argv[0], argv, envp, UMH_WAIT_PROC, NULL, hydra_coredump_cleanup, NULL);

	if (result != 0) {
		/*
		 * call_usermodehelper_fns() will free sp_info and call any cleanup function
		 * whether it succeeds or fails, so do not free argv.
		 */
		if (result == -ENOENT)
			os_trace_err("hydra: %s, call_usermodehelper() failed with %d, Coredump executable not present in '/system/bin'", __func__, result);
		else
			os_trace_err("hydra: %s, call_usermodehelper() failed with %d\n", __func__, result);
	} else
		os_trace_dbg("hydra: %s, Sucessfully invoked the coredump usermode app", __func__);
#else


	os_trace_dbg("hydra: %s, Linux Kernel Version is >=3.5.0 >3.10", __func__);
	/* Allocate sp_info and initialise pointers to argv and envp. */
	sp_info = call_usermodehelper_setup(argv[0], argv, envp, GFP_KERNEL,NULL,hydra_coredump_cleanup,NULL);

	if (!sp_info) {
		os_trace_err("hydra: %s, call_usermodehelper_setup() failed\n", __func__);
		argv_free(argv);
		return -1;
	}


	/*
	 * Put sp_info into work queue for processing by khelper.
	 * UMH_WAIT_PROC: wait for the process to complete
	 */
	os_trace_dbg("hydra: %s, Exec'ing the usermode Coredump app", __func__);

	result = call_usermodehelper_exec(sp_info, UMH_WAIT_PROC);

	if (result != 0) {
		/*
		 * call_usermodehelper_exec() will free sp_info and call any cleanup function
		 * whether it succeeds or fails, so do not free argv.
		 */
		if (result == -ENOENT)
		os_trace_err("hydra: %s, call_usermodehelper_exec() failed with %d, Coredump executable not present in '/system/bin'", __func__, result);
		else
			os_trace_err("hydra: %s, call_usermodehelper_exec() failed with %d\n", __func__, result);
	}

#endif
#endif

	return result;
}

static void hydra_coredump_recover_subsystem(void)
{
	struct hydra_coredump *coredump;
	struct hydra_service_manager *service_manager;

	while (!os_list_empty(&coredump_done_list)) {
		os_mutex_lock(&coredump_mutex);
		coredump = (struct hydra_coredump *)os_list_head(&coredump_done_list);
		os_list_del(&coredump->node);
		os_mutex_unlock(&coredump_mutex);

		service_manager = coredump->service_manager;
		os_trace_dbg("hydra: %s, coredump = %p, service_manager = %p, subsys_id  = %d",
				__func__, coredump, service_manager, coredump->subsys_id);

		if (coredump->flags & HYDRA_SERVICE_FAILED) {
			os_mutex_lock(&service_manager->mutex);
			if (--service_manager->crashed < 0) {
				service_manager->crashed = 0;
				os_trace_err("hydra: %s -ve crashed count", __func__);
			}

			if (service_manager->crashed == 0 && service_manager->state == HYDRA_SM_PAUSED) {
				service_manager->state = HYDRA_SM_INITIALISED;
				os_trace_dbg("hydra: SM state --> HYDRA_SM_INITIALISED");
			}
			os_mutex_unlock(&service_manager->mutex);

			hydra_send_event_to_service_driver(coredump->service_manager,
						coredump->subsys_id,
						HYDRA_SERVICE_EVENT_SERVICE_RESET);
		} else {
			os_trace_info("hydra: %s, Sending crash clear request, subsys_id = %d",  __func__, coredump->subsys_id);
			hydra_ccp_send_crash_clear_req(coredump->service_manager, coredump->subsys_id);
		}
		os_free(coredump);
	}
}

static void hydra_coredump_work(struct work_struct *work)
{
	int result;
	struct hydra_coredump *coredump = NULL;

	OS_UNUSED_PARAMETER(work);

	os_mutex_lock(&coredump_wq_mutex);

	if (!os_list_empty(&coredump_list)) {
		os_mutex_lock(&coredump_mutex);
		coredump = (struct hydra_coredump *)os_list_head(&coredump_list);
		os_mutex_unlock(&coredump_mutex);
	}  else {
		os_mutex_unlock(&coredump_wq_mutex);
		os_trace_err("hydra: %s, list is empty", __func__);
		return;
	}

	if (coredump) {
		os_trace_err("hydra: Invoking coredumpHelper for subsys_id %d", coredump->subsys_id);
		result = hydra_coredump_helper();
	}

	os_mutex_lock(&coredump_mutex);
	os_list_del(&coredump->node);
	os_mutex_unlock(&coredump_mutex);

	if (!hydra_chip_read_configkey(HYDRA_CRASH_RECOVERY)) {
		os_mutex_lock(&coredump_mutex);
		os_list_add_tail(&coredump_done_list, &coredump->node);
		os_mutex_unlock(&coredump_mutex);

		if (os_list_empty(&coredump_list))
			hydra_coredump_recover_subsystem();
	} else {
		os_free(coredump);
		os_trace_info("hydra: %s, crash recovery is disabled.",  __func__);
	}
	os_mutex_unlock(&coredump_wq_mutex);
}

static bool hydra_coredump_compare(struct os_list_node *node, void *arg)
{
	struct hydra_coredump *coredump = (struct hydra_coredump *)node;
	uint16_t subsys_id = *(uint16_t *)arg;

	return coredump->subsys_id == subsys_id;
}

void hydra_coredump_schedule_work(struct hydra_service_notifier *subsys, uint8_t flags)
{
	struct hydra_coredump *coredump;

	/* Checking if coredump for subsys_id is already running */
	os_mutex_lock(&coredump_mutex);
	coredump = (struct hydra_coredump *)os_list_find(&coredump_list,
						hydra_coredump_compare,
						&subsys->subsys_id);
	if (coredump) {
		os_trace_err("hydra: %s, coredump is already scheduled for subsys_id  = %d",
			__func__, subsys->subsys_id);
		os_mutex_unlock(&coredump_mutex);

		os_mutex_lock(&subsys->service_manager->mutex);
		subsys->service_manager->crashed--;
		os_mutex_unlock(&subsys->service_manager->mutex);
		return;
	}
	os_mutex_unlock(&coredump_mutex);

	/* Allocating a node and adding it at the tail of coredump_list */
	coredump = os_alloc(sizeof(struct hydra_coredump));
	if (coredump == NULL) {
		os_trace_err("hydra: %s alloc fail", __func__);
		goto done;
	}

	coredump->service_manager = subsys->service_manager;
	coredump->subsys_id = subsys->subsys_id;
	coredump->flags = flags;

	os_trace_dbg("hydra: %s, coredump = %p, service_manager = %p, subsys_id  = %d",
		__func__, coredump, coredump->service_manager, coredump->subsys_id);

	os_mutex_lock(&coredump_mutex);
	os_list_add_tail(&coredump_list, &coredump->node);
	os_mutex_unlock(&coredump_mutex);
done:
	os_trace_info("hydra: %s, Scheduling the coredump work", __func__);
	queue_work(coredump_wq, &coredump_work);
}

void hydra_coredump_init_workqueue(void)
{
	os_trace_dbg("hydra: %s, Initializing the coredump workqueue", __func__);

	coredump_wq = create_singlethread_workqueue("coredump_wq");
	INIT_WORK(&coredump_work, hydra_coredump_work);
	os_list_init(&coredump_done_list);
	os_list_init(&coredump_list);
	os_mutex_init(&coredump_mutex);
	os_mutex_init(&coredump_wq_mutex);
}

void hydra_coredump_exit_workqueue(void)
{
	flush_workqueue(coredump_wq);
	destroy_workqueue(coredump_wq);
	os_list_for_each(&coredump_list, (os_list_func_t)os_free, NULL);
	os_list_for_each(&coredump_done_list, (os_list_func_t)os_free, NULL);
	os_mutex_destroy(&coredump_mutex);
	os_mutex_destroy(&coredump_wq_mutex);
}
