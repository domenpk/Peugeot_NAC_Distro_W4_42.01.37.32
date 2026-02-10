/*
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifdef WIN32
#include <windows.h>
#endif
#include <hydra/mbuf.h>
#include <hydra/service_driver.h>
#include <hydra/service.h>
#include <hydra/ptap.h>
#include <hydra/libptap.h>
#include <oska/trace.h>

#define SERVICE_DRIVER_API_READ_BUF_SIZE 8192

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

struct service_driver_api_user {
	struct hydra_service_driver *driver;
	os_thread_t                 read_thread;
	os_thread_t                 work_thread;
	os_mutex_t                  mutex;
	os_mutex_t                  events_mutex;
	os_mutex_t                  work_mutex;
	uint16_t                    mbuf_id;
	uint16_t                    evt_token;
	struct os_list              services;
	struct os_list              mbuf_elements;
	struct os_list              events;
	struct os_list              works;
	os_event_t                  work_evt;
	bool                        work_thread_should_stop;
	hydra_ptap_handle_t         ptap_handle;
	uint8_t                     read_buf[SERVICE_DRIVER_API_READ_BUF_SIZE];
};

struct extended_q_pair {
	uint16_t conid;
};

struct mbuf_element {
	struct os_list_node node;
	struct hydra_mbuf   *mbuf;
	uint16_t            id;
};

struct event_element {
	struct os_list_node node;
	os_event_t          evt;
	uint16_t            token;
	uint8_t             res;
};

struct entry_exit_work {
	struct os_list_node  node;
	void                 (*func_ptr)(struct hydra_service *service);
	struct hydra_service *service;
	bool                 is_exit;
};

static void service_driver_api_user_read_thread(void *arg);
static void service_driver_api_user_work_thread(void *arg);

static uint8_t *build_message_header(uint8_t *buf, uint8_t id)
{
	*buf++ = PTAP_SERVICE_DRIVER_API_RPC & 0xff;
	*buf++ = (PTAP_SERVICE_DRIVER_API_RPC >> 8) & 0xff;

	*buf++ = id;

	return buf;
}

static uint8_t *build_message_header_token(uint8_t *buf, uint8_t id, uint16_t token)
{
	*buf++ = PTAP_SERVICE_DRIVER_API_RPC & 0xff;
	*buf++ = (PTAP_SERVICE_DRIVER_API_RPC >> 8) & 0xff;

	*buf++ = id;

	*buf++ = token & 0xff;
	*buf++ = (token >> 8) & 0xff;

	return buf;
}

static uint8_t wait_for_response(struct event_element           *ee,
				 struct service_driver_api_user *sd_au)
{
	uint8_t ret;

	os_event_wait(&ee->evt);

	os_trace_dbg("TOKEN RECEIVED: %d\n", ee->token);

	ret = ee->res;

	os_mutex_lock(&sd_au->events_mutex);

	os_list_del(&ee->node);

	os_mutex_unlock(&sd_au->events_mutex);

	os_free(ee);

	return ret;
}

static struct event_element *get_event_element(struct service_driver_api_user *sd_au)
{
	struct event_element *ee;

	ee = os_alloc(sizeof(*ee));

	os_mutex_lock(&sd_au->events_mutex);

	os_event_init(&ee->evt);
	ee->token = sd_au->evt_token++;
	os_trace_dbg("TOKEN DOWN: %d\n", ee->token);
	os_list_add_tail(&sd_au->events, &ee->node);

	os_mutex_unlock(&sd_au->events_mutex);

	return ee;
}

static struct hydra_service *
hydra_find_service_from_id(uint16_t       service_id,
			   struct os_list *services)
{
	struct os_list_node  *node;
	struct hydra_service *found = NULL;

	/* search network with given id */
	for (node = os_list_head(services);
	     node != os_list_end(services);
	     node = node->next) {
		struct hydra_service *service = (struct hydra_service *)node;

		if (service->sid == service_id) {
			found = service;
			break;
		}
	}

	return found;
}

