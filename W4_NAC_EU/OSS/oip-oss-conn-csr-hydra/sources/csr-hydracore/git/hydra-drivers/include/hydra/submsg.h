/*
 * Hydra driver -- Submsg layer.
 *
 * Copyright (c) 2015 The Linux Foundation. All rights reserved.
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

#ifndef HYDRA_SUBMSG_H
#define HYDRA_SUBMSG_H

#include <oska/all.h>
#include <oska/list.h>

/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

#define HYDRA_SUBMSG_TO_HOST_MBUF_COUNT 8
#define HYDRA_SUBMSG_TO_HOST_MBUF_SEG_SIZE 512
#define HYDRA_SUBMSG_FROM_HOST_MBUF_SEG_SIZE 128
#define HYDRA_SUBMSG_HEADER_LEN 2
#define HYDRA_TRB_HEADER_LEN 4
#define HYDRA_SUBMSG_INBAND_HDR_LEN 3
#define TRB_INBAND_PKT_LEN	12
#define TRB_PKT_LEN		16
#define TRB_PACKET_MAX_LEN	12

#define EXTENDED_ISP_HDR_LEN	4
/*MACROS for extracting Submsg values from packet, need mbuf containing complete TRB packet always*/
#define TRB_PACKET_OFFSET	4
#define SUBMSG_HDR_LEN_OFFSET	(TRB_PACKET_OFFSET+11)
#define SUBMSG_HDR_LEN_MSB_OFFSET_LOW	(TRB_PACKET_OFFSET+8)
#define SUBMSG_HDR_LEN_MSB_OFFSET_HIGH	(TRB_PACKET_OFFSET+9)
#define SUBMSG_HDR_PROTO_OFFSET (TRB_PACKET_OFFSET + 10)
		#define SUBMSG_E_MASK	0x80
#define GET_SUBMSG_LEN(mbuf) (((mbuf->data[SUBMSG_HDR_PROTO_OFFSET]&SUBMSG_E_MASK) == 0) ? mbuf->data[SUBMSG_HDR_LEN_OFFSET] : \
                              ((mbuf->data[SUBMSG_HDR_LEN_MSB_OFFSET_HIGH]<<16)|(mbuf->data[SUBMSG_HDR_LEN_MSB_OFFSET_LOW]<<8)|(mbuf->data[SUBMSG_HDR_LEN_OFFSET])))

#define GET_SUBMSG_CHAN(mbuf) (mbuf->data[SUBMSG_HDR_PROTO_OFFSET]&0x0F)
#define GET_SUBMSG_PROTOCOL(mbuf) (mbuf->data[SUBMSG_HDR_PROTO_OFFSET]&0x70)

#define SUBMSG_PAYLOAD_OFFSET	(TRB_PACKET_OFFSET+4)

#define SUBMSG_PAYLOAD_CMD_OFF	(SUBMSG_PAYLOAD_OFFSET+5)
	#define CMD_MASK	0x0F
#define SUBMSG_PAYLOAD_DIR_OFF	(SUBMSG_PAYLOAD_OFFSET+5)
	#define DIR_MASK	0x10
#define SUBMSG_PAYLOAD_TYPE_OFF	(SUBMSG_PAYLOAD_OFFSET+5)
	#define TYPE_MASK	0x60
#define SUBMSG_PAYLOAD_CHAN_OFF_BIT123	(SUBMSG_PAYLOAD_OFFSET+4)
#define SUBMSG_PAYLOAD_CHAN_OFF_BIT0	(SUBMSG_PAYLOAD_OFFSET+5)
#define SUBMSG_PAYLOAD_PORT_OFF	(SUBMSG_PAYLOAD_OFFSET+4)

