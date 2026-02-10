/*
 * PCIe TrB Driver for QuickSilver.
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
#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/pci.h>
#include <linux/msi.h>
#include <linux/interrupt.h>
#include <linux/ioport.h>
#include <linux/device.h>
#include <linux/slab.h>
//#include <linux/init.h
#include <linux/file.h>
#include <linux/cdev.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/delay.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/wait.h>
#include <linux/poll.h>
#include <linux/kthread.h>
#include <linux/version.h>

#define BOOLEAN bool
#include "hydra/trbapi.h"
#include "quicksilver_ioctls.h"
#include "pcie_trb.h"
#include "pcie_trb_fops.h"
#include "trb_userspaceif.h"
#ifdef QS_PROFILING
#include <linux/time.h>
#endif

#define QUICKSILVER_VENDOR_ID 0x18E5
#define QUICKSILVER_DEVICE_ID 0x0007
#define QUICKSILVER_CLASS     0x07
#define QUICKSILVER_INTERFACE 80
#define BASE_MINOR 0
#define PCIETRB_DEVS_MAX 1

int wait_for_pcietrb_tx_complete(struct completion *done, int timeout);
static int pcietrb_send_transactions(struct trb_device *trb_device, TRB_FRAME_RW *frames, uint32_t num_frames);
static void rx_bh(struct work_struct *);
static void pcie_trb_readHtbbTxn(struct pcie_trb_hwinfo *hw, u32 rxq_index, u32 rxq_outdex, u32 rxq_entries);
static int rcv_buf_stale_timer_poll_thread(void *data);
static void rcv_buff_remove(struct list_head *q, struct pcie_trb_hwinfo *hw);
static struct task_struct *rcv_stale_tmr_thread;
int                       rx_wq_cnt = 0x0;
static struct class       *pcie_trb_class;
static unsigned int       pcietrb_major;
u32                       rx_irq_rcvd = 0x0;
static DECLARE_COMPLETION(done);
Trb_Device_Type_t         trb_device_type;
unsigned char tbridge_subsys_id; /* Used for Sniffer: copy only transactions whose destination subsystem is not the TBridge subsystem ID */

void pcie_trb_blockiobuf_swap_to_le(u8 *buf, int txnReceived, struct pcie_trb_hwinfo *hw, u32 rxq_outdex, u32 rxq_entries);

/* PCIE Quicksilver Register Map */
unsigned const VBR1_COMMAND                = 0 << 2;  /**/
unsigned const VBR1_STATUS                 = 1 << 2;  /**/
unsigned const VBR1_TXQ1_ADDR_LSW          = 2 << 2;  /**/
unsigned const VBR1_TXQ1_ADDR_MSW          = 3 << 2;  /**/
unsigned const VBR1_TXQ2_ADDR_LSW          = 4 << 2;  /**/
unsigned const VBR1_TXQ2_ADDR_MSW          = 5 << 2;  /**/
unsigned const VBR1_RXQ_ADDR_LSW           = 6 << 2;  /**/
unsigned const VBR1_RXQ_ADDR_MSW           = 7 << 2;  /**/
unsigned const VBR1_TXQ1_ENTRIES           = 8 << 2;  /**/
unsigned const VBR1_TXQ2_ENTRIES           = 9 << 2;  /**/
unsigned const VBR1_RXQ_ENTRIES            = 10 << 2; /**/
unsigned const VBR1_TXQ1_INDEX             = 11 << 2; /**/
unsigned const VBR1_TXQ1_OUTDEX            = 12 << 2; /**/
unsigned const VBR1_TXQ2_INDEX             = 13 << 2; /**/
unsigned const VBR1_TXQ2_OUTDEX            = 14 << 2; /**/
unsigned const VBR1_RXQ_INDEX              = 15 << 2; /**/
unsigned const VBR1_RXQ_OUTDEX             = 16 << 2; /**/
unsigned const VBR1_RXQ_BATCH_SIZE         = 17 << 2; /**/
unsigned const VBR1_RXQ_INT_INTERVAL       = 18 << 2; /**/
unsigned const VBR1_RXQ_LAST_INT_INDEX     = 19 << 2; /**/
unsigned const VBR1_TXQ_INT_LEVEL          = 20 << 2; /**/
unsigned const VBR1_DEVICE_CHIP_ID         = 21 << 2; /**/
unsigned const VBR1_LINK_STATUS_RX         = 22 << 2; /**/
unsigned const VBR1_LINK_STATUS_TX         = 23 << 2; /**/
unsigned const VBR1_TRANS_BUS_DEBUG        = 24 << 2; /**/
unsigned const VBR1_HTBB_CLK_PRG_DM        = 25 << 2; /**/

unsigned const VBR1M_COMMAND_RUN           = 1 << 0;  /**/
unsigned const VBR1M_COMMAND_RXIRQEN       = 1 << 1;  /**/
unsigned const VBR1M_COMMAND_TX1IRQEN      = 1 << 2;  /**/
unsigned const VBR1M_COMMAND_TX2IRQEN      = 1 << 3;  /**/
unsigned const VBR1M_COMMAND_SPIIRQEN      = 1 << 6;  /**/
unsigned const VBR1M_COMMAND_SPIACC        = 1 << 7;  /*SPI acceleration ON*/

unsigned const VBR1M_STATUS_RUNNING        = 1 << 0;  /**/
unsigned const VBR1M_STATUS_RXIRQ          = 1 << 1;  /**/
unsigned const VBR1M_STATUS_TX1IRQ         = 1 << 2;  /**/
unsigned const VBR1M_STATUS_TX2IRQ         = 1 << 3;  /**/
unsigned const VBR1M_STATUS_SPIIRQ         = 1 << 6;  /**/

#ifdef QS_PROFILING
struct timeval Tx_Int_Timeout_St, Tx_Int_Timeout_Et;
struct timeval Tx_Int_St, Tx_Int_Et;
struct timeval Rx_Int_St, Rx_Int_Et;
long           tx_total_usec_elapsed = 0x0;
long           rx_total_usec_elapsed = 0x0;
#endif

/*u32 inline pciet_read_0(struct pcie_trb_hwinfo *dev, u32 reg)
{
	u32 ret;

	ret = readl(dev->bar0_vaddr + reg);

	return ret;
}

u32 inline pciet_read_2(struct pcie_trb_hwinfo *dev, u32 reg)
{
	u32 ret;

	ret = readl(dev->bar2_vaddr + reg);

	return ret;
}
*/

