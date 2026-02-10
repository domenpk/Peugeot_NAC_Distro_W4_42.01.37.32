/******************************************************************************

* Copyright (c) 2016, The Linux Foundation.
* All rights reserved.
* Redistribution and use in source and binary forms, with or without 
* modification, are permitted (subject to the limitations in the disclaimer 
* below) provided that the following conditions are met : 
*  	Redistributions of source code must retain the above copyright notice,
*	   this list of conditions and the following disclaimer. 
*  	Redistributions in binary form must reproduce the above copyright 
*	   notice, this list of conditions and the following disclaimer in the
*   	   documentation and/or other materials provided with the distribution.
* NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY 
* THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND 
* CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT 
* NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR  
* A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
* OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
* EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
* PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
* OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
* WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR 
* OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF 
* ADVISED OF THE POSSIBILITY OF SUCH DAMAGE

******************************************************************************/

/*
 ******************************************************************************
 * FILE : csr_wifi_hip_card.h
 *
 * PURPOSE : Defines abstract interface for hardware specific functions.
 *           Note, this is a different file from one of the same name in the
 *           Windows driver.
 *
 *****************************************************************************
 */
#ifndef CSR_WIFI_HIP_CARD_H__
#define CSR_WIFI_HIP_CARD_H__

#include "csr_synergy.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "csr_wifi_hip_card_sdio.h"
#include "csr_wifi_hip_signals.h"
#include "csr_wifi_hip_unifi_udi.h"

#define INCLUDE_SLOT_LIST 1

/*****************************************************************************
 * CardEnableInt -
 */
CsrResult CardEnableInt(card_t *card);

/*****************************************************************************
 * CardGenInt -
 */
CsrResult CardGenInt(card_t *card);

/*****************************************************************************
 * CardPendingInt -
 */
CsrResult CardPendingInt(card_t *card, CsrBool *pintr);

/*****************************************************************************
 * CardDisableInt -
 */
CsrResult CardDisableInt(card_t *card);

/*****************************************************************************
 * CardClearInt -
 */
CsrResult CardClearInt(card_t *card);

/*****************************************************************************
 * CardDisable -
 */
void CardDisable(card_t *card);

/*****************************************************************************
 * CardIntEnabled -
 */
CsrResult CardIntEnabled(card_t *card, CsrBool *enabled);

/*****************************************************************************
 * CardGetDataSlotSize
 */
CsrUint32 CardGetDataSlotSize(card_t *card);

/*****************************************************************************
 * CardWriteBulkData -
 */
CsrResult CardWriteBulkData(card_t *card, struct csrWifiHipPacketSchedulerQsig *qsig, CsrUint16 slot_list[], CsrUint16 *slot_count, CsrUint16 fh_buffer);

/*****************************************************************************
 * CardClearFromHostDataSlot -
 */
void CardClearFromHostDataSlot(card_t *card, const CsrUint16 aSlotNum, CsrBool free_net_buf);

/*****************************************************************************
 * CardGetFreeFromHostDataSlots -
 */
CsrUint16 CardGetFreeFromHostDataSlots(card_t *card);

void CardInFlightFromHostDataSlot(card_t *card, const CsrUint16 slot);
CsrUint16 CardAreAllFromHostDataSlotsEmpty(card_t *card);

CsrResult CardClearSlotQsigPtr(card_t *card, CsrUint16 slot, struct csrWifiHipPacketSchedulerQsig *qsig);
CsrResult card_wait_for_firmware_to_start(card_t *card, CsrUint32 *paddr);
CsrResult card_hip_start_streaming_buffer(card_t *card, CsrUint32 handle, CsrUint32 size, CsrUint32 scheduler_index);
CsrResult card_hip_stop_streaming_buffer(card_t *card, CsrUint32 handle);
CsrResult card_hip_get_streaming_buffer(card_t *card, CsrUint32 handle, CsrUint32 *size, CsrUint32 *scheduler_index);
CsrResult card_hip_start_streaming_buffer_u(card_t *card, CsrUint32 handle, CsrUint32 size, CsrUint32 scheduler_index);
CsrResult card_hip_stop_streaming_buffer_u(card_t *card, CsrUint32 handle);
CsrResult card_hip_get_streaming_buffer_u(card_t *card, CsrUint32 handle, CsrUint32 *size, CsrUint32 *scheduler_index);
CsrResult card_wait_for_firmware_to_start(card_t *card, CsrUint32 *paddr);
CsrResult card_start_processor(card_t *card, enum unifi_dbg_processors_select which);
#ifndef CSR_WIFI_DRIVER_HYDRA
CsrResult unifi_dl_firmware(card_t *card, void *arg);
CsrResult unifi_dl_patch(card_t *card, void *arg, CsrUint32 boot_ctrl);
CsrResult unifi_do_loader_op(card_t *card, CsrUint32 op_addr, CsrUint8 opcode);
void *unifi_dl_fw_read_start(card_t *card, CsrInt8 is_fw);
#endif
CsrResult ConvertCsrSdioToCsrHipResult(card_t *card, CsrResult csrResult);
#ifdef CSR_WIFI_HIP_DEBUG_OFFLINE_ENABLE
void unifi_debug_request_mark(CsrUint8 id);
void unifi_debug_log_to_buf(CsrInt16 append_flag, const CsrCharString *fmt, ...);
void unifi_debug_string_to_buf(CsrInt16 append_flag, const CsrCharString *str);
void unifi_debug_hex_to_buf(const CsrUint8 *buff, CsrUint16 length);
#endif
/*TODO: WAR */
extern CsrBool hip5_si_bufsize;

#ifdef __cplusplus
}
#endif

#endif /* __CARD_H__ */
