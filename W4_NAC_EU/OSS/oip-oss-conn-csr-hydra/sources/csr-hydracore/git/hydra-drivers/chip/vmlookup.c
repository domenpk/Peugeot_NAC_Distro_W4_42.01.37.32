/*
 *
        Copyright (c) 2015 The Linux Foundation. All rights reserved.

        Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

        NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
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
#include <hydra/submsg.h>
#include <oska/trace.h>
#include <hydra/vmlookup.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "vmlookup.tmh"
#endif

#define GET_VMLOOKUP_RSP_STATUS(buf) (buf[HYDRA_TRB_HEADER_LEN+4]&0x0F)
#define TRB_GET_DATA_ACCESS_STATUS(buf) (buf[HYDRA_TRB_HEADER_LEN+4]&0x0F)
#define TRB_GET_MSG_STATUS(buf) (buf[HYDRA_TRB_HEADER_LEN+4]&0x0F)

uint16_t hydra_submsg_get_validity_window_offset(struct hydra_mbuf *rxmbuf);

/**
 * Compile and send a vm lookup transaction over the transaction bridge.
 *  /param fd The file descriptor of the transaction bridge device
 *  /param ssid The remote subsystem ID
 *  /param handle The handle index of the buffer in the remote subsystem
 *  /param tag The value to put in the tag field of the transaction
 */
void send_vm_lookup_get_no_offset_req(struct hydra_mbuf *mbuf, uint8_t ssid, uint8_t handle, uint8_t tag,uint8_t rd_or_wr)
{
    uint8_t *tx_tr;
    int i;

    if(mbuf->data) {
		tx_tr = (mbuf->data+TRB_PACKET_OFFSET);
	}
    else {
		os_trace_err("hydra: %s mbuf arg is NULL ", __func__);
		return;
    }

    memset(tx_tr,0,12);/*reset data to 0*/
    for(i=0; i<12; ++i) {
        tx_tr[i] = 0;
	}

    TRB_SET_FIELD(tx_tr, BIT_OFFSET_OPCODE, 4, OPCODE_VM_LOOKUP_REQUEST);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_SOURCESUBSYS, 4, DEBUG_SUBSYS/*debug susbsys*/);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_SOURCE_BLOCKID, 4, 0);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_DESTSUBSYS, 4, APPS_SUBSYS/*ssid*/);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_DEST_BLOCKID, 4, 0);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_TAG, 4, tag);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_TYPE, 1, VM_LOOKUP_TYPE_NO_OFFSET);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_BUF_HANDLE, 7, handle >> 1);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_BUF_HANDLE+7, 1, handle & 1);

    if(rd_or_wr == 0) {/*read*/
	    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_READ_NOT_WRITE, 1, 1);
    }
    else {/*write*/
	    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_READ_NOT_WRITE, 1, 0);
    }
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_OFFSET_ONLY, 1, 0);

}

void send_vm_lookup_get_offset_req(struct hydra_mbuf *mbuf, uint8_t ssid, uint8_t handle, uint8_t tag,uint8_t rd_or_wr,uint32_t buffer_offset)
{
    uint8_t *tx_tr;
    int i;

    if(mbuf->data) {
		tx_tr = (mbuf->data+TRB_PACKET_OFFSET);
	}
    else {
		os_trace_err("hydra: %s mbuf arg is NULL ", __func__);
		return;
    }

    memset(tx_tr,0,12);/*reset data to 0*/
    for(i=0; i<12; ++i) {
        tx_tr[i] = 0;
	}

    TRB_SET_FIELD(tx_tr, BIT_OFFSET_OPCODE, 4, OPCODE_VM_LOOKUP_REQUEST);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_SOURCESUBSYS, 4, DEBUG_SUBSYS/*debug susbsys*/);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_SOURCE_BLOCKID, 4, 0);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_DESTSUBSYS, 4, APPS_SUBSYS/*ssid*/);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_DEST_BLOCKID, 4, 0);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_TAG, 4, tag);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_TYPE, 1, VM_LOOKUP_TYPE_OFFSET);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_BUF_HANDLE, 7, handle >> 1);
    TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_BUF_HANDLE+7, 1, handle & 1);

	if(rd_or_wr == 0) {
		TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_OFFSET_READ_OR_WRITE, 1, 1);
	}else{
		TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_OFFSET_READ_OR_WRITE, 1, 0);
	}
        TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_BUFFER_OFFSET, 6, buffer_offset>>12);
	TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_BUFFER_OFFSET+6, 8, ((buffer_offset>>4)&0xFF));
	TRB_SET_FIELD(tx_tr, BIT_OFFSET_VM_LOOKUP_BUFFER_OFFSET+6+8, 4, (buffer_offset&0x0F));
}


