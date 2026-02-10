/*
 * Hydra driver -- packet taps (service management ops).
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
#include <hydra/service.h>
#include <hydra/service_manager.h>
#include <hydra/ptap.h>
#include <hydra/chip_driver.h>
#include <hydra/uart_hif_common_def.h>
#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap_service_ops.tmh"
#endif

/**
 * Handle a PTAP_SERVICE_ADD request.
 *
 * This adds a new service to the system and responds with the SID of
 * the new service.  The new service will be treated as an
 * auto-started service.
 *
 * @param ptap        The packet tap.
 * @param curator_sid The SID of new service's curator.
 * @param class       The class for the service.
 * @param ies         Service record IEs.
 * @param ies_len     Length of 'ies' in octets.
 * @param sid         Returns the SID of the service.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_add(struct hydra_ptap *ptap, uint16_t curator_sid,
					     uint16_t class, uint8_t *ies, size_t ies_len,
					     uint16_t *sid)
{
	struct hydra_service  *curator = NULL;
	struct hydra_service  *service = NULL;
	enum ptap_status_code status;
	int                   ret;
	OS_UNUSED_PARAMETER(ptap);

	curator = hydra_service_get_by_sid(curator_sid);
	if (curator == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto err;
	}
	if (curator->class != HYDRA_SERVICE_CLASS_CURATOR) {
		status = PTAP_STATUS_INVALID_PARAM;
		goto err;
	}
	if (class == HYDRA_SERVICE_CLASS_CURATOR) {
		status = PTAP_STATUS_INVALID_PARAM;
		goto err;
	}

	service = hydra_service_create(curator, class);
	if (service == NULL) {
		status = PTAP_STATUS_NO_MEMORY;
		goto err;
	}

	service->auto_started = true;

	ret = hydra_service_record_add_ies(service, ies, ies_len);
	if (ret < 0) {
		status = hydra_ptap_err_to_status(ret);
		goto err;
	}

	ret = hydra_service_add(service);
	if (ret < 0) {
		status = hydra_ptap_err_to_status(ret);
		goto err;
	}
	*sid = service->sid;
	return PTAP_STATUS_SUCCESS;

err:
	hydra_service_unref(service);
	hydra_service_unref(curator);
	return status;
}


/**
 * Handle a PTAP_SERVICE_DEL request.
 *
 * This deletes the specified service from the system.  The service
 * can be in any state.
 *
 * @param ptap The packet tap.
 * @param sid  The SID of the service to be mapped.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_del(struct hydra_ptap *ptap, uint16_t sid)
{
	struct hydra_service  *service = NULL;
	enum ptap_status_code status;
	OS_UNUSED_PARAMETER(ptap);

	service = hydra_service_get_by_sid(sid);
	if (service == NULL)
		return PTAP_STATUS_NOT_FOUND;
	if (service->class == HYDRA_SERVICE_CLASS_CURATOR) {
		status = PTAP_STATUS_INVALID_PARAM;
		goto err;
	}

	hydra_service_del(service);

	/*
	 * Ideally we should check that the service was created by a ptap
	 * before dereferencing it.
	 */
	hydra_service_unref(service);

	hydra_service_unref(service);
	return PTAP_STATUS_SUCCESS;

err:
	hydra_service_unref(service);
	return status;
}

/**
 * Handle a PTAP_SERVICE_MAP request.
 *
 * This maps the specific service to the specified host interface.
 * The service must be in the STARTED state.
 *
 * @param ptap The packet tap.
 * @param sid  The SID of the service to be mapped.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_map(struct hydra_ptap *ptap, uint16_t sid)
{
	struct hydra_service  *service = NULL;
	enum ptap_status_code status;
	int                   ret;
	OS_UNUSED_PARAMETER(ptap);

	service = hydra_service_get_by_sid(sid);
	if (service == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto out;
	}

	ret = hydra_service_map(service);
	if (ret < 0) {
		status = hydra_ptap_err_to_status(ret);
		goto out;
	}

	status = PTAP_STATUS_SUCCESS;

out:
	hydra_service_unref(service);
	return status;
}

/**
 * Handle a PTAP_SERVICE_UNMAP request.
 *
 * This unmaps the specified service from the host interface.  The
 * service must be MAPPED and not a curator service.
 *
 * @param ptap The packet tap.
 * @param sid  The SID of the service to unmap.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_unmap(struct hydra_ptap *ptap, uint16_t sid)
{
	struct hydra_service  *service = NULL;
	enum ptap_status_code status;
	OS_UNUSED_PARAMETER(ptap);

	service = hydra_service_get_by_sid(sid);
	if (service == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto out;
	}

	/* Should check availability. */

	/* Cannot unmap curator services. */
	if (service->class == HYDRA_SERVICE_CLASS_CURATOR) {
		status = PTAP_STATUS_INVALID_PARAM;
		goto out;
	}

	hydra_service_unmap(service);
	status = PTAP_STATUS_SUCCESS;

out:
	hydra_service_unref(service);
	return status;
}

