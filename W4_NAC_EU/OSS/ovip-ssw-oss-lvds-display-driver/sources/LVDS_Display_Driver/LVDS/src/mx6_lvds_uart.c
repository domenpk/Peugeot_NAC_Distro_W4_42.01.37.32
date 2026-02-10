/*
 *  LVDS Driver Wave2_5: Custom UART device for Freescale IMX6Q LVDS display driver
 *  For more details look to LVDS_Network_Layer design object under LVDS_MessageScheduler.
 *
 *  Based on:
 *  1. drivers/char/serial.c, by Linus Torvalds, Theodore Ts'o.
 *  2. imx.c ( Driver for Motorola IMX serial ports )
 *  Author: Sascha Hauer <sascha@saschahauer.de>
 *  Copyright (C) 2004 Pengutronix
 *  Copyright (C) 2009 emlix GmbH
 *  Author: Fabian Godehardt (added IrDA support for iMX)
 *  3. mx6.h
 *  Copyright (C) 2011-2012 Freescale Semiconductor, Inc. All Rights Reserved.
 *
 *  mx6_lvds_uart.c (lvds uart real time driver)
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *  History of changes:
 *  Date                Author                          Reason
 *  25.03.2015          Olivia Popa                     Merge on WAVE2_5 from WAVE1_5
 *  20.02.2015          Ionut Lismanu                   Removed sleeping function called from invalid context (OvipRbt#30166)
 *  12.10.2014          Andrei Zanoaga                  patched for kernel 3.10 (no device tree)
 *  07.11.2014          Olivia Popa                     Merge on WAVE1_5 from SOP2
 *  04.11.2014          Aboobacker Siddiq               Changed UART Port for NAC RCC CN board   
 *  30.10.2014          Cosmin Vrinceanu                Decreased interrupt load
 *  29.10.2014          Alexandru OANA                  Merge from SOP1 into SOP2
 *  23.10.2014          Mihaela Carp                    OvipRbt#23596: SOP2:LVDS: dump register content of UART driver & serializer at startup
 *  08.10.2014          Andrei Zanoaga                  workaround for rx hang
 *  31.07.2014          A.Zanoaga/I.Frunza              Added support for 500000bps
 *  28.07.2014          Alexandru OANA                  Splitted logging ID ranges
 *  30.04.2014          Andrei Zanoaga                  added wakeups inside spin lock
 *  04.04.2014          Andrei Zanoaga                  minor changes in error reporting for uart init
 *  09.12.2013          Andrei Zanoaga                  minor changes
 *  25.11.2013          Andrei Zanoaga                  Made send/receive request intreruptible for debug reasons. Fix hang that occurs while ISR & HRT ISR are processed toghether.
 *  13.06.2013          A.Zanoaga/I.Frunza              inhibit preemption while copying send/receive buffers and while taking data from hardware buffers
 *  15.04.2013          Ionut Frunza                    initialize spin_lock objects before use
 *  25.03.2013          Ionut Frunza                    Small bug fixes
 *  13.03.2013          Ionut Frunza                    First version
 *
 */
#include <linux/version.h>
#include <asm/io.h>
#include <asm/atomic.h>
#include <asm/param.h>
#include <stdbool.h>
#include <linux/sched.h>
#include <linux/interrupt.h>
#include <linux/circ_buf.h>
#include <linux/delay.h>
#include <linux/completion.h>
#include <linux/spinlock.h>
#include <linux/ktime.h>
#include <linux/semaphore.h>
#include "mx6_lvds_uart.h"
#include "lvds_trace.h"

#define MXC_INT_UART3_ANDED     60
#define AIPS2_ARB_BASE_ADDR     0x02100000
#define ATZ2_BASE_ADDR          AIPS2_ARB_BASE_ADDR
#define AIPS2_OFF_BASE_ADDR     (ATZ2_BASE_ADDR + 0x80000)
#define UART3_BASE_ADDR         (AIPS2_OFF_BASE_ADDR + 0x6C000)
#define MX6Q_UART3_BASE_ADDR    UART3_BASE_ADDR
#define UART4_BASE_ADDR         (AIPS2_OFF_BASE_ADDR + 0x70000)
#define MX6Q_UART4_BASE_ADDR    UART4_BASE_ADDR
/* Added by Vishal and Aboo for rebaselining */
#define MXC_INT_UART4_ANDED     61
#define cpu_is_mx1()            (0)




/**********************************************************************************************************************
* Local defines, macros, constants and type definitions.
**********************************************************************************************************************/

#define DEBUG_LVDS_UART

/* debug */
#define LOG_UART_REGS_1                                 ( LOG_START_MX6UART_DRV + 1 )
#define LOG_UART_REGS_2                                 ( LOG_START_MX6UART_DRV + 2 )
#define LOG_UART_REGS_3                                 ( LOG_START_MX6UART_DRV + 3 )
#define LOG_UART_REGS_4                                 ( LOG_START_MX6UART_DRV + 4 )
#define LOG_UART_REGS_TEXT                              " %i  %i  %i  %i "
#define LOG_UART_THREADS_SEND                           ( LOG_START_MX6UART_DRV + 5 )
#define LOG_UART_THREADS_RECEIVE                        ( LOG_START_MX6UART_DRV + 6 )
#define LOG_UART_THREADS_UART_RECV_TH_BLOCKED_TEXT      "URECV_TH_BLK %i "
#define LOG_UART_THREADS_UART_SEND_TH_BLOCKED_TEXT      "USEND_TH_BLK %i "
#define LOG_UART_THREADS_UART_RECV_UNEXPECTED_TEXT      "URECV_UNEXP_ %i "
#define LOG_UART_THREADS_UART_SEND_UNEXPECTED_TEXT      "USEND_UNEXP_ %i "
#define LOG_UART_MISC_LOGGING                           ( LOG_START_MX6UART_DRV + 7 )
#define LOG_UART_MISC_LOGGING_PORT_NO_TEXT              "UART DRVER v %i "
#define LOG_UART_MISC_LOGGING_FAIL_MX6_UART_CTRL_TEXT   "FAIL_MX6_CTR %i "
#define LOG_UART_MISC_LOGGING_FAIL_IRQ_REQ_TEXT         "FAIL_IRQ_REQ %i "
#define LOG_UART_PRINT_REGS                             ( LOG_START_MX6UART_DRV + 8 )
#define LOG_UART_RECEIVER_REG                           "UART_RECEIVE %i "
#define LOG_UART_TRANSM_REG                             "UART_TRANSM_ %i "
#define LOG_UART_CTLR_REG_1                             "UART_CTRL_1_ %i "
#define LOG_UART_CTLR_REG_2                             "UART_CTRL_2_ %i "
#define LOG_UART_CTLR_REG_3                             "UART_CTRL_3_ %i "
#define LOG_UART_CTLR_REG_4                             "UART_CTRL_4_ %i "
#define LOG_UART_FIFO_CTLR_REG                          "UART_FIFO_CT %i "
#define LOG_UART_STATUS_REG_1                           "UART_STATUS1 %i "
#define LOG_UART_STATUS_REG_2                           "UART_STATUS2 %i "
#define LOG_UART_ESC_CHAR_REG                           "UART_ESC_CHR %i "
#define LOG_UART_ESC_TIMET_REG                          "UART_ESC_TMR %i "
#define LOG_UART_BRM_INC_REG                            "UART_BRM_INC %i "
#define LOG_UART_BRM_MOD_REG                            "UART_BRM_MOD %i "
#define LOG_UART_BR_CNT_REG                             "UART_BR_CNT_ %i "
#define LOG_UART_ONE_MS_REG                             "UART_ONE_MS_ %i "
#define LOG_UART_UART_TEST_REG                          "UART_TEST_RG %i "




