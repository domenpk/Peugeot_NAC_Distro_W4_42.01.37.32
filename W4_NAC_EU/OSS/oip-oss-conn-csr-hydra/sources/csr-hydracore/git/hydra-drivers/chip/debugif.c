/*
 * Hydra Drivers -- debug interfaces (DebugIFs).
 *
 * Copyright (c) 2015 The Linux Foundation. All rights reserved.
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
 */

#include <hydra/chip_driver.h>
#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/version.h>
#include <hydra/chip.h>
#include <hydra/service_manager.h>
#include <hydra/debugif.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "debugif.tmh"
#endif
/*Use the hif mutex and list */
extern os_mutex_t                         hifs_mutex;
extern struct os_list                     hifs;

/**
 * Add a new debug host interface.
 *
 * @param hif The host interface.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_hif_add_debug(struct hydra_hif *hif)
{
	int               ret;

	os_mutex_lock(&hifs_mutex);
	hif->id = hydra_hif_get_newid(hif);
	os_list_add_tail(&hifs, &hif->node);
	os_mutex_unlock(&hifs_mutex);
	ret = hydra_complete_start(&hif->complete, hif);
	if (ret < 0){
		goto err;
	}
	/*Create chip structure here so that we can store chip related into*/
	hif->chip = hydra_chip_create();
	hif->chip->primary_hif = NULL;
	if(hif->chip->debug_if){
		ret = -ENOTSUP;
		hydra_hif_del_debug(hif);
		os_trace_err("We support only one debug interface now!");
		goto err;
	}
	hif->chip->debug_if = os_alloc(sizeof(struct hydra_debug_if));
	if(hif->chip->debug_if == NULL){
		hydra_hif_del_debug(hif);
	    ret = -ENOMEM;
		goto err;
	}
    hif->chip->debug_if->hif = hif;
	hif->chip->debug_if->DeviceSerialNumber = 0x1234; /*Get his from context of debug driver*/
	hif->chip->debug_if->debug_port = 6; // hardcoded for Crescendo: TODO: get it from scarlet driver
	/*Store any information related to below transport*/

	/*Start ISP network if it is not started already with submsg*/
	ret = hydra_isp_network_setup((void*)hif->chip->debug_if,HYDRA_ISP_SUBMSG);
	return ret;

err:
	hydra_hif_del(hif);
	return ret;
}

/**
 * Remove a debug interface.
 *
 * This removes a host interface from the chip driver.
 *
 * @param hif The host interface.
 */
void hydra_hif_del_debug(struct hydra_hif *hif)
{
    if (hif == NULL )
		return;
	if(hif->chip->debug_if != NULL){
		hydra_isp_network_shutdown(hif->chip->debug_if,HYDRA_ISP_SUBMSG);
		os_free(hif->chip->debug_if);
	}
	hydra_complete_stop(&hif->complete);
	hydra_chip_free(hif->chip);
	hif->chip = NULL;
	os_mutex_lock(&hifs_mutex);
	os_list_del(&hif->node);
	os_mutex_unlock(&hifs_mutex);

}