void inline pciet_write_0(struct pcie_trb_hwinfo *dev, u32 reg, u32 val)
{
	writel(val, dev->bar0_vaddr + reg);
}

/*
inline void pciet_write_2(struct pcie_trb_hwinfo *dev, u32 reg, u32 val)
{
	writel(val, dev->bar2_vaddr + reg);
}
*/

void pcie_trb_buf_swap_to_le(u8 *buf)
{
	int i;

	for (i = 0; i < (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN); i += 4)
		swab32s((u32 *)(buf + i));
}


void pcie_trb_blockiobuf_swap_to_le(u8 *buf, int txnReceived, struct pcie_trb_hwinfo *hw, u32 rxq_outdex, u32 rxq_entries)
{
	int i = 0;
	int cnt = 0;

	for (cnt = 0; cnt < txnReceived; cnt++) {
		for (i = 0; i < (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN); i += 4)
			swab32s((u32 *)(buf + i));

		rxq_outdex++;
		rxq_outdex %= rxq_entries;
		/* If rxq_outdex Rollback happened */
		if (0 == rxq_outdex)
			buf = (unsigned char *)hw->virt_addr + RXQ_OFFSET;
		else
			buf += (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
	}
}

void print_bar0_regs(struct pcie_trb_hwinfo *hw)
{
	if (!hw) {
		trb_print(" hw is NULL in %s\n", __func__);
		return;
	}
	trb_print("VBR1_COMMAND = %x \n", pciet_read_0(hw, VBR1_COMMAND));
	trb_print("VBR1_STATUS = %x \n", pciet_read_0(hw, VBR1_STATUS));
	trb_print("VBR1_TXQ1_ADDR_LSW = %x \n", pciet_read_0(hw, VBR1_TXQ1_ADDR_LSW));
	trb_print("VBR1_TXQ1_ADDR_MSW = %x \n", pciet_read_0(hw, VBR1_TXQ1_ADDR_MSW));
	trb_print("VBR1_TXQ2_ADDR_LSW = %x \n", pciet_read_0(hw, VBR1_TXQ2_ADDR_LSW));
	trb_print("VBR1_TXQ2_ADDR_MSW = %x \n", pciet_read_0(hw, VBR1_TXQ2_ADDR_MSW));
	trb_print("VBR1_RXQ_ADDR_LSW = %x \n", pciet_read_0(hw, VBR1_RXQ_ADDR_LSW));
	trb_print("VBR1_RXQ_ADDR_MSW = %x \n", pciet_read_0(hw, VBR1_RXQ_ADDR_MSW));
	trb_print("VBR1_TXQ1_ENTRIES = %x \n", pciet_read_0(hw, VBR1_TXQ1_ENTRIES));
	trb_print("VBR1_TXQ2_ENTRIES = %x \n", pciet_read_0(hw, VBR1_TXQ2_ENTRIES));
	trb_print("VBR1_RXQ_ENTRIES = %x \n", pciet_read_0(hw, VBR1_RXQ_ENTRIES));
	trb_print("VBR1_TXQ1_INDEX = %x \n", pciet_read_0(hw, VBR1_TXQ1_INDEX));
	trb_print("VBR1_TXQ1_OUTDEX = %x \n", pciet_read_0(hw, VBR1_TXQ1_OUTDEX));
	trb_print("VBR1_TXQ2_INDEX = %x \n", pciet_read_0(hw, VBR1_TXQ2_INDEX));
	trb_print("VBR1_TXQ2_OUTDEX = %x \n", pciet_read_0(hw, VBR1_TXQ2_OUTDEX));
	trb_print("VBR1_RXQ_INDEX = %x \n", pciet_read_0(hw, VBR1_RXQ_INDEX));
	trb_print("VBR1_RXQ_OUTDEX = %x \n", pciet_read_0(hw, VBR1_RXQ_OUTDEX));
	trb_print("VBR1_RXQ_BATCH_SIZE = %x \n", pciet_read_0(hw, VBR1_RXQ_BATCH_SIZE));
	trb_print("VBR1_RXQ_INT_INTERVAL = %x \n", pciet_read_0(hw, VBR1_RXQ_INT_INTERVAL));
	trb_print("VBR1_RXQ_LAST_INT_INDEX = %x \n", pciet_read_0(hw, VBR1_RXQ_LAST_INT_INDEX));
	trb_print("VBR1_TXQ_INT_LEVEL = %x \n", pciet_read_0(hw, VBR1_TXQ_INT_LEVEL));
	trb_print("VBR1_DEVICE_CHIP_ID = %x \n", pciet_read_0(hw, VBR1_DEVICE_CHIP_ID));
	trb_print("htonl VBR1_DEVICE_CHIP_ID = %x \n", htonl(pciet_read_0(hw, VBR1_DEVICE_CHIP_ID)));
	trb_print("ntohl VBR1_DEVICE_CHIP_ID = %x \n", ntohl(pciet_read_0(hw, VBR1_DEVICE_CHIP_ID)));
	trb_print("VBR1_LINK_STATUS_RX = %x \n", pciet_read_0(hw, VBR1_LINK_STATUS_RX));
	trb_print("htonl VBR1_LINK_STATUS_RX = %x \n", htonl(pciet_read_0(hw, VBR1_LINK_STATUS_RX)));
	trb_print("ntohl VBR1_LINK_STATUS_RX = %x \n", ntohl(pciet_read_0(hw, VBR1_LINK_STATUS_RX)));
	trb_print("VBR1_LINK_STATUS_TX = %x \n", pciet_read_0(hw, VBR1_LINK_STATUS_TX));
	trb_print("htonl VBR1_LINK_STATUS_TX = %x \n", htonl(pciet_read_0(hw, VBR1_LINK_STATUS_TX)));
	trb_print("ntohl VBR1_LINK_STATUS_TX = %x \n", ntohl(pciet_read_0(hw, VBR1_LINK_STATUS_TX)));
	trb_print("VBR1_TRANS_BUS_DEBUG = %x \n", pciet_read_0(hw, VBR1_TRANS_BUS_DEBUG));
	trb_print("htonl VBR1_TRANS_BUS_DEBUG = %x \n", htonl(pciet_read_0(hw, VBR1_TRANS_BUS_DEBUG)));
	trb_print("ntohl VBR1_TRANS_BUS_DEBUG = %x \n", ntohl(pciet_read_0(hw, VBR1_TRANS_BUS_DEBUG)));
	trb_print("VBR1_HTBB_CLK_PRG_DM = %x \n", pciet_read_0(hw, VBR1_HTBB_CLK_PRG_DM));
	trb_print("htonl VBR1_HTBB_CLK_PRG_DM = %x \n", htonl(pciet_read_0(hw, VBR1_HTBB_CLK_PRG_DM)));
	trb_print("ntohl VBR1_HTBB_CLK_PRG_DM = %x \n", ntohl(pciet_read_0(hw, VBR1_HTBB_CLK_PRG_DM)));
}


void quicksilver_off(struct pcie_trb_hwinfo *hw)
{
	u32 result;

	if (hw->bar0_vaddr != NULL) {
		result = pciet_read_0(hw, VBR1_COMMAND);
		trb_print("In %s(): Comd Reg = %x\n", __func__, result);
		result &= ~VBR1M_COMMAND_RUN
			  & ~VBR1M_COMMAND_RXIRQEN
			  & ~VBR1M_COMMAND_TX1IRQEN
			  & ~VBR1M_COMMAND_TX2IRQEN;
		trb_print("In %s(): result = %x\n", __func__, result);

		pciet_write_0(hw, VBR1_COMMAND, result);
		result = pciet_read_0(hw, VBR1_STATUS);
		trb_print("In %s(): status reg = %x\n", __func__, result);
	}
}


void quicksilver_init(struct pcie_trb_hwinfo *hw)
{
	dma_addr_t phys_addr;

	//u32 status = 0x0;

	if (hw->bar0_vaddr != NULL) {
		hw->_hostTXQ1Size = TXQ1_SIZE;
		hw->_hostTXQ2Size = TXQ2_SIZE;
		hw->_hostRXQSize = RXQ_SIZE;
		phys_addr = hw->phys_addr;
		trb_print("TXQ1 addr = %x\n", (u32)phys_addr);
		// Transmit queue 1
		//dutCurAddress = (char*) hw->phys_addr;
		//pciet_write_0( hw , VBR1_TXQ1_ADDR_LSW, curAddress->LSW );
		pciet_write_0(hw, VBR1_TXQ1_ADDR_LSW, (u32)phys_addr);
		pciet_write_0(hw, VBR1_TXQ1_ADDR_MSW, 0x0);
		pciet_write_0(hw, VBR1_TXQ1_ENTRIES, hw->_hostTXQ1Size >> 4); //in HTBB transaction units
		pciet_write_0(hw, VBR1_TXQ1_INDEX, 0x0);

		// Transmit queue 2
		//dutCurAddress += hw->_hostTXQ1Size;
		//pciet_write_0( hw , VBR1_TXQ2_ADDR_LSW, curAddress->LSW );
		phys_addr += hw->_hostTXQ1Size;
		trb_print("TXQ2 addr = %x\n", (u32)phys_addr);
		pciet_write_0(hw, VBR1_TXQ2_ADDR_LSW, (u32)phys_addr);
		pciet_write_0(hw, VBR1_TXQ2_ADDR_MSW, 0x0);
		pciet_write_0(hw, VBR1_TXQ2_ENTRIES, hw->_hostTXQ2Size >> 4); //in HTBB transaction units
		pciet_write_0(hw, VBR1_TXQ2_INDEX, 0x0);

		// Receive queue 1
		//dutCurAddress += _hostTXQ2Size;
		//pciet_write_0( hw , VBR1_RXQ_ADDR_LSW, curAddress->LSW );
		phys_addr += hw->_hostTXQ2Size;
		trb_print("RXQ addr = %x\n", (u32)phys_addr);
		pciet_write_0(hw, VBR1_RXQ_ADDR_LSW, (u32)phys_addr);
		pciet_write_0(hw, VBR1_RXQ_ADDR_MSW, 0x0);
		pciet_write_0(hw, VBR1_RXQ_ENTRIES, hw->_hostRXQSize >> 4); //in HTBB transaction units
		pciet_write_0(hw, VBR1_RXQ_OUTDEX, 0x0);

		// HTBB clock -  write in the register below generates also a reset to the HTBB
		pciet_write_0(hw, VBR1_HTBB_CLK_PRG_DM, 0x0508);

		pciet_write_0(hw, VBR1_RXQ_INT_INTERVAL, 0xFFFF);
		pciet_write_0(hw, VBR1_RXQ_BATCH_SIZE, 0xAAAA);
		pciet_write_0(hw, VBR1_TXQ_INT_LEVEL, 0x1);

		pciet_write_0(hw, VBR1_COMMAND,  VBR1M_COMMAND_RUN);
#if 0
		do
			status = pciet_read_0(hw, VBR1_STATUS);
		while (0 == (status & VBR1M_STATUS_RUNNING));
#endif
		pciet_write_0(hw, VBR1_COMMAND,  VBR1M_COMMAND_RUN
			      | VBR1M_COMMAND_RXIRQEN
			      | VBR1M_COMMAND_TX1IRQEN
			      | VBR1M_COMMAND_TX2IRQEN);
		trb_print("Quicksilver init done \n");
		trb_imp_print("In %s(): QS FPGA version = 0x%x\n", __func__, pciet_read_2(hw, 0x0));
         /*
           * DEVICE_CHIP_ID Trb Block register description
              * Bit[15: 0] – Remote DUT chip version ID
          * Bit[31:16] contain the 16 bits which are output from the BUS_EXTERNAL_BRIDGE module on the LINK_PARAMETERS_OUT wires.
           * LINK_PARAMETERS_OUT is handily mapped onto a status register in normal chips:
           * BBLS_COMMON_PROTOCOL    0-7     default -       R       Common Protocol negotiated during link establishment.
           * BBLS_REMOTE_FLAGS       8-11    default -       R       Remote T-Bridge Protocol flags.
           * BBLS_REMOTE_NUM_SUBSYS  12-15   default -       R       Remote T-Bridge Number of subsystems.
           *
          */
          tbridge_subsys_id = pciet_read_0 ( hw, VBR1_DEVICE_CHIP_ID ) >> 28;
          trb_print("tbridge_subsys_id = 0x%x\n",tbridge_subsys_id);
	} else
		trb_print(" Null BAR0 pointer \n");
}


static const struct file_operations pcietrb_fops = {
	.owner    = THIS_MODULE,
	.read    = pcie_trb_read,
	.write    = pcie_trb_write,
	.poll    = pcie_trb_poll,
	.open     = pcie_trb_open,
	.release     = pcie_trb_close,
	.unlocked_ioctl = pcie_trb_ioctl,
	.poll     = pcie_trb_poll,
};


/* Waits until the Tx interrupt occured or Timeout happened */
/* Returns 0 on success; else
 * returns -1 for Timeout */
int wait_for_pcietrb_tx_complete(struct completion *done, int timeout)
{
	unsigned long expire;
	int           status = -1;

	expire = timeout ? msecs_to_jiffies(timeout) : MAX_SCHEDULE_TIMEOUT;
	if (!wait_for_completion_interruptible_timeout(done, expire))
		trb_print("In %s(): %s timed out \n", __func__, current->comm);

	else
		status = 0;

	return status;
}

/* MUX calls this function to actually send the TrB packet on TrB bus */
/* Returns TRB_STATUS_SUCCESS on success; else
 * returns TRB_STATUS_GEN_FAILURE for send failed */
static int pcietrb_send_transactions(struct trb_device *trb_device, TRB_FRAME_RW *frames, uint32_t num_frames)
{
	struct pcie_trb_hwinfo       *hw;
	int                          status = TRB_STATUS_GEN_FAILURE;
	uint32_t                     txq1_entries = 0xFFFFFFFF;
	uint32_t                     tx_q1_outdex = 0x0;
	struct quicksilver_tx_struct *qs_tx;
	void                         *virt_buf;
	int                          retval;
	struct pcietrb_timeouts      timeouts;

#ifdef QS_PROFILING
	long                         tx_timeout_usec_elapsed;
	static long                  total_usec_elapsed = 0x0;
	static long                  Tx_Int_Timeout_cnt = 0x0;
#endif

	qs_tx = (struct quicksilver_tx_struct *)(frames->pbuffer);
	if ((qs_tx != NULL) && (qs_tx->hw != NULL) && (qs_tx->buf != NULL) && (qs_tx->file != NULL)) {
		hw = qs_tx->hw;
		virt_buf = hw->virt_addr;
		if (virt_buf != NULL) {
			spin_lock(&hw->tx_lock);
			tx_q1_outdex = pciet_read_0(hw, VBR1_TXQ1_OUTDEX);
			qs_tx->tx_q1_index = pciet_read_0(hw, VBR1_TXQ1_INDEX);
			txq1_entries = pciet_read_0(qs_tx->hw, VBR1_TXQ1_ENTRIES);
			trb_print("In %s(): index = %d, outdex = %d, num_trb_frames = %d \n", __func__, qs_tx->tx_q1_index, tx_q1_outdex, qs_tx->num_trb_frames);
			virt_buf = (unsigned char *)virt_buf + (qs_tx->tx_q1_index * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN));

			if ((qs_tx->tx_q1_index + qs_tx->num_trb_frames) <= txq1_entries) {
				trb_print("Before memcpy 1\n");
				memcpy(virt_buf, qs_tx->buf, (qs_tx->num_trb_frames * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN)));
			} else {
				trb_print("Before memcpy 2\n");
				memcpy(virt_buf, qs_tx->buf, ((txq1_entries - qs_tx->tx_q1_index) * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN)));
				/* Resetting the virtual buffer to 0th index */
				virt_buf = hw->virt_addr;
				/* Allready copied (txq1_entries - qs_tx->tx_q1_index) transactions; so to copy the rest of the buffer, updating the buffer accordingly */
				qs_tx->buf = (unsigned char *)qs_tx->buf + ((txq1_entries - qs_tx->tx_q1_index) * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN));
				memcpy(virt_buf, qs_tx->buf, ((qs_tx->num_trb_frames - (txq1_entries - qs_tx->tx_q1_index)) * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN)));
			}
			hw->tx_done = &done;
			qs_tx->tx_q1_index += qs_tx->num_trb_frames;
			qs_tx->tx_q1_index %= txq1_entries;