/* Register definitions */
/* taken from original serial driver imx.c */
#define URXD0 0x0U  /* Receiver Register */
#define URTX0 0x40U /* Transmitter Register */
#define UCR1  0x80U /* Control Register 1 */
#define UCR2  0x84U /* Control Register 2 */
#define UCR3  0x88U /* Control Register 3 */
#define UCR4  0x8cU /* Control Register 4 */
#define UFCR  0x90U /* FIFO Control Register */
#define USR1  0x94U /* Status Register 1 */
#define USR2  0x98U /* Status Register 2 */
#define UESC  0x9cU /* Escape Character Register */
#define UTIM  0xa0U /* Escape Timer Register */
#define UBIR  0xa4U /* BRM Incremental Register */
#define UBMR  0xa8U /* BRM Modulator Register */
#define UBRC  0xacU /* Baud Rate Count Register */
#define MX2_ONEMS 0xb0U /* One Millisecond register */
#define UTS (cpu_is_mx1() ? 0xd0U : 0xb4U) /* UART Test Register */

/* UART Control Register Bit Fields.*/
#define  URXD_CHARRDY    (1<<15)
#define  URXD_ERR        (1<<14)
#define  URXD_OVRRUN     (1<<13)
#define  URXD_FRMERR     (1<<12)
#define  URXD_BRK        (1<<11)
#define  URXD_PRERR      (1<<10)
#define  UCR1_ADEN       (1<<15) /* Auto detect interrupt */
#define  UCR1_ADBR       (1<<14) /* Auto detect baud rate */
#define  UCR1_TRDYEN     (1<<13) /* Transmitter ready interrupt enable */
#define  UCR1_IDEN       (1<<12) /* Idle condition interrupt */
#define  UCR1_ICD_REG(x) (((x) & 3) << 10) /* idle condition detect */
#define  UCR1_RRDYEN     (1<<9)     /* Recv ready interrupt enable */
#define  UCR1_RDMAEN     (1<<8)     /* Recv ready DMA enable */
#define  UCR1_IREN       (1<<7)     /* Infrared interface enable */
#define  UCR1_TXMPTYEN   (1<<6)     /* Transimitter empty interrupt enable */
#define  UCR1_RTSDEN     (1<<5)     /* RTS delta interrupt enable */
#define  UCR1_SNDBRK     (1<<4)     /* Send break */
#define  UCR1_TDMAEN     (1<<3)     /* Transmitter ready DMA enable */
#define  MX1_UCR1_UARTCLKEN  (1<<2)     /* UART clock enabled, mx1 only */
#define  UCR1_ATDMAEN    (1<<2)  /* Aging DMA Timer Enable */
#define  UCR1_DOZE       (1<<1)     /* Doze */
#define  UCR1_UARTEN     (1<<0)     /* UART enabled */
#define  UCR2_ESCI          (1<<15) /* Escape seq interrupt enable */
#define  UCR2_IRTS       (1<<14) /* Ignore RTS pin */
#define  UCR2_CTSC       (1<<13) /* CTS pin control */
#define  UCR2_CTS        (1<<12) /* Clear to send */
#define  UCR2_ESCEN      (1<<11) /* Escape enable */
#define  UCR2_PREN       (1<<8)  /* Parity enable */
#define  UCR2_PROE       (1<<7)  /* Parity odd/even */
#define  UCR2_STPB       (1<<6)     /* Stop */
#define  UCR2_WS         (1<<5)     /* Word size */
#define  UCR2_RTSEN      (1<<4)     /* Request to send interrupt enable */
#define  UCR2_ATEN       (1<<3)  /* Aging Timer Enable */
#define  UCR2_TXEN       (1<<2)     /* Transmitter enabled */
#define  UCR2_RXEN       (1<<1)     /* Receiver enabled */
#define  UCR2_SRST      (1<<0)     /* SW reset */
#define  UCR3_DTREN      (1<<13) /* DTR interrupt enable */
#define  UCR3_PARERREN   (1<<12) /* Parity enable */
#define  UCR3_FRAERREN   (1<<11) /* Frame error interrupt enable */
#define  UCR3_DSR        (1<<10) /* Data set ready */
#define  UCR3_DCD        (1<<9)  /* Data carrier detect */
#define  UCR3_RI         (1<<8)  /* Ring indicator */
#define  UCR3_TIMEOUTEN  (1<<7)  /* Timeout interrupt enable */
#define  UCR3_RXDSEN     (1<<6)  /* Receive status interrupt enable */
#define  UCR3_AIRINTEN   (1<<5)  /* Async IR wake interrupt enable */
#define  UCR3_AWAKEN     (1<<4)  /* Async wake interrupt enable */
#define  MX1_UCR3_REF25      (1<<3)  /* Ref freq 25 MHz, only on mx1 */
#define  MX1_UCR3_REF30      (1<<2)  /* Ref Freq 30 MHz, only on mx1 */
#define  MX2_UCR3_RXDMUXSEL     (1<<2)  /* RXD Muxed Input Select, on mx2/mx3 */
#define  UCR3_INVT       (1<<1)  /* Inverted Infrared transmission */
#define  UCR3_BPEN       (1<<0)  /* Preset registers enable */
#define  UCR4_CTSTL_SHF  10      /* CTS trigger level shift */
#define  UCR4_CTSTL_MASK 0x3F    /* CTS trigger is 6 bits wide */
#define  UCR4_INVR       (1<<9)  /* Inverted infrared reception */
#define  UCR4_ENIRI      (1<<8)  /* Serial infrared interrupt enable */
#define  UCR4_WKEN       (1<<7)  /* Wake interrupt enable */
#define  UCR4_REF16      (1<<6)  /* Ref freq 16 MHz */
#define  UCR4_IDDMAEN    (1<<6)  /* DMA IDLE Condition Detected */
#define  UCR4_IRSC       (1<<5)  /* IR special case */
#define  UCR4_TCEN       (1<<3)  /* Transmit complete interrupt enable */
#define  UCR4_BKEN       (1<<2)  /* Break condition interrupt enable */
#define  UCR4_OREN       (1<<1)  /* Receiver overrun interrupt enable */
#define  UCR4_DREN       (1<<0)  /* Recv data ready interrupt enable */
#define  UFCR_RXTL_SHF   0       /* Receiver trigger level shift */
#define  UFCR_RFDIV      (7<<7)  /* Reference freq divider mask */
#define  UFCR_RFDIV_REG(x)    (((x) < 7 ? 6 - (x) : 6) << 7)
#define  UFCR_TXTL_SHF   10      /* Transmitter trigger level shift */
#define  UFCR_DCEDTE     (1<<6)
#define  USR1_PARITYERR  (1<<15) /* Parity error interrupt flag */
#define  USR1_RTSS       (1<<14) /* RTS pin status */
#define  USR1_TRDY       (1<<13) /* Transmitter ready interrupt/dma flag */
#define  USR1_RTSD       (1<<12) /* RTS delta */
#define  USR1_ESCF       (1<<11) /* Escape seq interrupt flag */
#define  USR1_FRAMERR    (1<<10) /* Frame error interrupt flag */
#define  USR1_RRDY       (1<<9)     /* Receiver ready interrupt/dma flag */
#define  USR1_TIMEOUT    (1<<7)     /* Receive timeout interrupt status */
#define  USR1_RXDS       (1<<6)     /* Receiver idle interrupt flag */
#define  USR1_AIRINT     (1<<5)     /* Async IR wake interrupt flag */
#define  USR1_AWAKE      (1<<4)     /* Aysnc wake interrupt flag */
#define  USR2_ADET       (1<<15) /* Auto baud rate detect complete */
#define  USR2_TXFE       (1<<14) /* Transmit buffer FIFO empty */
#define  USR2_DTRF       (1<<13) /* DTR edge interrupt flag */
#define  USR2_IDLE       (1<<12) /* Idle condition */
#define  USR2_IRINT      (1<<8)     /* Serial infrared interrupt flag */
#define  USR2_WAKE       (1<<7)     /* Wake */
#define  USR2_RTSF       (1<<4)     /* RTS edge interrupt flag */
#define  USR2_TXDC       (1<<3)     /* Transmitter complete */
#define  USR2_BRCD       (1<<2)     /* Break condition */
#define  USR2_ORE        (1<<1)     /* Overrun error */
#define  USR2_RDR        (1<<0)     /* Recv data ready */
#define  UTS_FRCPERR     (1<<13) /* Force parity error */
#define  UTS_LOOP        (1<<12) /* Loop tx and rx */
#define  UTS_TXEMPTY     (1<<6)     /* TxFIFO empty */
#define  UTS_RXEMPTY     (1<<5)     /* RxFIFO empty */
#define  UTS_TXFULL      (1<<4)     /* TxFIFO full */
#define  UTS_RXFULL      (1<<3)     /* RxFIFO full */
#define  UTS_SOFTRST     (1<<0)     /* Software reset */

