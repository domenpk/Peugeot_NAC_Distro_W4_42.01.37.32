/*
 * Hydra drivers -- UART HIF driver (UART management).
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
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

#ifndef HYDRA_UART_HIF_COMMON_GEN_H
#define HYDRA_UART_HIF_COMMON_GEN_H
#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/mbuf.h>
#include <hydra/queue.h>
#include <oska/all.h>
#include <hydra/hif.h>
#include <oska/trace.h>
#include <hydra/uart_hif_common_def.h>

/* defines */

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
#define IOCTL_UHIF_NAME_OF_THE_PORT UART_HIF_BASE_CODE+1
/*
 * IOCTL code used to send UART configuration parameters
 *
 */
#define IOCTL_UHIF_PORT_CONFIGURATIONS UART_HIF_BASE_CODE+2
/*
 * IOCTL code that an application might use to set transport channel to HCI
 *
 */
#define IOCTL_UHIF_CHANNEL_HCI UART_HIF_BASE_CODE+3
/*
 * IOCTL code that an application might use to set transport channel to ACL
 *
 */
#define IOCTL_UHIF_CHANNEL_ACL UART_HIF_BASE_CODE+4
/*
 * IOCTL code that an application might use to set transport channel to SCO
 *
 */
#define IOCTL_UHIF_CHANNEL_SCO UART_HIF_BASE_CODE+6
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
    BCSP,
    H4,
    NO_PROTO
};


/* This hif driver will use this structure to configure UART */
struct termios_common {
        unsigned short c_iflag;         /* input mode flags */
        unsigned short c_oflag;         /* output mode flags */
        unsigned short c_cflag;         /* control mode flags */
        unsigned short c_lflag;         /* local mode flags */
        unsigned char c_line;           /* line discipline */
        unsigned char c_cc[NCC];        /* control characters */
};

struct hydra_uart_hif;
/* Hydra framework functions */
/**
 * uart_hif_read_complete is called When a msg is ready for delivery to upper layers.
 *
 * @param buffer Received from bcsp, length of data
 *
 * @param length Length of data
 *
 * @return void
 */
int uart_hif_read_complete(unsigned char* buf, unsigned int length, unsigned char chan, struct hydra_uart_hif *_this);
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
int uart_hif_setup(struct hydra_hif* hif,struct hydra_service* service, const uint8_t* hif_info, size_t hif_info_len);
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
void uart_hif_tx_msg_q_clean(struct hydra_uart_hif *this_hif);
int start_next_packet( struct hydra_uart_hif *uhif);

/* A recvd msg from chip */
typedef struct recv_msg_node
{
    struct os_list_node node;
    unsigned char* msg;
    unsigned int len;
}recv_msg_node;

struct hydra_uart_q {
    struct os_list_node node;
    /**
     * Requests that are waiting from an mbuf to be queued.  These
     * requests will always be to-host.
     */
    struct os_list pending_recv_msg_node;

    struct hydra_q *q;
};
/* A recvd mbuf from enqueue */
typedef struct tx_mbuf_node
{
    struct os_list_node node;
    char* data;
    struct hydra_hif *hif;
    unsigned char chan;
    unsigned int len;
    struct hydra_mbuf* mbuf;
    struct hydra_q *q;
}tx_mbuf_node;