#ifdef QS_PROFILING
			do_gettimeofday(&Tx_Int_St);
			do_gettimeofday(&Rx_Int_St);
#endif
			pciet_write_0(qs_tx->hw, VBR1_TXQ1_INDEX, qs_tx->tx_q1_index);
			spin_unlock(&hw->tx_lock);
			tx_q1_outdex = pciet_read_0(hw, VBR1_TXQ1_OUTDEX);
			trb_print("In %s(): index = %d, outdex = %d \n", __func__, qs_tx->tx_q1_index, tx_q1_outdex);
#ifdef QS_PROFILING
			do_gettimeofday(&Tx_Int_Timeout_St);
#endif
			get_trb_timeouts(&hw->trb_uif->open_app_list, qs_tx->file, &timeouts);
			if (timeouts.write_timeout <= 0x0) {
				trb_imp_print("In %s(): Assigning the default write timeout\n", __func__);
				timeouts.write_timeout = 1;
			}
			retval = wait_for_pcietrb_tx_complete(&done, timeouts.write_timeout);
			if (retval) {
				tx_q1_outdex = pciet_read_0(hw, VBR1_TXQ1_OUTDEX);
#ifdef QS_PROFILING
				do_gettimeofday(&Tx_Int_Timeout_Et);
				tx_timeout_usec_elapsed = USECS_ELAPSED(Tx_Int_Timeout_St, Tx_Int_Timeout_Et);
				total_usec_elapsed += tx_timeout_usec_elapsed;
				Tx_Int_Timeout_cnt++;
#endif
				trb_print("%s: error %d completing TXQ1_INDEX = %d, TXQ2_OUTDEX=%d, HZ=%d\n",
					  __func__, retval, qs_tx->tx_q1_index, tx_q1_outdex, HZ);
				if (tx_q1_outdex == qs_tx->tx_q1_index)
					status = TRB_STATUS_SUCCESS;
			} else {
				status = TRB_STATUS_SUCCESS;
				tx_q1_outdex = pciet_read_0(hw, VBR1_TXQ1_OUTDEX);
				trb_print("%s: Tx-Success TXQ1_INDEX = %d, TXQ2_OUTDEX=%d\n",
					  __func__, qs_tx->tx_q1_index, tx_q1_outdex);
			}
		} else
			trb_print("%s: virt_buf is NULL\n", __func__);
	} else
		trb_print("In %s(): failed, qs_tx is NULL \n", __func__);
	trb_print("In %s(): status = 0x%x\n", __func__, status);
	return status;
}


