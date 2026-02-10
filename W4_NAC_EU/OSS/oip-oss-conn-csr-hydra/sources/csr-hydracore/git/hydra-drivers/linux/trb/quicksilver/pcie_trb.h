/*
 * PCIe TrB driver header file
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
#ifndef __PCIE_TRB_H
#define __PCIE_TRB_H

#define TRB_NAME "pcietrb"

/* Physical memory for TX & RX Queues */
#define TXQ1_SIZE 0x15000
#define TXQ1_OFFSET 0x0
#define TXQ2_SIZE 0x15000
#define TXQ2_OFFSET (TXQ1_OFFSET + TXQ1_SIZE)
#define RXQ_SIZE (TXQ1_SIZE + TXQ2_SIZE)
#define RXQ_OFFSET (TXQ2_OFFSET + TXQ2_SIZE)
#define TOTAL_TXQ_RXQ_SIZE (TXQ1_SIZE + TXQ2_SIZE + RXQ_SIZE)

#define PCIE_TRB_BAR0_MAX_REG_OFFSET 0x64
#define PCIE_TRB_BAR2_MAX_REG_OFFSET 0x10
#define PCIE_TRB_BAR0 0x0
#define PCIE_TRB_BAR2 0x2
#define PCIE_TRB_READ_TIMEOUT (6) // Wait time for getting Trb Buffer from DUT

/*
 * Per device, used to track global memory allocations.
 */
struct pcie_trb_hwinfo {
	/* BAR0 registers on device */
	void __iomem                             *bar0_vaddr;
#ifdef CONFIG_X86_64
	uint64_t                                 bar0_addr1;
#else
	uint32_t                                 bar0_addr1;
#endif

	/* BAR2 registers on device */
	void __iomem                             *bar2_vaddr;
#ifdef CONFIG_X86_64
	uint64_t                                 bar2_addr1;
#else
	uint32_t                                 bar2_addr1;
#endif

	struct pci_dev                           *pdev;
	uint32_t                                 _hostTXQ1Size;
	uint32_t                                 _hostTXQ2Size;
	uint32_t                                 _hostRXQSize;
	void                                     *virt_addr;
	dma_addr_t                               phys_addr;

	int                                      irq;

	/* waitqueue for recv data */
	wait_queue_head_t                        wait_data;
	struct mutex                             io_mutex;
	int                                      open_count; /* count the number of openers */
	unsigned char                            tag_cnt;    /* A 4-bit general-purpose tag field */
	struct                  workqueue_struct *workqueue;
	struct work_struct                       worker;
	struct work_struct                       rx_work;
	rwlock_t                                 rw_lock;
	spinlock_t                               tx_lock;
	struct list_head                         blockio_recv_buff_list;
	u32                                      recv_buf_list_1st_invalid_index;
	__u8                                     status;                    /* holds the current device status */
	unsigned long                            *open_subsysblk_srcids;    /* Open sub system block source ids */
	unsigned long                            open_subsysblk_srcid_hint; /* Previous Open sub system block source id */
	struct file                              *logger_file;
	__u8                                     is_logger_running;
	struct kref                              kref;
	int                                      msi_enabled; /* whether this driver enabled msi for the device */

	struct cdev                              cdev;
	struct trb_uif_struct                    *trb_uif;
	void                                     *tx_done;
};

struct quicksilver_tx_struct {
	uint32_t    tx_q1_index;
	void        *hw;  //device struct pointer
	void        *buf; //copy of the user buffer
	int         num_trb_frames;
	struct file *file;
};

/* Current device status */
enum {
	STATUS_UNINITIALIZED    = 0,
	STATUS_IDLE,
	STATUS_STARTING,
	STATUS_SHUTTING_DOWN,
	STATUS_STREAMING,
	STATUS_ERROR,
	STATUS_DISCONNECTED,
};

extern u32               rx_irq_rcvd;
extern Trb_Device_Type_t trb_device_type;
extern unsigned char tbridge_subsys_id;
#define to_trb_dev(d) container_of(d, struct pcie_trb_hwinfo, kref)

//#define QS_PROFILING
#ifdef QS_PROFILING
extern long tx_total_usec_elapsed;
extern long rx_total_usec_elapsed;
#endif
#define USECS_ELAPSED(start_time, end_time)  (end_time.tv_sec - start_time.tv_sec) * 1000000 + (end_time.tv_usec - start_time.tv_usec)
#define MSECS_ELAPSED(start_time, end_time)  (end_time.tv_sec - start_time.tv_sec) * 1000 + ((end_time.tv_usec - start_time.tv_usec) / 1000)
#define SECS_ELAPSED(start_time, end_time)  (end_time.tv_sec - start_time.tv_sec)
static inline u32 pciet_read_0(struct pcie_trb_hwinfo *dev, u32 reg)
{
        u32 ret;\

        ret = readl(dev->bar0_vaddr + reg);\

        return ret;\
};
 static inline u32 pciet_read_2(struct pcie_trb_hwinfo *dev, u32 reg)
{
     u32 ret;\
        ret = readl(dev->bar2_vaddr + reg);\
        return ret;\
};
static inline void pciet_write_2(struct pcie_trb_hwinfo *dev, u32 reg, u32 val)
{
	writel(val, dev->bar2_vaddr + reg);
};
void print_bar0_regs(struct pcie_trb_hwinfo *hw);
void pcie_trb_buf_swap_to_le(u8 *buf);
void pcie_trb_delete(struct kref *kref);
int wait_for_pcietrb_tx_complete(struct completion *done, int timeout);

#endif /* __PCIE_TRB_H */