int hydra_service_driver_register(struct hydra_service_driver *driver)
{
	struct service_driver_api_user *sd_au;
	struct event_element           *ee;
	size_t                         rpc_len = 7;
	uint8_t                        *rpc_buf, *buf;
	int                            ret;

	os_trace_dbg("%s", __func__);

	sd_au = os_alloc(sizeof(*sd_au));
	if (sd_au == NULL)
		goto fail1;

	sd_au->driver = driver;
	driver->priv = sd_au;
	sd_au->mbuf_id = 0;
	sd_au->evt_token = 0;
	sd_au->work_thread_should_stop = false;
	os_event_init(&sd_au->work_evt);
	os_list_init(&sd_au->services);
	os_list_init(&sd_au->mbuf_elements);
	os_list_init(&sd_au->events);
	os_list_init(&sd_au->works);
	os_mutex_init(&sd_au->events_mutex);
	os_mutex_init(&sd_au->work_mutex);
	os_mutex_init(&sd_au->mutex);

	sd_au->ptap_handle = hydra_ptap_open();
	if (sd_au->ptap_handle == NULL) {
		os_trace_err("ERROR: failed to open ptap device");
		goto fail2;
	}

	os_thread_create(&sd_au->read_thread, "service_driver_read_thread",
			 service_driver_api_user_read_thread, sd_au);

	os_thread_create(&sd_au->work_thread, "service_driver_work_thread",
			 service_driver_api_user_work_thread, sd_au);

	rpc_buf = buf = os_alloc(rpc_len);
	if (rpc_buf != NULL) {
		ee = get_event_element(sd_au);

		buf = build_message_header_token(buf, SERVICE_DRIVER_REGISTER_REQ, ee->token);

		*buf++ = driver->class & 0xff;
		*buf++ = (driver->class >> 8) & 0xff;

		ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, rpc_len);
		if(ret <0){
		    os_trace_dbg("ERROR: hydra_ptap_write returned %d",ret);
        }
		else{
		    ret = wait_for_response(ee, sd_au);
		}
		os_free(rpc_buf);
	}
	else
		goto fail2;

	return ret;

fail2:
	os_free(sd_au);
fail1:
	return -ENOMEM;
}

void hydra_service_driver_unregister(struct hydra_service_driver *driver)
{
	struct service_driver_api_user *sd_au = (struct service_driver_api_user *)driver->priv;
	struct event_element           *ee;
	size_t                         rpc_len = 7;
	uint8_t                        *rpc_buf, *buf;
	int                            ret = 0;

	os_trace_dbg("%s", __func__);

	rpc_buf = buf = os_alloc(rpc_len);

	ee = get_event_element(sd_au);

	buf = build_message_header_token(buf, SERVICE_DRIVER_UNREGISTER_REQ, ee->token);

	*buf++ = driver->class & 0xff;
	*buf++ = (driver->class >> 8) & 0xff;

	ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
	    os_trace_dbg("ERROR: while unreg_req, hydra_ptap_write returned %d",ret);
    }
	else{
	/* wait before freeing the resources */
	    wait_for_response(ee, sd_au);
	}

	os_thread_stop(&sd_au->work_thread, &sd_au->work_evt);

	buf = rpc_buf;
	build_message_header(buf, SERVICE_DRIVER_UNREGISTERED_REQ);
	ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, 3);
	if(ret <0){
	    os_trace_dbg("ERROR: while unreged_req, hydra_ptap_write returned %d",ret);
    }
	os_free(rpc_buf);

	os_thread_stop(&sd_au->read_thread, NULL);

	os_mutex_destroy(&sd_au->mutex);
	os_mutex_destroy(&sd_au->events_mutex);
	os_mutex_destroy(&sd_au->work_mutex);
	hydra_ptap_close(sd_au->ptap_handle);

	os_free(sd_au);
	driver->priv = NULL;
}

int hydra_service_create_q_pair(struct hydra_service *service, uint16_t conid,
				struct hydra_q_pair **q_pair)
{
	struct service_driver_api_user *sd_au = (struct service_driver_api_user *)service->driver->priv;
	struct event_element           *ee;
	size_t                         rpc_len = 9;
	uint8_t                        *rpc_buf, *buf;
	struct extended_q_pair         *ext_q_pair;
	int                            ret;

	os_trace_dbg("%s", __func__);

	rpc_buf = buf = os_alloc(rpc_len);
	ee = get_event_element(sd_au);
	buf = build_message_header_token(buf, SERVICE_DRIVER_CREATE_Q_PAIR_REQ, ee->token);

	*buf++ = service->sid & 0xff;
	*buf++ = (service->sid >> 8) & 0xff;

	*buf++ = conid & 0xff;
	*buf++ = (conid >> 8) & 0xff;

	ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
	    os_trace_dbg("ERROR: while unreged_req, hydra_ptap_write returned %d",ret);
    }
	else{
        /* wait before freeing the resources */
		ret = wait_for_response(ee, sd_au);
	}
	os_free(rpc_buf);
	/* create a dummy q_pair struct for the user */
	ext_q_pair = os_alloc(sizeof(*ext_q_pair));
	if (ext_q_pair == NULL)
		return -ENOMEM;

	ext_q_pair->conid = conid;

	*q_pair = (struct hydra_q_pair *)ext_q_pair;

	return ret;
}

