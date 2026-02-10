/*
 *       Copyright (c) Continental AG and subsidiaries 2012.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */
/**
 *  Date         	Author           		Reason
 *  06.02.2015		Dan Dulman				Changed delay test message format (OvipRbt#18729)
 *  11.12.2014		Marian Postevca			Ported the spi driver to kernel 3.10.17
 *  17.11.2014      Marian Postevca			Added (again!!!) code to run this driver as a module(let's hope that the managers stick to this decision)
 *  13.11.2014      Dan Dulman              Merged parallel versions
 *  24.10.2014		Marian Postevca			Added code to detect current running image, and set delay_tx_us accordingly
 *  06.08.2014		Dan Dulman				Added timestamps if the delays test message is sent over the communication test channel (OvipRbt#18729)
 *  02.07.2014		Marian Postevca			Implemented a different work-around for the HW bug(SPI controller transmits garbage, when TXFIFO empty)
 *  24.06.2014 		Marian Postevca			Added a module param to handle the sleep between two TX(OvipRbt#16573)
 *  26.05.2014		Marian Postevca			Added a dummy write of 15 words, fixed possible deadlock in controller_trimMsg_worker(OvipRbt#15266)
 *  14.02.2014		Marian Postevca			Code cleanup, new implementation of rtp parser
 *  26.11.2013      Ionut Frunza            remove the busy wait mdelay from spi_send_thread
 *  28.02.2013		Marian Postevca			Added a verification in controller_trimMsg_worker
 *  										to handle situation when partial packets are sent(PR OvipRbt#1095)
 *  30.11.2012   	Marian Postevca  		Take over
 */

#include <linux/kmod_tracing.h>
#include <linux/completion.h>
#include <linux/platform_device.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/io.h>
#include <linux/irq.h>
#include <linux/module.h>
#include <linux/delay.h>
#include <linux/types.h>
#include <linux/clk.h>
#include <linux/time.h>
#include <linux/spi/spi.h>
#include <linux/gpio.h>
#include <linux/rtc.h>
#include <asm/atomic.h>
#include <asm/uaccess.h>
#include <linux/kthread.h>
#include "mx6q_spi_slave.h"
#include <linux/device.h>
#include <linux/jiffies.h>
#include <linux/kthread.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/of_address.h>
#include <inc/rtp.h>
#include <linux/kfifo.h>
#include "rtp_prot_parser.h"
#include <inc/rtp_mon.h>
#include <linux/moduleparam.h>
#include <inc/perf_rb.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>
#include <inc/latency_rb.h>

#define SPI_TAG      "spi_slave: "
#define SPI_D        KERN_DEBUG SPI_TAG
#define SPI_I        KERN_INFO SPI_TAG
#define SPI_W        KERN_WARNING SPI_TAG
#define SPI_E        KERN_ERR SPI_TAG

/***************************************************** DEFINE SECTION ***************************************/
#define FRAME_END 						0x00000000
#define FRAME_START1 					0x99999999
#define FRAME_START2 					0xFFFFFFFF

/* For Testing, Choice is the slot 1*/
#define RXDATA_SHIFT					0x00	/** Receive Data Register (ECSPIx_RXDATA)			**/
#define TXDATA_SHIFT					0x04	/** Transmit Data Register (ECSPIx_TXDATA)			**/
#define CTRL_SHIFT						0x08	/** Control Register (ECSPIx_CONREG)				**/
#define CONFIG_SHIFT					0x0C	/** Config Register (ECSPIx_CONFIGREG)				**/
#define INT_SHIFT						0x10	/** Interrupt Control Register (ECSPIx_INTREG)		**/
#define DMA_SHIFT						0x14	/** DMA Control Register (ECSPIx_DMAREG)			**/
#define STATUS_SHIFT					0x18	/** Status Register (ECSPIx_STATREG)				**/
#define PERIOD_SHIFT					0x1C	/** Sample Period Control Register(ECSPIx_PERIODREG)**/
#define TEST_SHIFT						0x20	/** Test Control Register (ECSPIx_TESTREG)			**/
#define MSGDATA_SHIFT					0x40	/** Message Data Register (ECSPIx_MSGDATA)			**/

#define INT_TEEN						(1<<0)		/** TXFIFO Empty Interrupt enable			**/
#define INT_TDREN						(1<<1)		/** TXFIFO Half Empty Interrupt enable		**/
#define INT_TFEN						(1<<2)		/** TXFIFO Full Interrupt enable			**/
#define INT_RREN						(1<<3)		/** RXFIFO Ready Interrupt enable			**/
#define INT_RDREN     					(1<<4)		/** RXFIFO Half Full Interrupt enable		**/
#define INT_RFEN      					(1<<5)		/** RXFIFO Full Interrupt enable			**/
#define INT_ROEN     					(1<<6)		/** RXFIFO Overflow Interrupt enable		**/
#define INT_TCEN      					(1<<7)		/** Transfer Completed Interrupt enable		**/
#define INT_TOTAL						8                  /* interrupt totals */

#define STAT_TE							(1<<0)			/** TXFIFO Empty 			**/
#define STAT_TDR						(1<<1)			/** TXFIFO Data Request		**/
#define STAT_TF							(1<<2)			/** TXFIFO Full				**/
#define STAT_RR							(1<<3)			/** RXFIFO Ready			**/
#define STAT_RDR						(1<<4)			/** RXFIFO Data Request		**/
#define STAT_RF							(1<<5)			/** RXFIFO Full				**/
#define STAT_RO							(1<<6)			/** RXFIFO Overflow			**/
#define STAT_TC							(1<<7)			/** Transfer Completed Status bit**/

/** Control Register
* 			0 --> SPI Module Enable Control 	[1]
*			1 --> Hardware Trigger Enable 		[0]
*			2 --> SPI Exchange Bit				[0]
*			3 --> Start Mode Control			[0]--
*			4-7		--> SPI CHANNEL MODE selects the mode for each SPI channel [0000]--
*			8-11	--> SPI Post Divider, clock control	[0000]--
*			12-15 	--> SPI Pre Divider,clock control	[0000]--
*			16-17 --> SPI Data Ready Control	[00]
*			18-19 --> SPI CHANNEL SELECT 		[00]--
*			20-31 --> Burst Length. A SPI burst contains all 32 bits in a word [0x01F]
*/
#define MX6Q_ECSPI_CONREG						0xFFF0F209

/** Config Register
* 			0-3 --> SPI Clock/Data Phase Control	[0000]
*			4-7 --> SPI Clock Polarity Contro		[0]
*			8-11	--> SPI SS Wave Form Select		[0]
*			3 --> Start Mode Control				[0]--
*			12-15	--> SPI SS Polarity Select		[0000]--
*			16-19	--> SPI DATA CTL				[0000]--
*			20-23 	--> SPI SCLK CTL				[0000]--
*			24-28 	--> SPI HT LENGTH				[0000]
*			29-31 --> Reserved
*
*----------29----------24---------20-----------16----------12----------8-----------4------------0
* Reserved	| HT LENGTH	| SCLK CTL	| DATA CTL	| SS POL	| SS CTL	| SCLK POL	| SCLK PHA	|
*-----------------------------------------------------------------------------------------------*
*/

/* Values for ECSPI config register */
#define MX6Q_ECPI_CONFIGREG					0x00000011


// -----------------------------------------------------------------------
#ifdef SGM358_B1

#define SPI_BUS_NUM						1

#else //for NACRCC_B1

#define SPI_BUS_NUM						0

#endif
// -----------------------------------------------------------------------



#define MX6Q_ECPI_DMA_REG					0x0000001E