int TRB_message_status(struct hydra_mbuf * mbuf)
{
	uint8_t sts=0;

	sts = TRB_GET_MSG_STATUS(mbuf->data);

	switch(sts)
	{
		case 0:
			os_trace_info("hydra: %s No error", __func__);
			break;
		case 1:
			os_trace_err("hydra: %s ERROR: Subsytem power OFF", __func__);
		break;
		case 2:
			os_trace_err("hydra: %s ERROR: Subsystem asleep", __func__);
		break;
		case 3:
			os_trace_err("hydra: %s ERROR: Routing error", __func__);
		break;
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
		case 10:
		case 11:
		case 12:
		case 13:
			os_trace_err("hydra: %s ERROR: UNUSED", __func__);
		break;
		case 14:
			os_trace_err("hydra: %s ERROR: No error no interrupt", __func__);
		break;
		case 15:
			os_trace_err("hydra: %s ERROR: Retry required", __func__);
		break;
		default:
			os_trace_err("hydra: %s ERROR: UNKNOWN", __func__);
		break;

	}
	return sts;
}
int TRB_data_access_status(struct hydra_mbuf * mbuf)
{
	uint8_t sts=0;

	sts = TRB_GET_DATA_ACCESS_STATUS(mbuf->data);

	switch(sts)
	{
		case 0:
			os_trace_info("hydra: %s No error", __func__);
			break;
		case 1:
			os_trace_err("hydra: %s ERROR: Subsytem power OFF", __func__);
		break;
		case 2:
			os_trace_err("hydra: %s ERROR: Subsystem asleep", __func__);
		break;
		case 3:
			os_trace_err("hydra: %s ERROR: Routing error", __func__);
		break;
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
		case 10:
			os_trace_err("hydra: %s ERROR: RESERVED STATUS", __func__);
		break;
		case 11:
			os_trace_err("hydra: %sERROR: Access Protection", __func__);
		break;
		case 12:
			os_trace_err("hydra: %s ERROR: No Memory Here", __func__);
		break;
		case 13:
			os_trace_err("hydra: %s ERROR: Wrong length", __func__);
		break;
		case 14:
			os_trace_err("hydra: %s ERROR: Not Writeable", __func__);
		break;
		case 15:
			os_trace_err("hydra: %s ERROR: Bad Alignment", __func__);
		break;
		default:
			os_trace_err("hydra: %s ERROR: UNKNOWN", __func__);
		break;

	}
	return sts;
}

void vmlookup_check_rsp(struct hydra_mbuf *mbuf,
						int* errnum,
						uint32_t* phy_addr,
						uint16_t *valid_window,
						uint16_t *offset)
{
	uint8_t status=0;
	*errnum = 0;

	status = check_vmlookup_rsp_status(mbuf);

	if(!status)
	{
		os_trace_err("hydra: %s ERROR: VMLOOKUP_REQ suceeded", __func__);

		*phy_addr = hydra_submsg_get_phy_addr(mbuf);
		*valid_window =    hydra_submsg_get_validity_window(mbuf);
		*offset =    hydra_submsg_get_page_offset(mbuf);

		*errnum =0;
	}
	else
	{
		os_trace_err("hydra: %s ERROR: VMLOOKUP_REQ failed", __func__);
		*errnum = status;
	}

	return ;
}