static void build_service_destroy_q_pair(uint16_t sid, uint16_t conid, uint8_t *buf)
{
	*buf++ = PTAP_SERVICE_DRIVER_API_RPC & 0xff;
	*buf++ = (PTAP_SERVICE_DRIVER_API_RPC >> 8) & 0xff;

	*buf++ = SERVICE_DRIVER_DESTROY_Q_PAIR_REQ;

	*buf++ = sid & 0xff;
	*buf++ = (sid >> 8) & 0xff;

	*buf++ = conid & 0xff;
	*buf++ = (conid >> 8) & 0xff;
}

void hydra_service_destroy_q_pair(struct hydra_service *service, struct hydra_q_pair *q_pair)
{
	struct service_driver_api_user *sd_au = (struct service_driver_api_user *)service->driver->priv;
	struct extended_q_pair         *ext_q_pair = (struct extended_q_pair *)q_pair;
	uint16_t                       conid = ext_q_pair->conid;
	size_t                         rpc_len = 7;
	uint8_t                        *rpc_buf;
	int                            ret;

	os_trace_dbg("%s", __func__);

	rpc_buf = os_alloc(rpc_len);

	build_service_destroy_q_pair(service->sid, conid, rpc_buf);
	ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
	    os_trace_dbg("ERROR: while unreged_req, hydra_ptap_write returned %d",ret);
    }
	os_free(rpc_buf);

	os_free(ext_q_pair);
}

static void build_service_enqueue(uint16_t sid, uint8_t direction,
				  uint16_t mbufid, uint16_t conid,
				  uint8_t *buf, struct hydra_mbuf *mbuf)
{
	uint8_t *mbuf_data = mbuf->data;
	size_t  mbuf_len = mbuf->length;

	*buf++ = PTAP_SERVICE_DRIVER_API_RPC & 0xff;
	*buf++ = (PTAP_SERVICE_DRIVER_API_RPC >> 8) & 0xff;

	*buf++ = SERVICE_DRIVER_ENQUEUE_REQ;

	*buf++ = sid & 0xff;
	*buf++ = (sid >> 8) & 0xff;

	*buf++ = direction;

	*buf++ = mbufid & 0xff;
	*buf++ = (mbufid >> 8) & 0xff;

	*buf++ = conid & 0xff;
	*buf++ = (conid >> 8) & 0xff;

	memcpy(buf, mbuf_data, mbuf_len);
}

void hydra_service_enqueue(struct hydra_service *service,
			   struct hydra_q_pair *q_pair, enum hydra_q_dir dir,
			   struct hydra_mbuf *mbuf)
{
	struct service_driver_api_user *sd_au = (struct service_driver_api_user *)service->driver->priv;
	struct extended_q_pair         *ext_q_pair = (struct extended_q_pair *)q_pair;
	uint16_t                       conid = ext_q_pair->conid;
	size_t                         rpc_len = 10 + mbuf->length;
	uint8_t                        *rpc_buf;
	struct mbuf_element            *mbuf_element;
	int                            ret = 0;

	os_trace_dbg("%s", __func__);

	rpc_buf = os_alloc(rpc_len);

	mbuf_element = os_alloc(sizeof(*mbuf_element));
	if (mbuf_element == NULL) {
		os_trace_dbg("ERROR: hydra_service_enqueue out of memory");
		mbuf->status = HYDRA_MBUF_STATUS_FAILED;
		if(mbuf->complete != NULL)
			mbuf->complete(mbuf);
		goto exit;
	}

	os_mutex_lock(&sd_au->mutex);
	/* put the user mbuf into a list to use it for the completion */

	/* mbuf_id should per q_pair & direction*/
	mbuf_element->id = sd_au->mbuf_id++;
	mbuf_element->mbuf = mbuf;
	os_list_add_tail(&sd_au->mbuf_elements, &mbuf_element->node);

	os_mutex_unlock(&sd_au->mutex);