#define SUBMSG_GET_SUP_PORT(mbuf) (mbuf->data[SUBMSG_PAYLOAD_PORT_OFF]&0x1F>>3)
#define SUBMSG_GET_SUP_CHAN(mbuf) ((mbuf->data[SUBMSG_PAYLOAD_CHAN_OFF_BIT0]&0x80)>>7|(mbuf->data[SUBMSG_PAYLOAD_CHAN_OFF_BIT123]&0x07)<<1)
#define SUBMSG_GET_SUP_TYPE(mbuf) ((mbuf->data[SUBMSG_PAYLOAD_TYPE_OFF]&TYPE_MASK)>>5)
#define SUBMSG_GET_SUP_DIR(mbuf) ((mbuf->data[SUBMSG_PAYLOAD_DIR_OFF]&DIR_MASK)>>4)
#define SUBMSG_GET_SUP_CMD(mbuf) (mbuf->data[SUBMSG_PAYLOAD_CMD_OFF]&CMD_MASK)

#define SUBMSG_PAYLOAD_BUFHANDLE_LOW	(SUBMSG_PAYLOAD_OFFSET+3)
#define SUBMSG_PAYLOAD_BUFHANDLE_HIGH	(SUBMSG_PAYLOAD_OFFSET+2)
#define SUBMSG_GET_SUP_BUFFER_HANDLE(mbuf)	((mbuf->data[SUBMSG_PAYLOAD_BUFHANDLE_HIGH]<<8)|mbuf->data[SUBMSG_PAYLOAD_BUFHANDLE_LOW])

#define SUBMSG_PAYLOAD_BUFADDR_HIGH	(SUBMSG_PAYLOAD_OFFSET)
#define SUBMSG_PAYLOAD_BUFADDR_LOW	(SUBMSG_PAYLOAD_OFFSET+1)
#define SUBMSG_GET_SUP_BUFFER_SIZE(mbuf)	((mbuf->data[SUBMSG_PAYLOAD_BUFADDR_HIGH]<<8)|mbuf->data[SUBMSG_PAYLOAD_BUFADDR_LOW])

#define SUBMSG_SET_PAYLOAD_CMD(mbuf,Port,Chan,Type,Dir,Cmd) \
									mbuf->data[SUBMSG_PAYLOAD_CMD_OFF] = (Cmd&CMD_MASK)|((Dir&0x01)<<4)|((Type&0x03)<<5)|((Chan&0x1)<<7); \
									 mbuf->data[SUBMSG_PAYLOAD_PORT_OFF] = ((Port&0x1F)<<3)|(Chan&0x7);
#if 1
#define SUBMSG_SET_PAYLOAD_BUFF_HANDLE(mbuf,handle) \
									mbuf->data[SUBMSG_PAYLOAD_BUFHANDLE_HIGH] = (handle&0xFF00)>>8; \
									mbuf->data[SUBMSG_PAYLOAD_BUFHANDLE_LOW] = (handle&0xFF);
#define SUBMSG_SET_PAYLOAD_BUFF_SIZE(mbuf,size) \
									mbuf->data[SUBMSG_PAYLOAD_BUFADDR_HIGH] = (size&0xFF00)>>8; \
									mbuf->data[SUBMSG_PAYLOAD_BUFADDR_LOW] = (size&0xFF);

#define SUBMSG_HDR_OFFSET		(SUBMSG_PAYLOAD_OFFSET+6)
#define SUBMSG_HDR_HIGH	(SUBMSG_HDR_OFFSET)
#define SUBMSG_HDR_LOW	(SUBMSG_HDR_OFFSET+1)
#define SUBMSG_SET_HDR(mbuf,e,proto,channel,len) \
									mbuf->data[SUBMSG_HDR_HIGH] = ((e&0x1)<<7)|((proto&0x7)<<4) |(channel&0xF); \
									mbuf->data[SUBMSG_HDR_LOW] = (len&0xFF);
#endif