void  vmlookup_offset_check_rsp(struct hydra_mbuf *mbuf, int *errnum, uint32_t *phy_addr, uint16_t *valid_window, uint16_t *valid_window_offset)
{
	uint8_t status=0;
	*errnum = 0;

	status = check_vmlookup_rsp_status(mbuf);

	if(!status)
	{
		os_trace_err("hydra: %s ERROR: VMLOOKUP_REQ suceeded", __func__);

		*phy_addr = hydra_submsg_get_phy_addr(mbuf);
		*valid_window =    hydra_submsg_get_validity_window(mbuf);
		*valid_window_offset =  hydra_submsg_get_validity_window_offset(mbuf);

		*errnum =0;
	}
	else
	{
		os_trace_err("hydra: %s ERROR: VMLOOKUP_REQ failed", __func__);
		*errnum = status;
	}

	return ;
}

uint8_t check_vmlookup_rsp_status(struct hydra_mbuf *mbuf)
{
	uint8_t sts;

	sts = GET_VMLOOKUP_RSP_STATUS(mbuf->data);

	switch(sts)
	{
		case 0:
			os_trace_info("hydra: %s No error", __func__);
			break;
		case 1:
			os_trace_err("hydra: %s ERROR: Subsytem power OFF", __func__);
		break;
		case 2:
			os_trace_err("hydra: %s ERROR: Subsystem asleep", __func__);
		break;
		case 3:
			os_trace_err("hydra: %s ERROR: Routing error", __func__);
		break;
		case 4:
		case 5:
		case 6:
			os_trace_err("hydra: %s ERROR: RESERVED STATUS", __func__);
		break;
		case 7:
			os_trace_err("hydra: %s ERROR: Unmapped buffer", __func__);
		break;
		case 8:
			os_trace_err("hydra: %s ERROR: Mapping pages for read", __func__);
		break;
		case 9:
			os_trace_err("hydra: %s ERROR: Out of free pages", __func__);
		break;
		case 10:
			os_trace_err("hydra: %s ERROR: Access Protection", __func__);
		break;
		case 11:
			os_trace_err("hydra: %sERROR: No Scatter/gather buffer", __func__);
		break;
		case 12:
			os_trace_err("hydra: %s ERROR: Scatter/gather list exhausted", __func__);
		break;
		case 13:
			os_trace_err("hydra: %s ERROR: Null buffer request", __func__);
		break;
		case 14:
			os_trace_err("hydra: %s ERROR: Invalid handle", __func__);
		break;
		case 15:
			os_trace_err("hydra: %s ERROR: Invalid page table offset", __func__);
		break;
		default:
			os_trace_err("hydra: %s ERROR: UNKNOWN", __func__);
		break;

	}
	return sts;
}



uint32_t hydra_submsg_get_phy_addr(struct hydra_mbuf *rxmbuf)
{
	uint32_t addr=0;

	addr	 = (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_PHYSICAL_ADDR, 8) << 24)
							            | (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_PHYSICAL_ADDR+8, 8) << 16)
								    | (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_PHYSICAL_ADDR+16, 8) << 8)
							            | TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_PHYSICAL_ADDR+24, 8);

	return addr;
}

uint16_t hydra_submsg_get_validity_window(struct hydra_mbuf *rxmbuf)
{
	uint16_t valid_window=0;

	valid_window =    (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET),BIT_OFFSET_VM_LOOKUP_VALID_WINDOW, 8) << 2)
								       | TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_VALID_WINDOW+8, 2);

	return valid_window;
}
uint16_t hydra_submsg_get_page_offset(struct hydra_mbuf *rxmbuf)
{
	uint16_t page_offset=0;

	page_offset =    (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_RSP_OFFSET, 6) << 12)
								            | (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_RSP_OFFSET+6, 8) << 4)
								            | TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_RSP_OFFSET+14, 4);

	return page_offset;
}
uint16_t hydra_submsg_get_validity_window_offset(struct hydra_mbuf *rxmbuf)
{
	uint16_t page_offset=0;

	page_offset =    (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_RSP_OFFSET, 6) << 4)
								            | (TRB_GET_FIELD((rxmbuf->data+TRB_PACKET_OFFSET), BIT_OFFSET_VM_LOOKUP_RSP_OFFSET+6, 4) );

	return page_offset;
}