	build_service_enqueue(service->sid, dir, mbuf_element->id, conid, rpc_buf, mbuf);

	ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
		os_trace_dbg("ERROR: hydra_service_enqueue hydra_ptap_write returned %d",ret);
		/* mbuf is not sent down so remove it from the list and complete it */
		os_mutex_lock(&sd_au->mutex);
		os_list_del(&mbuf_element->node);
		os_mutex_unlock(&sd_au->mutex);
		os_free(mbuf_element);
		mbuf->status = HYDRA_MBUF_STATUS_FAILED;
		if(mbuf->complete != NULL)
			mbuf->complete(mbuf);
       }

exit:
	os_free(rpc_buf);
}

static int __hydra_service_enable(struct hydra_service *service, uint8_t type)
{
	struct service_driver_api_user *sd_au = (struct service_driver_api_user *)service->driver->priv;
	struct event_element           *ee;
	size_t                         rpc_len = 7;
	uint8_t                        *rpc_buf, *buf;
	int                            ret;

	os_trace_dbg("%s", __func__);

	rpc_buf = buf = os_alloc(rpc_len);

	ee = get_event_element(sd_au);
	buf = build_message_header_token(buf, SERVICE_DRIVER_SERVICE_ENABLE_REQ, ee->token);

	*buf++ = service->sid & 0xff;
	*buf++ = (service->sid >> 8) & 0xff;

	ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
	    os_trace_dbg("ERROR: while unreged_req, hydra_ptap_write returned %d",ret);
    }
	else{
          /* wait before freeing the resources */
        ret =  wait_for_response(ee, sd_au);
	}
	os_free(rpc_buf);

	return ret;
}

int hydra_service_enable(struct hydra_service *service)
{
	return __hydra_service_enable(service, SERVICE_DRIVER_SERVICE_ENABLE_REQ);
}

int hydra_service_enable_nomap(struct hydra_service *service)
{
	return __hydra_service_enable(service, SERVICE_DRIVER_SERVICE_ENABLE_NOMAP_REQ);
}

int hydra_service_disable(struct hydra_service *service)
{
	struct service_driver_api_user *sd_au = (struct service_driver_api_user *)service->driver->priv;
	struct event_element           *ee;
	size_t                         rpc_len = 7;
	uint8_t                        *rpc_buf, *buf;
	int                            ret;

	os_trace_dbg("%s", __func__);

	rpc_buf = buf = os_alloc(rpc_len);
	ee = get_event_element(sd_au);

	buf = build_message_header_token(buf, SERVICE_DRIVER_SERVICE_DISABLE_REQ, ee->token);

	*buf++ = service->sid & 0xff;
	*buf++ = (service->sid >> 8) & 0xff;

	ret = hydra_ptap_write(sd_au->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
	    os_trace_dbg("ERROR: while unreged_req, hydra_ptap_write returned %d",ret);
    }
	else{
		ret = wait_for_response(ee, sd_au);
	}
	os_free(rpc_buf);


	return ret;
}

static void handle_service_driver_mbuf_completed(struct service_driver_api_user *sd_au,
						 uint8_t *data, size_t len)
{
	struct os_list_node *node;
	struct mbuf_element *found = NULL;
	uint16_t            mbuf_id;
	uint8_t             direction;
	struct hydra_mbuf *mbuf;


	direction = data[0];
	mbuf_id = (data[2] << 8) | data[1];

	os_mutex_lock(&sd_au->mutex);

	for (node = os_list_head(&sd_au->mbuf_elements);
	     node != os_list_end(&sd_au->mbuf_elements);
	     node = node->next) {
		struct mbuf_element *mbuf_element = (struct mbuf_element *)node;

		if (mbuf_element->id == mbuf_id) {
			found = mbuf_element;
			break;
		}
	}

	if (found != NULL)
		os_list_del(&found->node);

	os_mutex_unlock(&sd_au->mutex);

	if(found) {
	       found->mbuf->status = data[3];
	       mbuf = found->mbuf;
	       os_free(found);

	/* copy all data if TO_HOST direction */
		if (direction == HYDRA_Q_TO_HOST) {
			memcpy(mbuf->data, &data[4], len - 4);
			mbuf->length = len - 4;
		}

		mbuf->complete(mbuf);
	}
}

static void add_work(struct service_driver_api_user *sd_au, struct entry_exit_work *work)
{
	os_trace_dbg("%s", __func__);

	os_mutex_lock(&sd_au->work_mutex);
	os_list_add_tail(&sd_au->works, &work->node);
	os_mutex_unlock(&sd_au->work_mutex);

	os_event_raise(&sd_au->work_evt, 1);
}