#define UART4_MODNAME                      "UART4-LVDS"

/* this values corresponds to particular UART clocks   */
/* The following examples show how to determine what values are to be programmed into
 * UBIR and UBMR for a given reference frequency and desired baud rate. The following
 * equation can be used to help determine these values:
 * BaudRate = Ref Freq /(16*(UBMR + 1)/(UBIR + 1))     */
#define UBIR_115200_UART_BAUD                   0x000001f7U
#define UBMR_115200_UART_BAUD                   0x00000c34U
#define UBIR_9600_UART_BAUD                     0x00000029U
#define UBMR_9600_UART_BAUD                     0x00000c34U
#define UFCR_DIV_7                              0x00000300U
#define T_BYTE_115200_8E1                       96U
/* Ref Freq = 80MHz/7. module_clock is 80MHz */
#define UBIR_500000_UART_BAUD                   0x00001116U
#define UBMR_500000_UART_BAUD                   0x00001869U
#define T_BYTE_500000_8E1                       22U


/* default TXTL: A maskable interrupt is generated whenever the
 * data level in the TxFIFO falls below the selected threshold */
#define TXTL                                 2U

/*  Controls the threshold at which a maskable interrupt is generated by the
 *  RxFIFO. A maskable interrupt is generated whenever the data level in the RxFIFO
 *  reaches the selected  threshold */
#define RXTL                                 1U

/*  Maximum receiver trigger level threshold at which a maskable interrupt is
 *  generated by the RxFIFO */
#define MAX_RXTL                             24U

#define CLEAR_UFCR_RXTL                      0xFFFFFFC0U

#define RX_RING_OVERRUN                      0x200U
#define LS_BYTE_MASK                         0xFFU

/* is used to mask error flags for each received byte 00110110 read from URXD
 * from LSB to MSB: RX_RING_OVVERUN, PRERR, FRMERR RXFIFO_OVRRUN */
#define URXD_ERROR_FLAGS                     0x3600U

/* MXC_INT_UART4_ANDED is defined in mach/mx6.h   */
#define MX6Q_IRQ_UART4                       (MXC_INT_UART4_ANDED)

#define LVDS1_UART_PORT                      4

/* NAC RCC CN using UART 4 for LVDS 1 */
#define LVDS1_UART_BASE_ADDR	(MX6Q_UART4_BASE_ADDR)

/* macros taken from serial_core.h,  */
#define circ_buf_empty(circ)                ((circ)->head == (circ)->tail)
#define circ_buf_clear(circ)                ((circ)->head = (circ)->tail = 0)

#define LVDS_ERR_UART_WRITE_TIMEOUT         (LVDS_UART_ERR + 2)

#define US_TO_NS(x)                         ((x) * 1000L)


/* RX and TX ring buffers must have a size equal with power of 2
 * in order to work correctly the ring buffer reading and writing logic */
/* the size of the circular bufferused for UART TX  */
#define UART_TX_SIZE                         256U

/* 2 bytes are taken from URXD register
 * the MSB contains some flags like parity error, frame error
 * and the LSB is the actual received data  */
#define RX_ENTRY_SIZE                        2U

/* RX and TX ring buffers must have a size equal with power of 2
 * in order to work correctly the ring buffer reading and writing logic */
/* for received bytes, we have to store the actual data
 * and additional information regarding parity error, buffer overrun, frame error */
#define UART_RX_SIZE                         (UART_TX_SIZE * RX_ENTRY_SIZE)

#define IS_POWER_OF_2(x) ( !((x) & ((x)-1)) && ((x)>0) )


#if ( (!IS_POWER_OF_2(UART_TX_SIZE)) || (!IS_POWER_OF_2(UART_RX_SIZE)) )
    #error "Ring buffer size must be power of 2, otherwise ring buffer logic won't work"
#endif

/* completion_reason is used to distinguish between a completion from rx-tx interrupt
 * or a completion caused by the expiration of the tx_timer/ rx_timer */
typedef enum {
    NO_COMPLETION                   = 0,
    COMPLETION_BY_TIMEOUT       = 2,
    COMPLETION_BY_EVENT         = 4
} completion_reason;

#define SECONDS(X)              ((X)/1000000U)
#define HERTZ(SEC)                  ((SEC)*HZ)

struct mx6_uartdev
{
    void*            port_membase;
    struct completion       tx_completion;
    completion_reason       tx_completion_reason;
    wait_queue_head_t        rx_completion;
    completion_reason       rx_completion_reason;
    struct circ_buf         txRingBuffer;
    struct semaphore        uart_send_sem;
    struct circ_buf         rxRingBuffer;
    struct semaphore        uart_read_sem;
    unsigned int            rx_count;
    spinlock_t              port_rx_lock;
    spinlock_t              port_tx_lock;
    unsigned int            frame_err;
    unsigned int            parity_err;
    unsigned int            buf_overrun;
    unsigned int            port_no;
    unsigned int            tx_ring_size;
    unsigned int            rx_ring_size;

};





/**********************************************************************************************************************
* Local module variables
**********************************************************************************************************************/

static char                            txBuffer[UART_TX_SIZE]             = {0};
static char                            rxBuffer[UART_RX_SIZE]             = {0};
static atomic_t                        uart_initialized                   = {0};
static struct mx6_uartdev              mx6_uart4_port                     =
{
	.port_membase           = 0,
    .tx_completion_reason   =  NO_COMPLETION,
    .rx_completion_reason   =  NO_COMPLETION,
    .txRingBuffer           = {txBuffer, 0, 0},
    .rxRingBuffer           = {rxBuffer, 0, 0},
    .rx_count               = 0,
    .frame_err              = 0,
    .parity_err             = 0,
    .buf_overrun            = 0,
    .port_no                = LVDS1_UART_PORT,
    .tx_ring_size           = UART_TX_SIZE,
    .rx_ring_size           = UART_RX_SIZE,
};

static struct hrtimer rx_threshold_timer;

unsigned int g_uart_interrupt 	  = MX6Q_IRQ_UART4;
unsigned int g_uart4_base_address = MX6Q_UART4_BASE_ADDR;

/**********************************************************************************************************************
* Prototypes for file local functions (see implementation for description)
**********************************************************************************************************************/

static inline completion_reason getCompletionReason(void);
static int mx6q_uart_controller_config(const struct mx6_uartdev * sport);
static enum hrtimer_restart tx_timer_expired(struct hrtimer* timer);
static enum hrtimer_restart rx_timer_expired(struct hrtimer* timer);
static inline void mx6_stop_uart_tx( void* uart_port_membase);
static inline void mx6_start_uart_tx( void* uart_port_membase);
static irqreturn_t imx_rxint(struct mx6_uartdev* sport);
static irqreturn_t imx_txint(struct mx6_uartdev* sport);
static irqreturn_t imx6_uart4_isr( int irq, void *devinfo);
static enum hrtimer_restart rx_threshold_timer_callback(struct hrtimer* rx_th_timer);




/**********************************************************************************************************************
* Function implementation
**********************************************************************************************************************/

// TODO: to be later updated to reflect coding data
volatile int mx6_uart_get_drv_mode = UART3_MODE;




