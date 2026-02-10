/*
 * Hydra drivers -- UART HIF driver (UART management).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *
 * This is common file across linux and windows. The functions here used by the hydra driver.
 * The functions here can only call platform specific calls for UART functions.
 * The platform specific calls should be of the format UartDrv_*()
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

#ifndef HYDRA_UART_HIF_COMMON_H
#define HYDRA_UART_HIF_COMMON_H
#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/mbuf.h>
#include <hydra/queue.h>
#include <oska/all.h>
#include <hydra/hif.h>
#include "../bcsp/csr_abcsp.h"
#include <oska/trace.h>
#include <hydra/uart_hif_common_def.h>

/* defines */
#define TYPEDEF typedef
#define DEFAULT_PORT_NAME "/dev/ttyS0"
#define DEFAULT_PORT_NAME_LEN 10
#define QUEUE_SIZE 9000
#define Q_MAPPED 1
#define Q_UNMAPPED 0
/*
 * Custom defined start of IOCTL codes
 *
 */
#define UART_HIF_BASE_CODE 0x0001
/*
 * IOCTL code used to communicate name of the port to be opened (ex ttyS0)
 *
 */
#define IOCTL_UHIF_NAME_OF_THE_PORT (UART_HIF_BASE_CODE + 1)
/*
 * IOCTL code used to send UART configuration parameters
 *
 */
#define IOCTL_UHIF_PORT_CONFIGURATIONS (UART_HIF_BASE_CODE + 2)
/*
 * IOCTL code that an application might use to set transport channel to HCI
 *
 */
#define IOCTL_UHIF_CHANNEL_HCI (UART_HIF_BASE_CODE + 3)
/*
 * IOCTL code that an application might use to set transport channel to ACL
 *
 */
#define IOCTL_UHIF_CHANNEL_ACL (UART_HIF_BASE_CODE + 4)
/*
 * IOCTL code that an application might use to request to start BCSP
 *
 */
#define IOCTL_UHIF_CHANNEL_SCO (UART_HIF_BASE_CODE + 6)
/*
 * IOCTL code that an application might use to request to start BCSP
 *
 */
#define IOCTL_UHIF_START_BCSP (UART_HIF_BASE_CODE + 5)
/*
 * MAX size of an Rx msg
 *
 */
#define UART_HIF_MAX_RX_MSG 1024
/*
 * HCI internal value
 *
 */
#define CHANNEL_HCI 0x0
/*
 * ACL internal value
 *
 */
#define CHANNEL_SCO 0x2
/*
 * ACL internal value
 *
 */

#define CHANNEL_ACL 0x1
/*
 * Custom defined start of IOCTL codes
 *
 */

#define NCC 8

/* We could dynamically switch between BCSP and any other protocol (when that support is added) */
enum hydra_uart_protocol {
	BCSP, H4
};

/* This hif driver will use this structure to configure UART */
struct termios_common {
	unsigned short c_iflag;         /* input mode flags */
	unsigned short c_oflag;         /* output mode flags */
	unsigned short c_cflag;         /* control mode flags */
	unsigned short c_lflag;         /* local mode flags */
	unsigned char  c_line;          /* line discipline */
	unsigned char  c_cc[NCC];       /* control characters */
};

struct hydra_uart_hif;
/* Hydra framework functions */
/**
 * uart_hif_read_complete is called When a BCSP msg is ready for delivery to upper layers.
 *
 * @param buffer Received from bcsp, length of data
 *
 * @param length Length of data
 *
 * @return void
 */
void uart_hif_read_complete(unsigned char *buf, unsigned int length, unsigned char chan, struct hydra_uart_hif *_this);
/**
 * Hydra calls set up soon after huart hif registers with hydra.
 *
 * @param hif - hydra framework's hif context for this hif
 *
 * @param service - hydra framework service driver context
 *
 * @param info - data containing configuration parameters for UART
 *
 * @return Success- 0 or failure non-0
 */