static void pcie_trb_readHtbbTxn(struct pcie_trb_hwinfo *hw, u32 rxq_index, u32 rxq_outdex, u32 rxq_entries)
{
	int                  numRxEntries = rxq_index - rxq_outdex;
	int                  txnReceived;

#ifdef QS_UNIT_TEST_DEBUG
	int                  i;
	int                  j;
#endif
	unsigned char        *virt_buf;
	unsigned char        *temp_virt_buf;
	u32                  temp_rxq_outdex;
	struct trb_rx_buffer *rx_buffer = NULL;
	u8                   *mem;

	if (0 > numRxEntries)
		numRxEntries += rxq_entries;
	else if (0 == numRxEntries) {
		trb_print("In %s: Wrong index/outdex combination: Index - %d, Outdex - %d\n", __func__, rxq_index, rxq_outdex);
		return;
	}

	txnReceived = numRxEntries;
	trb_imp_print("In %s: txnReceived = %d\n", __func__, txnReceived);
	pciet_write_0(hw, VBR1_RXQ_OUTDEX, rxq_index);
	virt_buf = (unsigned char *)hw->virt_addr;
	virt_buf += (RXQ_OFFSET);
	virt_buf += (rxq_outdex * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN));
	temp_virt_buf = virt_buf;
	temp_rxq_outdex = rxq_outdex;

	pcie_trb_blockiobuf_swap_to_le((u8 *)virt_buf, txnReceived, hw, rxq_outdex, rxq_entries);