/* How to pass the termios structure information to UART */
struct uart_hif_config_data
{
        unsigned long ctl_code;
        unsigned long length;
        unsigned char* data; /* For any standard IOCTL, this is struct termios as defined in termios.h of linux */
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
struct hydra_uart_hif
{
        int conid;                                      /* connection id obtained from hydra */
        struct hydra_hif *hif;                          /* hydra hif context */
        bool uart_higher_msg_delivered;                 /* when a msg is ready this flag is used */
        os_spinlock_t read_spin_lock;                   /* syncronize */
		os_spinlock_t recv_buff_spin_lock;				/* syncronize access to pending_recv_msg_node */
        os_mutex_t read_mutex;                          /* Mutex to sync read thread*/
        os_thread_t read_thread;                        /* thread infrastructure */
        os_thread_t write_thread;                       /* thread infrastructure */
        bool reader_thread_running;                     /* flags */
        bool writer_thread_running;                     /* flags */
        bool uart_running;                              /* flags */
        enum hydra_uart_hif_state state;                /*state of driver*/
        bool run;
        bool already_writing;                           /* If the Xmit path is busy? */
        struct uart_proto *proto;
        void* CsrUartInstanceData;                      /* protocol stack corresponding to this HIF */
        char rx_uart_queue[QUEUE_SIZE+10];              /* RX data queue */
        char tx_uart_queue[QUEUE_SIZE+10];              /* Tx data queue */
        struct os_list tx_mbuf_list;                    /* to store all recvd tx mbufs */
        void* tty;                                      /* Platform specific place holders */
        void* rx_isr_queue;                             /* Platform specific place holders */
        void* tx_block;                                 /* Platform specific place holders */
        struct hydra_service *bt_service;
        struct hydra_hif_driver * hif_drv;
        struct os_list hard_qs;
        int num_qs;
};

struct uart_proto {
    enum hydra_uart_protocol id;
    int (*init)(struct hydra_uart_hif *uhif);
    void (*exit)(struct hydra_uart_hif *uhif);
    uint32_t (*TxMsgSend)(unsigned char *buf, unsigned int buflen, unsigned char chan, void *InstanceData);
    uint32_t (*RxBytesDeliver)(unsigned char *buf, unsigned int len, void *InstanceData);
};

int uart_proto_init(struct uart_proto *p);
int uart_proto_exit(struct uart_proto *p);
#define UART_MAX_PROTO 1
#define UART_PROTO BCSP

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
bool UartDrv_Tx(const char* thedata, unsigned len, unsigned* bytes_written, struct hydra_uart_hif* this_hif);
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

bool UartDrv_Rx(struct hydra_uart_hif* this_hif, unsigned char* thedata, unsigned len, unsigned* bytes_written);
/**
 * Configure UART connection
 *
 * @param this_hif -  uart context structure
 *
 * @param data - configuration data as defined in common.h for UART HIF
 *
 * @return true on success false on failure
 */
bool UartDrv_Configure(struct hydra_uart_hif* this_hif, struct uart_hif_config_data* data);
/**
 * Start the UART connection
 *
 * @param uart context structure
 *
 * @return true on success false on failure
 */
bool UartDrv_Start(struct hydra_uart_hif* this_hif);
/**
 * Stop the UART.
 *
 * @param this_hif uart context structure
 *
 * @return nothing
 */
void UartDrv_Stop(struct hydra_uart_hif* this_hif);
/**
 * Rx poll thread starter
 *
 * @param uart context structure
 *
 * @return success 0 or failure non-0
 */
int UartDrv_StartReader(struct hydra_uart_hif* this_hif);

/* Definitions for transport channels */

/* Send primitive on a unreliable channel */
#define TRANSPORT_UNRELIABLE_CHANNEL         (0)

/* Send primitive on a reliable channel */
#define TRANSPORT_RELIABLE_CHANNEL           (1)

#define TRANSPORT_CHANNEL_BCCMD              (2)
#define TRANSPORT_CHANNEL_HQ                 (3)
#define TRANSPORT_CHANNEL_DM                 (4)
#define TRANSPORT_CHANNEL_HCI                (5)
#define TRANSPORT_CHANNEL_ACL                (6)
#define TRANSPORT_CHANNEL_SCO                (7)
#define TRANSPORT_CHANNEL_L2CAP              (8)
#define TRANSPORT_CHANNEL_RFCOMM             (9)
#define TRANSPORT_CHANNEL_SDP                (10)
#define TRANSPORT_CHANNEL_DFU                (12)
#define TRANSPORT_CHANNEL_VM                 (13)
#define TRANSPORT_CHANNEL_VENDOR             (14)

/* Defines for setting/resetting the msb of the handle for downstream/upstream primitives */
#define TRANSPORT_HANDLE_ON_CHIP_FLAG_SET    (0x8000)
#define TRANSPORT_HANDLE_ON_CHIP_FLAG_RESET  (0x7FFF)

/* Definitions of transport types */
#define TRANSPORT_TYPE_UNKNOWN               (0x0)
#define TRANSPORT_TYPE_BCSP                  (0x1)
#define TRANSPORT_TYPE_USB                   (0x2)
#define TRANSPORT_TYPE_H4_UART               (0x3) /* Unsupported - Use the H4DS protocol */
#define TRANSPORT_TYPE_H5_THREE_WIRE         (0x6) /* Unsupported - Use the BCSP protocol */
#define TRANSPORT_TYPE_H4_DS                 (0x7)
#define TRANSPORT_TYPE_TYPE_A                (0x8)
#define TRANSPORT_TYPE_PIPE                  (0x9)
#define TRANSPORT_TYPE_RAW                   (0xA) /* Raw - internal usage only */
#define TRANSPORT_TYPE_H4_I                  (0xB)
#define TRANSPORT_TYPE_BLUEZ                 (0xC) /* BlueZ raw socket/device */

void *CsrHciTransportCreate(void *type);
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
#define   CS_MASK5   0000000
#define   CS_MASK6   0000020
#define   CS_MASK7   0000040
#define   CS_MASK8   0000060
#define C2STOP_BIT  0000100
#define ENABLE_RECEIVER   0000200
#define PARITY_ENABLE  0000400
#define PARITY_ODD  0001000
#define LOWER_MODEM_CTRL_PROCESS_CLOSE   0002000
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
#define USE_STICK_PARITY    010000000000          /* mark or space (stick) parity */
#define HARDWARE_FLOWCTRL_EN   020000000000          /* flow control */
#endif