#define len_shift							3
#define FRAMEWARPLEN						5						/* Framelen = len + FRAMEWARPLEN */
#define ONEFRAMEW							64
#define HW_FIFO_SIZE						(ONEFRAMEW * 4) /* The size of a word is 4 bytes */
#define	ISR_BUFFER_SIZE						512
#define FIRST_PART_DUMMY_WRITE				2U
#define SECOND_PART_DUMMY_WRITE				3U
#define MAX_DUMMY_WRITES					(FIRST_PART_DUMMY_WRITE+SECOND_PART_DUMMY_WRITE)
#define MAX_TX_SIZEW						(ONEFRAMEW - MAX_DUMMY_WRITES)

/* Driver description */
#define DRV_DESC							"mx6Q_spi"


#define io_rd32(a)							(*(volatile u32 *)(a))
#define io_rd8(a)							(*(volatile u8 *)(a))

/* This macro creates a word of 32 bits based on 4 consecutive bytes*/
#define CastToWord(a)						io_rd8(a)<<24 | io_rd8(a+1)<<16 |io_rd8(a+2)<<8|io_rd8(a+3)

#define swap_to_le32(x) ((__u32)(                         \
        (((__u32)(x) & (__u32)0x000000ffUL) << 24) |            \
        (((__u32)(x) & (__u32)0x0000ff00UL) <<  8) |            \
        (((__u32)(x) & (__u32)0x00ff0000UL) >>  8) |            \
        (((__u32)(x) & (__u32)0xff000000UL) >> 24)))
/* Constants used for MRQ pads (SPI slave) */
#define ASSERTMRQ							0
#define DEASSERTMRQ							1

#define ArrayToWord(a)		     			(( a[0])<<24 | (a[1])<<16 |( a[2])<<8 |(a[3]))

#define NO_TRANSMISSION						0
#define START_TRANSMISSION					1
#define TWOPART_TRANSMISSION				2
#define FINISH_TRANSMISSION					3

#define DEFAULT_DELAY_BETWEEN_TX			150
/***************************************************** TYPE DEFINTION SECTION ***************************************/

static int delay_tx_us = DEFAULT_DELAY_BETWEEN_TX; /* The default value, 150 us for APP and TSW */
module_param(delay_tx_us, int, 0444); /* The value is only world readable from sysfs */
MODULE_PARM_DESC(delay_tx_us, "The delay between two transmission from SOC to VUC in microseconds, pass 0 to disable the sleep, 150 is the default value if no arguments are passed");

static const char driver_name[] = DRV_DESC;

#define ISR_DATA_AVAIL				1
#define ISR_DATA_UNAVAIL			0

/********* defines for the message used for testing the delays *********/
/*
 * The test message structure is:
 *		b0				b1				b2				b3
 * w0   channel_id		cmd_id (0x00)   scmd_id (0x01)	len_lsB
 * w1   len_msB			cnt_lsB			cnt_msB			cmd_type (0x01 for delay measurement)
 * w2	0xa5			0xa5			0xa5			0xa5
 * w3   0xa5			0xa5			T0L				T0H
 * w4	T1L				T1H				T2L				T2H
 * w5	T3L				T3H				T4L				T4H
 *
 * channel_id is CONFIG_CONTI_VUCDEV_TEST_PROTID (0x32)
 * cmd_id is ECHO_TEST
 * scmd_id is PERF
 * len_lsB and len_msB form the payload size, excepting the lengt bytes and the counter bytes
 * cnt_lsB and cnt_msB form the current index of the message
 * cmd_type is 0x01 for delay measurement
 * T0 is the timestamp (time since boot) when the message was sent by the test application
 * T1 is the timestamp when the RTP driver received the message from the test application
 * T2 is the timestamp when the SPI driver sent the message to VUC
 * T3 is the timestamp when the SPI received back the message from VUC
 * T4 is the timestamp when the RTP driver sent back the message to the test application
 */

#define SPI_SOF_WORD				0xAAAAU
#define SPI_SOF_BYTE				0xAAU
#define SPI_SOF_MASK				0xFFFFU
#define SPI_TEST_SOF_LEN			2
#define SPI_TEST_SOF_INDEX			0
#define SPI_TEST_SOF_LEN_INDEX		3
#define SPI_TEST_FRAME_TYPE_LEN		1
#define SPI_TEST_MSG_LEN_LEN		1
#define SPI_TEST_LRC_LEN			1
#define SPI_TEST_FRAME_TYPE_INDEX	2
#define SPI_TEST_FRAME_TYPE_MASK	0xE0U
#define SPI_TEST_FRAME_INDEX_MASK	0x1F
#define SPI_TEST_MSG_LEN_INDEX		3
#define SPI_TEST_FRM_CHN_ID_INDEX	4
#define SPI_TEST_FRAME_HEADER_LEN	(SPI_TEST_SOF_LEN + SPI_TEST_FRAME_TYPE_LEN + SPI_TEST_MSG_LEN_LEN)
#define SPI_TEST_USER_DATA_FRAME	0x00
#define SPI_TEST_MSG_SYNC_DWORD		0xA5A5A5A5U
#define SPI_TEST_MSG_SYNC_BYTE		0XA5
#define SPI_TEST_CHN_ID				0x32
#define SPI_TEST_CHN_ID_INDEX		4
#define SPI_TEST_CMD_INDEX			5
#define SPI_TEST_SCMD_INDEX			6
#define SPI_TEST_SCMD_TYPE_INDEX	11

/*
 * Min length for the delay test message payload:
 * - channel id				- 1 byte
 * - command id (ECHO_TEST)	- 1 byte
 * - subcommand id (PERF)	- 1 byte
 * - payload size			- 2 bytes
 * - message counter		- 2 bytes
 * - command type (0x01)	- 1 byte
 * - sync sequence			- 6 bytes
 * - timestamps				- 10 bytes
 */
#define SPI_TEST_MSG_MIN_LEN		24U
#define SPI_TEST_REGISTER_SIZE		4
#define SPI_TEST_T2L_INDEX			22
#define SPI_TEST_T2H_INDEX			23
#define SPI_TEST_T3L_INDEX			24
#define SPI_TEST_T3H_INDEX			25
#define SPI_TEST_FRAME_MIN_LEN		(SPI_TEST_MSG_MIN_LEN + SPI_TEST_FRAME_HEADER_LEN + SPI_TEST_LRC_LEN)
#define SPI_TEST_CMD_ECHO_TEST		0x00
#define SPI_TEST_SCMD_PERF			0x03
#define SPI_TEST_SCMD_PERF_DELAY	0X01

typedef struct
{
	unsigned char 			*txbuffer;
	struct spi_master 		*master;
	unsigned int 			mrq_gpio;
	int 					irq;
	void __iomem 			*ioaddr;
	struct clk 				*core_clk;
	struct platform_device 	*ecspi_pdev;
	u32						bus_num;
	u32						chipselect_num;
}mx6Q_spi_slave_device;

static atomic_t TxBuf_state = ATOMIC_INIT(NO_TRANSMISSION);
static unsigned char one_frame_buf_sending[ONEFRAME];           /* one frame-long buffer */

struct task_struct *mx6Q_sending_worker_ts = NULL;
static struct completion mx6Q_spi_int_completion;

struct task_struct *g_rtp_isr_data_ts = NULL;
static DECLARE_WAIT_QUEUE_HEAD(g_data_avail_queue);				/* The wait queue on which the isr data handler thread waits*/
static unsigned char g_isr_buffer[ISR_BUFFER_SIZE];				/* Buffer associated with the isr kfifo */
static struct kfifo g_isr_fifo;									/* The receive fifo */
static int g_data_avail = ISR_DATA_UNAVAIL;
static DEFINE_SPINLOCK(g_data_avail_lock);
static DEFINE_SPINLOCK(g_interrupt_lock);
static DEFINE_SPINLOCK(g_rx_isr_lock);
static bool g_rx_interrupt_disabled = false;