int uart_hif_setup(struct hydra_hif *hif, struct hydra_service *service, const uint8_t *hif_info, size_t hif_info_len);
/**
 * Shutdown the hif
 *
 * @param hif - hydra framework's this hif context
 *
 * @param service - hydra framework's service driver context
 *
 * @return Nothing
 */
void uart_hif_shutdown(struct hydra_hif *hif, struct hydra_service *service);
/**
 * Performe a Tx or Rx
 *
 * @param hif - hydra framework's this hif context
 *
 * @param q - hydra framework's mapped queues
 *
 * @param mbuf - buffer structure that hold data
 *
 * @return Success or failure
 */
bool uart_hif_enqueue(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf);
/**
 * Cancel routine
 *
 * @param hydra hif,  Rx or Tx queue, data in the mbuf
 *
 * @return Success or failure
 */
bool uart_hif_cancel(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf, enum hydra_mbuf_status status);
/**
 * Request hif to map it's queues to that of hydra
 *
 * @param hydra hif, Rx or Tx queue
 *
 * @return Success-0
 */
int uart_hif_map_q(struct hydra_hif *hif, struct hydra_q *q);
/**
 * Request hif to unmap it's queues
 *
 * @param hydra hif, Rx or Tx queue
 *
 * @return nothing
 */
void uart_hif_unmap_q(struct hydra_hif *hif, struct hydra_q *q);
/**
 * Send down a HCI transaction
 *
 * @param buf - data to send
 *
 * @param buflen - length of data
 *
 * @return True
 */
bool hydra_uart_hif_protocol_send(unsigned char *buf, unsigned int buflen, unsigned char chan, struct hydra_uart_hif *_this);
/**
 * Send down an ACL transaction
 *
 * @param buf - data to send
 *
 * @param buflen - length of data
 *
 * @return True
 */
bool hydra_uart_hif_protocol_send_acl(unsigned char *buf, unsigned int buflen);

/* A recvd msg from chip */
TYPEDEF struct recv_msg_node {
	struct os_list_node node;
	unsigned char       *msg;
	unsigned int        len;
} recv_msg_node;

/* A recvd mbuf from enqueue */
TYPEDEF struct recv_mbuf_node {
	struct os_list_node node;
	struct hydra_mbuf   *mbuf;
	struct hydra_hif    *hif;
	unsigned int        len;
} recv_mbuf_node;

/* A recvd mbuf from enqueue */
TYPEDEF struct tx_mbuf_node {
	struct os_list_node node;
	char                *data;
	struct hydra_hif    *hif;
	unsigned char       chan;
	unsigned int        len;
	struct hydra_mbuf   *mbuf;
	struct hydra_q      *q;
} tx_mbuf_node;

