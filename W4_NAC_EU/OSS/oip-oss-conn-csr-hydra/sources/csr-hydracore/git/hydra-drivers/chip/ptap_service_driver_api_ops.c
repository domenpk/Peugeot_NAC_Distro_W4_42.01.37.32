/*
 * Hydra driver -- packet taps (service drivers api ops).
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
#include <hydra/queue_pair.h>
#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/ptap.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap_service_driver_api_ops.tmh"
#endif

enum service_driver_api_rpc {
	SERVICE_DRIVER_RSP_EVT = 0,
	SERVICE_DRIVER_REGISTER_REQ,
	SERVICE_DRIVER_REGISTER_RSP,
	SERVICE_DRIVER_UNREGISTER_REQ,
	SERVICE_DRIVER_UNREGISTER_RSP,
	SERVICE_DRIVER_UNREGISTERED_REQ,
	SERVICE_DRIVER_UNREGISTERED_RSP,
	SERVICE_DRIVER_CREATE_Q_PAIR_REQ,
	SERVICE_DRIVER_CREATE_Q_PAIR_RSP,
	SERVICE_DRIVER_DESTROY_Q_PAIR_REQ,
	SERVICE_DRIVER_ENQUEUE_REQ,
	SERVICE_DRIVER_MBUF_COMPLETED,
	SERVICE_DRIVER_SERVICE_ENABLE_REQ,
	SERVICE_DRIVER_SERVICE_ENABLE_RSP,
	SERVICE_DRIVER_SERVICE_DISABLE_REQ,
	SERVICE_DRIVER_SERVICE_DISABLE_RSP,
	SERVICE_DRIVER_ENTRY,
	SERVICE_DRIVER_EXIT,
	SERVICE_DRIVER_SUSPEND,
	SERVICE_DRIVER_RESUME,
	SERVICE_DRIVER_SERVICE_ENABLE_NOMAP_REQ,
};

struct kernel_user_service_driver_api {
	struct hydra_service_driver driver;
	struct hydra_ptap           *ptap;
	os_mutex_t                  mutex;
	struct os_list              q_pairs;
};

struct hydra_driver {
	struct os_list_node         node;
	struct hydra_service_driver *service_driver;
};

struct hydra_service_id {
	struct os_list_node         node;
	struct hydra_service        *service;
	struct hydra_service_driver *driver;
};

struct mbuf_private {
	uint16_t                              mbuf_id;
	uint8_t                               direction;
	struct kernel_user_service_driver_api *us_da;
	bool                                  force_complete;
};


#define node_to_service_driver(node) (((struct hydra_driver *)(node))->service_driver)

static struct os_list drivers;
static struct os_list services_added_from_proxy;
static os_mutex_t     drivers_mutex;

/**
 * Initialize the service driver API user space module.
 */
void ptap_service_driver_api_module_init(void)
{
	os_list_init(&drivers);
	os_list_init(&services_added_from_proxy);
	os_mutex_init(&drivers_mutex);
}

/**
 * Clean-up the service driver API user space module.
 */
void ptap_service_driver_api_module_cleanup(void)
{
	os_mutex_destroy(&drivers_mutex);
}

static bool try_entry(struct hydra_service_driver *driver, struct hydra_service_id *service_id)
{
	struct hydra_service *service = service_id->service;

	if (service_id->driver == NULL && service->available && driver->class == service->class) {
		service_id->driver = driver;
		driver->entry(service);
		return true;
	}
	return false;
}

static bool try_exit(struct hydra_service_driver *driver, struct hydra_service_id *service_id)
{
	struct hydra_service *service = service_id->service;

	if (service_id->driver && service_id->driver == driver) {
		driver->exit(service);
		service_id->driver = NULL;
		return true;
	}
	return false;
}

static bool try_exit_begin(struct hydra_service_driver *driver, struct hydra_service_id *service_id)
{
	struct hydra_service *service = service_id->service;

	if (service_id->driver && service_id->driver == driver) {
		driver->exit(service);
		/* service_id->driver = NULL; */
		return true;
	}
	return false;
}

