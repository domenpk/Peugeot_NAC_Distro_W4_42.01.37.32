/*
 * TrB userspace interface header file
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
#ifndef _TRB_USERSPACEIF_H
#define _TRB_USERSPACEIF_H

/* All the open application lists */
struct trb_open_app_list {
	struct list_head        app_list;

	struct file             *file;

	unsigned char           subsys_block_src_id; /* 4bits of Sub-System block source ID */
	unsigned char           tag;                 /* 4bits general purpose tag field */
	int                     read_filter;         /* Combination of subsys_dst_id, subsys_block_dst_id & tag - 12bits */
	size_t                  id_handle;           /* TrB Mux Connection handle */
	struct pcietrb_timeouts qs_timeouts;         /* Quicksilver timeouts */
};


/* trb receive buffer list */
struct trb_rx_buffer {
	struct list_head buff_list;

	void             *buf;  // this is for Quicksilver

	void             *hw;   // pointer to struct pcie_trb_hwinfo(Quicksilver)

	struct urb       *urb;  // this is for Sonic

	void             *dev;  //pointer to struct usb_trb(Sonic)

	uint             pos;   // This is for Sonic

	__u8             status;

	unsigned char    subsys_dst_id;

	unsigned char    subsys_block_dst_id;

	int              read_filter;

	__u8             is_buf_served; //This flag bit0 is set to 1 once the buffer is given to application; bit1 is set to 1 once the buffer is given to logger

	struct timeval   st_time;       /* Start time stamp for rx packet */

	int              txnReceived;

	__u8             *isbufserved;   //This flag bit0 is set to 1 once the buffer is given to application; bit1 is set to 1 once the buffer is given to logger
};

/* TrB User-if main data structure */
struct trb_uif_struct {
	struct trb_device *trb_device;
	struct list_head  recv_buff_list;      /* Receive buffer list */
	struct list_head  free_buff_list;      /* Available buffer list */
	struct list_head  open_app_list;       /* Open applications filter stuff */
};

/* buffer status */
enum {
	TRB_BUFSTAT_UNINITIALIZED = 0,
	TRB_BUFSTAT_AVAILABLE,
	TRB_BUFSTAT_INPROGRESS,
	TRB_BUFSTAT_READY,
};

/* TrB Bus Transaction Specification */
#define TRB_OPCODE_INDEX 0
#define TRB_OPCODE_MASK 0xF0

#define TRB_SUBSYSTEM_SRC_ID_INDEX 0
#define TRB_SUBSYSTEM_SRC_ID_MASK 0x0F

#define TRB_SUBSYSTEM_BLOCK_SRC_ID_INDEX 1
#define TRB_SUBSYSTEM_BLOCK_SRC_ID_MASK 0xF0

#define TRB_SUBSYSTEM_DST_ID_INDEX 1
#define TRB_SUBSYSTEM_DST_ID_MASK 0x0F

#define TRB_SUBSYSTEM_BLOCK_DST_ID_INDEX 2
#define TRB_SUBSYSTEM_BLOCK_DST_ID_MASK 0xF0

#define TRB_TAG_INDEX 2
#define TRB_TAG_MASK 0x0F

#define TRB_READ_FILTER_INDEX 2
#define INVALID_TRB_READ_FILTER -1

#define INVALID_TRB_ID_HANDLE -1

#define MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS 0x10
#define INVALID_SUB_SYS_BLOCK_DST_ID 0xFF
#define INVALID_SUB_SYS_DST_ID 0xFF

#define MAX_TRB_PACKET_LEN      12
/* For Rx direction only. Set to zero in transmit buffer. */
#define HTTB_TIMESTAMP_LEN  4
#define TRB_MAX_TAG_CNT 0x10
#define TRB_INVALID_TAG_VALUE 0xFF
#define TRB_INVALID_SUBSYSTEM_BLOCK_SRC_ID 0xFF

#define PCIE_TRB_MAX_RX_BUF_CNT 8192 //0x10000 // running the spiutil readblock and writeblock commands performing lot of transactions on the bus, that's why increased this buffer size to capture all the transactions
#define NUM_USB_TRB_RX_BUFFERS 100

#define TRB_BUF_GIVEN_TO_APPLICATION 0x01
#define TRB_BUF_GIVEN_TO_LOGGER 0x02
#define TRB_BUF_GIVEN_TO_APP_AND_LOGGER 0x03

/*#define FUNCTION_TRANCE*/
#ifdef FUNCTION_TRANCE
#define FUNC_IN()     printk("---> Enter %s()\n", __func__)
#define FUNC_OUT()    printk("<--- Exit %s()\n", __func__)
#else
#define FUNC_IN()
#define FUNC_OUT()
#endif
/*#define IMPORTANT_DEBUG*/
/*#define DEBUG_BUILD*/
#ifdef DEBUG_BUILD
#define IMPORTANT_DEBUG
#define trb_print    printk
#else
#define trb_print(...)
#endif

#ifdef IMPORTANT_DEBUG
#define trb_imp_print    printk
#else
#define trb_imp_print(...)
#endif

int trb_userif_open(struct file *file, unsigned int subsys_block_src_id, struct trb_uif_struct *trb_uif);
int trb_userif_close(struct file *file, struct trb_uif_struct *trb_uif);
unsigned char get_trb_subsys_block_src_id(struct list_head *head, struct file *file);
HYD_STATUS trb_userif_write(struct file *file, unsigned char subsys_src_id, unsigned char subsys_block_src_id, unsigned char tag, void *buf, struct trb_uif_struct *trb_uif);
int get_trb_read_filter(struct list_head *head, struct file *file);
ssize_t trb_userif_read(struct file *file, int read_filter, struct trb_rx_buffer **buf, struct trb_uif_struct *trb_uif, unsigned char is_it_for_logger, signed long timeout);
void move_the_served_buffer_to_free_list(struct trb_uif_struct *trb_uif, __u8 is_logger_running);
int trb_userif_free_open_app_list(struct list_head *head);
uint list_size(struct list_head *list);
void set_trb_timeouts(struct list_head *head, struct file *file, struct pcietrb_timeouts *timeouts);
void get_trb_timeouts(struct list_head *head, struct file *file, struct pcietrb_timeouts *timeouts);

#endif