/* How to pass the termios structure information to UART */
struct uart_hif_config_data {
	unsigned long ctl_code;
	unsigned long length;
	unsigned char *data; /* For any standard IOCTL, this is struct termios as defined in termios.h of linux */
};
/*TODO : check where all these states needs to be updated*/
enum hydra_uart_hif_state {
	HYDRA_UART_HIF_INIT,
	HYDRA_UART_HIF_STARTED,
	HYDRA_UART_HIF_CONFIGURED,
	HYDRA_UART_HIF_MAPPED,
	HYDRA_UART_HIF_SHUTDOWN
};
/* Context for UART HIF */
struct hydra_uart_hif {
	int                       conid;                          /* connection id obtained from hydra */
	struct hydra_hif          *hif;                           /* hydra hif context */
	bool                      bcsp_higher_msg_delivered;      /* when a bcsp msg is ready this flag is used */
	os_spinlock_t             read_spin_lock;                 /* syncronize */
	os_spinlock_t             rx_spin_lock;                   /* syncronize */
	os_mutex_t                read_mutex;                     /* Mutex to sync read thread*/
	os_thread_t               read_thread;                    /* thread infrastructure */
	os_thread_t               write_thread;                   /* thread infrastructure */
	bool                      reader_thread_running;          /* flags */
	bool                      writer_thread_running;          /* flags */
	bool                      abcsp_running;                  /* flags */
	enum hydra_uart_hif_state state;                          /*state of driver*/
	bool                      run;
	bool                      already_writing;                /* If the Xmit path is busy? */
	struct os_list            hci_list;                       /* to store all recvd hci msgs */
	struct os_list            sco_list;                       /* to store all recvd sco msgs */
	struct os_list            acl_list;                       /* to store all recvd acl msgs */
	struct os_list            vendor_list;                    /* to store all recvd vendor msgs */
	struct os_list            bccmd_list;                     /* to store all recvd bccmd msgs */
	struct os_list            hq_list;                        /* to store all recvd hq msgs */
	struct os_list            dm_list;                        /* to store all recvd dm msgs */
	struct os_list            l2cap_list;                     /* to store all recvd l2cap msgs */
	struct os_list            rfcomm_list;                    /* to store all recvd rfcomm msgs */
	struct os_list            sdp_list;                       /* to store all recvd sdp msgs */
	struct os_list            dfu_list;                       /* to store all recvd dfu msgs */
	struct os_list            vm_list;                        /* to store all recvd vm msgs */
	struct os_list            hci_mbuf_list;                  /* to store all recvd hci mbufs */
	struct os_list            sco_mbuf_list;                  /* to store all recvd sco mbufs */
	struct os_list            acl_mbuf_list;                  /* to store all recvd acl mbufs */
	struct os_list            vendor_mbuf_list;               /* to store all recvd vendor mbufs */
	struct os_list            bccmd_mbuf_list;                /* to store all recvd bccmd mbufs */
	struct os_list            hq_mbuf_list;                   /* to store all recvd hq mbufs */
	struct os_list            dm_mbuf_list;                   /* to store all recvd dm mbufs */
	struct os_list            l2cap_mbuf_list;                /* to store all recvd l2cap mbufs */
	struct os_list            rfcomm_mbuf_list;               /* to store all recvd rfcomm mbufs */
	struct os_list            sdp_mbuf_list;                  /* to store all recvd sdp mbufs */
	struct os_list            dfu_mbuf_list;                  /* to store all recvd dfu mbufs */
	struct os_list            vm_mbuf_list;                   /* to store all recvd vm mbufs */
	struct os_list            tx_mbuf_list;                   /* to store all recvd tx mbufs */
	abcsp                     CsrAbcspInstanceData;           /* BCSP stack corresponding to this HIF */
	char                      rx_uart_queue[QUEUE_SIZE + 10]; /* RX data queue */
	char                      tx_uart_queue[QUEUE_SIZE + 10]; /* Tx data queue */
	void                      *tty;                           /* Platform specific place holders */
	void                      *rx_isr_queue;                  /* Platform specific place holders */
	void                      *tx_block;                      /* Platform specific place holders */
	struct hydra_service      *bt_service;
	struct hydra_hif_driver   *hif_drv;
	int                       hci_q;
	int                       acl_q;
	int                       sco_q;
	int                       vendor_q;
	int                       bccmd_q;
	int                       hq_q;
	int                       dm_q;
	int                       l2cap_q;
	int                       rfcomm_q;
	int                       sdp_q;
	int                       dfu_q;
	int                       vm_q;
};

/* Platform functions */
/**
 * Perform a single Tx transaction.
 *
 * @param this_hif      - UART HIF context
 *
 * @param thedata       - buffer
 *
 * @param len           - size of the buffer
 *
 * @param bytes_Written - bytes written/read
 *
 * @return Return true/false (asynchronous)
 */
bool UartDrv_Tx(const char *thedata, unsigned len, unsigned *bytes_written, struct hydra_uart_hif *this_hif);
/**
 * Perform a single Rx transaction.
 *
 * @param this_hif      - UART HIF context
 *
 * @param thedata       - buffer
 *
 * @param len           - size of the buffer
 *
 * @param bytes_Written - bytes written/read
 *
 * @return Return true (asynchronous)
 */