static bool try_exit_end(struct hydra_service_driver *driver, struct hydra_service_id *service_id)
{
	struct hydra_service *service = service_id->service;
	struct hydra_q_pair  *q_pair;

	if (service_id->driver && service_id->driver == driver) {
		/*
		 * Make sure every queue pair is destroyed and the service is
		 * disabled in case the user space service driver died before
		 * it destroyed its queue pairs or disabled the service.
		 */
		for (;; ) {
			os_mutex_lock(&service->mutex);
			if (!os_list_empty(&service->q_pairs)) {
				q_pair = (struct hydra_q_pair *)os_list_head(&service->q_pairs);
				hydra_q_pair_ref(q_pair);
			} else
				q_pair = NULL;
			os_mutex_unlock(&service->mutex);

			if (q_pair == NULL)
				break;
			hydra_service_destroy_q_pair(service, q_pair);
			hydra_q_pair_unref(q_pair);
		}
		hydra_service_disable(service);
		service_id->driver = NULL;
		return true;
	}
	return false;
}

static void forward_service_driver_entry(struct kernel_user_service_driver_api *us_da,
					 struct hydra_service                  *service)
{
	struct hydra_mbuf *mbuf;
	struct hydra_ptap *ptap = us_da->ptap;
	uint8_t           *data;
	int               len = 3;

	os_trace_dbg("%s", __func__);

	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL) {
		os_trace_dbg("%s hydra_mbuf_alloc failed", __func__);
		return;
	}

	mbuf->complete = hydra_mbuf_free;
	data = mbuf->data;

	*data++ = SERVICE_DRIVER_ENTRY;

	*data++ = service->sid & 0xff;
	*data++ = (service->sid >> 8) & 0xff;

	ptap->send(ptap, mbuf);
}

void proxy_service_driver_entry(struct hydra_service *service)
{
	struct hydra_service_id               *service_id_glob = service->driver_data;
	struct hydra_service_driver           *driver = service_id_glob->driver;
	struct kernel_user_service_driver_api *us_da = (struct kernel_user_service_driver_api *)driver;

	os_trace_dbg("%s", __func__);

	forward_service_driver_entry(us_da, service);
}

static void forward_service_driver_exit(struct kernel_user_service_driver_api *us_da,
					struct hydra_service                  *service)
{
	struct hydra_mbuf *mbuf;
	struct hydra_ptap *ptap = us_da->ptap;
	uint8_t           *data;
	int               len = 3;

	os_trace_dbg("%s", __func__);

	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL) {
		os_trace_dbg("%s hydra_mbuf_alloc failed", __func__);
		return;
	}

	mbuf->complete = hydra_mbuf_free;
	data = mbuf->data;

	*data++ = SERVICE_DRIVER_EXIT;

	*data++ = service->sid & 0xff;
	*data++ = (service->sid >> 8) & 0xff;

	ptap->send(ptap, mbuf);
}

void proxy_service_driver_exit(struct hydra_service *service)
{
	struct hydra_service_id               *service_id_glob = service->driver_data;
	struct hydra_service_driver           *driver = service_id_glob->driver;
	struct kernel_user_service_driver_api *us_da = (struct kernel_user_service_driver_api *)driver;

	os_trace_dbg("%s", __func__);

	forward_service_driver_exit(us_da, service);
}

static void send_rpc_response(struct hydra_ptap           *ptap,
			      uint8_t                     *data,
			      enum service_driver_api_rpc rpc_id,
			      uint8_t                     value)
{
	struct hydra_mbuf *mbuf;
	size_t            len = 5;

	os_trace_dbg("%s", __func__);

	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL) {
		os_trace_err("ptap: no memory for response");
		return;
	}
	mbuf->complete = hydra_mbuf_free;

	mbuf->data[0] = SERVICE_DRIVER_RSP_EVT;
	mbuf->data[1] = rpc_id;
	mbuf->data[2] = data[0];
	mbuf->data[3] = data[1];
	mbuf->data[4] = value;
	ptap->send(ptap, mbuf);
}

static void service_driver_api_register_proxy_callbacks(struct hydra_service_driver *driver)
{
	driver->entry = proxy_service_driver_entry;
	driver->exit = proxy_service_driver_exit;
}

bool ptap_entry_user_space_service_driver(struct hydra_service_id *service_id)
{
	struct os_list_node *node;
	bool                found = false;

	os_trace_dbg("%s", __func__);

	for (node = os_list_head(&drivers); node != os_list_end(&drivers); node = node->next) {
		struct hydra_service_driver *driver = node_to_service_driver(node);
		if (try_entry(driver, service_id)) {
			found = true;
			break;
		}
	}

	return found;
}

bool ptap_exit_user_space_service_driver(struct hydra_service_id *service_id)
{
	struct os_list_node *node;
	bool                found = false;

	os_trace_dbg("%s", __func__);

	for (node = os_list_head(&drivers); node != os_list_end(&drivers); node = node->next) {
		struct hydra_service_driver *driver = node_to_service_driver(node);
		if (try_exit(driver, service_id)) {
			found = true;
			break;
		}
	}

	return found;
}