/* TRB macors*/
#define TRB_WORD1(buf,id,op,src,dest) {buf[0] = (((op&0x0F)<<4) | (src&0x0F));buf[1] = (((id&0x0F)<<4) | (dest&0x0F));}
#define	TRB_WORD2(buf,id,subopcode,tag)  buf[2] = ( (id&0xF)<<4)|(tag&0xF);buf[3] = (subopcode&0xF)<<4;
#define TRB_DBG_WR_WORD2(buf,id,subopcode,Datasize) buf[2] = ( (id&0xF0)>>4);buf[3] = ((subopcode&0xF)<<4)|(((Datasize-1)&0x03)<<2);
#define TRB_WORD3(handle, buf) buf[6/*4*/]=((handle)&0xFF00)>>8;buf[7/*5*/]=((handle)&0xFF);
#define TRB_WORD4(handle, buf) buf[4/*6*/]=((handle)&0xFF000000)>>24;buf[5/*7*/]=((handle)&0x00FF0000)>>16;
#define MAX_PAYLOAD_SIZE	4

#define TRB_GET_OPCODE(mbuf) ((mbuf->data[TRB_PACKET_OFFSET]&0xF0)>>4)
#define TRB_GET_SUBOPCODE(mbuf) ((mbuf->data[TRB_PACKET_OFFSET+3]&0xF0)>>4)
#define TRB_GET_APPID(mbuf) ((mbuf->data[TRB_PACKET_OFFSET+1]&0xF0)|(mbuf->data[TRB_PACKET_OFFSET+2]&0x0F))
#define INVALID_ADDR	0//NULL
/*here give plain buffer not mbuf*/
#define TRB_GET_APPID_FROM_TRB_PKT(buf) ((buf[1]&0xF0)|(buf[2]&0x0F))

#define TRB_GET_SRC_ADDR(mbuf) (mbuf->data[TRB_PACKET_OFFSET]&0xF)
#define TRB_GET_DEST_ADDR(mbuf) (mbuf->data[TRB_PACKET_OFFSET+1]&0xF)

#define TRB_GET_B4_LEN(buf) ((buf[4]&0xC0)>>6)
#define TRB_GET_TAG(mbuf)	(mbuf->data[TRB_PACKET_OFFSET+2]&0xF)
#define TRB_GET_SUBSYS_SRC_ID(mbuf)	((mbuf->data[1+TRB_PACKET_OFFSET]&0xF0)>>4)
/**/
#define MAX_LOOKUP_INDEX	20 //5000//500/*12	*/
/**
 * Commands for managing \c submsg links.
 *
 * Note these don't handle failures.
 */
typedef enum SUBMSG_SUPERVISORY_COMMAND {
    /** Indication of link establishment, no confirmation */
    SUBMSG_SUPER_ESTABLISH_IND,
    /** Request to establish a link, requires confirmation */
    SUBMSG_SUPER_ESTABLISH_REQ,
    /** Confirmation that a link has been established */
    SUBMSG_SUPER_ESTABLISH_CFM,
    /** Indication of link disconnection, no confirmation */
    SUBMSG_SUPER_DISCONNECT_IND,
    /** Request to disconnect a link, requires confirmation */
    SUBMSG_SUPER_DISCONNECT_REQ,
    /** Confirmation that a link has been disconnected */
    SUBMSG_SUPER_DISCONNECT_CFM
} SUBMSG_SUPERVISORY_COMMAND;

/** Construct the \c payload header element of \c SUBMSG_MSG.
 *
 * Arguments are:
 * - the length of the PDU in octets, or for \c SUBMSG_LINK_TYPE_IN_BAND
 *   the lower octet of word 3 (8 bits)
 * - the channel (4 bits)
 * - the protocol (3 bits) from \c SUBMSG_PAYLOAD_PROTOCOL, or
 *   for \c SUBMSG_LINK_TYPE_IN_BAND the length (0 to 7 octets).
 * - the extended bit (1), either 0 or 1.
 */
#define SUBMSG_CREATE_PAYLOAD_HEADER(len_word3, chan, proto_slen, extended) \
    ((len_word3) | ((chan) << 8) | ((proto_slen) << 12) | (extended << 15))


/**
 * The types of link carried by submsg.
 * Values defined in CS-212333-SP section 8.3.1.
 */