/**
* @brief   Returns the number or received bytes from the driver start
* @param   none
* @return  number of received bytes
*/
int mx6_uart_get_rx_count(void)
{
    int                 rxcount   = 0;
    struct mx6_uartdev  *sport    = &mx6_uart4_port;
    unsigned long       flags;
    /* enter critical section  -------------------------------- */
    spin_lock_irqsave(&(sport->port_rx_lock), flags);
    rxcount = sport->rx_count;
    /* exit critical section  -------------------------------- */
    spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

    return rxcount;
}

/**
* @brief       Fills the output parameters with the current number of parity errors, frame errors and the number of RX FIFO overruns
* @param[out]  parity_err_count   pointer the number of parity errors
* @param[out]  frame_err_count    pointer the number of frame errors
* @param[out]  overrun_count      pointer the number of RX FIFO overruns
* @return      0 in case of success, -1 otherwise
*/
int mx6_uart_get_rx_errors(int * parity_err_count, int * frame_err_count, int *overrun_count)
{
    int                 retval   = 0;
    struct mx6_uartdev  *sport    = &mx6_uart4_port;
    unsigned long       flags;

    if( (NULL == parity_err_count) || (NULL == frame_err_count) || (NULL == overrun_count) )
    {
        retval = -1;
    }
    else
    {
        /* enter critical section  -------------------------------- */
        spin_lock_irqsave(&(sport->port_rx_lock), flags);
        *parity_err_count = sport->parity_err;
        *frame_err_count  = sport->frame_err;
        *overrun_count    = sport->buf_overrun;
        /* exit critical section  -------------------------------- */
        spin_unlock_irqrestore(&(sport->port_rx_lock), flags);
        retval = 0;
    }
    return retval;
}


/**
* @brief      Callback function called when tx_timer expires.
* @param[in]  timer   pointer the timer that expired
* @return     HRTIMER_NORESTART (one shot timer)
* @note       It triggers the tx_completion to signal the transmission timeout.
*/
static enum hrtimer_restart tx_timer_expired(struct hrtimer* timer)
{
    struct mx6_uartdev *sport   = &mx6_uart4_port;
    unsigned long       flags;
    /* enter critical section  -------------------------------- */
    spin_lock_irqsave(&(sport->port_tx_lock), flags);
    if(NO_COMPLETION ==  sport->tx_completion_reason )
    {
        /* complete the tx_completion only if not already done by the UART tx event */
        complete(&(sport->tx_completion));
    }
    sport->tx_completion_reason |= COMPLETION_BY_TIMEOUT;
    /* exit critical section  -------------------------------- */
    spin_unlock_irqrestore(&(sport->port_tx_lock), flags);

    return HRTIMER_NORESTART;
}


/**
* @brief      Callback function called when rx_timer expires.
* @param[in]  timer   pointer to timer that expired
* @return     HRTIMER_NORESTART (one shot timer)
* @note       It triggers the rx_completion to signal the receiving timeout.
*/
static enum hrtimer_restart rx_timer_expired(struct hrtimer* timer)
{
    struct mx6_uartdev *sport   = &mx6_uart4_port;
    unsigned long       flags;

    /* enter critical section  -------------------------------- */
    spin_lock_irqsave(&(sport->port_rx_lock), flags);
    sport->rx_completion_reason |= COMPLETION_BY_TIMEOUT;   /* set. will be checked by the thread to see if timeout occured together with intrerupt */

    wake_up(&(sport->rx_completion));     /* as seen in sched.c complete implementation */
    /* exit critical section  -------------------------------- */

    spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

    return HRTIMER_NORESTART;
}


/**
* @brief      Stops the uart transmission by disabling the TXFIFO empty interrupt.
* @param[in]  uart_port_membase uart port
* @return     none
*/
static inline void mx6_stop_uart_tx( void* uart_port_membase)
{
        unsigned long ucr1;

        /* disable TX empty interrupt */
        ucr1 = readl(uart_port_membase + UCR1);
        ucr1 &= ~UCR1_TXMPTYEN;
        writel(ucr1, uart_port_membase + UCR1);
}


/**
 * @brief      Starts the uart transmission by enabling the TXFIFO empty interrupt.
 * @param[in]  uart_port_membase uart port
 * @return     none
 */
static inline void mx6_start_uart_tx( void* uart_port_membase)
{
        unsigned long ucr1;

        /* enable TX empty interrupt */
        ucr1 = readl(uart_port_membase + UCR1);
        ucr1 |= UCR1_TXMPTYEN;
        writel(ucr1, uart_port_membase + UCR1);

}


/**
 * @brief      Handles the bytes received in RXFIFO by copying them into RX ring buffer
 * @param[in]  sport   pointer to device structure
 * @return     IRQ_HANDLED
 * @note       The function does not sleep. safe to be called in interrupt context.
 */
static inline irqreturn_t imx_rxint(struct mx6_uartdev* sport)
{
    /* No need to check *sport pinter. The caller ensures the pointer is correct */
    struct circ_buf    *pRxRngBuf      = &(sport->rxRingBuffer);
    unsigned int        urxd;
    unsigned long       flags;
    unsigned int        fifo_read_counter =  0;

   /* enter critical section  -------------------------------- */
   spin_lock_irqsave(&(sport->port_rx_lock), flags);

    while (readl(sport->port_membase + USR2) & USR2_RDR)
    {
        sport->rx_count++;
        /*
        *  OvipRbt#20000: unexpected rx hang at startup reproduced only on 3.2.7.
        *  The CPU does not clear the USR2_RDR flag when the buffer should be empty.
        *  This workaround is not allowing a RX read that is bigger than the size of RX fifo.
        */
        // TODO: check uart init sequence
        fifo_read_counter++;
        if (33 == fifo_read_counter) /* 33 = rx fifosize + 1 */
        {
            break;
        }
        /* read the current received byte together with its error flags */
        urxd = readl(sport->port_membase + URXD0);


        /* unlikely will tell to the compiler to optimize the code for 'else' branch */
        if (unlikely(urxd & URXD_ERR))
        {
            if (urxd & URXD_PRERR)
            {
                sport->parity_err++;
            }
            if (urxd & URXD_FRMERR)
            {
                sport->frame_err++;
            }
            if (urxd & URXD_OVRRUN)
            {
                sport->buf_overrun++;
            }
        }

        if( ((pRxRngBuf->head + RX_ENTRY_SIZE) & (sport->rx_ring_size - 1)) == pRxRngBuf->tail)
        {
            /* if the ring buffer is full discard the current entry(2 bytes) on tail in order
             * to make space for the received byte */
            pRxRngBuf->tail = (pRxRngBuf->tail + RX_ENTRY_SIZE) & (sport->rx_ring_size - 1);
            /* use UART reserved bit 9 to signal the rx ring buffer overrun */
            urxd |= RX_RING_OVERRUN;
        }

        /* on the first position, write the additional received data byte(error flags )*/
        pRxRngBuf->buf[pRxRngBuf->head] = (char)((urxd & URXD_ERROR_FLAGS) >> 8);
        /* update head before writing to buffer because head might be equal to sport->rx_ring_size - 1 */
        pRxRngBuf->head = (pRxRngBuf->head + 1) & (sport->rx_ring_size - 1);

        /* on the second position, write the received data byte */
        pRxRngBuf->buf[pRxRngBuf->head] = (char)(urxd & LS_BYTE_MASK);
        pRxRngBuf->head = (pRxRngBuf->head + 1) & (sport->rx_ring_size - 1);

        barrier();
    }


    sport->rx_completion_reason |= COMPLETION_BY_EVENT;


    wake_up(&(sport->rx_completion));

    /* exit critical section  -------------------------------- */
    spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

    return IRQ_HANDLED;
}

/**
* @brief      Callback function called when rx_threshold_timer expires.
* @param[in]  timer   pointer to timer that expired
* @return     HRTIMER_NORESTART (one shot timer)
* @note       Sets the RXTL to default value
*/
static enum hrtimer_restart rx_threshold_timer_callback(struct hrtimer* rx_th_timer)
{
    struct mx6_uartdev *sport = &mx6_uart4_port;
    unsigned long       ufcr  = 0;
    unsigned long       flags;