void ptap_service_driver_entered(struct hydra_service *service)
{
	struct hydra_service_id *service_id;

	os_trace_dbg("%s", __func__);

	service_id = os_alloc(sizeof(*service_id));
	if (service_id == NULL) {
		os_trace_err("ptap: no memory for hydra_service_id");
		return;
	}

	service_id->service = service;
	service->driver_data = service_id;

	os_mutex_lock(&drivers_mutex);

	os_list_add_tail(&services_added_from_proxy, &service_id->node);
	ptap_entry_user_space_service_driver(service_id);

	os_mutex_unlock(&drivers_mutex);
}

void ptap_service_driver_exited(struct hydra_service *service)
{
	struct hydra_service_id *service_id = service->driver_data;

	os_trace_dbg("%s", __func__);

	os_mutex_lock(&drivers_mutex);

	ptap_exit_user_space_service_driver(service_id);
	os_list_del(&service_id->node);

	os_mutex_unlock(&drivers_mutex);

	os_free(service_id);
	service->driver_data = NULL;
}

static int ptap_service_driver_register(struct hydra_service_driver *driver)
{
	struct hydra_driver *drv;
	struct os_list_node *node;

	os_trace_dbg("%s", __func__);

	drv = os_alloc(sizeof(*drv));
	if (drv == NULL)
		return -ENOMEM;
	drv->service_driver = driver;
	driver->priv = drv;

	os_mutex_lock(&drivers_mutex);
	os_list_add_tail(&drivers, &drv->node);

	for (node = os_list_head(&services_added_from_proxy);
	     node != os_list_end(&services_added_from_proxy);
	     node = node->next) {
		struct hydra_service_id *service_id = (struct hydra_service_id *)node;
		if (try_entry(driver, service_id))
			break;
	}
	os_mutex_unlock(&drivers_mutex);

	return 0;
}

static void ptap_service_driver_unregister(struct hydra_service_driver *driver)
{
	struct os_list_node *node;

	os_trace_dbg("%s", __func__);

	os_mutex_lock(&drivers_mutex);

	for (node = os_list_head(&services_added_from_proxy);
	     node != os_list_end(&services_added_from_proxy);
	     node = node->next) {
		struct hydra_service_id *service_id = (struct hydra_service_id *)node;
		try_exit_begin(driver, service_id);
	}

	os_mutex_unlock(&drivers_mutex);
}

static void ptap_service_driver_unregistered(struct hydra_service_driver *driver)
{
	struct hydra_driver *drv = driver->priv;
	struct os_list_node *node;

	os_trace_dbg("%s", __func__);

	os_mutex_lock(&drivers_mutex);

	for (node = os_list_head(&services_added_from_proxy);
	     node != os_list_end(&services_added_from_proxy);
	     node = node->next) {
		struct hydra_service_id *service_id = (struct hydra_service_id *)node;
		try_exit_end(driver, service_id);
	}

	if (drv != NULL) {
		os_list_del(&drv->node);
		os_free(drv);
	}

	os_mutex_unlock(&drivers_mutex);
}

static void handle_service_driver_register(struct hydra_ptap *ptap, uint8_t *data)
{
	struct hydra_service_driver           *driver;
	struct kernel_user_service_driver_api *us_da;
	uint8_t                               ret;

	os_trace_dbg("%s", __func__);

	us_da = os_alloc(sizeof(*us_da));
	if (us_da == NULL) {
		os_trace_err("ptap: no memory for us_da");
		return;
	}

	ptap->us_da = us_da;
	us_da->ptap = ptap;

	os_list_init(&us_da->q_pairs);
	os_mutex_init(&us_da->mutex);

	driver = &(us_da->driver);

	/* fill in driver_struct */
	driver->class = (data[3] << 8) | data[2];
	service_driver_api_register_proxy_callbacks(driver);

	ret = (uint8_t)ptap_service_driver_register(driver);

	send_rpc_response(ptap, data, SERVICE_DRIVER_REGISTER_RSP, ret);
}

static void handle_service_driver_unregister(struct hydra_ptap *ptap, uint8_t *data)
{
	struct kernel_user_service_driver_api *us_da = ptap->us_da;

	os_trace_dbg("%s", __func__);

	ptap_service_driver_unregister(&us_da->driver);

	/* response will terminate user space read thread */
	send_rpc_response(ptap, data, SERVICE_DRIVER_UNREGISTER_RSP, 0);
}