typedef enum SUBMSG_LINK_TYPE
{
    /** Data carried in messages with buffer back-up for long messages */
    SUBMSG_LINK_TYPE_IN_OUT_BAND = 0,
    /** Data carried exclusively in messages */
    SUBMSG_LINK_TYPE_IN_BAND = 1,
    /**
     * Data carried in MMU buffer outside \c submsg control, with
     * reports passed by \c submsg.
     */
    SUBMSG_LINK_TYPE_OUT_BAND = 2,
    /** The maximum valid type from the above list */
    SUBMSG_LINK_TYPE_MAX_VALID = 2
} SUBMSG_LINK_TYPE;

/* Enum definitions from submsg.h */

/*Supervisory frame wait timeout*/
#define HYDRA_SUBMSG_SUP_TIMEOUT 2000

/* In this initial implementation we are only going to set last 2
 * bits to one and zero the rest of the header
 */
//#define HYDRA_SUBMSG_HEADER 0x0003

/* Define a special header for control messages that will not reach the chip */
//#define HYDRA_SUBMSG_CTRL 0xff00

struct hydra_isp_network;


/* borrowed from firmware submsg code*/
/**
 * The protocol field identifying the payload of a \c submsg frame
 * as defined in CS-212333-SP section 8.2
 */
typedef enum SUBMSG_PAYLOAD_PROTOCOL
{
    /** Supervisory frame, channel 0 */
    SUBMSG_PP_SUPERVISORY = 0,
    /** Full ISP header, no compression */
    SUBMSG_PP_ISP_FULL = 1,
    /** Compressed ISP single-word header */
    SUBMSG_PP_ISP_SINGLE_COMPRESSED = 2,
    /** Compressed ISP multi-word header */
    SUBMSG_PP_ISP_MULTI_COMPRESSED = 3
} SUBMSG_PAYLOAD_PROTOCOL;


/**
 * \name Link definitions
 */
/*@{*/

/**
 * Direction of \c submsg link in supervisory frame or link setup function.
 * All \c submsg links are unidirectional, but they often occur in
 * pairs.
 */
typedef enum SUBMSG_LINK_DIR
{
    /** Originator of frame will receive data */
    SUBMSG_LINK_DIR_RX = 0,
    /** Originator of frame will transmit data */
    SUBMSG_LINK_DIR_TX = 1
} SUBMSG_LINK_DIR;

/**
 * Operation that occurred on a link.
 *
 * Used for the supervisory API.
 */
typedef enum SUBMSG_LINK_OP
{
    /**
     * Confirmation that a link activated by the local end is now active.
     */
    SUBMSG_LINK_OP_ESTABLISH_CFM,
    /**
     * Indication that a link registered locally was activated by the
     * remote peer.
     */
    SUBMSG_LINK_OP_ESTABLISH_IND,
    /**
     * Confirmation that a link for which disconnection was requested by
     * the local end has been removed.  \c submsg will remove
     * local resources on conclusion of the callback.
     */
    SUBMSG_LINK_OP_DISCONNECT_CFM,
    /**
     * Indication that a link has been disconnected by the remote peer.
     * \c submsg will remove local resources on conclusion of the
     * callback.
     */
    SUBMSG_LINK_OP_DISCONNECT_IND,
    /**
     * The link has been disconnected because the local subsystem
     * deleted all references to the remote subsystem.  This
     * indicates the remote subsystem is powering off or restarting,
     * or has crashed.
     */
    SUBMSG_LINK_OP_RESET_IND
} SUBMSG_LINK_OP;



/* Link creation status TYPE*/
typedef enum LINK_STATUS
{
    STARTED = 0,
    TX_ESTAB_REQ,
    TX_ESTAB_CFM,
    RX_ESTAB_REQ,
    RX_ESTAB_CFM,
    COMPLETED
} LINK_STATUS;