#ifdef LATENCY_RB
#define SPI_ISR_NODE_NAME		"SPI_ISR"
#define SPI_ISR_EVENT_COUNT 15
static char *g_spi_isr_event_table[SPI_ISR_EVENT_COUNT] =
{
	"SPI_ISR_ENTERED",
	"SPI_ISR_FIRST_TX",
	"SPI_ISR_SECOND_TX",
	"SPI_ISR_FINISH_TX",
	"SPI_ISR_RX",
	"SPI_ISR_ONE_PART_DMA",
	"SPI_ISR_TWO_PART_DMA",
	"SPI_ISR_FINISH_DMA",
	"SPI_ISR_FINISHED_TX",
	"SPI_ISR_PARSE_TEST_START",
	"SPI_ISR_PARSE_TEST_END",
	"SPI_ISR_NO_SPACE",
	"SPI_ISR_COPY_START",
	"SPI_ISR_COPY_END",
	"SPI_ISR_EXIT"
};

typedef enum
{
	SPI_ISR_ENTERED = 0,
	SPI_ISR_FIRST_TX,
	SPI_ISR_SECOND_TX,
	SPI_ISR_FINISH_TX,
	SPI_ISR_RX,
	SPI_ISR_ONE_PART_DMA,
	SPI_ISR_TWO_PART_DMA,
	SPI_ISR_FINISH_DMA,
	SPI_ISR_FINISHED_TX,
	SPI_ISR_PARSE_TEST_START,
	SPI_ISR_PARSE_TEST_END,
	SPI_ISR_NO_SPACE,
	SPI_ISR_COPY_START,
	SPI_ISR_COPY_END,
	SPI_ISR_EXIT
}SPI_ISR_EVENT;

static int g_spi_isr_event_node = -1;

#define SPI_SEND_NODE_NAME		"SPI_SEND"
#define SPI_SEND_EVENT_COUNT 7
static char *g_spi_send_event_table[SPI_SEND_EVENT_COUNT] =
{
	"SPI_SEND_SLEEP",
	"SPI_SEND_WOKEUP",
	"SPI_SEND_TIMESTAMP",
	"SPI_SEND_DMA",
	"SPI_SEND_INT",
	"SPI_SEND_WOKEUP_INT",
	"SPI_SEND_SLEEP_FINISHED"
};

typedef enum
{
	SPI_SEND_SLEEP = 0,
	SPI_SEND_WOKEUP,
	SPI_SEND_TIMESTAMP,
	SPI_SEND_DMA,
	SPI_SEND_INT,
	SPI_SEND_WOKEUP_INT,
	SPI_SEND_SLEEP_FINISHED
}SPI_SEND_EVENT;

static int g_spi_send_event_node = -1;


#define SPI_CONSUMER_NODE_NAME		"SPI_CONSUMER"
#define SPI_CONSUMER_EVENT_COUNT 	9
static char *g_spi_consumer_event_table[SPI_CONSUMER_EVENT_COUNT] =
{
	"SPI_CONS_SLEEP",
	"SPI_CONS_WOKEUP",
	"SPI_CONS_LEN",
	"SPI_CONS_TIMESTAMP",
	"SPI_CONS_LOAD_PARSER",
	"SPI_CONS_FLAG_START",
	"SPI_CONS_FLAG_END",
	"SPI_CONS_WAIT_CHECK",
	"SPI_CONS_WAIT_CHECK_END"
};

typedef enum
{
	SPI_CONS_SLEEP = 0,
	SPI_CONS_WOKEUP,
	SPI_CONS_LEN,
	SPI_CONS_TIMESTAMP,
	SPI_CONS_LOAD_PARSER,
	SPI_CONS_FLAG_START,
	SPI_CONS_FLAG_END,
	SPI_CONS_WAIT_CHECK,
	SPI_CONS_WAIT_CHECK_END
}SPI_CONSUMER_EVENT;

static int g_spi_consumer_event_node = -1;

#endif
static int mx6Q_spi_controller_probe(struct platform_device *pdev);
static int mx6Q_spi_controller_remove(struct platform_device *pdev);

static int mx6Q_spi_prepare_transfer_hardware(struct spi_master *master)
{
	return 0;
}

static int mx6Q_spi_unprepare_transfer_hardware(struct spi_master *master)
{
	return 0;
}

static int mx6Q_spi_transfer_one_message(struct spi_master *master, struct spi_message *mesg)
{
	return 0;
}

static int mx6Q_spi_slave_setup(struct spi_device *spi)
{
	return 0;
}

static void mx6Q_spi_slave_cleanup (struct spi_device *spi)
{
	return;
}

static inline void mx6Q_spi_dummy_write( mx6Q_spi_slave_device *ssd, unsigned int count )
{
	unsigned int i = 0U;

	for( i = 0U; i < count; i++ )
	{
		iowrite32(FRAME_END, ssd->ioaddr + TXDATA_SHIFT);
	}
}

static int mx6Q_spi_set_dma_reg( mx6Q_spi_slave_device *ssd, unsigned int value )
{
	unsigned long flags = 0UL;

	spin_lock_irqsave(&g_interrupt_lock, flags);
	iowrite32(value, ssd->ioaddr + DMA_SHIFT);
	spin_unlock_irqrestore(&g_interrupt_lock, flags);

	return 0;
}

static int mx6Q_spi_enable_interrupt(mx6Q_spi_slave_device *ssd, unsigned int irqs)
{
	unsigned long flags = 0UL;
	int ret = 0;
	if (irqs & ~((1 << INT_TOTAL) - 1))
	{
		kmod_trace(SPI_E"enable irq %d error!\n",irqs);
		ret = -1;
	}
	else
	{
		spin_lock_irqsave(&g_interrupt_lock, flags);
		iowrite32( ( irqs | ioread32(ssd->ioaddr + INT_SHIFT)), ssd->ioaddr + INT_SHIFT );
		spin_unlock_irqrestore(&g_interrupt_lock, flags);
	}
	return ret;
}

static int mx6Q_spi_disable_interrupt(mx6Q_spi_slave_device *ssd, unsigned int irqs)
{
	unsigned long flags = 0UL;
	int ret = 0;

	if (irqs & ~((1 << INT_TOTAL) - 1))
	{
		kmod_trace(SPI_E"disable irq %d error!\n",irqs);
		ret = -1;
	}
	else
	{
		spin_lock_irqsave(&g_interrupt_lock, flags);
		iowrite32((~irqs & ioread32(ssd->ioaddr + INT_SHIFT)),ssd->ioaddr + INT_SHIFT);
		spin_unlock_irqrestore(&g_interrupt_lock, flags);
	}
	return ret;
}

void mx6Q_spi_mrq(mx6Q_spi_slave_device *ssd, int value)
{
	gpio_set_value(ssd->mrq_gpio,value);
}

int mx6Q_spi_get_mrq(mx6Q_spi_slave_device *ssd)
{
	return gpio_get_value(ssd->mrq_gpio);
}

/****************************************************************************
* Function : mx6Q_spi_controller_reset
*--------------------------------------------------------------------------
* Description : function called at initialization time in order
*     			to initialize the control register, then to enable the module
* --------------------------------------------------------------------------
* IN   : none
* OUT  : none
*--------------------------------------------------------------------------
* 	Date        	:    History
* 23/07/2012	  	:	 Creation
****************************************************************************/
static void mx6Q_spi_controller_reset( mx6Q_spi_slave_device *ssd )
{
	iowrite32(0x0,ssd->ioaddr + CTRL_SHIFT);
	udelay(1);
	iowrite32(0x1,ssd->ioaddr + CTRL_SHIFT);
	udelay(1);
}