#ifdef QS_UNIT_TEST_DEBUG
	trb_print("Reading: @%p : \n", virt_buf);
	for (j = 0; j < txnReceived; j++) {
		for (i = 0; i < (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN); i++)
			trb_print("0x%.2x ", *((u8 *)virt_buf + i));
		trb_print("\n");

		rxq_outdex++;
		rxq_outdex %= rxq_entries;
		/* If rxq_outdex Rollback happened */
		if (0 == rxq_outdex)
			virt_buf = (unsigned char *)hw->virt_addr + RXQ_OFFSET;
		else
			virt_buf += (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
	}
#endif

	rx_buffer = kzalloc(sizeof(struct trb_rx_buffer), GFP_KERNEL);
	if (!rx_buffer) {
		trb_imp_print("In %s: cannot allocate buffer\n", __func__);
		/* Drop the rest of the rx packets and update RX_OUTDEX to RXQ_INDEX */
		pciet_write_0(hw, VBR1_RXQ_OUTDEX, rxq_index);
		return;
	}
	rx_buffer->hw = hw;
	rx_buffer->txnReceived = txnReceived;

	mem = kzalloc(((txnReceived) * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN)), GFP_KERNEL);
	if (!mem) {
		trb_imp_print("In %s: cannot allocate pcie trb rx buffer\n", __func__);
		pciet_write_0(hw, VBR1_RXQ_OUTDEX, rxq_index);
		kfree(rx_buffer);
		return;
	}
	rx_buffer->buf = mem;

	virt_buf = temp_virt_buf;
	rxq_outdex =  temp_rxq_outdex;

	// Copy the RX_FIFO virtual buffer to recv_buf_list
	if ((rxq_outdex + txnReceived) <= rxq_entries)
		memcpy((void *)mem, virt_buf, (txnReceived * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN)));
	else {
		memcpy((void *)mem, virt_buf, ((rxq_entries - rxq_outdex) * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN)));
		/* Resetting the virtual buffer to 0th index */
		virt_buf = (unsigned char *)hw->virt_addr;
		virt_buf += (RXQ_OFFSET);
		/* Allready copied (rxq_entries - rxq_outdex) transactions; so to copy the rest of the buffer, updating the buffer accordingly */
		mem = (unsigned char *)mem + ((rxq_entries - rxq_outdex) * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN));
		memcpy((void *)mem, virt_buf, ((txnReceived - (rxq_entries - rxq_outdex)) * (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN)));
	}

	rx_buffer->is_buf_served = 0x0;
	rx_buffer->isbufserved = kzalloc(txnReceived, GFP_KERNEL);
	do_gettimeofday(&rx_buffer->st_time);

	list_add_tail(&rx_buffer->buff_list, &hw->blockio_recv_buff_list);

	rxq_outdex += txnReceived;
	rxq_outdex %= rxq_entries;
	//update the buffer position
	pciet_write_0(hw, VBR1_RXQ_OUTDEX, rxq_outdex);
}


static void rx_bh(struct work_struct *work)
{
	struct pcie_trb_hwinfo *hw = container_of(work, struct pcie_trb_hwinfo, rx_work);
	u32                    rxq_outdex;
	u32                    rxq_index;
	u32                    rxq_entries = 0xFFFFFFFF;
	int                    txnReceived;

	trb_print("In %s() \n", __func__);
	if (hw == NULL) {
		trb_print("In %s() - hw is NULL \n", __func__);
		return;
	}
	rxq_outdex = pciet_read_0(hw, VBR1_RXQ_OUTDEX);
	rxq_index = pciet_read_0(hw, VBR1_RXQ_INDEX);
	rxq_entries = pciet_read_0(hw, VBR1_RXQ_ENTRIES);
	txnReceived = rxq_index - rxq_outdex;
	pcie_trb_readHtbbTxn(hw, rxq_index, rxq_outdex, rxq_entries);
	trb_imp_print("In %s(): rx_wq_cnt = %d, rxq_index = %d, rxq_outdex = %d\n", __func__, rx_wq_cnt++, rxq_index, rxq_outdex);
	wake_up_interruptible(&hw->wait_data);
}


/* This is Rx Buffer list stale timer thread(runs every 1 second) */
static int rcv_buf_stale_timer_poll_thread(void *data)
{
	struct pcie_trb_hwinfo *hw = data;

	//unsigned long flags;

	while (1) {
		if (kthread_should_stop() || signal_pending(current))
			break;
		msleep(1);
		rcv_buff_remove(&hw->blockio_recv_buff_list, hw);
	}
	trb_print("Exit %s():\n", __func__);
	return 0;
}