struct hydra_submsg_link{
	struct os_list_node          node;
	uint8_t                     src_addr;
	uint8_t                     dest_addr;
	SUBMSG_LINK_DIR 					 dir;
	uint8_t                     src_port;
	uint8_t                     dest_port;
	uint8_t                     channel;
	SUBMSG_LINK_TYPE             link_type;
	uint16_t					 bufferHandle;
	uint16_t					 BufferSize;
//	bool                         link_status;
	struct hydra_debug_if        *debug_if;
	os_event_t 				evt;
	os_thread_t                  sbmsg_thread;
	os_thread_t			sbmsg_rx_thread;
	struct hydra_isp_network *isp_net;
	uint8_t			b2_recv_count;
	uint8_t			b4_recv_count;
	uint16_t		partial_index;
	struct hydra_mbuf *isp_mbuf;
	uint8_t tag;
	uint8_t msgid;
	/*v2*/
	uint8_t	appid;

	LINK_STATUS link_status;

	/*bufffer related data struct*/
	uint32_t	phy_addr;
	uint16_t	validity_window;
	uint16_t 	page_offset;

	/*vmlookup related*/
	uint32_t start_addr_tx[MAX_LOOKUP_INDEX];
	uint32_t start_addr_rx[MAX_LOOKUP_INDEX];
	uint32_t tx_consumed[MAX_LOOKUP_INDEX];
	uint32_t addr_tx_window[MAX_LOOKUP_INDEX];
	uint32_t addr_tx_win_offset[MAX_LOOKUP_INDEX];
	uint32_t addr_rx_window[MAX_LOOKUP_INDEX];
	uint32_t addr_rx_win_offset[MAX_LOOKUP_INDEX];


	uint32_t cur_offset_tx[MAX_LOOKUP_INDEX];
	uint32_t cur_offset_rx[MAX_LOOKUP_INDEX];


	uint8_t	tx_vmlookup_done_once;
	uint8_t	rx_vmlookup_done_once;


	uint8_t tx_circular_buf_start_index;
	uint8_t rx_circular_buf_start_index;

	uint8_t tx_circular_buf_end_index;
	uint8_t rx_circular_buf_end_index;

	uint32_t end_addr_tx[MAX_LOOKUP_INDEX];
	uint32_t end_addr_rx[MAX_LOOKUP_INDEX];
	uint32_t rx_consumed[MAX_LOOKUP_INDEX];

	uint32_t tx_addr_index_count;
	uint32_t rx_addr_index_count;
	uint32_t next_offset_tx;
	uint32_t next_offset_rx;
	uint32_t total_tx_size;
	uint32_t total_rx_size;
};

#define TRB_OPCODE_EXT	0x9
#define TRB_OPCODE_DEBUG	0xB
#define DEBUG_SUBSYS	0x6
#define APPS_SUBSYS			0x4
#define DEBUG_WRITE_REQ 1
#define DEBUG_WRITE_RSP 2
#define DEBUG_READ_REQ 3
#define DEBUG_READ_RSP 4

#define EXTENDED_MSG 3
#define EXTENDED_MSG_RSP 4
#define INBAND_PAYLOAD_LEN 6
#define SUBMSG_SUP_PAYLOAD_LEN 6
#define ISP_HEADER_LEN 4
#define TEST_TUNNEL_PORT 0xA

/*PAVKET TYPE*/
typedef enum PACKET_TYPE
{
    ISP = 0,
    TRB
} PACKET_TYPE;


/* state machine*/
/**

 */
typedef enum TRB_STATE_MACHINE
{
    IDLE = 0,
    STATE_DBG_WR_REQ,/*b.1 debug write req*/
	STATE_DBG_WR_RSP,/*b.2 debug write rsp*/
	STATE_EXTD_MSG_REQ,/*9.3 Message*/
	STATE_EXTD_MSG_RSP,/*9.4 Message Response*/
	STATE_DBG_RD_REQ,/*b.3 debug read req*/
	STATE_DBG_RD_RSP,/*b.4 debug read rsp*/
	STATE_EXTD_SUP_MSG,/*9.3 supervisory */
	STATE_VMLOOKUP_TX_REQ,/*1 vmlookup*/
	STATE_VMLOOKUP_RX_REQ,/*1 vmlookup*/
	STATE_VMLOOKUP_RSP,/*2 vmlookup response*/
	STATE_INVALID
} TRB_STATE;