/****************************************************************************
* Function : mx6Q_spi_controller_init
*--------------------------------------------------------------------------
* Description : function called at initialization time in order
*     			to initialize the control register, then to enable the module
*     			This function initializes also the cfg and the ctrl registers
*     			with values previously defined
*
* --------------------------------------------------------------------------
* IN   : none
* OUT  : none
*--------------------------------------------------------------------------
* 	Date        	:    History
* 23/07/2012	  	:	 Creation
****************************************************************************/
static void mx6Q_spi_controller_init(mx6Q_spi_slave_device 	*ssd)
{
	mx6Q_spi_controller_reset(ssd);
	iowrite32(0x01 ,ssd->ioaddr + CTRL_SHIFT);
	iowrite32(MX6Q_ECPI_CONFIGREG,ssd->ioaddr + CONFIG_SHIFT);
	iowrite32(MX6Q_ECSPI_CONREG ,ssd->ioaddr + CTRL_SHIFT);
	iowrite32(0x00 ,ssd->ioaddr + DMA_SHIFT);
	iowrite32(0x00 ,ssd->ioaddr + PERIOD_SHIFT);
	iowrite32(0x00 ,ssd->ioaddr + TEST_SHIFT);
	iowrite32(0x00 ,ssd->ioaddr + MSGDATA_SHIFT);
}

/****************************************************************************
* Function : mx6Q_spi_slave_write
*--------------------------------------------------------------------------
* Description : this function is called by the ISR. It is called in interrupt
* 				context.
*
* --------------------------------------------------------------------------
* IN   : none
* OUT  : 	0 on success
* 			-1 on error
*--------------------------------------------------------------------------
* 	Date        	:    History
* 23/07/2012	  	:	 Creation
****************************************************************************/
static inline int mx6Q_spi_slave_write( mx6Q_spi_slave_device *ssd )
{
	const u8* tx_buf = (const u8*)ssd->txbuffer;
	int i;
	const u8* tx_buf_tmp =  tx_buf;
	bool sendEndFrame = true;
	u8 nword = 0U;
	u8 offset = 0U;
	unsigned int val = 0U;
	bool  firstTransmission = false;
	/* Get the frame length and divide by 4 in order to determine the number
	 * of words to fill in the TX FIFO
	 */

	nword = (*(tx_buf+len_shift) + FRAMEWARPLEN + 3)>>2;
	if( atomic_read(&TxBuf_state) == START_TRANSMISSION )
	{
	    /* rtpmon */
	    rtp_mon_start_stopwatch(TAG_FILL_START_TRANSFER);
	    /* first time we are here for a new spi message */
		firstTransmission = true;
		if( nword > MAX_TX_SIZEW )
		{
			unsigned int count = ONEFRAMEW - MAX_TX_SIZEW; /* the maximum words we can transmit in second TX */
			/* The message is bigger than 59 words, so the transmission will be split */
			nword = MAX_TX_SIZEW;
			atomic_set( &TxBuf_state, TWOPART_TRANSMISSION );	/* mark the fact that we have a two part transmission */
			mx6Q_spi_set_dma_reg(ssd, ONEFRAMEW - count - SECOND_PART_DUMMY_WRITE); /* set to be interrupted when there is space
																						   for at least the second part of the
																						   transmission and the dummy bytes*/
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_TWO_PART_DMA);
#endif
			sendEndFrame = false;
		}
		else
		{
			mx6Q_spi_set_dma_reg(ssd, SECOND_PART_DUMMY_WRITE-1); /* set to be interrupted when all the real data and a zero were transmitted */
			atomic_set( &TxBuf_state, FINISH_TRANSMISSION );	/* mark the fact that we are done with the transmission */
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_ONE_PART_DMA);
#endif
		}
	}
	else
	{
	    /* rtpmon */
	    rtp_mon_start_stopwatch(TAG_CONTINUE_TRANSFER);
	    /* This is the second time we're here
		   send the remaining word, and then the zero word */
	    val = ioread32(ssd->ioaddr + TEST_SHIFT);
		kmod_trace(SPI_D"second part, TX = %d\n, RX = %d\n",val & 0x7F, (val & 0x7F00)>>8);
		nword -= MAX_TX_SIZEW;
		offset = MAX_TX_SIZEW;
		tx_buf += offset * 4;
		tx_buf_tmp += offset * 4;

		mx6Q_spi_set_dma_reg(ssd, SECOND_PART_DUMMY_WRITE-1); /* set to be interrupted when all the real data and a zero were transmitted */
		atomic_set( &TxBuf_state, FINISH_TRANSMISSION );	/* mark the fact that we are done with the transmission */
#ifdef LATENCY_RB
		latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_FINISH_DMA);
#endif
	}

	/* When the number of words is greater than the allowed number,
	 * no word is written
	 */

	if(nword > ONEFRAMEW)
	{
		return -1;
	}

    /* First we are writing some dummy words so that until the real words are added to the TXFIFO
     * the SPI controller will not output garbage to the VUC, which might look like a real start of frame
     */
	if( true == firstTransmission )
	{
		mx6Q_spi_dummy_write(ssd, FIRST_PART_DUMMY_WRITE);
	}

	mx6Q_spi_mrq(ssd,ASSERTMRQ);

	/* MRQ is asserted, now we write the real words to the TX FIFO.
	 * Because we added some dummy words before asserting,
	 * the SOC will output those zero words and there is no chance for garbage to come out
	 */
	/* Fill the TX FIFO with valid words */
	for(i=0 ; i < nword; i++)
	{
		iowrite32(CastToWord(tx_buf), ssd->ioaddr + TXDATA_SHIFT);
		tx_buf += 4;
	}

	if( true == sendEndFrame )
	{
		mx6Q_spi_dummy_write( ssd, SECOND_PART_DUMMY_WRITE );
	}

	val = ioread32(ssd->ioaddr + TEST_SHIFT);
	if( nword >= 3 && firstTransmission == true)
	{
		kmod_trace(SPI_D"set MRQ for = %02x %02x %02x %02x, TX = %d\n, RX = %d\n", tx_buf_tmp[4],tx_buf_tmp[5],tx_buf_tmp[6],tx_buf_tmp[7],val & 0x7F, (val & 0x7F00)>>8);
	}
	else if( firstTransmission == true )
	{
		kmod_trace(SPI_D"set MRQ for = %02x %02x %02x %02x, TX = %d\n, RX = %d\n", tx_buf_tmp[2],tx_buf_tmp[3],tx_buf_tmp[4],tx_buf_tmp[5],val & 0x7F, (val & 0x7F00)>>8);
	}
#ifdef LATENCY_RB
	latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_FINISHED_TX);
#endif
	return 0;
}

/****************************************************************************
* Function : controller_parseMsg
*--------------------------------------------------------------------------
* Description : this function is in interrupt context; it searches for a test
* message ID on SPI_TEST_CHN_ID channel and fills the SOF timestamp in it
* --------------------------------------------------------------------------
* IN / OUT   : the current RX word
*--------------------------------------------------------------------------
* 	Date        	:    History
* 01/08/2014	  	:	 Creation
****************************************************************************/