/**
 * Handle a PTAP_SERVICE_START request.
 *
 * This starts the specified service.  The service must be
 * INACTIVE/UNAVAILABLE.  This requires the service manager so the
 * driver mode must be semi-auto or auto.
 *
 * @param ptap The packet tap.
 * @param sid  The SID of the service to stop.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_start(struct hydra_ptap *ptap, uint16_t sid, struct hydra_service_additional_info *hif_info_ptap)
{
	struct hydra_service  *service = NULL;
	enum ptap_status_code status;
	int                   ret;
	uint16_t              hif_type;
	const uint8_t         *hif_info;
	size_t                hif_info_len;
	OS_UNUSED_PARAMETER(ptap);

	if (hydra_chip_driver_mode == HYDRA_CHIP_DRIVER_MODE_MANUAL) {
		status = PTAP_STATUS_NOT_SUPPORTED;
		goto out;
	}

	service = hydra_service_get_by_sid(sid);
	if (service == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto out;
	}

	os_mutex_lock(&service->mutex);

	if (service->state != CHIP_DRIVER_SERVICE_INACTIVE || service->available) {
		status = PTAP_STATUS_INVALID_STATE;
		goto out_unlock;
	}

	ret = hydra_service_start(service);
	if (ret < 0) {
		status = hydra_ptap_err_to_status(ret);
		goto out_unlock;
	}

	status = PTAP_STATUS_SUCCESS;

	ret = hydra_service_record_find_hif_parse(service, &hif_type, &hif_info, &hif_info_len);
	if (ret < 0) {
		os_trace_err("hydra_service_record_find_hif did not match (%d)", ret);
		return ret;
	}

	if (hif_info_len > 0) { /* We make sure we have enough data to parse. Parser needs atleast 4 bytes to parse _something_*/
		ret = hydra_service_record_parse(hif_info, hif_info_len, hif_type, hif_info_ptap);
		service->host_info = hif_info_ptap->baud;
	}

out_unlock:
	os_mutex_unlock(&service->mutex);
out:
	hydra_service_unref(service);
	return status;
}

/**
 * Handle a PTAP_SERVICE_STOP request.
 *
 * This stops the specified service.  The service must be
 * STARTED/UNAVAILABLE and cannot be an auto-started service.  This
 * requires the service manager so the driver mode must be semi-auto
 * or auto.
 *
 * @param ptap The packet tap.
 * @param sid  The SID of the service to stop.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_stop(struct hydra_ptap *ptap, uint16_t sid)
{
	int ret;
	struct hydra_service  *service = NULL;
	enum ptap_status_code status;
	OS_UNUSED_PARAMETER(ptap);

	if (hydra_chip_driver_mode == HYDRA_CHIP_DRIVER_MODE_MANUAL) {
		status = PTAP_STATUS_NOT_SUPPORTED;
		goto out;
	}

	service = hydra_service_get_by_sid(sid);
	if (service == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto out;
	}

	if (service->auto_started) {
		status = PTAP_STATUS_INVALID_PARAM;
		goto out;
	}

	os_mutex_lock(&service->mutex);

	if (service->state != CHIP_DRIVER_SERVICE_STARTED || service->available) {
		status = PTAP_STATUS_INVALID_STATE;
		goto out_unlock;
	}

	ret = hydra_service_stop(service);
	if (ret)
		status = PTAP_STATUS_TIMEOUT;
	else
		status = PTAP_STATUS_SUCCESS;

out_unlock:
	os_mutex_unlock(&service->mutex);
out:
	hydra_service_unref(service);
	return status;
}

static enum ptap_status_code set_availability(struct hydra_ptap *ptap,
					      uint16_t sid, bool available)
{
	struct hydra_service  *service = NULL;
	enum ptap_status_code status;
	int                   ret;
	OS_UNUSED_PARAMETER(ptap);

	service = hydra_service_get_by_sid(sid);
	if (service == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto out;
	}

	/* Cannot change curator service availability */
	if (service->class == HYDRA_SERVICE_CLASS_CURATOR) {
		status = PTAP_STATUS_INVALID_PARAM;
		goto out;
	}

	if (available) {
		ret = hydra_service_set_available(service);
		status = hydra_ptap_err_to_status(ret);
	} else {
		hydra_service_set_unavailable(service);
		status = PTAP_STATUS_SUCCESS;
	}

out:
	hydra_service_unref(service);
	return status;
}

/**
 * Handle a PTAP_SERVICE_AVAILABLE request.
 *
 * This sets the specified service as AVAILABLE, allowing it to be
 * used by a service driver.
 *
 * @param ptap The packet tap.
 * @param sid  The SID of the service to make available.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_available(struct hydra_ptap *ptap, uint16_t sid)
{
	return set_availability(ptap, sid, true);
}

/**
 * Handle a PTAP_SERVICE_UNAVAILABLE request.
 *
 * This sets the specified service as UNAVAILABLE, preventing it from
 * being used be service drivers and stopping as service driver that's
 * already using the service.
 *
 * @param ptap The packet tap.
 * @param sid  The SID of the service to make unavailable.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_service_unavailable(struct hydra_ptap *ptap, uint16_t sid)
{
	return set_availability(ptap, sid, false);
}