    spin_lock_irqsave(&(sport->port_rx_lock), flags);
    /* set the Transmitter Trigger Level to default value*/
    ufcr = readl(sport->port_membase + UFCR);
    /*clear the current RXTL*/
    ufcr &= CLEAR_UFCR_RXTL;
    ufcr |= RXTL;
    writel(ufcr, sport->port_membase + UFCR);
    spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

    return HRTIMER_NORESTART;
}

/**
 * @brief      Handles the  bytes to be transmitted by copying them from TX ring buffer to TX FIFO.
 * @param[in]  sport   pointer to device structure
 * @return     IRQ_HANDLED
 * @note       The function does not sleep. safe to be called in interrupt context.
 */
static inline irqreturn_t imx_txint(struct mx6_uartdev* sport)
{

    unsigned long       flags;
    /* bTxCompleted: when true, the waiting task need to be informed about completion  */
    bool                bTxCompleted      = false;
    struct circ_buf    *pTxRngBuf         = &(sport->txRingBuffer);
    bool                tx_ring_buf_empty = false;
    /* No need to check *sport pinter. The caller ensures the pointer is correct */

    /* enter critical section  -------------------------------- */
    spin_lock_irqsave(&(sport->port_tx_lock), flags);

    tx_ring_buf_empty = circ_buf_empty(pTxRngBuf);

    if (tx_ring_buf_empty)
    {
        /* TXTL =  2: TX interrupt is generated whenever the
         * data level in the TxFIFO falls below the TXTL, which means that
         * before stopping the transmission (in case of ring buffer empty), there
         * will remain one byte in TXFIFO to be transmitted without SW intervention.
         * The waiting task will be informed with with maximum (TXTL -1)*T_transmission_byte
         * before actual finish of the transfer at physical layer */
        mx6_stop_uart_tx(sport->port_membase);
        bTxCompleted = true;
    }

    while ( !tx_ring_buf_empty && !(readl(sport->port_membase + UTS) & UTS_TXFULL) )
    {
        writel(pTxRngBuf->buf[pTxRngBuf->tail], sport->port_membase + URTX0);
        pTxRngBuf->tail = (pTxRngBuf->tail + 1) & (sport->tx_ring_size - 1);

        /* update loop exit condition*/
        tx_ring_buf_empty =  circ_buf_empty(pTxRngBuf);

        /* memory barrier used to tell the compiler not to take fallowing variables from cache */
        barrier();
    }

    if (true == bTxCompleted)
    {
         if (NO_COMPLETION ==  sport->tx_completion_reason)
         {
            complete(&(sport->tx_completion));
         }
         sport->tx_completion_reason |= COMPLETION_BY_EVENT;
    }


    /* exit critical section  -------------------------------- */
    spin_unlock_irqrestore(&(sport->port_tx_lock), flags);
    return IRQ_HANDLED;
}



/**
 * @brief      Interrupt service routine that handles the UART interrupts.
 * @param[in]  irq
 * @param[in]  devinfo   pointer to device structure
 * @return     IRQ_HANDLED
 * @note       The function must not sleep since it is called from interrupt context.
 */
static irqreturn_t imx6_uart4_isr( int irq, void *devinfo)
{

    unsigned int sts;
    struct mx6_uartdev *sport = (struct mx6_uartdev*)devinfo;
    irqreturn_t         retval =  IRQ_NONE;

    if(NULL != sport)
    {
        sts = readl(sport->port_membase + USR1);

        if (sts & USR1_RRDY)
        {
            retval = imx_rxint(sport);
        }

        if ((sts & USR1_TRDY) &&
            (readl(sport->port_membase + UCR1) & UCR1_TXMPTYEN))
        {
           retval = imx_txint(sport);
        }
        /* Asynchronous WAKE Interrupt Flag. Indicates that a falling edge was detected on the RXD pin. Clear
         * AWAKE by writing 1 to it. Writing 0 to AWAKE has no effect.
         * 0 No falling edge was detected on the RXD Serial pin
         * 1 A falling edge was detected on the RXD Serial pin  */
        if (sts & USR1_AWAKE)
        {
            writel(USR1_AWAKE, sport->port_membase + USR1);
            retval = IRQ_HANDLED;
        }
    }
    return retval;


}

/**
* @brief   Gets Thread Wakeup reason
* @param   none
* @return  completion reason
*/
static inline completion_reason getCompletionReason(void)
{
unsigned long         flags;
completion_reason cRet = NO_COMPLETION;
struct mx6_uartdev    *sport      = &mx6_uart4_port;

spin_lock_irqsave(&(sport->port_rx_lock), flags);
cRet = sport->rx_completion_reason;
spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

return cRet;
}

/**
 * @brief Read data from UART driver internal buffer in blocking or none blocking mode.
 *
 * @param[in, out]  read_buf          pointer to read buffer
 * @param[in]       len               the length to be read
 * @param[in]       read_timeout_us   the timeout for read opperation in microseconds
 *                                    or 0 in case of noneblocking read
 * @param[out]      error_flags       accumulated RX error flags with possible values:
 *                  RX_FLAG_RING_OVERRUN, RX_FLAG_PRERR, RX_FLAG_FRMERR, RX_FLAG_FIFO_OVVERUN
 *                  or a combination of these flags.
 *                  for example if RX_FLAG_PRERR is set, at least one byte in read buffer
 *                  had parity error
 * @return          the number of actual read bytes or negative value in case of error,
 *                  -EINVAL: parameters are invalid
 */