static void controller_parseMsg(unsigned int* pCurrentValue)
{
	static unsigned char uchLenBytes = 0;
	static unsigned char uchLenWords = 0;
	static unsigned char uchCurrentWord = 0;
	static bool bIsParsing = false;
	static unsigned int uintSum = 0;
	static unsigned int t3 = 0;
	struct timespec ttms;
	unsigned int reg_stat = *pCurrentValue;
	u8* pchRxBuf = (u8*)pCurrentValue;

	if (false == bIsParsing)
	{
		/* Start parsing if SOF is detected AND the message length is at least SPI_TEST_MSG_MIN_LEN */
		if ((SPI_SOF_WORD == (reg_stat & SPI_SOF_MASK)) && (pchRxBuf[SPI_TEST_MSG_LEN_INDEX] >= SPI_TEST_MSG_MIN_LEN))
		{
			getrawmonotonic(&ttms);
			t3 = 1000U * ttms.tv_sec + ttms.tv_nsec / 1000000U;
			bIsParsing = true;
			uchLenBytes = pchRxBuf[SPI_TEST_MSG_LEN_INDEX];
			/* Compute the number of words that correspond to the entire message (uchLenBytes plus 1 byte for LRC) */
			uchLenWords = ((uchLenBytes + 1) / SPI_TEST_REGISTER_SIZE) + ((((uchLenBytes + 1) % SPI_TEST_REGISTER_SIZE) != 0) ? 1 : 0);
			uintSum = uchLenBytes + pchRxBuf[SPI_TEST_FRAME_TYPE_INDEX];
			uchCurrentWord = 0;
		}
	}
	else
	{
		int i = 0;
		switch (uchCurrentWord)
		{
		case 0:
			/* Expected word is len_lsB 0x01 0x00 0x32 */
			if ((SPI_TEST_CHN_ID != pchRxBuf[0]) || (SPI_TEST_CMD_ECHO_TEST != pchRxBuf[1]) || (SPI_TEST_SCMD_PERF != pchRxBuf[2]))
			{
				bIsParsing = false;
			}
			break;
		case 1:
			/* Expected word is cmd_type counter_msB counter_lsB len_msB */
			if (SPI_TEST_SCMD_PERF_DELAY != pchRxBuf[3])
			{
				bIsParsing = false;
			}
			break;
		case 2:
			/* Expected word is 0xa5a5a5a5 */
			if (SPI_TEST_MSG_SYNC_DWORD != reg_stat)
			{
				bIsParsing = false;
			}
			break;
		case 3:
			/* Expected word is xx xx 0xa5 0xa5 */
			if ((SPI_TEST_MSG_SYNC_BYTE != pchRxBuf[0]) || (SPI_TEST_MSG_SYNC_BYTE != pchRxBuf[1]))
			{
				bIsParsing = false;
			}
			break;
		case 5:
			/* write the timestamp at the moment when SOF was received (t3) at positions 15 (H) and 14 (L)*/
			pchRxBuf[0] = t3 & 0xff;
			pchRxBuf[1] = (t3 >> 8) & 0xff;
			break;
		default:
			/* if it's the last word, update the checksum and write it to the appropriate position*/
			if (uchCurrentWord >= uchLenWords - 1)
			{
				unsigned int uCrcPos = uchLenBytes % SPI_TEST_REGISTER_SIZE;
				bIsParsing = false;
				for (i = 0; i < uCrcPos; i++)
				{
					uintSum += pchRxBuf[i];
				}
				pchRxBuf[uCrcPos] = ApplyTag(uintSum);
			}
			break;
		}

		if (bIsParsing)
		{
			/* update the checksum at every new word */
			for (i = 0; i < SPI_TEST_REGISTER_SIZE; i++)
			{
				uintSum += pchRxBuf[i];
			}
			++uchCurrentWord;
		}
		else
		{
			uintSum = 0;
			uchCurrentWord = 0;
			uchLenBytes = 0;
			uchLenWords = 0;
		}
	}
}


/****************************************************************************
* Function : controller_trimMsg_worker
*--------------------------------------------------------------------------
* Description : this function is in interrupt context; it has to get the RX word
* 				and it stores this word in the current buffer. Then, after receiving
* 				a whole frame, it calls a work_task that handles the frame
* 				in a thread context
*
* --------------------------------------------------------------------------
* IN   : none
* OUT  : none
*--------------------------------------------------------------------------
* 	Date        	:    History
* 23/07/2012	  	:	 Creation
*
* 02/08/2012			  Disable of interrupt is done here
* 						  This function also triggers the task that
* 						  activates the wxriting to the RTP
****************************************************************************/

static void controller_trimMsg_worker( mx6Q_spi_slave_device *ssd )
{
	unsigned int reg_stat = 0U;
	unsigned int wrote = 0U;
	unsigned int bytesToWrite = 0U;
	u8* rx_buf = (u8*)&reg_stat;
	unsigned long flags = 0UL;
	bool  wrote_data = false;
	static u8 timestamp_buffer[256];
	int offset = 0;

	while(ioread32(ssd->ioaddr + STATUS_SHIFT) & STAT_RR)/* During the receiving process, some new words may be received */
	{
		if( kfifo_avail(&g_isr_fifo) >= sizeof( reg_stat ) )
		{
			/* There is enough space in the kfifo to write at least a word */
			reg_stat = ioread32(ssd->ioaddr + RXDATA_SHIFT);
			if( reg_stat != 0U )
			{
				kmod_trace(SPI_D"recv = 0x%08x\n", reg_stat);
			}
			reg_stat = swap_to_le32(reg_stat);
			bytesToWrite = sizeof( reg_stat );
			if( offset + bytesToWrite <= 256 )
			{
				memcpy(timestamp_buffer+offset, rx_buf, bytesToWrite);
				offset += bytesToWrite;
			}
			wrote = 0U;

			/* Parse the word in order to add timestamp if the test message is found */
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_PARSE_TEST_START);
#endif
			controller_parseMsg(&reg_stat);
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_PARSE_TEST_END);
#endif
			while( bytesToWrite > 0U )
			{
				unsigned int kfifo_wrote = 0U;
				kfifo_wrote = kfifo_in( &g_isr_fifo, rx_buf + wrote, bytesToWrite );
				bytesToWrite -= kfifo_wrote;
				wrote += kfifo_wrote;
			}
#ifndef RTP_MON_REMOVED
			{
		    	unsigned int fifo_bytes_avail = kfifo_avail(&g_isr_fifo);
		    	rtp_mon_atomic_update_space_avail(RTP_BUF_IND_ISR_FIFO_MIN_BYTES_AVAIL, fifo_bytes_avail);
			}
#endif /* RTP_MON_REMOVED */
			wrote_data = true;
		}
		else
		{
			/* there is no space in the kfifo for a word, disable the rx interrupt so as not to cause
			    a interrupt storm and let the consumer threads run, these threads will then
				enable the rx interrupt after there is space for at least 256 bytes */
			spin_lock_irqsave(&g_rx_isr_lock, flags);
			if( false == g_rx_interrupt_disabled )
			{
				mx6Q_spi_disable_interrupt(ssd,INT_RREN);
				g_rx_interrupt_disabled = true;
			}
			spin_unlock_irqrestore(&g_rx_isr_lock, flags);
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_NO_SPACE);
#endif
			break;
		}
	}


	if( true == wrote_data )
	{
#ifdef LATENCY_RB
		latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_COPY_START);
#endif
		timestamp_rb_add(timestamp_buffer,offset,_ISR_PRE_ADD_STEP);
		spin_lock_irqsave(&g_data_avail_lock, flags);
		timestamp_rb_update(timestamp_buffer,offset,_ISR_POST_ADD_STEP);
		g_data_avail = ISR_DATA_AVAIL;
		wake_up_interruptible(&g_data_avail_queue);
		spin_unlock_irqrestore(&g_data_avail_lock, flags);
#ifdef LATENCY_RB
		latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_COPY_END);
#endif
	}
}

/****************************************************************************
* Function : mx6Q_spi_isr
*--------------------------------------------------------------------------
* Description : function defined to handle the ECSPI interrupt
*
* --------------------------------------------------------------------------
* IN   : irqs --> interrupt value set by the kernel
* 			 dev_id --> address of the device
*
* OUT  : irqreturn_t :   irq handle status
*--------------------------------------------------------------------------
* 	Date        	:    History
* 23/07/2012	  	:	 Creation
****************************************************************************/

static irqreturn_t mx6Q_spi_isr(int irq, void *dev_id)
{
	mx6Q_spi_slave_device *ssd = dev_id;
	unsigned int val = 0U;

#ifdef LATENCY_RB
	latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_ENTERED );