static void handle_service_driver_unregistered(struct hydra_ptap *ptap)
{
	struct kernel_user_service_driver_api *us_da = ptap->us_da;
	struct hydra_mbuf                     *mbuf;
	uint8_t                               *data;

	os_trace_dbg("%s", __func__);

	mbuf = hydra_mbuf_alloc(1);
	if (mbuf == NULL) {
		os_trace_dbg("%s hydra_mbuf_alloc failed", __func__);
		return;
	}

	mbuf->complete = hydra_mbuf_free;
	data = mbuf->data;

	*data++ = SERVICE_DRIVER_UNREGISTERED_RSP;

	ptap->send(ptap, mbuf);

	/* now clean up the state */

	/* disable all the services left enabled from user space */
	ptap_service_driver_unregistered(&us_da->driver);

	os_mutex_destroy(&us_da->mutex);
	os_free(us_da);

	ptap->us_da = NULL;
}

void hydra_force_unregister_service_driver_from_ptap(struct hydra_ptap *ptap)
{
	/* Application might have exited without unregistering cleanly. */
	if (ptap->us_da != NULL)
		handle_service_driver_unregistered(ptap);
}

static void handle_service_driver_create_q_pair(struct hydra_ptap *ptap,
						uint8_t *data, size_t len)
{
	uint16_t             conid, sid;
	struct hydra_service *service = NULL;
	struct hydra_q_pair  *q_pair;
	int                  ret = 0;

	os_trace_dbg("%s", __func__);

	sid = (data[3] << 8) | data[2];
	conid = (data[5] << 8) | data[4];

	os_trace_dbg("conid=0x%x sid=%d len=0x%" PR_SIZET "x", conid, sid, len);

	service = hydra_service_get_by_sid(sid);
	if (service) {
		ret = hydra_service_create_q_pair(service, conid, &q_pair);
		hydra_service_unref(service);
	}

	send_rpc_response(ptap, data, SERVICE_DRIVER_CREATE_Q_PAIR_RSP, ret < 0 ? 0x01 : 0x00);
}

static void handle_service_driver_destroy_q_pair(struct hydra_ptap *ptap,
						 uint8_t *data, size_t len)
{
	struct hydra_service *service = NULL;
	struct hydra_q_pair  *q_pair = NULL;
	uint16_t             sid, conid;
	OS_UNUSED_PARAMETER(ptap);

	os_trace_dbg("%s", __func__);

	sid = (data[1] << 8) | data[0];
	conid = (data[3] << 8) | data[2];

	os_trace_dbg("conid=0x%x sid=%d len=0x%" PR_SIZET "x", conid, sid, len);

	service = hydra_service_get_by_sid(sid);
	if (service) {
		os_mutex_lock(&service->mutex);
		q_pair = hydra_q_pair_find_by_conid(&service->q_pairs, conid);
		os_mutex_unlock(&service->mutex);

		if (q_pair)
			hydra_service_destroy_q_pair(service, q_pair);
		hydra_service_unref(service);
	}
}

static void dummy_mbuf_complete(struct hydra_mbuf *mbuf)
{
	struct hydra_mbuf                     *new_mbuf;
	struct mbuf_private                   *mbuf_private = (struct mbuf_private *)mbuf->priv;
	struct kernel_user_service_driver_api *us_da = mbuf_private->us_da;
	struct hydra_ptap                     *ptap = us_da->ptap;
	uint16_t                              mbuf_id = mbuf_private->mbuf_id;
	uint8_t                               direction = mbuf_private->direction;
	int                                   info_len = 5;
	uint8_t                               *mbuf_data = mbuf->data;
	size_t                                mbuf_len = 0;
	uint8_t                               *data;

	if (mbuf_private->direction == HYDRA_Q_TO_HOST)

		/* a copy will be needed so allaw for more space */
		mbuf_len = mbuf->length;

	new_mbuf = hydra_mbuf_alloc(info_len + mbuf_len);
	if (new_mbuf == NULL) {
		os_trace_dbg("%s hydra_mbuf_alloc failed", __func__);
		return;
	}

	new_mbuf->complete = hydra_mbuf_free;
	data = new_mbuf->data;

	*data++ = SERVICE_DRIVER_MBUF_COMPLETED;

	*data++ = direction & 0xff;

	*data++ = mbuf_id & 0xff;
	*data++ = (mbuf_id >> 8) & 0xff;
	*data++ = mbuf->status;

	if (mbuf_private->direction == HYDRA_Q_TO_HOST)
		/* a copy is needed */
		memcpy(data, mbuf_data, mbuf_len);

	ptap->send(ptap, new_mbuf);

	os_free(mbuf_private);
	hydra_mbuf_free(mbuf);
}