static void rcv_buff_remove(struct list_head *q, struct pcie_trb_hwinfo *hw)
{
	struct list_head     *tmp;
	struct list_head     *p;
	struct trb_rx_buffer *rx_buf;
	struct timeval       end_time;
	long                 usec_elapsed;

	for (p = q->next; p != q; ) {
		rx_buf = list_entry(p, struct trb_rx_buffer, buff_list);
		if (rx_buf == NULL)
			break;
		do_gettimeofday(&end_time);
		usec_elapsed = USECS_ELAPSED(rx_buf->st_time, end_time);
		if (usec_elapsed > (1000 * 100)) {
			tmp = p->next;
			write_lock(&hw->rw_lock);
			list_del(p);
			write_unlock(&hw->rw_lock);
			kfree(rx_buf->buf);
			kfree(rx_buf->isbufserved);
			kfree(rx_buf);
			p = tmp;
		} else
			break;
	}
	//trb_print("Exit %s:\n",__func__);
}

/* PCIE TrB ISR routine */
static irqreturn_t pcie_trb_isr(int irq, void *data)
{
	u32                    status = 0x0;
	struct pcie_trb_hwinfo *hw = data;
	u32                    rxq_outdex;
	u32                    rxq_index;
	u32                    rxq_entries = 0xFFFFFFFF;
	struct completion      *completeit;

#ifdef QS_PROFILING
	long                   usec_elapsed;
	static long            Tx_Int_cnt = 0x0;
	long                   rx_usec_elapsed;
	static long            Rx_Int_cnt = 0x0;
#endif
	u32                    txq1_outdex;
	u32                    txq1_index;
	u32                    txq2_outdex;
	u32                    txq2_index;

	if (hw != NULL) {
		status = pciet_read_0(hw, VBR1_STATUS);
		rxq_outdex = pciet_read_0(hw, VBR1_RXQ_OUTDEX);
		rxq_index = pciet_read_0(hw, VBR1_RXQ_INDEX);
		txq1_outdex = pciet_read_0(hw, VBR1_TXQ1_OUTDEX);
		txq1_index = pciet_read_0(hw, VBR1_TXQ1_INDEX);
		txq2_outdex = pciet_read_0(hw, VBR1_TXQ2_OUTDEX);
		txq2_index = pciet_read_0(hw, VBR1_TXQ2_INDEX);
		rxq_entries = pciet_read_0(hw, VBR1_RXQ_ENTRIES);
		trb_imp_print("---%s: IRQ1--- status = %x, rxq_outdex = %d, rxq_index = %d, txq1_index = %d, txq1_outdex = %d\n", __func__, status, rxq_outdex, rxq_index, txq1_index, txq1_outdex);
		if ((status & VBR1M_STATUS_TX1IRQ) && (status & VBR1M_STATUS_RUNNING)) {
			trb_imp_print("---%s: TX1 - IRQ--- status = %x, rxq_outdex = %d, rxq_index = %d, txq1_index = %d, txq1_outdex = %d, txq2_index = %d, txq2_outdex = %d\n", __func__, status, rxq_outdex, rxq_index, txq1_index,
				      txq1_outdex, txq2_index, txq2_outdex);
#ifdef QS_PROFILING
			do_gettimeofday(&Tx_Int_Et);
			usec_elapsed = USECS_ELAPSED(Tx_Int_St, Tx_Int_Et);
			tx_total_usec_elapsed += usec_elapsed;
			Tx_Int_cnt++;
#endif
			pciet_write_0(hw, VBR1_STATUS, VBR1M_STATUS_TX1IRQ); //clear TX IRQ
			completeit = hw->tx_done;
			if (completeit)
				/* Wake up the waiting task */
				complete(completeit);
			else {
				trb_imp_print("completeit is NULL\n");
				return IRQ_NONE;
			}
		} else if ((status & VBR1M_STATUS_TX2IRQ) && (status & VBR1M_STATUS_RUNNING)) {
			trb_imp_print("---%s: TX2 - IRQ--- status = %x, rxq_outdex = %d, rxq_index = %d, txq1_index = %d, txq1_outdex = %d, txq2_index = %d, txq2_outdex = %d\n", __func__, status, rxq_outdex, rxq_index, txq1_index,
				      txq1_outdex, txq2_index, txq2_outdex);
			pciet_write_0(hw, VBR1_STATUS, VBR1M_STATUS_TX2IRQ); //clear TX IRQ
			completeit = &tx_q2_done;
			if (completeit)
				/* Wake up the waiting task */
				complete(completeit);
			else {
				trb_imp_print("completeit is NULL\n");
				return IRQ_NONE;
			}
		} else if ((status & VBR1M_STATUS_RXIRQ) && (status & VBR1M_STATUS_RUNNING)) {
			trb_imp_print("---%s: RX - IRQ--- status = %x, rxq_outdex = %d, rxq_index = %d, txq1_index = %d, txq1_outdex = %d\n", __func__, status, rxq_outdex, rxq_index, txq1_index, txq1_outdex);
#ifdef QS_PROFILING
			do_gettimeofday(&Rx_Int_Et);
			rx_usec_elapsed = USECS_ELAPSED(Rx_Int_St, Rx_Int_Et);
			rx_total_usec_elapsed += rx_usec_elapsed;
			Rx_Int_cnt++;
#endif

			pciet_write_0(hw, VBR1_STATUS, VBR1M_STATUS_RXIRQ); //clear RX IRQ
			rx_irq_rcvd = 1;
			status = pciet_read_0(hw, VBR1_STATUS);
			rxq_outdex = pciet_read_0(hw, VBR1_RXQ_OUTDEX);
			rxq_index = pciet_read_0(hw, VBR1_RXQ_INDEX);
			trb_imp_print("---: IRQ3--- rxstatus = %x, rxq_outdex=%d rxq_index=%d\n", status, rxq_outdex, rxq_index);
			schedule_work(&hw->rx_work);
		} else
			trb_imp_print("---%s: No IRQ5 --- status = %x \n", __func__, status);
	} else {
		trb_imp_print("---%s: hw is NULL \n", __func__);
		return IRQ_NONE;
	}
	return IRQ_HANDLED;
}