#endif

	if (ioread32(ssd->ioaddr + STATUS_SHIFT) & STAT_RO)
	{
		iowrite32(STAT_RO, ssd->ioaddr + STATUS_SHIFT ); /* clear the RX FIFO overflow bit */
		kmod_trace(SPI_E"RX FIFO has overflowed\n");
		printk(SPI_E"RX FIFO has overflowed\n");
	}

	val = ioread32(ssd->ioaddr + TEST_SHIFT);

	kmod_trace(SPI_D"TX = %d, RX = %d\n",val & 0x7F, (val & 0x7F00)>>8);

	if( (ioread32(ssd->ioaddr + INT_SHIFT) & INT_TDREN)
		&&
		(ioread32(ssd->ioaddr + STATUS_SHIFT) & STAT_TDR)
	)
	{
		/* The number of words in the TXFIFO is lower or equal to TX THRESHOLD */
		if( ( atomic_read( &TxBuf_state ) == START_TRANSMISSION ) || ( atomic_read( &TxBuf_state ) == TWOPART_TRANSMISSION ) )
		{
#ifdef LATENCY_RB
			if( atomic_read( &TxBuf_state ) == START_TRANSMISSION )
			{
				latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_FIRST_TX);
			}
			else
			{
				latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_SECOND_TX);
			}
#endif
			mx6Q_spi_slave_write(ssd);
		}
		else if( atomic_read( &TxBuf_state ) == FINISH_TRANSMISSION )
		{
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_FINISH_TX);
#endif
			kmod_trace(SPI_D"MRQ disabled, TX = %d, RX = %d\n",val & 0x7F, (val & 0x7F00)>>8);

			mx6Q_spi_mrq(ssd,DEASSERTMRQ);
			mx6Q_spi_disable_interrupt( ssd, INT_TDREN ); /* disable THRESHOLD interrupt */
			mx6Q_spi_set_dma_reg( ssd,0U );
			atomic_set( &TxBuf_state, NO_TRANSMISSION );
			complete(&mx6Q_spi_int_completion);
			rtp_mon_stop_stopwatch();
		}
	}

	if(
		(ioread32(ssd->ioaddr + INT_SHIFT) & INT_RREN)
		&&
		(ioread32(ssd->ioaddr + STATUS_SHIFT) & STAT_RR)
	)
	{
#ifdef LATENCY_RB
		   latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_RX);
#endif
		/* Word is received by the ECSPI */
		   controller_trimMsg_worker(ssd);
	}
#ifdef LATENCY_RB
	latency_rb_mark_event(g_spi_isr_event_node, SPI_ISR_EXIT);
#endif
	return IRQ_HANDLED;
}

static bool rtp_isr_is_data_avail( void )
{
	bool ret_value = false;
	unsigned long flags = 0UL;

#ifdef LATENCY_RB
	latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_WAIT_CHECK);
#endif
	spin_lock_irqsave(&g_data_avail_lock, flags);
	if( g_data_avail == ISR_DATA_AVAIL )
	{
		ret_value = true;
	}
	spin_unlock_irqrestore(&g_data_avail_lock, flags);
#ifdef LATENCY_RB
	latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_WAIT_CHECK_END);
#endif
	return ret_value;
}

static int rtp_isr_data_thread(void *data)
{
	static unsigned char temp_buffer[ISR_BUFFER_SIZE];
	unsigned int len = 0U;
	int ret = 0;
	unsigned long flags = 0UL;
	mx6Q_spi_slave_device *ssd = (mx6Q_spi_slave_device *)data;

	kmod_trace(SPI_I"starting rtp_parser\n");
    printk(SPI_I"starting rtp_parser\n");
	ret = rtp_init_parser();
#ifdef LATENCY_RB
	g_spi_consumer_event_node = latency_rb_add_node(SPI_CONSUMER_EVENT_COUNT,SPI_CONSUMER_NODE_NAME,g_spi_consumer_event_table);
#endif

	if( ret >= 0 )
	{
		while(!kthread_should_stop())
		{
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_SLEEP);
#endif
			do
			{
				ret = wait_event_interruptible_timeout( g_data_avail_queue, rtp_isr_is_data_avail() == true, msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
			}while(ret <= 0);
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_WOKEUP);
#endif
			if( ret > 0 )
			{
				len = kfifo_len( &g_isr_fifo );
				while( len > 0 )
				{
					if( len > ISR_BUFFER_SIZE )
					{
						len = ISR_BUFFER_SIZE;
					}
#ifdef LATENCY_RB
					latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_LEN);
#endif
					len = kfifo_out(&g_isr_fifo, temp_buffer, len);
					timestamp_rb_update(temp_buffer,len,_PROT_PARSER_STEP);
#ifdef LATENCY_RB
					latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_TIMESTAMP);
#endif
					rtp_load_with_data(temp_buffer, len);
#ifdef LATENCY_RB
					latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_LOAD_PARSER);
#endif
					kmod_trace(SPI_D"loaded\n");
					len = kfifo_len( &g_isr_fifo );
				}
#ifdef LATENCY_RB
				latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_FLAG_START);
#endif

				len = kfifo_len( &g_isr_fifo );
				if( ISR_BUFFER_SIZE - len >= HW_FIFO_SIZE )
				{
					/* there is enough space for the whole HW FIFO to fit */
					spin_lock_irqsave(&g_rx_isr_lock, flags);
					if( true == g_rx_interrupt_disabled )
					{
						mx6Q_spi_enable_interrupt(ssd,INT_RREN);
						g_rx_interrupt_disabled = false;
					}
					spin_unlock_irqrestore(&g_rx_isr_lock, flags);
				}

				spin_lock_irqsave(&g_data_avail_lock, flags);
				len = kfifo_len( &g_isr_fifo );
				if( len == 0 )
				{
					g_data_avail = ISR_DATA_UNAVAIL;
				}
				spin_unlock_irqrestore(&g_data_avail_lock, flags);
#ifdef LATENCY_RB
				latency_rb_mark_event(g_spi_consumer_event_node, SPI_CONS_FLAG_END);
#endif
			}
		}
	}
	else
	{
	    kmod_trace(SPI_E"failed to load rtp_parser\n");
        printk(SPI_E"failed to load rtp_parser\n");
	}
	return 0;
}

static void spi_testMsg_addTimestamp(void* data)
{
	int i = 0;
	u8* pdata = (u8*)data;
	if ((NULL != pdata) && (SPI_SOF_BYTE == pdata[SPI_TEST_SOF_INDEX]) && (SPI_SOF_BYTE == pdata[SPI_TEST_SOF_INDEX + 1])			/* SOF */
			&& (0x00U == (pdata[SPI_TEST_FRAME_TYPE_INDEX] & SPI_TEST_FRAME_TYPE_MASK))												/* is user data frame */
			&& (pdata[SPI_TEST_SOF_LEN_INDEX] >= SPI_TEST_MSG_MIN_LEN)																/* valid length */
			&& (SPI_TEST_CHN_ID == pdata[SPI_TEST_FRM_CHN_ID_INDEX]) && (SPI_TEST_CMD_ECHO_TEST == pdata[SPI_TEST_CMD_INDEX])		/* channel id and command id */
			&& (SPI_TEST_SCMD_PERF == pdata[SPI_TEST_SCMD_INDEX]) && (SPI_TEST_SCMD_PERF_DELAY == pdata[SPI_TEST_SCMD_TYPE_INDEX]))	/* subcommand id and subcommand type */
	{
		unsigned int sum = 0;
		unsigned int t2 = 0;
		unsigned int uLrcPos = SPI_TEST_FRAME_HEADER_LEN + (unsigned int)pdata[SPI_TEST_MSG_LEN_INDEX];
		struct timespec tts;
		getrawmonotonic(&tts);
		t2 = 1000U * tts.tv_sec + tts.tv_nsec / 1000000U;
		pdata[SPI_TEST_T2L_INDEX] = t2 & (unsigned int)0xFF;
		pdata[SPI_TEST_T2H_INDEX] = (t2 >> 8) & (unsigned int)0xFF;
		for (i = 0; i < uLrcPos; ++i)
		{
			/* SOF bytes don't count for LRC*/
			if (i >= 2)
			{
				sum += pdata[i];
			}
		}
		pdata[i] = ApplyTag(sum);
	}
}