static void handle_service_driver_enqueue(struct hydra_ptap *ptap, uint8_t *data, size_t len)
{
	struct hydra_mbuf    *mbuf;
	struct mbuf_private  *mbuf_private;
	struct hydra_service *service = NULL;
	struct hydra_q_pair  *q_pair = NULL;
	uint16_t             mbuf_id, sid, conid;
	uint8_t              direction;
	int                  info_len = 7;

	sid = (data[1] << 8) | data[0];
	direction = data[2];
	mbuf_id = (data[4] << 8) | data[3];
	conid = (data[6] << 8) | data[5];

	service = hydra_service_get_by_sid(sid);

	if (service) {
		os_mutex_lock(&service->mutex);

		q_pair = hydra_q_pair_find_by_conid(&service->q_pairs, conid);
		if (q_pair) {
			mbuf = hydra_mbuf_alloc(len - info_len);
			if (mbuf) {
				memcpy(mbuf->data, &data[info_len], len - info_len);
				mbuf->complete = dummy_mbuf_complete;

				mbuf_private = os_alloc(sizeof(*mbuf_private));
				if (mbuf_private) {
					mbuf->priv = mbuf_private;
					mbuf_private->mbuf_id = mbuf_id;
					mbuf_private->direction = direction;
					mbuf_private->us_da = ptap->us_da;

					hydra_service_enqueue(service, q_pair, direction, mbuf);
				} else
					os_free(mbuf);
			}
		}

		os_mutex_unlock(&service->mutex);
		hydra_service_unref(service);
	}
}

static void handle_service_driver_enable(struct hydra_ptap *ptap, uint8_t *data, uint8_t type)
{
	struct hydra_service *service = NULL;
	uint16_t             sid;
	int                  ret = -1;

	os_trace_dbg("%s", __func__);

	sid = (data[3] << 8) | data[2];

	service = hydra_service_get_by_sid(sid);
	if (service) {
		if (type == SERVICE_DRIVER_SERVICE_ENABLE_REQ)
			ret = hydra_service_enable(service);
		else
			ret = hydra_service_enable_nomap(service);
		hydra_service_unref(service);
	}

	send_rpc_response(ptap, data, SERVICE_DRIVER_SERVICE_ENABLE_RSP, ret < 0 ? 0x01 : 0x00);
}

static void handle_service_driver_disable(struct hydra_ptap *ptap, uint8_t *data)
{
	struct hydra_service *service = NULL;
	uint16_t             sid;
	int                  ret = -1;

	os_trace_dbg("%s", __func__);

	sid = (data[3] << 8) | data[2];

	service = hydra_service_get_by_sid(sid);
	if (service) {
		ret = hydra_service_disable(service);
		hydra_service_unref(service);
	}

	send_rpc_response(ptap, data, SERVICE_DRIVER_SERVICE_DISABLE_RSP, ret < 0 ? 0x01 : 0x00);
}

void hydra_ptap_service_driver_api_rpc(struct hydra_ptap *ptap,
				       uint8_t rpc_id,
				       uint8_t *buf, size_t len)
{
	switch (rpc_id) {
	case SERVICE_DRIVER_REGISTER_REQ:
		handle_service_driver_register(ptap, buf);
		break;
	case SERVICE_DRIVER_UNREGISTER_REQ:
		handle_service_driver_unregister(ptap, buf);
		break;
	case SERVICE_DRIVER_UNREGISTERED_REQ:
		handle_service_driver_unregistered(ptap);
		break;
	case SERVICE_DRIVER_CREATE_Q_PAIR_REQ:
		handle_service_driver_create_q_pair(ptap, buf, len);
		break;
	case SERVICE_DRIVER_DESTROY_Q_PAIR_REQ:
		handle_service_driver_destroy_q_pair(ptap, buf, len);
		break;
	case SERVICE_DRIVER_ENQUEUE_REQ:
		handle_service_driver_enqueue(ptap, buf, len);
		break;
	case SERVICE_DRIVER_SERVICE_ENABLE_REQ:
	case SERVICE_DRIVER_SERVICE_ENABLE_NOMAP_REQ:
		handle_service_driver_enable(ptap, buf, rpc_id);
		break;
	case SERVICE_DRIVER_SERVICE_DISABLE_REQ:
		handle_service_driver_disable(ptap, buf);
		break;
	default:
		os_trace_dbg("PTAP SERVICE DRIVER API OPS: wrong message ID: %d", rpc_id);
	}
}