static void pcie_trb_unmap_device(struct pci_dev *pdev, struct pcie_trb_hwinfo *hw)
{
	pci_iounmap(pdev, hw->bar2_vaddr);
	pci_iounmap(pdev, hw->bar0_vaddr);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(3,8,0)
static int __devinit pcie_trb_map_device(struct pci_dev *pdev, struct pcie_trb_hwinfo *hw)
#else
static int pcie_trb_map_device(struct pci_dev *pdev, struct pcie_trb_hwinfo *hw)
#endif
{
	int error = -ENOMEM;

	/* map the memory mapped i/o registers */
	hw->bar0_vaddr = pci_iomap(pdev, 0, 0);
	if (hw->bar0_vaddr == NULL) {
		trb_print("Error mapping mmio\n");
		goto out;
	}
#ifdef CONFIG_X86_64
	hw->bar0_addr1 = (uint64_t)hw->bar0_vaddr;
#else
	hw->bar0_addr1 = (uint32_t)hw->bar0_vaddr;
#endif
	/* map the BAR2 memory region */
	hw->bar2_vaddr = pci_iomap(pdev, 2, 0);
	if (hw->bar2_vaddr == NULL) {
		trb_print("Error mapping shared mem\n");
		goto bar0_free;
	}
#ifdef CONFIG_X86_64
	hw->bar2_addr1 = (uint64_t)hw->bar2_vaddr;
#else
	hw->bar2_addr1 = (uint32_t)hw->bar2_vaddr;
#endif

	return 0;
bar0_free:
	pci_iounmap(pdev, hw->bar0_vaddr);
out:
	return error;
}


void pcie_trb_delete(struct kref *kref)
{
	struct pcie_trb_hwinfo *hw = to_trb_dev(kref);

	trb_print("%s: Enter \n", __func__);
	kfree(hw->open_subsysblk_srcids);
	kfree(hw->trb_uif->trb_device);
	kfree(hw->trb_uif);
	kfree(hw);
	trb_print("%s: Exit \n", __func__);
}


static void pcie_trb_remove(struct pci_dev *pdev)
{
	int                    minor;
	struct pcie_trb_hwinfo *pcie_trb_hw = pci_get_drvdata(pdev);

	trb_print("%s: Enter \n", __func__);
	quicksilver_off(pcie_trb_hw);
	kthread_stop(rcv_stale_tmr_thread);
	pcie_trb_hw->status = STATUS_DISCONNECTED;
	pcie_trb_hw->is_logger_running = 0x0;
	pcie_trb_hw->logger_file = NULL;
	wake_up_interruptible(&pcie_trb_hw->wait_data);
	msleep(100);
	flush_workqueue(pcie_trb_hw->workqueue);
	destroy_workqueue(pcie_trb_hw->workqueue);
	print_bar0_regs(pcie_trb_hw);
	minor = MINOR(pcie_trb_hw->cdev.dev);
	device_destroy(pcie_trb_class, MKDEV(pcietrb_major, minor));
	cdev_del(&pcie_trb_hw->cdev);
	free_irq(pdev->irq, pcie_trb_hw);
	if (pcie_trb_hw->msi_enabled) {
		pcie_trb_hw->msi_enabled = 0;
#ifdef CONFIG_PCI_MSI
		pci_disable_msi(pdev);

#endif
	}
	pcie_trb_unmap_device(pdev, pcie_trb_hw);
	pci_release_regions(pdev);
	pci_disable_device(pdev);
	pcietrb_free_buffers(pcie_trb_hw);
	pci_free_consistent(pcie_trb_hw->pdev, TOTAL_TXQ_RXQ_SIZE, pcie_trb_hw->virt_addr, pcie_trb_hw->phys_addr);
	trb_device_destroy(pcie_trb_hw->trb_uif->trb_device);
	/* decrement our usage count */
	kref_put(&pcie_trb_hw->kref, pcie_trb_delete);
	trb_print("%s: Exit \n", __func__);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(3, 8, 0)
static int __devinit pcie_trb_probe(struct pci_dev             *pdev,
				    const struct pci_device_id *ent)
#else
static int pcie_trb_probe(struct pci_dev             *pdev,
				    const struct pci_device_id *ent)
#endif
{
	int                    devnum = 0, minor = 0, start, error;
	struct pcie_trb_hwinfo *pcie_trb_hw;
	struct device          *dev;
	struct trb_device      *trb_device;
	struct trb_uif_struct  *trb_uif;
	HYD_STATUS             hyd_status = TRB_STATUS_GEN_FAILURE;

	trb_print("%s: Enter \n", __func__);

	/* track global allocations for this device */
	error = -ENOMEM;
	trb_device_type = QS_TRB;
	pcie_trb_hw = kzalloc(sizeof(*pcie_trb_hw), GFP_KERNEL);
	if (!pcie_trb_hw) {
		trb_print("pcie_trb_hw NULL\n");
		goto out;
	}
	/* Allocate memory for TrB User-IF */
	trb_uif = kzalloc(sizeof(*trb_uif), GFP_KERNEL);
	if (!trb_uif) {
		trb_print("trb_uif NULL\n");
		goto out;
	}
	pcie_trb_hw->trb_uif = trb_uif;
	mutex_init(&pcie_trb_hw->io_mutex);
	pcie_trb_hw->pdev = pdev;
	pcie_trb_hw->status = STATUS_IDLE;
	kref_init(&pcie_trb_hw->kref);
	init_completion(&done);
	pcie_trb_hw->logger_file = NULL;
	pcie_trb_hw->virt_addr = pci_alloc_consistent(pdev, TOTAL_TXQ_RXQ_SIZE, &pcie_trb_hw->phys_addr);
	if ((!pcie_trb_hw->virt_addr) || (pcie_trb_hw->phys_addr == 0)) {
		trb_print("pcie_trb_hw->virt_addr NULL\n");
		goto free;
	}
	memset(pcie_trb_hw->virt_addr, 0x0, TOTAL_TXQ_RXQ_SIZE);
	trb_print(" virt_addr = %p, phys_addr = %x \n", pcie_trb_hw->virt_addr, (u32)pcie_trb_hw->phys_addr);

	/* Init wait queue for recv data */
	init_waitqueue_head(&pcie_trb_hw->wait_data);
	INIT_LIST_HEAD(&pcie_trb_hw->trb_uif->open_app_list);

	error = pci_enable_device(pdev);
	if (error) {
		trb_print("error pci_enable_device\n");
		goto free_phys_mem;
	}

	pci_set_master(pdev);

	error = pci_request_regions(pdev, TRB_NAME);
	if (error) {
		trb_print("error pci_request_regions\n");
		goto disable;
	}

	error = pcie_trb_map_device(pdev, pcie_trb_hw);
	if (error) {
		trb_print("error pci_trb_map_device\n");
		goto free_regions;
	}

	/* If MSI doesn't work we'll just get spammed with interrupts as
	 * the handler won't clear them. */
#ifdef CONFIG_PCI_MSI
	error = pci_enable_msi(pdev);
#endif
	if (error == 0)
		pcie_trb_hw->msi_enabled = 1;
	else {
		pcie_trb_hw->msi_enabled = 0;
		trb_print("In %s(): failed to enable MSI: %d\n", __func__, error);
	}

	pci_set_drvdata(pdev, pcie_trb_hw);
	//clear_device(pcie_trb_hw);

	rwlock_init(&pcie_trb_hw->rw_lock);
	spin_lock_init(&pcie_trb_hw->tx_lock);
	INIT_LIST_HEAD(&pcie_trb_hw->blockio_recv_buff_list);
	INIT_WORK(&pcie_trb_hw->rx_work, rx_bh);
	pcie_trb_hw->workqueue = create_singlethread_workqueue("pcietrb_buf_wq");
	if (!pcie_trb_hw->workqueue)
		goto unmap;

	error = request_irq(pdev->irq, pcie_trb_isr, IRQF_SHARED, KBUILD_MODNAME, pcie_trb_hw);
	if (error) {
		trb_print("error request_irq\n");
		goto unmap;
	}

	quicksilver_init(pcie_trb_hw);

	cdev_init(&pcie_trb_hw->cdev, &pcietrb_fops);
	pcie_trb_hw->cdev.owner = THIS_MODULE;
	start = 0;
	error = cdev_add(&pcie_trb_hw->cdev, MKDEV(pcietrb_major, start), 1);
	if (error) {
		trb_print("Could not add cdev\n");
		goto remove_isr;
	}

	dev = device_create(pcie_trb_class, &pdev->dev,
			    MKDEV(pcietrb_major, minor), NULL,
			    "pcietrb%d", devnum);
	if (IS_ERR(dev)) {
		trb_print("Could not create files\n");
		goto cdev_delete;
	}

	pcie_trb_hw->open_subsysblk_srcids = kmalloc(BITS_TO_LONGS(MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS) * sizeof(unsigned long), GFP_KERNEL);
	if (!pcie_trb_hw->open_subsysblk_srcids) {
		trb_print("In %s: for open_subsysblk_srcids Out of memory", __func__);
		error = -ENOMEM;
		goto destroywq;
	}
	bitmap_zero(pcie_trb_hw->open_subsysblk_srcids, MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS);

	/* allocate memory for struct trb device */
	trb_device = kzalloc(sizeof(*trb_device), GFP_KERNEL);
	if (!trb_device) {
		trb_print("In %s: for trb_device Out of memory", __func__);
		error = -ENOMEM;
		goto del_open_subsysblk_srcids;
	}
	trb_device->send_transactions = pcietrb_send_transactions;
	trb_device->brdgdrv_ctxt = pcie_trb_hw;
	pcie_trb_hw->trb_uif->trb_device = trb_device;
	hyd_status = trb_device_create(trb_device);
	rcv_stale_tmr_thread = kthread_run(rcv_buf_stale_timer_poll_thread, pcie_trb_hw, "rcv_buffer_stale_time_thread");
	if (IS_ERR(rcv_stale_tmr_thread)) {
		trb_imp_print("Can't start up our rcv_buf_stale_timer_poll_thread");
		goto del_open_subsysblk_srcids;
		//return PTR_ERR(rcv_stale_tmr_thread);
	}

	trb_print("%s: Exit \n", __func__);
	return 0;

del_open_subsysblk_srcids:
	kfree(pcie_trb_hw->open_subsysblk_srcids);
destroywq:
	destroy_workqueue(pcie_trb_hw->workqueue);
cdev_delete:
	cdev_del(&pcie_trb_hw->cdev);
remove_isr:
	free_irq(pdev->irq, pcie_trb_hw);
unmap:
	if (pcie_trb_hw->msi_enabled)
#ifdef PCI_CONFIG_MSI
		pci_disable_msi(pdev);
#endif
	pcie_trb_unmap_device(pdev, pcie_trb_hw);
free_regions:
	pci_release_regions(pdev);
disable:
	pci_disable_device(pdev);
free_phys_mem:
	pci_free_consistent(pcie_trb_hw->pdev, TOTAL_TXQ_RXQ_SIZE, pcie_trb_hw->virt_addr, pcie_trb_hw->phys_addr);
free:
	kfree(pcie_trb_hw->trb_uif);
out:
	kfree(pcie_trb_hw);
	trb_print("%s: Exit error=%d\n", __func__, error);
	return error;
}


static struct pci_device_id pcie_trb_devices[] = {
	{ PCI_DEVICE(QUICKSILVER_VENDOR_ID, QUICKSILVER_DEVICE_ID) },
	{ }
};
MODULE_DEVICE_TABLE(pci, pcie_trb_devices);

static struct pci_driver    pcietrb_driver = {
	.name       = TRB_NAME,
	.id_table = pcie_trb_devices,
	.probe       = pcie_trb_probe,
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,8,0)
	.remove   = __devexit_p(pcie_trb_remove),
#else
	.remove   = pcie_trb_remove,
#endif
};


static int __init pcie_trb_init(void)
{
	int   error;
	dev_t dev;

	trb_print("%s: Enter \n", __func__);
	pcie_trb_class = class_create(THIS_MODULE, TRB_NAME);
	if (IS_ERR(pcie_trb_class)) {
		error = PTR_ERR(pcie_trb_class);
		goto out;
	}

	error = alloc_chrdev_region(&dev, BASE_MINOR, PCIETRB_DEVS_MAX, TRB_NAME);
	if (error)
		goto class_destroy;

	pcietrb_major = MAJOR(dev);

	error =    pci_register_driver(&pcietrb_driver);
	if (error)
		goto chr_remove;

	trb_print("%s: Exit \n", __func__);
	return 0;
chr_remove:
	unregister_chrdev_region(dev, PCIETRB_DEVS_MAX);
class_destroy:
	class_destroy(pcie_trb_class);
out:
	trb_print("%s: Exit error=%d\n", __func__, error);
	return error;
}


static void __exit pcie_trb_exit(void)
{
	trb_print("%s: Enter \n", __func__);
	pci_unregister_driver(&pcietrb_driver);
	unregister_chrdev_region(MKDEV(pcietrb_major, BASE_MINOR), PCIETRB_DEVS_MAX);
	class_destroy(pcie_trb_class);
}


MODULE_DESCRIPTION("Quick Silver PCIe TrB Driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");

module_init(pcie_trb_init);
module_exit(pcie_trb_exit);