static void spi_reset(mx6Q_spi_slave_device *ssd)
{
	u8* pdata = (u8*)ssd->txbuffer;
	if ((NULL != pdata) && (SPI_SOF_BYTE == pdata[0]) && (SPI_SOF_BYTE == pdata[1])			/* SOF */
			&& (0x00U != (pdata[2] & 0xE0))												    /* is not user data frame */
			&& (pdata[3] == 0x00))               											/* 0 length */
	{

		iowrite32(0x0,ssd->ioaddr + CTRL_SHIFT);
		udelay(1);

		iowrite32(0x01 ,ssd->ioaddr + CTRL_SHIFT);
		udelay(1);

		iowrite32(MX6Q_ECPI_CONFIGREG,ssd->ioaddr + CONFIG_SHIFT);
		iowrite32(MX6Q_ECSPI_CONREG ,ssd->ioaddr + CTRL_SHIFT);
		iowrite32(0x00 ,ssd->ioaddr + DMA_SHIFT);
		iowrite32(0x00 ,ssd->ioaddr + PERIOD_SHIFT);
		iowrite32(0x00 ,ssd->ioaddr + TEST_SHIFT);
		iowrite32(0x00 ,ssd->ioaddr + MSGDATA_SHIFT);

		mx6Q_spi_enable_interrupt(ssd,INT_RREN);
	}
}

/*****************************************************************************************************************************************************************/
/****************************************************************************
* Function : spi_send_thread
*--------------------------------------------------------------------------
* Description : this function does a blocking read on the "transmit" FIFO
* 				in order to retrieve frames to be transmitted
* 				When a new frame becomes available, it enables the transmit
* 				interrupt that triggers the interrupt. ISR is then executed
*
* --------------------------------------------------------------------------
* IN   : none
* OUT  : none
*--------------------------------------------------------------------------
* 	Date        	:    History
* 23/07/2012	  	:	 Creation
****************************************************************************/
int spi_send_thread(void *thread_data)
{
	mx6Q_spi_slave_device *ssd = (mx6Q_spi_slave_device *)thread_data;
	int numberWait;
	long completeWait;
	int ret = 0;
#ifdef LATENCY_RB
	g_spi_send_event_node = latency_rb_add_node(SPI_SEND_EVENT_COUNT,SPI_SEND_NODE_NAME,g_spi_send_event_table);
#endif
	while(1)
	{
		memset(ssd->txbuffer, 0 , RTP_ONEFRAME);
		kmod_trace(SPI_D"starting send\n");
#ifdef LATENCY_RB
		latency_rb_mark_event(g_spi_send_event_node, SPI_SEND_SLEEP );
#endif
		ret = pqmgr_read( rtp_get_transmit_group(), ssd->txbuffer, RTP_ONEFRAME, NULL);
#ifdef LATENCY_RB
		latency_rb_mark_event(g_spi_send_event_node, SPI_SEND_WOKEUP );
#endif
		if( ret <= 0 )
		{
			kmod_trace(SPI_E"pqmgr returned error, ret = %d\n",ret);
		}
		else
		{
			/* it the current message is the RTP delay test message, fill the t2 timestamp into it and recompute LRC */
			spi_testMsg_addTimestamp(ssd->txbuffer);
			/* reset spi cell in case of non-user data frame*/
			spi_reset(ssd);
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_send_event_node, SPI_SEND_TIMESTAMP );
#endif
			atomic_set(&TxBuf_state, START_TRANSMISSION);
			/* rtpmon */
			rtp_mon_start_stopwatch(TAG_START_TRANSFER);

			mx6Q_spi_set_dma_reg(ssd, SECOND_PART_DUMMY_WRITE); /* when there is no transmission we always have at most SECOND_PART_DUMMY_WRITE words in the TX FIFO
                 	 	 	 	 	 	 	 	 	   so if we set to be interrupted at MAX_DUMMY_WRITES+1, we will be immediately interrupted */
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_send_event_node, SPI_SEND_DMA );
#endif
			mx6Q_spi_enable_interrupt(ssd,INT_TDREN);
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_send_event_node, SPI_SEND_INT );
#endif
			numberWait = 0;

			/* the send thread waits here until the end of the transmission
			 * the mx6Q_spi_int_completion is set in the ISR after transmission
			 * completion
			 */
			completeWait = wait_for_completion_interruptible(&mx6Q_spi_int_completion);
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_send_event_node, SPI_SEND_WOKEUP_INT );
#endif
			/*	notify that the frame was sent
                	We don't check if we actually sent a frame of type SYNC,
                	but we don't care because the overhead for calling rtp_admin_set_sending_sync
                	is low because we use atomic_set */
			rtp_admin_set_sending_sync(false);

			/*
			 * 26.11.2013, Ionut Frunza: mdelay call is a busy sleep call which cause unjustified CPU load
			 * The call can be replaced with msleep(2),
			 * but after code analysis, it seams the sleep is not needed within current implementation
			 * The initial comment "EMA20120627 .." does not make any sense in the current implementation
			 * mdelay(2);//EMA20120627 added in order to cope with persitent low MRQ level -changed 20120307 for KTR
			 */

			/*
			 * 23.06.2014 Marian Postevca: It seems we do need a sleep between two transmissions.
			 * In rescue image, the VUC isn't running an OS, and can't setup an interrupt on MRQ.
			 * If the transition from LOW to HIGH and back to LOW is too fast, the VUC will miss this transition,
			 * and consider it the same transmission(VUC is polling on the MRQ line in rescue image).
			 * So the sleep in rescue image should be twice the VUC polling time, which currently is 1 ms, so we should have
			 * a sleep of 2 ms.
			 * In application mode and TSW we will use a sleep of about 150-200 us to account for the MRQ transition latency.
			 * It seems that the MRQ transition from LOW to HIGH is about 100 us, and the VUC doesn't detect the second message if in
			 * a timeframe under 100 us two messages are transmitted from SOC to VUC.
			 */
			if( delay_tx_us > 0 )
			{
				usleep_range(delay_tx_us, delay_tx_us + (delay_tx_us/4));
			}
#ifdef LATENCY_RB
			latency_rb_mark_event(g_spi_send_event_node, SPI_SEND_SLEEP_FINISHED );
#endif
		}
		if(kthread_should_stop())
			break;
	}

	return 0;
}


static const struct of_device_id imx6spi_of_match[] = {
	{ .compatible = "conti,ntw", },
	{ /* end of list */ },
};

MODULE_DEVICE_TABLE(of, imx6spi_of_match);