static void handle_service_driver_entry(struct service_driver_api_user *sd_au,
					uint8_t                        *data)
{
	struct hydra_service   *service;
	struct entry_exit_work *work;

	os_trace_dbg("%s", __func__);

	service = os_alloc(sizeof(*service));
	if(service == NULL) {
	  os_trace_dbg("Unable to allocate service");
	  return;
	}

	work = os_alloc(sizeof(*work));
	if (work == NULL) {
	    os_free(service);
	    os_trace_dbg("Unable to allocate work");
	    return;
	}

	service->sid = (data[1] << 8) | data[0];
	service->driver = sd_au->driver;

	os_mutex_lock(&sd_au->mutex);
	os_list_add_tail(&sd_au->services, &service->node);
	os_mutex_unlock(&sd_au->mutex);

	work->func_ptr = sd_au->driver->entry;
	work->service = service;
	work->is_exit = false;

	add_work(sd_au, work);
}

static void handle_service_driver_exit(struct service_driver_api_user *sd_au,
				       uint8_t                        *data)
{
	struct hydra_service   *service;
	struct entry_exit_work *work;
	uint16_t               service_id;

	os_trace_dbg("%s", __func__);

	work = os_alloc(sizeof(*work));
	if (work == NULL) {
	    os_trace_dbg("Unable to allocate work");
	    return;
	}

	service_id = (data[1] << 8) | data[0];

	os_mutex_lock(&sd_au->mutex);
	service = hydra_find_service_from_id(service_id, &sd_au->services);
	os_list_del(&service->node);
	os_mutex_unlock(&sd_au->mutex);

	work->func_ptr = sd_au->driver->exit;
	work->is_exit = true;
	work->service = service;

	add_work(sd_au, work);
}

static void handle_service_driver_rsp_evt(struct service_driver_api_user *sd_au,
					  uint8_t                        *data)
{
	struct os_list      *events = &sd_au->events;
	struct os_list_node *node;
	uint16_t            token;

	os_trace_dbg("rsp sig ID: %d", data[0]);

	token = (data[2] << 8) | data[1];

	os_mutex_lock(&sd_au->events_mutex);

	for (node = os_list_head(events);
	     node != os_list_end(events);
	     node = node->next) {
		struct event_element *ee = (struct event_element *)node;

		if (ee->token == token) {
			ee->res = data[3];
			os_event_raise(&ee->evt, 1);
			break;
		}
	}

	os_mutex_unlock(&sd_au->events_mutex);
}

static void service_driver_api_user_work_thread(void *arg)
{
	struct service_driver_api_user *sd_au = arg;
	while (!os_thread_should_stop(&sd_au->work_thread)) {
		os_event_wait(&sd_au->work_evt);

		for (;; ) {
			struct entry_exit_work *work = NULL;

			os_mutex_lock(&sd_au->work_mutex);

			if (!os_list_empty(&sd_au->works)) {
				work = (struct entry_exit_work *)os_list_head(&sd_au->works);
				os_list_del(&work->node);
			}

			os_mutex_unlock(&sd_au->work_mutex);

			if (work == NULL)
				break;

			work->func_ptr(work->service);
			if (work->is_exit) {
				os_free(work->service);
				os_free(work);
			}

		}


	}


	return;
}

static void service_driver_api_user_read_thread(void *arg)
{
	struct service_driver_api_user *sd_au = arg;
	size_t                         len;
	uint8_t                        sig_id;
	uint8_t                        *buf = &(sd_au->read_buf[1]);
	int                            ret;

	os_trace_dbg("%s", __func__);

	for (;; ) {
		len = SERVICE_DRIVER_API_READ_BUF_SIZE;

		ret = hydra_ptap_read(sd_au->ptap_handle, sd_au->read_buf, &len);
		if(ret <0){
			os_trace_dbg("%s ptap read returned %d", __func__,ret);
			continue;
		}
		sig_id = sd_au->read_buf[0];
		len--;

		os_trace_dbg("sig ID: %d", sig_id);

		switch (sig_id) {
		case SERVICE_DRIVER_RSP_EVT:
			handle_service_driver_rsp_evt(sd_au, buf);
			break;
		case SERVICE_DRIVER_UNREGISTERED_RSP:
			return;
		case SERVICE_DRIVER_MBUF_COMPLETED:
			handle_service_driver_mbuf_completed(sd_au, buf, len);
			break;
		case SERVICE_DRIVER_ENTRY:
			handle_service_driver_entry(sd_au, buf);
			break;
		case SERVICE_DRIVER_EXIT:
			handle_service_driver_exit(sd_au, buf);
			break;
		}
	}
}