typedef enum TRB_MODES
{
	SUPERVISORY=0,
	DATA
} TRB_MODE;

/* A recvd mbuf from enqueue */
typedef struct trb_tx_mbuf_node
{
    struct os_list_node node;
    struct hydra_mbuf* mbuf;
	uint8_t	src_addr;
	uint8_t	src_port;
	uint8_t	dst_addr;
	uint8_t	dst_port;
	PACKET_TYPE pkt_type;
	struct hydra_isp_network *isp_net;
}trb_tx_mbuf_node;

#define LINK_NOT_AVAILBALE	NULL
#define LINK_CREATION_SUCCESSFUL 0
#define TX_SUCESSFUL 0

/*rx tx thread macros*/
#define TX_THREAD_TIMEOUT	2000
#define RX_THREAD_TIMEOUT	2000

/** See http://cognidox/vdocs/CS-129670-SP-LATEST.pdf
 * for definitions of field values.
 */
/*/ field offsets*/
enum {
    BIT_OFFSET_OPCODE                           = 0,
    BIT_OFFSET_SOURCESUBSYS                     = 4,
    BIT_OFFSET_SOURCE_BLOCKID                   = 8,
    BIT_OFFSET_DESTSUBSYS                       = 12,
    BIT_OFFSET_DEST_BLOCKID                     = 16,
    BIT_OFFSET_TAG                              = 20,
    BIT_OFFSET_VM_LOOKUP_TYPE                   = 24,
    BIT_OFFSET_VM_LOOKUP_BUF_HANDLE             = 25,
    BIT_OFFSET_VM_LOOKUP_READ_NOT_WRITE         = 33,
    BIT_OFFSET_VM_LOOKUP_OFFSET_ONLY            = 34,
    BIT_OFFSET_VM_LOOKUP_STATUS                 = 28,
    BIT_OFFSET_VM_LOOKUP_PHYSICAL_ADDR          = 32,
    BIT_OFFSET_VM_LOOKUP_VALID_WINDOW           = 64,
    BIT_OFFSET_VM_LOOKUP_RSP_OFFSET             = 74,
    BIT_OFFSET_VM_LOOKUP_RSP_VALID_OFFSET       = 74,
    BIT_OFFSET_VM_WRITEBACK_BUF_HANDLE          = 24,
    BIT_OFFSET_VM_WRITEBACK_OFFSET              = 32,
    BIT_OFFSET_VM_WRITEBACK_MARK_INVALID        = 50,
    BIT_OFFSET_DATA_WRITE_REQUEST_ADDR          = 24,
    BIT_OFFSET_DATA_WRITE_REQUEST_LEN           = 56,
    BIT_OFFSET_DATA_WRITE_REQUEST_DATA_32       = 64,
    BIT_OFFSET_DATA_WRITE_REQUEST_DATA_16       = 80,
    BIT_OFFSET_DATA_WRITE_REQUEST_DATA_8        = 88,
    BIT_OFFSET_DATA_WRITE_RESPONSE_STATUS       = 24,
    BIT_OFFSET_DATA_READ_REQUEST_ADDR           = 24,
    BIT_OFFSET_DATA_READ_REQUEST_LEN            = 56,
    BIT_OFFSET_DATA_READ_RESPONSE_STATUS        = 24,
    BIT_OFFSET_DATA_READ_RESPONSE_LEN           = 28,
    BIT_OFFSET_DATA_READ_RESPONSE_DATA_64       = 32,
    BIT_OFFSET_DATA_READ_RESPONSE_DATA_32       = 64,
    BIT_OFFSET_DATA_READ_RESPONSE_DATA_16       = 80,
    BIT_OFFSET_DATA_READ_RESPONSE_DATA_8        = 88,
    BIT_OFFSET_DEBUG_OPCODE                     = 24,
    BIT_OFFSET_DEBUG_DATA_WRITE_REQUEST_LEN     = 28,
    BIT_OFFSET_DEBUG_DATA_WRITE_REQUEST_ADDR    = 32,
    BIT_OFFSET_DEBUG_DATA_WRITE_REQUEST_DATA_32 = 64,
    BIT_OFFSET_DEBUG_DATA_WRITE_REQUEST_DATA_16 = 80,
    BIT_OFFSET_DEBUG_DATA_WRITE_REQUEST_DATA_8  = 88,
    BIT_OFFSET_DEBUG_DATA_WRITE_RESPONSE_STATUS = 28,
    BIT_OFFSET_DEBUG_DATA_READ_REQUEST_LEN      = 28,
    BIT_OFFSET_DEBUG_DATA_READ_REQUEST_ADDR     = 32,
    BIT_OFFSET_DEBUG_DATA_READ_RESPONSE_STATUS  = 28,
    BIT_OFFSET_DEBUG_DATA_READ_RESPONSE_LEN     = 32,
    BIT_OFFSET_DEBUG_DATA_READ_RESPONSE_DATA_32 = 64,
    BIT_OFFSET_DEBUG_DATA_READ_RESPONSE_DATA_16 = 80,
    BIT_OFFSET_DEBUG_DATA_READ_RESPONSE_DATA_8  = 88,
    BIT_OFFSET_EXT_OPCODE                       = 24,
    BIT_OFFSET_MSG_STATUS_CODE                  = 28,
    BIT_OFFSET_MESSAGE                          = 32,