static struct platform_driver imx6_of_driver = {
	.driver = {
		.name = DRV_DESC,
		.owner = THIS_MODULE,
		.of_match_table = imx6spi_of_match,
	},
	.probe		= mx6Q_spi_controller_probe,
	.remove		= mx6Q_spi_controller_remove,
};
static int mx6Q_spi_controller_probe(struct platform_device *pdev)
{
	struct spi_master 		*master = NULL;
	struct device_node 		*ecspi_np = NULL;
	mx6Q_spi_slave_device 	*ssd = NULL;
	struct resource 		mem;
	int 					ret = 0;
	struct sched_param 		param = { .sched_priority = MAX_RT_PRIO - 3 };

	kmod_trace(SPI_I"probe called\n");
	rtp_admin_start_sync(); /* start the syncronization process when we know that the spi driver is being probed */
							/* in case the probe operation fails the timeout timer will expire and cause a system reset */
							/* before, this function was called from rtp_admin layer, but this layer can sometimes start by more than 250 ms before the spi probe function */
							/* this caused a rtp resync */
	master = spi_alloc_master(&pdev->dev, sizeof (mx6Q_spi_slave_device));
	if(!master)
	{
		kmod_trace(SPI_E"probe - spi_alloc_master failed!\n");
		ret = -ENOMEM;
		goto failed_ret;
	}
	ssd = spi_master_get_devdata(master);

	ssd->bus_num =	SPI_BUS_NUM; /* [VISHAL & ARIEL]: Merged for Rebaseline of 5.0.5 Task */
	of_property_read_u32(pdev->dev.of_node, "bus-num", &ssd->bus_num);
	kmod_trace(SPI_I"using bus_num = %d\n",ssd->bus_num);

	ssd->chipselect_num = 1;	/* [VISHAL & ARIEL]: Merged for Rebaseline of 5.0.5 Task */

	of_property_read_u32(pdev->dev.of_node, "chipselect-num", &ssd->chipselect_num);
	kmod_trace(SPI_I"using chipselect_num = %d\n",ssd->chipselect_num);

	ecspi_np = of_parse_phandle(pdev->dev.of_node, "ecspi-module", 0);
	if (!ecspi_np)
	{
		kmod_trace(SPI_E"ecspi-module entry not found\n");
		ret = -EINVAL;
		goto fail_parse_phandle;
	}

	ssd->ecspi_pdev = of_find_device_by_node(ecspi_np);
	if (!ssd->ecspi_pdev)
	{
		kmod_trace(SPI_E"failed to find ECSPI platform device\n");
		ret = -EINVAL;
		goto fail_find_ecspi;
	}

	of_address_to_resource(ssd->ecspi_pdev->dev.of_node, 0, &mem);

	of_irq_to_resource(ssd->ecspi_pdev->dev.of_node, 0, &mem);
	ssd->irq = mem.start;

	ssd->ioaddr = of_iomap(ssd->ecspi_pdev->dev.of_node,0);
	if(ssd->ioaddr==NULL)
	{
		kmod_trace(SPI_E"Error while iomap\n");
		ret = -ENOMEM;
		goto fail_ioremap;
	};

	/* enable ecspi peripheral clock */
	ssd->core_clk = devm_clk_get(&(ssd->ecspi_pdev->dev), "per");
	if (IS_ERR(ssd->core_clk))
	{
		ret = PTR_ERR(ssd->core_clk);
		kmod_trace(SPI_E"Cannot get the clock: %d\n", ret);
		goto fail_clk_get;
	}
	clk_prepare_enable(ssd->core_clk);

	ssd->mrq_gpio = of_get_named_gpio(pdev->dev.of_node, "mrq-gpio", 0);
	if (!gpio_is_valid(ssd->mrq_gpio))
	{
		kmod_trace(SPI_E"invalid or missing mrq-gpio\n");
		ret = -ENODEV;
		goto fail_mrq;
	}

	ret = gpio_request(ssd->mrq_gpio, "SPI_MRQ");
	if( ret )
	{
		kmod_trace(SPI_E"failed to request GPIOs!\n");
		goto fail_mrq_request;
	}

	gpio_direction_output(ssd->mrq_gpio, 1);

	ssd->master = master;
	ssd->txbuffer = one_frame_buf_sending;
	master->bus_num = (typeof(master->bus_num))(ssd->bus_num);
	master->num_chipselect = (typeof(master->num_chipselect))(ssd->chipselect_num);
	master->cleanup = mx6Q_spi_slave_cleanup;
	master->setup = mx6Q_spi_slave_setup;
	master->transfer_one_message = mx6Q_spi_transfer_one_message;
	master->unprepare_transfer_hardware = mx6Q_spi_unprepare_transfer_hardware;
	master->prepare_transfer_hardware = mx6Q_spi_prepare_transfer_hardware;

	platform_set_drvdata(pdev, ssd);

	ret = spi_register_master (master);
	if( ret < 0 )
	{
		kmod_trace(SPI_E"can't register master\n");
		ret = -ENXIO;
		goto failed_spi_register;
	}

	mx6Q_spi_mrq(ssd,DEASSERTMRQ);
	mx6Q_spi_controller_init(ssd);

	ret = request_irq (ssd->irq, mx6Q_spi_isr, 0, driver_name, ssd);
	if (ret)
	{
		kmod_trace(SPI_E"Error requesting irq, ret = %d \n", ret);
		ret = -EINVAL;
		goto fail_request_irq;
	}

	/* enable rx ready interrupt for reading */
	mx6Q_spi_enable_interrupt(ssd,INT_RREN);

	g_rtp_isr_data_ts = kthread_run(rtp_isr_data_thread  , ssd, "rtp_isr_data_thread" );
	if(IS_ERR(g_rtp_isr_data_ts))
	{
		printk(KERN_ERR"ntw: cannot create rtp_isr_data_thread\n");
	}
	else
	{
		if( sched_setscheduler(g_rtp_isr_data_ts, SCHED_FIFO, &param) )
		{
			printk(KERN_ERR"ntw: cannot set rtp_isr_data_thread scheduling policy\n");
		}
	}

	/* This thread is used for the transmission of frames on the SPI */
	mx6Q_sending_worker_ts = kthread_run(spi_send_thread, ssd, "spi_send_thread");
	if(IS_ERR(mx6Q_sending_worker_ts))
	{
		printk(KERN_ERR"ntw: cannot create spi_send_thread\n");
	}
	else
	{
		if( sched_setscheduler(mx6Q_sending_worker_ts, SCHED_FIFO, &param) )
		{
			printk(KERN_ERR"ntw: cannot set spi_send_thread scheduling policy\n");
		}
	}

	kmod_trace(SPI_I"done probe\n");
	return 0;

fail_request_irq:
failed_spi_register:
	gpio_free(ssd->mrq_gpio);
	platform_set_drvdata(pdev, NULL);
fail_mrq_request:
fail_mrq:
	clk_disable(ssd->core_clk);
	devm_clk_put(&ssd->ecspi_pdev->dev, ssd->core_clk);
fail_clk_get:
	iounmap(ssd->ioaddr);
fail_ioremap:
fail_find_ecspi:
fail_parse_phandle:
	 spi_master_put(master);
failed_ret:
	return ret;
}

static int mx6Q_spi_controller_remove(struct platform_device *pdev)
{
	return 0;
}


int __init mx6Q_spi_init(void)
{
	if( delay_tx_us < 0 )
	{
		printk(SPI_W"delay_tx_us is negative = %d, setting to %d\n", delay_tx_us, DEFAULT_DELAY_BETWEEN_TX );
		delay_tx_us = DEFAULT_DELAY_BETWEEN_TX;
	}
	printk(SPI_I"delay_tx_us = %d\n", delay_tx_us);
	atomic_set(&TxBuf_state, 0);
	kfifo_init(&g_isr_fifo,g_isr_buffer,ISR_BUFFER_SIZE);
	init_completion(&mx6Q_spi_int_completion);
#ifdef LATENCY_RB
	g_spi_isr_event_node = latency_rb_add_node(SPI_ISR_EVENT_COUNT,SPI_ISR_NODE_NAME,g_spi_isr_event_table);
#endif
	return platform_driver_register(&imx6_of_driver);
}

/****************************************************************************
* Function : mx6Q_spi_exit
*--------------------------------------------------------------------------
* Description : this function is called automatically when we unload the
* 				spi driver module
*
*
* --------------------------------------------------------------------------
* IN   : none
* OUT  : none
*--------------------------------------------------------------------------
* 	Date        	:    History
* 23/07/2012	  	:	 Creation
****************************************************************************/
void __exit mx6Q_spi_exit(void)
{
	platform_driver_unregister(&imx6_of_driver);
}