int mx6_uart4_receive(char *read_buf, int len, unsigned long read_timeout_us,unsigned int *error_flags)
{
    struct mx6_uartdev    *sport      = &mx6_uart4_port;
    struct circ_buf       *pRxRngBuf  = &(sport->rxRingBuffer);
    ktime_t               rx_ktime;
    int                   rxbuf_idx   = 0;
    bool                  rx_timeout  = false;                         /* indicates a read timeout */
    bool                  ring_empty  = false;
    unsigned long         flags;
    unsigned long         ufcr        = 0;
    signed int iWaitResult;

    /* must be static since the pointer is passed to the timer expiration callback */
    static struct hrtimer rx_timer;

    static bool   rx_timer_initialized      = false;

    if( (NULL == read_buf) || (NULL == error_flags) || (len <= 0) )
    {
        return -EINVAL;
    }
    else
    {

        (void)hrtimer_cancel(&rx_threshold_timer);

        spin_lock_irqsave(&(sport->port_rx_lock), flags);
        ufcr = readl(sport->port_membase + UFCR);
        /*clear the current RXTL*/
        ufcr &= CLEAR_UFCR_RXTL;

        if ((UART3_SOP2  == mx6_uart_get_drv_mode)         &&
            (read_timeout_us >= (len * T_BYTE_500000_8E1)))
        {
            if (len <= MAX_RXTL)
            {
                ufcr |= len;
            }
            else
            {
                ufcr |= MAX_RXTL;
            }
        }
        else if ((UART3_SOP1  == mx6_uart_get_drv_mode)    &&
            (read_timeout_us >= (len * T_BYTE_115200_8E1)))
        {
            if (len <= MAX_RXTL)
            {
                ufcr |= len;
            }
            else
            {
                ufcr |= MAX_RXTL;
            }
        }
        else
        {
            ufcr |= RXTL;
        }
        writel(ufcr, sport->port_membase + UFCR);
        spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

        if ((UART3_SOP2  == mx6_uart_get_drv_mode)         &&
            (read_timeout_us >= (len * T_BYTE_500000_8E1)))
        {
            rx_ktime = ktime_set( 0, US_TO_NS(len * T_BYTE_500000_8E1));
            hrtimer_start(&rx_threshold_timer, rx_ktime, HRTIMER_MODE_REL );
        }
        else if ((UART3_SOP1  == mx6_uart_get_drv_mode)    &&
            (read_timeout_us >= (len * T_BYTE_115200_8E1)))
        {
            rx_ktime = ktime_set( 0, US_TO_NS(len * T_BYTE_115200_8E1));
            hrtimer_start(&rx_threshold_timer, rx_ktime, HRTIMER_MODE_REL );
        }

    }

    down(&(sport->uart_read_sem));

    /* at first call init the tx_timer structure  */
    if(false == rx_timer_initialized)
    {
        hrtimer_init( &rx_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
        rx_timer.function = &rx_timer_expired;
        rx_timer_initialized = true;
    }

    /* in case of blocking UART read, initialize the rx_completion, and start the rx_timer */
    if( 0 != read_timeout_us)
    {
        rx_ktime = ktime_set( 0, US_TO_NS(read_timeout_us));
        /* reset the completion reasson */

     spin_lock_irqsave(&(sport->port_rx_lock), flags);
        sport->rx_completion_reason = NO_COMPLETION;
     spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

        hrtimer_start(&rx_timer, rx_ktime, HRTIMER_MODE_REL );

    }

    /* This loop will be executed only once in case of none -blocking read
     * For the blocking case, it will be executed as many time as the rx_timer allows
     * until read_buf contains the number of bytes requested */
    while((false == rx_timeout) && (rxbuf_idx < len))
    {

        /* we are still in time (the time set by the rx_timer)
         * the loop will be executed only once in case of none blocking call
         * read_buf is not filled yet with the expected len
         * if there are some bytes to be read from rx ring buffer, copy them into read_buf */

        /* enter critical section  -------------------------------- */
        spin_lock_irqsave(&(sport->port_rx_lock), flags);

        ring_empty = circ_buf_empty(pRxRngBuf);

        while ((!ring_empty) && (rxbuf_idx < len ))
        {
            /* if rx circular buffer  is not empty, extract data from it */
            /* accumulate the errors for all read bytes  */
            *error_flags          |= pRxRngBuf->buf[pRxRngBuf->tail];
            pRxRngBuf->tail       = (pRxRngBuf->tail + 1) & (sport->rx_ring_size - 1);
            read_buf[rxbuf_idx]   = pRxRngBuf->buf[pRxRngBuf->tail];
            pRxRngBuf->tail       = (pRxRngBuf->tail + 1) & (sport->rx_ring_size - 1);
            rxbuf_idx ++;

        /* update loop exit condition*/
            ring_empty = circ_buf_empty(pRxRngBuf);
        }
     /* exit critical section  -------------------------------- */
    spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

        if(0 == read_timeout_us)
        {
            /* when pRxRngBuf is empty, there is no time left to wait for further bytes to fill read_buf
             * set the timeout loop exit condition and return the actual read bytes  */
            rx_timeout = true;
        }
        else /*(0 != read_timeout_us) - blocking read */
        {
            /* read_buf not filled yet with the expected len and pRxRngBuf is empty
             * block until read_buf will be filled with expected len or until rx_timer expires  */
            if(ring_empty && (rxbuf_idx < len ))
            {
                /* wait for completion: triggered by rx_timer or by rxint the first one */
                iWaitResult = wait_event_interruptible_timeout(sport->rx_completion,(getCompletionReason()  != NO_COMPLETION) ,(HERTZ(SECONDS(read_timeout_us) +1 )));
                if (iWaitResult == 0)
          {
            LVDS_TRACE(LOG_UART_THREADS_RECEIVE, LOG_DEBUG(LOG_UART_THREADS_RECEIVE),( makeLog16_12_4(LOG_UART_THREADS_UART_RECV_TH_BLOCKED_TEXT, sport->rx_completion_reason) ),LOG_MAX(sizeof(LOG_UART_THREADS_UART_RECV_TH_BLOCKED_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            spin_lock_irqsave(&(sport->port_rx_lock), flags);
            sport->rx_completion_reason = COMPLETION_BY_TIMEOUT;
            spin_unlock_irqrestore(&(sport->port_rx_lock), flags);
          }
          else if (iWaitResult < 0 )
          {
            LVDS_TRACE(LOG_UART_THREADS_RECEIVE, LOG_DEBUG(LOG_UART_THREADS_RECEIVE),( makeLog16_12_4(LOG_UART_THREADS_UART_RECV_UNEXPECTED_TEXT, iWaitResult) ),LOG_MAX(sizeof(LOG_UART_THREADS_UART_RECV_UNEXPECTED_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            spin_lock_irqsave(&(sport->port_rx_lock), flags);
            sport->rx_completion_reason = COMPLETION_BY_TIMEOUT;
            spin_unlock_irqrestore(&(sport->port_rx_lock), flags);
          }
                /* check the reason of the completion: rx_timer or rxint  */
                /* enter critical section  -------------------------------- */
                spin_lock_irqsave(&(sport->port_rx_lock), flags);

                if(COMPLETION_BY_TIMEOUT == (COMPLETION_BY_TIMEOUT &  sport->rx_completion_reason) )
                {
                    /* rx_timer expired, there is no time to wait for the remianing bytes. exit the loop*/
                    rx_timeout = true;
                }
                else /* completed by rx event - new byte(s) received and are ready to be copied */
                {
                    /* reset completion reason
                     * for the next read_buf filling loop  */
                    sport->rx_completion_reason = NO_COMPLETION;
                }

               /* exit critical section  -------------------------------- */
                spin_unlock_irqrestore(&(sport->port_rx_lock), flags);

                if(false ==  rx_timeout)
                {
                    // TODO check if the completion need to be re-initialized
                    /*init_completion(&(sport->rx_completion));*/
                }
            }
            /* else:  (pRxRngBuf empty or not) && (rxbuf_idx == len ) - read_buf filled  */
            else if  ( rxbuf_idx == len)
            {
                (void)hrtimer_cancel(&rx_timer);
                (void)hrtimer_cancel(&rx_threshold_timer);
            }
            /* no other else */
        }

    } /* while((false == rx_timeout) && (rxbuf_idx < len )) */

    up(&(sport->uart_read_sem));


    return rxbuf_idx;
}



/**
 * @brief      Send data to UART device in blocking or none blocking mode
 *
 * @param[in]  buf                  pointer to data to be written
 * @param[in]  len                  the length to be written
 * @param[in]  sending_timeout_us   the timeout for write opperation in microseconds
 *             or 0 in case of none blocking write. If blocking write is requested,
 *             the call will exit when the TX finishes or when the requested timer expires.
 * @return     number of bytes actually transmitted. A timeout event occured if the
 *             return value is smaller than len
 *
 *
 * @note       The function is optimized for the number of task-interrupt switches,
 *             for big data chunks and small timeouts, it is possible that the function
 *             will exit after the timeout and report all data has been sent, but in fact some data
 *             might be still in the TX ring buffer and might wait to be sent from interrupt.
 *             if timeout precision is preffered, the size of the tx ring buffer must be decreased
 *             Nevertheless the data taht is reported as sent, will be eventually sent
 */
int mx6_uart4_send(const char *buf, int len, unsigned long sending_timeout_us)
{
    struct mx6_uartdev     *sport           = &mx6_uart4_port;
    struct circ_buf*       pTxRngBuf        = &(sport->txRingBuffer);
    ktime_t                tx_ktime;
    int                    copyIdx          = 0;
    bool                   tx_timeout       = false;
    unsigned long          flags            = 0;
    unsigned int           ring_free_space  = 0;


    static struct hrtimer  tx_timer;
    static bool   tx_timer_initialized      = false;

    signed int iWaitResult;

    /* multi threading protection: only one call at a time is alowed */
    down(&(sport->uart_send_sem));

    /* first time init the tx_timer structure  */
    if(false == tx_timer_initialized)
    {
        /* the completion will be set either by txint , either by the hrtimer callback */
        init_completion(&(sport->tx_completion));
        hrtimer_init( &tx_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
        tx_timer.function = &tx_timer_expired;
        tx_timer_initialized = true;
    }

    /* blocking UART send, start the tx hr_timer */
    if( 0 != sending_timeout_us)
    {
        tx_ktime = ktime_set(0, US_TO_NS(sending_timeout_us));
       hrtimer_start(&tx_timer, tx_ktime, HRTIMER_MODE_REL );
    }

    /* try to copy into tx ring buffer the entire buffer to be sent, but stop when timeout */
    while((copyIdx < len) && (false == tx_timeout))
    {
        /* enter critical section  -------------------------------- */
        spin_lock_irqsave(&(sport->port_tx_lock), flags);

        ring_free_space = CIRC_SPACE(pTxRngBuf->head, pTxRngBuf->tail, sport->tx_ring_size);

        /* copy as much as possible from the buffer to be sent into tx ring buffer */
        while((ring_free_space) && (copyIdx < len))
        {
            pTxRngBuf->buf[pTxRngBuf->head] = buf[copyIdx];
            pTxRngBuf->head = (pTxRngBuf->head + 1) & (sport->tx_ring_size - 1);
            copyIdx++;

            /* update loop exit condition */
            ring_free_space = CIRC_SPACE(pTxRngBuf->head, pTxRngBuf->tail, sport->tx_ring_size);
        }
        spin_unlock_irqrestore(&(sport->port_tx_lock), flags);

        /* tx ring buffer is full or the entire buffer to be sent was copied to ring buffer:
         * reset the completion reason and start the UART transmission  */
        sport->tx_completion_reason = NO_COMPLETION;
        mx6_start_uart_tx(sport->port_membase);

        /* in case of blocking write */
        if(0 != sending_timeout_us)
        {
            /*  wait for task to be woken up by completion event or by timeout(the firts that comes)  */
            iWaitResult =wait_for_completion_interruptible_timeout(&(sport->tx_completion),(HERTZ(SECONDS(sending_timeout_us) +1 )) );
         if (iWaitResult == 0)
         {
            LVDS_TRACE(LOG_UART_THREADS_SEND, LOG_DEBUG(LOG_UART_THREADS_SEND),( makeLog16_12_4(LOG_UART_THREADS_UART_SEND_TH_BLOCKED_TEXT, sport->tx_completion_reason) ),LOG_MAX(sizeof(LOG_UART_THREADS_UART_SEND_TH_BLOCKED_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            spin_lock_irqsave(&(sport->port_tx_lock), flags);
            sport->tx_completion_reason = COMPLETION_BY_TIMEOUT;
            spin_unlock_irqrestore(&(sport->port_tx_lock), flags);
         }
         else if (iWaitResult < 0 )
         {
            LVDS_TRACE(LOG_UART_THREADS_SEND, LOG_DEBUG(LOG_UART_THREADS_SEND),( makeLog16_12_4(LOG_UART_THREADS_UART_SEND_UNEXPECTED_TEXT, iWaitResult) ),LOG_MAX(sizeof(LOG_UART_THREADS_UART_SEND_UNEXPECTED_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            spin_lock_irqsave(&(sport->port_tx_lock), flags);
            sport->tx_completion_reason = COMPLETION_BY_TIMEOUT;
            spin_unlock_irqrestore(&(sport->port_tx_lock), flags);
         }
            /*  check if the completion is triggerd by tx interrupt or by timeout */
            /* enter critical section  -------------------------------- */
            spin_lock_irqsave(&(sport->port_tx_lock), flags);

            if(COMPLETION_BY_TIMEOUT ==  (COMPLETION_BY_TIMEOUT & sport->tx_completion_reason) )
            {
                /* out of time, set loop exit condition */
                tx_timeout = true;
            }

            /* exit critical section  -------------------------------- */
            spin_unlock_irqrestore(&(sport->port_tx_lock), flags);
        }
        else
        {
            /* for none blocking, timeout after the first data chunk that fits to tx ring buffer */
            tx_timeout = true;
        }

    }

    /* if blocking and entire buffer sent, try to cance the timer */
    if ( ((len == copyIdx) && ( 0 != sending_timeout_us)) )
    {
        (void)hrtimer_cancel(&tx_timer);
    }

    up(&(sport->uart_send_sem));
    /* return the number of bytes actually transmitted */
    return copyIdx;


}



/**
 * @brief   Deinitialize the UART4 port driver.
 * @param   none
 * @return  none
 */
void lvds_mx6_uart4_deinit(void)
{
    if(0 != atomic_read(&uart_initialized))
    {
        free_irq( g_uart_interrupt, &mx6_uart4_port );
        atomic_set(&uart_initialized, 0);
    }
}



/**
 * @brief   Initialize and configure UART4 port for LVDS display driver.
 * @param   none
 * @return  0 on success, different than 0 otherwise (error code)-LVDS_ERR_UART_CONFIG
 */
int __must_check lvds_mx6_uart4_init(void)
{

    unsigned long       ucr1    = 0;
    unsigned long       ucr2    = 0;
    unsigned long       ucr3    = 0;
    int                 retval  = 0;
    struct mx6_uartdev  *sport  = &mx6_uart4_port;
    mx6_uart4_port.port_membase = (void *)IO_ADDRESS(g_uart4_base_address);

    LVDS_TRACE(LOG_UART_MISC_LOGGING, LOG_DEBUG(LOG_UART_MISC_LOGGING),( makeLog16_12_4(LOG_UART_MISC_LOGGING_PORT_NO_TEXT, sport->port_no) ),LOG_MAX(sizeof(LOG_UART_MISC_LOGGING_PORT_NO_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    if(0 == atomic_read(&uart_initialized))
    {
        /* configure the UART registers */
        retval = mx6q_uart_controller_config(sport);

        if(0 == retval)
        {
            /* initialize spin locks */
            spin_lock_init(&(sport->port_rx_lock));
            spin_lock_init(&(sport->port_tx_lock));
            /* initialize receive and send semaphores as unlocked */
            sema_init(&(sport->uart_send_sem), 1);
            sema_init(&(sport->uart_read_sem), 1);

            init_waitqueue_head( &(sport->rx_completion) );

            init_completion(&(sport->tx_completion));


            /* reset the global structure */
            sport->port_no                = LVDS1_UART_PORT;
            sport->tx_ring_size           = UART_TX_SIZE;
            sport->port_membase           = IO_ADDRESS(g_uart4_base_address);
            sport->tx_completion_reason   = NO_COMPLETION;
            sport->txRingBuffer.buf       = txBuffer;
            circ_buf_clear(&(sport->txRingBuffer));

            /* no need to clean the buffers since head and tail are reseted */
            /* memset(mx6_uart4_port.txRingBuffer.buf, 0, UART_TX_SIZE);
               memset(mx6_uart4_port.rxRingBuffer.buf, 0, UART_RX_SIZE);
            */


            sport->rx_completion_reason   = NO_COMPLETION;
            sport->rx_ring_size           = UART_RX_SIZE;
            sport->rxRingBuffer.buf       = rxBuffer;
            circ_buf_clear(&(sport->rxRingBuffer));
            sport->rx_count               = 0;
            sport->frame_err              = 0;
            sport->parity_err             = 0;
            sport->buf_overrun            = 0;

            /* Make sure that UART Interupt is not requiested before UART configuration */
			mb();
			
			/* connect UART4 IRQ with imx6_uart4_isr */
			retval = request_irq(g_uart_interrupt, imx6_uart4_isr, 0, UART4_MODNAME, sport );

			if( 0 == retval )
			{

		        /* clear and enable interrupts */
		        /*  Recv ready interrupt enable, UART enable */
		        ucr1 = readl(sport->port_membase + UCR1);
		        ucr1 |= (UCR1_RRDYEN | UCR1_UARTEN);
		        /* no need to enable the DMA interrupts */
		        writel(ucr1, sport->port_membase + UCR1);

		        ucr2 = readl(sport->port_membase + UCR2);
		        ucr2 |= (UCR2_RXEN | UCR2_TXEN);
		        writel(ucr2, sport->port_membase + UCR2);

		        /* RXD Muxed Input Selected.
		         * Selects proper input pins for serial and Infrared input signal.
		         * for mx6q  chip, UARTs are used in MUXED mode, so that this bit should always be set.*/
		        ucr3 = readl(sport->port_membase + UCR3);
		        ucr3 |= MX2_UCR3_RXDMUXSEL;
		        writel(ucr3, sport->port_membase + UCR3);

		        atomic_set(&uart_initialized, 1);

		    }
		    else
		    {
		        LVDS_TRACE(LOG_UART_MISC_LOGGING, LOG_ERROR(LOG_UART_MISC_LOGGING),( makeLog16_12_4(LOG_UART_MISC_LOGGING_FAIL_IRQ_REQ_TEXT, retval) ),LOG_MAX(sizeof(LOG_UART_MISC_LOGGING_FAIL_IRQ_REQ_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
		    }
		}
        else
        {
            LVDS_TRACE(LOG_UART_MISC_LOGGING, LOG_ERROR(LOG_UART_MISC_LOGGING),( makeLog16_12_4(LOG_UART_MISC_LOGGING_FAIL_MX6_UART_CTRL_TEXT, retval) ),LOG_MAX(sizeof(LOG_UART_MISC_LOGGING_FAIL_MX6_UART_CTRL_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
        }

    }


        LVDS_TRACE(LOG_UART_REGS_3, LOG_DEBUG(LOG_UART_REGS_3),makeLog16_FourIntegers(LOG_UART_REGS_TEXT,
                                                                                      (unsigned int)readl(sport->port_membase + UCR1),
                                                                                      (unsigned int)readl(sport->port_membase + UCR2),
                                                                                      (unsigned int)readl(sport->port_membase + UCR3),
                                                                                      (unsigned int)readl(sport->port_membase + UBMR)),
                                                                                      MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );

        LVDS_TRACE(LOG_UART_REGS_4, LOG_DEBUG(LOG_UART_REGS_4),makeLog16_FourIntegers(LOG_UART_REGS_TEXT,
                                                                                      (unsigned int)readl(sport->port_membase + UBIR),
                                                                                      (unsigned int)readl(sport->port_membase + UFCR),
                                                                                      (unsigned int)readl(IO_ADDRESS(g_uart4_base_address + UBMR)),
                                                                                      (unsigned int)readl(IO_ADDRESS(g_uart4_base_address + UBIR))),
                                                                                      MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );

    hrtimer_init( &rx_threshold_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    rx_threshold_timer.function = &rx_threshold_timer_callback;

    return retval;
}



/**
 * @brief      Configure UART controller for port indicated by sport->port_membase
 *             with 115200bps, 8E1 (LVDS display driver settings)
 * @param[in]  sport   pointer to device structure
 * @return     0 on success, an error!= 0 otherwise LVDS_ERR_UART_CONFIG
 */
static int mx6q_uart_controller_config(const struct mx6_uartdev* sport)
{
     unsigned long ucr2       = 0;
     unsigned long ufcr       = 0;
     int           retval     = 0;

   /* No need to check *sport pinter. The caller ensures the pointer is correct */

    if(UART3_SOP1 == mx6_uart_get_drv_mode)
    {

        /* set the Transmitter Trigger Level and Receiver Trigger Level.*/
        ufcr = (TXTL << UFCR_TXTL_SHF) | RXTL;

        /* RFDIV for UART4(ttymxc3) is 7 - value b'110xxxxxxx'  */
        /*apply the same settings RFDIV to this UART port */
        ufcr |= UFCR_DIV_7;
        writel(ufcr, sport->port_membase + UFCR);


        /* The UBIR and UBMR values corresponding to 115200bps
         UBIR_115200_UART_BAUD                 0x000001f7
         UBMR_115200_UART_BAUD                 0x00000c34  */
        writel(UBIR_115200_UART_BAUD, sport->port_membase + UBIR);
        writel(UBMR_115200_UART_BAUD, sport->port_membase + UBMR);

        /* set parity EVEN, 8bit data size and ignore RTS pin  */
        ucr2 = readl(sport->port_membase + UCR2);
        ucr2 |= UCR2_PREN | UCR2_WS | UCR2_SRST | UCR2_IRTS;
        writel(ucr2, sport->port_membase + UCR2);

    }
    else if (UART3_SOP2  == mx6_uart_get_drv_mode )
    {

        /* set the Transmitter Trigger Level and Receiver Trigger Level.*/
        ufcr = (TXTL << UFCR_TXTL_SHF) | RXTL;

        /* RFDIV for UART4(ttymxc3) is 7 - value b'110xxxxxxx'  */
        /*apply the same settings RFDIV to this UART port */
        ufcr |= UFCR_DIV_7;
        writel(ufcr, sport->port_membase + UFCR);

        /* The UBIR and UBMR values corresponding to 500000bps */

        writel(UBIR_500000_UART_BAUD, sport->port_membase + UBIR);
        writel(UBMR_500000_UART_BAUD, sport->port_membase + UBMR);

        /* set parity EVEN, 8bit data size and ignore RTS pin  */
        ucr2 = readl(sport->port_membase + UCR2);
        ucr2 |= UCR2_PREN | UCR2_WS | UCR2_SRST | UCR2_IRTS;
        writel(ucr2, sport->port_membase + UCR2);


    }
    else
    {
         retval = -LVDS_ERR_UART_CONFIG;
    }

    return retval;

}

/**
 * @brief   Reads all bytes from the wart buffer.
 * @param   none
 * @return  none
 */
void CleanGarbageInUartBuffer(void)
{
  unsigned char c            = 0;      /* Byte to be read and discarded. */
  signed int error_flags = 0;      /* Error flag for mx6_uart4_receive function */

  /* Read byte from uart untill no bytes left. */
  while( 0 < mx6_uart4_receive(&c, 1, 0, &error_flags) )
  {
    /* Do not check mx6_uart4_receive response for errors. */
  }
}

 /**
  * @brief   Print uart registers.
  * @param   none
  * @return  none
  */
  void uart_printregisters(void)
  {
    unsigned int  reg_val          = 0;
    const volatile void* uart_port_membase = mx6_uart4_port.port_membase;

    reg_val = (unsigned int )readl(uart_port_membase + URXD0);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_RECEIVER_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_RECEIVER_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + URTX0);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_TRANSM_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_TRANSM_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UCR1);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_CTLR_REG_1, reg_val) ),LOG_MAX(sizeof(LOG_UART_CTLR_REG_1)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UCR2);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_CTLR_REG_2, reg_val) ),LOG_MAX(sizeof(LOG_UART_CTLR_REG_2)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UCR3);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_CTLR_REG_3, reg_val) ),LOG_MAX(sizeof(LOG_UART_CTLR_REG_3)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UCR4);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_CTLR_REG_4, reg_val) ),LOG_MAX(sizeof(LOG_UART_CTLR_REG_4)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UFCR);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_FIFO_CTLR_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_FIFO_CTLR_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + USR1);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_STATUS_REG_1, reg_val) ),LOG_MAX(sizeof(LOG_UART_STATUS_REG_1)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + USR2);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_STATUS_REG_2, reg_val) ),LOG_MAX(sizeof(LOG_UART_STATUS_REG_2)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UESC);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_ESC_CHAR_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_ESC_CHAR_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UTIM);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_ESC_TIMET_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_ESC_TIMET_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UBIR);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_BRM_INC_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_BRM_INC_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UBMR);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_BRM_MOD_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_BRM_MOD_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UBRC);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_BR_CNT_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_BR_CNT_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + MX2_ONEMS);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_ONE_MS_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_ONE_MS_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    reg_val = (unsigned int )readl(uart_port_membase + UTS);
    LVDS_TRACE(LOG_UART_PRINT_REGS, LOG_DEBUG(LOG_UART_PRINT_REGS), ( makeLog16_12_4(LOG_UART_UART_TEST_REG, reg_val) ),LOG_MAX(sizeof(LOG_UART_UART_TEST_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
  }