    /*vmlook*/
    BIT_OFFSET_VM_LOOKUP_BUFFER_OFFSET	        = 34,
    BIT_OFFSET_VM_LOOKUP_OFFSET_READ_OR_WRITE   =33


};
/*/ opcodes*/
enum {
    OPCODE_VM_LOOKUP_REQUEST   = 1,
    OPCODE_VM_LOOKUP_RESPONSE  = 2,
    OPCODE_VM_WRITEBACK        = 3,
    OPCODE_DATA_WRITE          = 4,
    OPCODE_DATA_WRITE_REQUEST  = 5,
    OPCODE_DATA_WRITE_RESPONSE = 6,
    OPCODE_DATA_READ_REQUEST   = 7,
    OPCODE_DATA_READ_RESPONSE  = 8,
    OPCODE_EXTENDED            = 9,
    OPCODE_STREAM              = 10,
    OPCODE_DEBUG               = 11
};
enum {
    VM_LOOKUP_TYPE_NO_OFFSET = 0,
    VM_LOOKUP_TYPE_OFFSET = 1
};
/**
 * The transaction bus data format is given in
 * http://cognidox/vdocs/CS-129670-SP-LATEST.pdf
 * This describes the format from a digital perspective where
 * registers are filled from the most significant bit downwards.
 * The register bit position definitions from trb.h need these
 * macros to set and get fields from the transactions by translating
 * between the digital view and C code.
 */
#define TRB_SET_FIELD(msg, offset, size, value)   \
                msg[(offset)/8] |= ((value) & ((1<<size)-1)) << ((8-size) -((offset) & 7))
#define TRB_GET_FIELD(msg, offset, size)    \
                ((msg[(offset)/8] >> ((8-size) - ((offset) & 7))) & ((1 << size)-1))

#if 0
int hydra_submsg_setup(struct hydra_isp_network *isp_network);
int hydra_submsg_shutdown(struct hydra_isp_network *isp_network);
void hydra_submsg_from_host_send(struct hydra_isp_network *isp_network,
				  struct hydra_mbuf        *mbuf);

void hydra_submsg_ctrl_send(struct hydra_isp_network *isp_network,
			     struct hydra_mbuf        *mbuf);

#endif
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_SUBMSG_H */