bool UartDrv_Rx(struct hydra_uart_hif *this_hif, unsigned char *thedata, unsigned len, unsigned *bytes_written);
/**
 * Configure UART connection
 *
 * @param this_hif -  uart context structure
 *
 * @param data - configuration data as defined in common.h for UART HIF
 *
 * @return true on success false on failure
 */
bool UartDrv_Configure(struct hydra_uart_hif *this_hif, struct uart_hif_config_data *data);
/**
 * Start the UART connection
 *
 * @param uart context structure
 *
 * @return true on success false on failure
 */
bool UartDrv_Start(struct hydra_uart_hif *this_hif);
/**
 * Stop the UART.
 *
 * @param this_hif uart context structure
 *
 * @return nothing
 */
void UartDrv_Stop(struct hydra_uart_hif *this_hif);
/**
 * Perform a single Rx using BCSP
 *
 * @param this_hif - hydra uart hif context, with buffer and length
 *
 * @param buffer - buffer to read data into
 *
 * @param length - size of the buffer
 *
 * @return bytes read, function blocks until successful or timeout
 */
int UartDrv_ReadOneBcspMsg(struct hydra_uart_hif *this_hif, char *buffer, size_t length);
/**
 * Rx poll thread starter
 *
 * @param uart context structure
 *
 * @return success 0 or failure non-0
 */
int UartDrv_StartReader(struct hydra_uart_hif *this_hif);


int UartDrv_ReadOneBcspMsgDrv(struct hydra_uart_hif *this_hif, char *buffer, size_t length);

int start_next_packet(struct hydra_uart_hif *uhif);

void drain_all_lists(struct hydra_uart_hif *this_hif);
/* We will redefine these here because the termios.h is not available in windows */
#define BAUD_MASK   0010017
#define  BAUD_0     0000000         /* hang up */
#define  BAUD_50    0000001
#define  BAUD_75    0000002
#define  BAUD_110   0000003
#define  BAUD_134   0000004
#define  BAUD_150   0000005
#define  BAUD_200   0000006
#define  BAUD_300   0000007
#define  BAUD_600   0000010
#define  BAUD_1200  0000011
#define  BAUD_1800  0000012
#define  BAUD_2400  0000013
#define  BAUD_4800  0000014
#define  BAUD_9600  0000015
#define  BAUD_19200 0000016
#define  BAUD_38400 0000017
#define EXTERNAL_A B19200
#define EXTERNAL_B B38400
#define CHAR_SIZE_MASK   0000060
#define   CS_MAKS5   0000000
#define   CS_MASK6   0000020
#define   CS_MASK7   0000040
#define   CS_MASK8   0000060
#define C2STOP_BIT  0000100
#define ENABLE_RECEIVER   0000200
#define PARITY_ENABLE  0000400
#define PARITY_ODD  0001000
#define LOWER_MODEL_CTRL_PROCESS_CLOSE   0002000
#define IGNORE_MODEM_CONTROL  0004000
#define BAUD_EXTENDED_MASK 0010000
#define    BAUD57_6K 0010001
#define   BAUD115_2K 0010002
#define   BAUD230_4K 0010003
#define   BAUD460_8K 0010004
#define   BAUD500K 0010005
#define   BAUD576K 0010006
#define   BAUD921_6K 0010007
#define  BAUD1000K 0010010
#define  BAUD1152K 0010011
#define  BAUD1500K 0010012
#define  BAUD2000K 0010013
#define  BAUD2500K 0010014
#define  BAUD3000K 0010015
#define  BAUD3500K 0010016
#define  BAUD4000K 0010017
#define INPUT_BAUD_MASK    002003600000  /* input baud rate (not used) */
#define USE_STICK_PARITY    010000000000  /* mark or space (stick) parity */
#define HARDWARE_FLOWCTRL_EN   020000000000  /* flow control */

#undef TYPEDEF
#endif
