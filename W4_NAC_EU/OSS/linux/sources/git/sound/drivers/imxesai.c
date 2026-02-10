/*
 *  ESAI soundcard driver
 *  Copyright (c) by Jaroslav Kysela <perex@perex.cz> (original dummy.c)
 *  Copyright (c) 2011-2015 Freescale
 *  Copyright (c) 2014 Delphi (tx_rx_config)
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA
 *
 *   Note: this file is based on sound/drivers/dummy.c
 */

/*

  TODO:

  * review snd_card_imxesai_pcm_prepare() concerning
    potential missing periods at start of playback

  potential optimisations:

  * start internal sound buffer when first sound channel is
    opened and stop it when last sound channel is closed.
    This saves memory bandwidth in case no sound channel is
    in use.

  BK

 */

// #define USE_ERRIRQ
#define USE_ERRCHK
#define USE_GUIDANCE
#define USE_WATERMARKRESET

/* ESAI external sound buffer parameters */
#define ESAI_FORMATS SNDRV_PCM_FMTBIT_S16_LE

#include <linux/module.h>
#include <linux/init.h>
#include <linux/err.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/time.h>
#include <linux/wait.h>
#include <linux/moduleparam.h>
#include <linux/delay.h>
#include <linux/kthread.h>
#include <linux/of_platform.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <sound/core.h>
#include <sound/control.h>
#include <sound/tlv.h>
#include <sound/pcm.h>
#include <sound/initval.h>

#include <linux/clk.h>
#include <sound/soc.h>
#include <linux/dma-mapping.h>
#include <asm/mach-types.h>
#include <linux/dmaengine.h>
#include <linux/platform_data/dma-imx.h>

#include "imxesai.h"

#define ESAI_SLOTS_MAX 32
#define ESAI_PERIODS_MAX 16

#define ESAI_SLOTSIZE_16BIT 0
#define ESAI_SLOTSIZE_32BIT 1

#define ESAI_TX_FRAMESYNC_EARLY     (1<<0)
#define ESAI_TX_FRAMESYNC_1BIT      (1<<1)
#define ESAI_TX_FRAMESYNC_LOWACTIVE (1<<2)
#define ESAI_TX_BITCLOCK_LOWACTIVE  (1<<3)
#define ESAI_TX_SLOT_MSB            (1<<4)
#define ESAI_RX_FRAMESYNC_EARLY     (1<<5)
#define ESAI_RX_FRAMESYNC_1BIT      (1<<6)
#define ESAI_RX_FRAMESYNC_LOWACTIVE (1<<7)
#define ESAI_RX_BITCLOCK_LOWACTIVE  (1<<8)
#define ESAI_RX_SLOT_MSB            (1<<9)
#define ESAI_HCKT_OUTPUT            (1<<10)
#define ESAI_SCKT_OUTPUT            (1<<11)
#define ESAI_FST_OUTPUT             (1<<12)
#define ESAI_HCKR_OUTPUT            (1<<13)
#define ESAI_SCKR_OUTPUT            (1<<14)
#define ESAI_FSR_OUTPUT             (1<<15)
#define ESAI_TPSR_BYPASS            (1<<16)
#define ESAI_RPSR_BYPASS            (1<<17)
#define ESAI_ETI                    (1<<18)
#define ESAI_ETO                    (1<<19)
#define ESAI_ERI                    (1<<20)
#define ESAI_ERO                    (1<<21)
#define ESAI_SYNC_MODE              (1<<31)

/* Port C Control */
#define PORTC_RX_BIT_CLK	(1 << 0)
#define PORTC_RX_FRAME_SYNC	(1 << 1)
#define PORTC_RX_HIGH_FREQ_CLK	(1 << 2)
#define PORTC_TX_BIT_CLK	(1 << 3)
#define PORTC_TX_FRAME_SYNC	(1 << 4)
#define PORTC_TX_HIGH_FREQ_CLK	(1 << 5)
#define PORTC_TX5_RX0		(1 << 6)
#define PORTC_TX4_RX1		(1 << 7)
#define PORTC_TX3_RX2		(1 << 8)
#define PORTC_TX2_RX3		(1 << 9)
#define PORTC_TX1		(1 << 10)
#define PORTC_TX0		(1 << 11)

/* Define the maximum transmitters and receivers allowed.
 * The actual numbers used might be less, and are defined by the devicetree. */
#define MAX_ESAI_TRANSMITTERS	6
#define MAX_ESAI_RECEIVERS	4

struct esai_alsa_interface_s {
	u32 tx_slots, tx_slot_offset, tx_slot_increment;
	u32 rx_slots, rx_slot_offset, rx_slot_increment;
	u32 framerate;
};

struct snd_imxesai {
	/* setup */
	struct snd_card *card;
	struct platform_device *pdev;
	int base;
	int irq;
	void __iomem *ioaddr;
	struct clk *core_clk;
	struct clk *dma_clk;
	struct task_struct *resetthread;
	struct dma_chan *sdma_txchannel;
	struct dma_chan *sdma_rxchannel;
	struct dma_slave_config tx_slave_config;
	struct dma_slave_config rx_slave_config;
	struct dma_async_tx_descriptor *tx_desc;
	struct dma_async_tx_descriptor *rx_desc;
 	dma_cookie_t tx_cookie;
 	dma_cookie_t rx_cookie;
	dma_addr_t txphys_addr;
	dma_addr_t rxphys_addr;
	u8 *txvirt_addr;
	u8 *rxvirt_addr;
	int alsa_playback_interfaces;
	int alsa_capture_interfaces;
	int alsa_playback_interface_index[ESAI_SLOTS_MAX];
	int alsa_capture_interface_index[ESAI_SLOTS_MAX];
	struct snd_imxesai_pcm* imxesai_pcm[ESAI_SLOTS_MAX];
	atomic_t esai_txslot_active[ESAI_SLOTS_MAX];
	atomic_t esai_rxslot_active[ESAI_SLOTS_MAX];
	struct mutex esai_slotprotection;
	int esai_txperiodsize;
	int esai_txbuffersize;
	int esai_rxperiodsize;
	int esai_rxbuffersize;
	int esai_tx_slot_use_count[ESAI_SLOTS_MAX];
	int esai_rx_slot_use_count[ESAI_SLOTS_MAX];

	/* run-time */
	int txperiod;
	int rxperiod;
	int running;

	/* configuration */
	u32 esai_slots_per_pin;
	u32 esai_slotsize;
	u32 esai_bytespersample;
	u32 esai_parameters;
	u32 esai_tx_samplesperperiod;
	u32 esai_tx_slots;
	u32 esai_tx_periods;
	u32 esai_tx_framerate;
	u32 esai_rx_samplesperperiod;
	u32 esai_rx_slots;
	u32 esai_rx_periods;
	u32 esai_rx_framerate;
	u32 esai_num_tx_enables;
	u32 esai_tx_enable_flags;
	u32 esai_num_rx_enables;
	u32 esai_rx_enable_flags;
	u32 esai_portc;
	u32 esai_dmaprefilladjust;
	u32 esai_tfp;
	u32 esai_tpm;
	u32 esai_rfp;
	u32 esai_rpm;
	u32 esai_subslotdivider;
	u32 alsa_buffer_size_max;
	u32 alsa_periods_min;
	u32 alsa_interfaces;
	struct esai_alsa_interface_s *alsa_interface_list;

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION

	/* tx timing debugging */
	atomic_t tx_cputime_avg;
	atomic_t tx_cputime_max;
	atomic_t tx_interval_avg;
	atomic_t tx_jitter_avg;
	atomic_t tx_jitter_max;
	atomic_t tx_jitter_threshold;
	atomic_t tx_watermark_avg;
	atomic_t tx_watermark_min;
	atomic_t tx_watermark_resetlevel;
	atomic_t idlemarkercount;
	atomic_t idlemarkerdebugstart;
	atomic_t idlemarkerdebugsize;
	atomic_t idlemarkerdebugslotmask;
	atomic_t idlemarkerdeadtime;
	ktime_t trst;
	ktime_t tx_t0;
	ktime_t tx_expected;
	int tx_watermark_avg_fp;

	/* rx timing debugging */
	atomic_t rx_cputime_avg;
	atomic_t rx_cputime_max;
	atomic_t rx_interval_avg;
	atomic_t rx_jitter_avg;
	atomic_t rx_jitter_max;
	atomic_t rx_jitter_threshold;
	atomic_t rx_watermark_resetlevel;
	ktime_t rx_t0;
	ktime_t rx_expected;

#endif
};

struct snd_imxesai_pcm_stream {
	spinlock_t lock;
	struct snd_imxesai *imxesai;
	struct snd_pcm_substream *substream;
	unsigned int sample;	/* Modulus buffer_size counter */
	unsigned int period;	/* Modulus period_size counter */
	atomic_t active;
};

struct snd_imxesai_pcm {
	int number;
	int tx_slots, tx_slot_offset, tx_slot_increment;
	int rx_slots, rx_slot_offset, rx_slot_increment;
	int framerate;
	int tx_samplesperperiod;
	int rx_samplesperperiod;
	struct snd_pcm *pcm;
	struct snd_imxesai_pcm_stream txpcm;
	struct snd_imxesai_pcm_stream rxpcm;
	int silence[ESAI_PERIODS_MAX];
};



/* ---- ESAI interface layer ---- */



static void esai_reset(struct snd_imxesai *imxesai);

static DECLARE_WAIT_QUEUE_HEAD(imxesai_reset_thread_wait);

static void esai_stop(struct snd_imxesai *imxesai) {
	imxesai->running = 0;
	wake_up(&imxesai_reset_thread_wait);
}

static irqreturn_t esai_irq(int irq, void *dev_id)
{
	struct snd_imxesai *imxesai = (struct snd_imxesai *)(dev_id);
	unsigned int sr;
	void __iomem *ioaddr = imxesai->ioaddr;

	sr = __raw_readl(ioaddr+ESAI_SAISR);

	/* reset ESAI in case an overrun or underrun occurs */
	if (sr & (ESAI_SAISR_TUE | ESAI_SAISR_ROE)) {
		dev_warn(imxesai->card->dev, "Resetting ESAI due to TUE/ROE (SR=%08x)\n", sr);
		esai_stop(imxesai);	
	} else
		dev_warn(imxesai->card->dev, "Unexpected IRQ, SAISR=0x%08x\n", sr);

	return IRQ_HANDLED;
}

static int snd_card_imxesai_pcm_stream_tx(struct snd_imxesai_pcm_stream *dpcm);

static void esai_txperiod(struct snd_imxesai *imxesai)
{
	unsigned int i;

	/* re-fill sound buffer with user data if any, otherwise silence the channel */
	for (i = 0; i < imxesai->alsa_playback_interfaces; i++) {
		int idx = imxesai->alsa_playback_interface_index[i];
		struct snd_imxesai_pcm* imxesai_pcm = imxesai->imxesai_pcm[idx];
		struct snd_imxesai_pcm_stream *dpcm = &imxesai_pcm->txpcm;
		struct snd_pcm_substream *substream = dpcm->substream;
		int elapsed = 0;
		unsigned long flags;

		spin_lock_irqsave(&dpcm->lock, flags);
		if (atomic_read(&dpcm->active)) {
			elapsed = snd_card_imxesai_pcm_stream_tx(dpcm);
			imxesai_pcm->silence[imxesai->txperiod] = 0;
		} else {
			if (imxesai_pcm->silence[imxesai->txperiod] == 0) {
				unsigned int j;
				int increment = imxesai_pcm->tx_slot_increment;
				unsigned short *optr;
				optr = (unsigned short *)(imxesai->txvirt_addr +
						          imxesai->txperiod * imxesai->esai_txperiodsize +
						          imxesai_pcm->tx_slot_offset * imxesai->esai_bytespersample);
				
				if(imxesai->esai_tx_slot_use_count[imxesai_pcm->tx_slot_offset]>1) {
					for ( j = 0;  j < imxesai->esai_tx_samplesperperiod; j++) {
						*optr = -32768;
						optr += imxesai->esai_tx_slots;
					}
				}
				else {
					for ( j = 0;  j <imxesai_pcm->tx_samplesperperiod; j++) {
						int k;
						int slot = 0;
						for ( k = 0; k < imxesai_pcm->tx_slots; k++) {
							optr[slot] = 0;
							slot += increment;						
						}
						optr += imxesai->esai_tx_slots;
					}
				}
				imxesai_pcm->silence[imxesai->txperiod] = 1;
			}
		}
		spin_unlock_irqrestore(&dpcm->lock, flags);

		/* snd_pcm_period_elapsed calls xxx_pcm_stream_trigger to stop the stream
		   when being finished, but the trigger function aquires the dpcm lock, too.
		   So we need to call the elapsed function outside the above critical section */
		if(elapsed)
			snd_pcm_period_elapsed(substream);
	}

	/* The DMA errors shouldn't happen and if they do then the FIFO will
	 * empty and give us a reset soon enough.  There's not much we can
	 * do about it here except emit a message.  */

	imxesai->txperiod = (imxesai->txperiod + 1) % imxesai->esai_tx_periods;

#ifdef USE_WATERMARKRESET
	if(imxesai->running) {
		int watermark_cur;
		void __iomem *ioaddr = imxesai->ioaddr;
		watermark_cur = __raw_readl(ioaddr+ESAI_TFSR) & 0xff;
		if(watermark_cur <= atomic_read(&imxesai->tx_watermark_resetlevel)) {
			dev_warn(imxesai->card->dev, "Resetting ESAI due to TX FIFO underflow (watermark=%i)\n", watermark_cur);
			esai_stop(imxesai);	
		}
	}
#endif

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	do {
		int watermark_cur;
		int watermark_min;
		void __iomem *ioaddr = imxesai->ioaddr;

		watermark_cur = __raw_readl(ioaddr+ESAI_TFSR) & 0xff;
		
		/* calculate average watermark using a complementary filter */
		imxesai->tx_watermark_avg_fp = (imxesai->tx_watermark_avg_fp * 127 + (watermark_cur << 16)) >> 7;
		atomic_set(&imxesai->tx_watermark_avg, imxesai->tx_watermark_avg_fp >> 16);
		
		/* update worst case execution time */
		watermark_min = atomic_read(&imxesai->tx_watermark_min);
		if(watermark_cur<watermark_min) atomic_set(&imxesai->tx_watermark_min, watermark_cur);
	} while(0);
#endif

#ifdef USE_ERRCHK
	if(imxesai->running) {
		unsigned int sr;
		void __iomem *ioaddr = imxesai->ioaddr;
		
		sr = __raw_readl(ioaddr+ESAI_SAISR);
		if (sr & (ESAI_SAISR_TUE | ESAI_SAISR_ROE)) {
			dev_warn(imxesai->card->dev, "Resetting ESAI due to TUE/ROE (SR=%08x)\n", sr);
			esai_stop(imxesai);	
		}
	}
#endif	

}

static void esai_dump_rxperiod(struct snd_imxesai *imxesai, const unsigned short *bptr) {

	int slotmask = atomic_read(&imxesai->idlemarkerdebugslotmask);
	int start = atomic_read(&imxesai->idlemarkerdebugstart);
	int size = atomic_read(&imxesai->idlemarkerdebugsize);
	int end;
	int i;

	bptr += start * imxesai->esai_rx_slots;

	end = start+size;
	if(end > imxesai->esai_rx_samplesperperiod) end = imxesai->esai_rx_samplesperperiod;

	if((end>start) && (slotmask&0xff)) {
		printk("esai rx buffer content:\n");
		for (i=start; i<end; i++) {
			int j = slotmask;
			printk("% 4i: ",i);
			while(j) {
				int slot = ffs(j)-1;
				printk(" %04x", bptr[slot]);
				j &= ~(1<<slot);
			}
			printk("\n");
			bptr += imxesai->esai_rx_slots;
		}
	}
}

static int snd_card_imxesai_pcm_stream_rx(struct snd_imxesai_pcm_stream *dpcm);

static void esai_rxperiod(struct snd_imxesai *imxesai)
{
	int i;

#ifdef USE_GUIDANCE
	if(atomic_read(&imxesai->idlemarkercount) && imxesai->running) {
		int guidanceslot = 7;
		int div = imxesai->esai_subslotdivider;
		int samplespersubslotperiod = imxesai->esai_rx_samplesperperiod / div;
		const unsigned short *bptr = (unsigned short *)(imxesai->rxvirt_addr +
								imxesai->rxperiod * imxesai->esai_rxperiodsize);
		const unsigned short *bptr2 = bptr + guidanceslot;

		for (i = 0; i < div; i++) {
			int idlemarkercount = 0;
			int j;

			for (j = 0; j < samplespersubslotperiod; j++) {
				if(*bptr2==0x8000) idlemarkercount++;
				bptr2 += imxesai->esai_rx_slots;
			}

			if(idlemarkercount<atomic_read(&imxesai->idlemarkercount)) {
				ktime_t now = ktime_get();
				s64 diff = ktime_to_ms(ktime_sub(now, imxesai->trst));
				if(diff >= atomic_read(&imxesai->idlemarkerdeadtime)) {
					imxesai->trst = now;
					dev_warn(imxesai->card->dev, "Resetting ESAI due to idlemarker undercount (CNT=%i)\n",
						 idlemarkercount);
					esai_stop(imxesai);
					esai_dump_rxperiod(imxesai, bptr);
					goto guidance_exit;
				}
			}

			bptr += samplespersubslotperiod * imxesai->esai_rx_slots;
		}
	}
guidance_exit:
#endif

	/* drain sound buffer */
	for (i = 0; i < imxesai->alsa_capture_interfaces; i++) {
		int idx = imxesai->alsa_capture_interface_index[i];
		struct snd_imxesai_pcm_stream *dpcm = &imxesai->imxesai_pcm[idx]->rxpcm;
		struct snd_pcm_substream *substream = dpcm->substream;
		int elapsed = 0;
		unsigned long flags;

		spin_lock_irqsave(&dpcm->lock, flags);
		if (atomic_read(&dpcm->active))
			elapsed = snd_card_imxesai_pcm_stream_rx(dpcm);
		spin_unlock_irqrestore(&dpcm->lock, flags);

		/* snd_pcm_period_elapsed calls xxx_pcm_stream_trigger to stop the stream
		   when being finished, but the trigger function aquires the dpcm lock, too.
		   So we need to call the elapsed function outside the above critical section */
		if(elapsed)
			snd_pcm_period_elapsed(substream);
	}

	imxesai->rxperiod++;
	if (imxesai->rxperiod == imxesai->esai_rx_periods)
		imxesai->rxperiod = 0;

#ifdef USE_WATERMARKRESET
	if(imxesai->running) {
		int watermark_cur;
		void __iomem *ioaddr = imxesai->ioaddr;
		watermark_cur = __raw_readl(ioaddr+ESAI_RFSR) & 0xff;
		if(watermark_cur >= atomic_read(&imxesai->rx_watermark_resetlevel)) {
			dev_warn(imxesai->card->dev, "Resetting ESAI due to RX FIFO overflow (watermark=%i)\n", watermark_cur);
			esai_stop(imxesai);	
		}
	}
#endif

#ifdef USE_ERRCHK
	if(imxesai->running) {
		unsigned int sr;
		void __iomem *ioaddr = imxesai->ioaddr;
		
		sr = __raw_readl(ioaddr+ESAI_SAISR);
		if (sr & (ESAI_SAISR_TUE | ESAI_SAISR_ROE)) {
			dev_warn(imxesai->card->dev, "Resetting ESAI due to TUE/ROE (SR=%08x)\n", sr);
			esai_stop(imxesai);	
		}
	}
#endif

}

static void esai_txdma_callback(void *data)
{
	struct snd_imxesai *imxesai = (struct snd_imxesai *)data;

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	ktime_t start, end;
	int cputime_cur;
	int cputime_max;
	int cputime_avg;
	int jitter_cur;
	int jitter_max;
	int jitter_avg;
	int jitter_threshold;
	int interval_cur;
	s64 interval_avg;
	int delta;

	/* perform mixing and capture start and finish times */
	start = ktime_get();
#endif

	esai_txperiod(imxesai);

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	end = ktime_get();
	
	/* calculate average execution time using a complementary filter */
	cputime_cur = ktime_to_ns(ktime_sub(end, start));
	cputime_avg = atomic_read(&imxesai->tx_cputime_avg);
	cputime_avg = ( cputime_avg * 127 + cputime_cur ) >> 7;
	atomic_set(&imxesai->tx_cputime_avg, cputime_avg);

	/* update worst case execution time */
	cputime_max = atomic_read(&imxesai->tx_cputime_max);
	if(cputime_cur>cputime_max) atomic_set(&imxesai->tx_cputime_max, cputime_cur);

	/* calculate average interval time using a complementary filter */
	interval_cur = ktime_to_ns(ktime_sub(start, imxesai->tx_t0));
	interval_avg = atomic_read(&imxesai->tx_interval_avg);
	interval_avg = ( interval_avg * 127 + interval_cur ) >> 7;
	atomic_set(&imxesai->tx_interval_avg, interval_avg);

	/* determine expected interrupt time */
	imxesai->tx_expected = ktime_add_ns(imxesai->tx_expected, interval_avg);

	/* determine jitter from expected interrupt time */
	jitter_cur = abs(ktime_to_ns(ktime_sub(start, imxesai->tx_expected)));

	/* calculate average jitter using a complementary filter */
	jitter_avg = atomic_read(&imxesai->tx_jitter_avg);
	jitter_avg = ( jitter_avg * 127 + jitter_cur ) >> 7;
	atomic_set(&imxesai->tx_jitter_avg, jitter_avg);

	/* update worst case jitter */
	jitter_max = atomic_read(&imxesai->tx_jitter_max);
	if(jitter_cur>jitter_max) atomic_set(&imxesai->tx_jitter_max, jitter_cur);

	/* P-controller */
	delta = ktime_to_ns(ktime_sub(start, imxesai->tx_expected));
	imxesai->tx_expected = ktime_add_ns(imxesai->tx_expected, delta>>7);

	/* print a warning if the jitter exceeds the threshold */
	jitter_threshold = atomic_read(&imxesai->tx_jitter_threshold);
	if(jitter_threshold>0) {
		if(jitter_cur > jitter_threshold) {
			dev_warn(imxesai->card->dev,
				 "tx jitter (%i) exceeds threshold (%i)\n",
				 jitter_cur, jitter_threshold);
		}
	}

	imxesai->tx_t0 = start;

#endif
}

static void esai_rxdma_callback(void *data)
{
	struct snd_imxesai *imxesai = (struct snd_imxesai *)data;

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	ktime_t start, end;
	int cputime_cur;
	int cputime_max;
	int cputime_avg;
	int jitter_cur;
	int jitter_max;
	int jitter_avg;
	int jitter_threshold;
	int interval_cur;
	s64 interval_avg;
	int delta;

	/* perform de-mixing and capture start and finish times */
	start = ktime_get();
#endif

	esai_rxperiod(imxesai);

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	end = ktime_get();
	
	/* calculate average execution time using a complementary filter */
	cputime_cur = ktime_to_ns(ktime_sub(end, start));
	cputime_avg = atomic_read(&imxesai->rx_cputime_avg);
	cputime_avg = ( cputime_avg * 127 + cputime_cur ) >> 7;
	atomic_set(&imxesai->rx_cputime_avg, cputime_avg);

	/* update worst case execution time */
	cputime_max = atomic_read(&imxesai->rx_cputime_max);
	if(cputime_cur>cputime_max) atomic_set(&imxesai->rx_cputime_max, cputime_cur);

	/* calculate average interval time using a complementary filter */
	interval_cur = ktime_to_ns(ktime_sub(start, imxesai->rx_t0));
	interval_avg = atomic_read(&imxesai->rx_interval_avg);
	interval_avg = ( interval_avg * 127 + interval_cur ) >> 7;
	atomic_set(&imxesai->rx_interval_avg, interval_avg);

	/* determine expected interrupt time */
	imxesai->rx_expected = ktime_add_ns(imxesai->rx_expected, interval_avg);

	/* determine jitter from expected interrupt time */
	jitter_cur = abs(ktime_to_ns(ktime_sub(start, imxesai->rx_expected)));

	/* calculate average jitter using a complementary filter */
	jitter_avg = atomic_read(&imxesai->rx_jitter_avg);
	jitter_avg = ( jitter_avg * 127 + jitter_cur ) >> 7;
	atomic_set(&imxesai->rx_jitter_avg, jitter_avg);

	/* update worst case jitter */
	jitter_max = atomic_read(&imxesai->rx_jitter_max);
	if(jitter_cur>jitter_max) atomic_set(&imxesai->rx_jitter_max, jitter_cur);

	/* P-controller */
	delta = ktime_to_ns(ktime_sub(start, imxesai->rx_expected));
	imxesai->rx_expected = ktime_add_ns(imxesai->rx_expected, delta>>7);

	/* print a warning if the jitter exceeds the threshold */
	jitter_threshold = atomic_read(&imxesai->rx_jitter_threshold);
	if(jitter_threshold>0) {
		if(jitter_cur > jitter_threshold) {
			dev_warn(imxesai->card->dev,
				 "tx jitter (%i) exceeds threshold (%i)\n",
				 jitter_cur, jitter_threshold);
		}
	}

	imxesai->rx_t0 = start;
#endif
}

static int esai_resetthread(void *data)
{
	struct snd_imxesai *imxesai = (struct snd_imxesai *)data;
	while (1) {
		interruptible_sleep_on(&imxesai_reset_thread_wait);
		if (kthread_should_stop())
			return 0;
		esai_reset(imxesai);
	}
	return 0;
}

static int esai_init_common(struct snd_imxesai *imxesai)
{
	struct platform_device *pdev = imxesai->pdev;
	struct sched_param param = {.sched_priority = 50 };
	struct resource res;
	int ret;

	mutex_init(&imxesai->esai_slotprotection);

	/* get esai base address */
	of_address_to_resource(pdev->dev.of_node, 0, &res);
	imxesai->base = res.start;

	/* get esai interrupt number */
	of_irq_to_resource(pdev->dev.of_node, 0, &res);
	imxesai->irq = res.start;

	/* reserve memory for tx dma */
	imxesai->card->dev->coherent_dma_mask = DMA_BIT_MASK(32);
	imxesai->txvirt_addr = dma_alloc_writecombine(imxesai->card->dev,
						      imxesai->esai_txbuffersize,
						      &imxesai->txphys_addr,
						      GFP_KERNEL);
	if (!imxesai->txvirt_addr) {
		dev_err(imxesai->card->dev, "Error allocating TX DMA memory\n");
		ret = -ENOMEM;
		goto fail_tx_dma_alloc;
	}

	/* reserve memory for rx dma */
	imxesai->card->dev->coherent_dma_mask = DMA_BIT_MASK(32);
	imxesai->rxvirt_addr = dma_alloc_writecombine(imxesai->card->dev,
						      imxesai->esai_rxbuffersize,
						      &imxesai->rxphys_addr,
						      GFP_KERNEL);
	if (!imxesai->rxvirt_addr) {
		dev_err(imxesai->card->dev, "Error allocating RX DMA memory\n");
		ret = -ENOMEM;
		goto fail_rx_dma_alloc;
	}

	/* map easi registers */
	imxesai->ioaddr = of_iomap(pdev->dev.of_node,0);
	if(imxesai->ioaddr==0) {
		dev_err(imxesai->card->dev, "Error while iormap\n");
		ret = -ENOMEM;
		goto fail_ioremap;
	};

	/* enable esai peripheral clock */
	imxesai->core_clk = devm_clk_get(&pdev->dev, "core");
	if (IS_ERR(imxesai->core_clk)) {
		ret = PTR_ERR(imxesai->core_clk);
		dev_err(&pdev->dev, "Cannot get the clock: %d\n", ret);
		goto fail_clk_get;
	}
	clk_prepare_enable(imxesai->core_clk);

	/* enable sdma clock */
	imxesai->dma_clk = devm_clk_get(&pdev->dev, "dma");
	if (IS_ERR(imxesai->dma_clk)) {
		ret = PTR_ERR(imxesai->dma_clk);
		dev_err(&pdev->dev, "Cannot get dma clock: %d\n", ret);
		goto fail_dma_clk_get;
	}
	clk_prepare_enable(imxesai->dma_clk);

	/* install interrupt service routine */
	ret = request_irq(imxesai->irq, esai_irq, 0, "esai", (void *)imxesai);
	if (ret) {
		dev_err(imxesai->card->dev, "Error while request_irq (%d)\n", ret);
		goto fail_request_irq;
	}

	/* initialize reset thread */
	imxesai->resetthread = kthread_create(esai_resetthread, imxesai, "esai_reset");
	sched_setscheduler(imxesai->resetthread, SCHED_FIFO, &param);
	wake_up_process(imxesai->resetthread);

	return 0;
	
fail_request_irq:
	clk_disable(imxesai->dma_clk);
	devm_clk_put(&pdev->dev, imxesai->dma_clk);

fail_dma_clk_get:
	clk_disable(imxesai->core_clk);
	devm_clk_put(&pdev->dev, imxesai->core_clk);

fail_clk_get:
	iounmap(imxesai->ioaddr);

fail_ioremap:
	dma_free_writecombine(imxesai->card->dev, imxesai->esai_rxbuffersize,
			      imxesai->rxvirt_addr, imxesai->rxphys_addr);
fail_rx_dma_alloc:
	dma_free_writecombine(imxesai->card->dev, imxesai->esai_txbuffersize,
			      imxesai->txvirt_addr, imxesai->txphys_addr);
fail_tx_dma_alloc:

	return ret;
};

static int esai_init_sdma(struct snd_imxesai *imxesai)
{
	int ret;
	struct platform_device *pdev = imxesai->pdev;

	/* request TX DMA channel */
	imxesai->sdma_txchannel = dma_request_slave_channel(&pdev->dev, "tx");

	if(!imxesai->sdma_txchannel) {
		dev_err(imxesai->card->dev, "Error requesting TX dma channel\n");
		ret = -ENOMEM;
		goto fail_tx_dma_request;
	}; 
 
	/* configure TX DMA channel */
	imxesai->tx_slave_config.direction = DMA_TO_DEVICE;
	imxesai->tx_slave_config.dst_addr = imxesai->base + ESAI_ETDR;
	imxesai->tx_slave_config.dst_addr_width = DMA_SLAVE_BUSWIDTH_2_BYTES;
	imxesai->tx_slave_config.dst_maxburst = 4 * DMA_SLAVE_BUSWIDTH_2_BYTES;

	ret = dmaengine_slave_config(imxesai->sdma_txchannel, &imxesai->tx_slave_config);
	if(ret) {
		dev_err(imxesai->card->dev, "Error setting up TX dma config\n");
		goto fail_tx_dma_config;
	};

	/* prepare TX DMA channel */
	imxesai->tx_desc = dmaengine_prep_dma_cyclic(imxesai->sdma_txchannel,
						     imxesai->txphys_addr,
						     imxesai->esai_txbuffersize,
						     imxesai->esai_txperiodsize,
						     DMA_TO_DEVICE,
						     DMA_CTRL_ACK|DMA_PREP_INTERRUPT);
	if(!imxesai->tx_desc) {
		dev_err(imxesai->card->dev, "could not prepare tx dma buffer\n");
		ret = -ENOMEM;
		goto fail_tx_dma_prep;
	}

	/* setup TX DMA callback function */
	imxesai->tx_desc->callback = esai_txdma_callback;
	imxesai->tx_desc->callback_param = (void*)imxesai;

	/* start TX DMA (transfer will not begin until ESAI is initialized, later */
	imxesai->tx_cookie = dmaengine_submit(imxesai->tx_desc);
	if(imxesai->tx_cookie<0) {
		dev_err(imxesai->card->dev, "could not start dma buffer\n");
		ret = -ENOMEM;
		goto fail_tx_dma_start;
	};

 	dma_async_issue_pending(imxesai->sdma_txchannel);



	/* request RX DMA channel */
	imxesai->sdma_rxchannel = dma_request_slave_channel(&pdev->dev, "rx");

	if(!imxesai->sdma_rxchannel) {
		dev_err(imxesai->card->dev, "Error requesting RX dma channel\n");
		ret = -ENOMEM;
		goto fail_rx_dma_request;
	}; 

	/* configure RX DMA channel */
	imxesai->rx_slave_config.direction = DMA_FROM_DEVICE;
	imxesai->rx_slave_config.src_addr = imxesai->base + ESAI_ERDR;
	imxesai->rx_slave_config.src_addr_width = DMA_SLAVE_BUSWIDTH_2_BYTES;
	imxesai->rx_slave_config.src_maxburst = 4 * DMA_SLAVE_BUSWIDTH_2_BYTES;

	ret = dmaengine_slave_config(imxesai->sdma_rxchannel, &imxesai->rx_slave_config);
	if(ret) {
		dev_err(imxesai->card->dev, "Error setting up RX dma config\n");
		goto fail_rx_dma_config;
	};

	imxesai->rx_desc = dmaengine_prep_dma_cyclic(imxesai->sdma_rxchannel,
						     imxesai->rxphys_addr,
						     imxesai->esai_rxbuffersize,
						     imxesai->esai_rxperiodsize,
						     DMA_FROM_DEVICE,
						     DMA_CTRL_ACK|DMA_PREP_INTERRUPT);
	if(!imxesai->rx_desc) {
		dev_err(imxesai->card->dev, "could not prepare rx dma buffer\n");
		ret = -ENOMEM;
		goto fail_rx_dma_prep;
	}

	/* setup RX DMA callback function */
	imxesai->rx_desc->callback = esai_rxdma_callback;
	imxesai->rx_desc->callback_param = (void*)imxesai;

	/* start RX DMA (transfer will not begin until ESAI is initialized, later */
	imxesai->rx_cookie = dmaengine_submit(imxesai->rx_desc);
	if(imxesai->rx_cookie<0) {
		dev_err(imxesai->card->dev, "could not start dma buffer\n");
		ret = -ENOMEM;
		goto fail_rx_dma_start;
	};
	dma_async_issue_pending(imxesai->sdma_rxchannel);

	return 0;

fail_rx_dma_start:
fail_rx_dma_prep:
fail_rx_dma_config:
	dma_release_channel(imxesai->sdma_rxchannel);
fail_rx_dma_request:
fail_tx_dma_start:
fail_tx_dma_prep:
fail_tx_dma_config:
	dma_release_channel(imxesai->sdma_txchannel);
fail_tx_dma_request:
	return ret;
}

static void esai_init_esai(struct snd_imxesai *imxesai)
{
	void __iomem *ioaddr = imxesai->ioaddr;
	int i;
	int reg;
#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	unsigned long flags;
	ktime_t kt;
	int tx_period_ns;
	int rx_period_ns;
#endif
	int timeout = 1000;
	int prefill_frames;

	/* 27.4.1 step 1: Enable the ESAI logic clock by asserting bit 0 of ESAI Control Register */
	__raw_writel(ESAI_ECR_ESAIEN, ioaddr+ESAI_ECR);


	/* 27.4.1 step 2: Hardware, software, ESAI individual reset. */
	__raw_writel(ESAI_ECR_ESAIEN | ESAI_ECR_ERST, ioaddr+ESAI_ECR);
	reg = ESAI_ECR_ESAIEN;
	if(imxesai->esai_parameters & ESAI_ETI) reg |= ESAI_ECR_ETI;
	if(imxesai->esai_parameters & ESAI_ETO) reg |= ESAI_ECR_ETO;
	if(imxesai->esai_parameters & ESAI_ERI) reg |= ESAI_ECR_ERI;
	if(imxesai->esai_parameters & ESAI_ERO) reg |= ESAI_ECR_ERO;
	__raw_writel(reg, ioaddr+ESAI_ECR);
	__raw_writel(ESAI_TCR_TPR, ioaddr+ESAI_TCR);
	__raw_writel(ESAI_RCR_RPR, ioaddr+ESAI_RCR);
	
	/* disconnect pins */
	__raw_writel(0, ioaddr+ESAI_PRRC);
	__raw_writel(0, ioaddr+ESAI_PCRC);


	/* 27.4.1 step 3: Reset ESAI FIFOs by asserting bit 1 of ESAI_TFCR and ESAI_RFCR. */
	__raw_writel(ESAI_TFCR_TFR, ioaddr+ESAI_TFCR);
	__raw_writel(ESAI_RFCR_RFR, ioaddr+ESAI_RFCR);


	/* 27.4.1 step 4: Program ESAI control and time slot registers. */

	/* setup transmit control register */
	reg  = ESAI_TCR_TMOD_NETWORK;
	if(imxesai->esai_parameters & ESAI_TX_SLOT_MSB) reg |= ESAI_TCR_TSHFD_MSB;
	if(imxesai->esai_slotsize==ESAI_SLOTSIZE_32BIT)
		reg |= ESAI_TCR_TSWS_STL32_WDL16;  /* 16 bit data in 32 bit slot */
	else
		reg |= ESAI_TCR_TSWS_STL16_WDL16;  /* 16 bit data in 16 bit slot */    
	if(imxesai->esai_parameters & ESAI_TX_FRAMESYNC_EARLY) reg |= ESAI_TCR_TFSR; /* early frame sync */
	if(imxesai->esai_parameters & ESAI_TX_FRAMESYNC_1BIT) reg |= ESAI_TCR_TFSL;  /* bit length frame sync (always early?) */ 
	reg |= ESAI_TCR_TPR;               /* keep transmitter in personal reset */
#ifdef USE_ERRIRQ
	reg |= ESAI_TCR_TEIE;
#endif
	__raw_writel(reg, ioaddr+ESAI_TCR);
	
	/* setup receive control register */
	reg  = ESAI_RCR_RMOD_NETWORK;
	if(imxesai->esai_parameters & ESAI_RX_SLOT_MSB) reg |= ESAI_RCR_RSHFD_MSB;
	if(imxesai->esai_slotsize==ESAI_SLOTSIZE_32BIT)
		reg |= ESAI_RCR_RSWS_STL32_WDL16;  /* 16 bit data in 32 bit slot */
	else
		reg |= ESAI_RCR_RSWS_STL16_WDL16;  /* 16 bit data in 16 bit slot */
	if(imxesai->esai_parameters & ESAI_RX_FRAMESYNC_EARLY) reg |= ESAI_RCR_RFSR; /* early frame sync */
	if(imxesai->esai_parameters & ESAI_RX_FRAMESYNC_1BIT) reg |= ESAI_RCR_RFSL;  /* bit length frame sync (always early?) */ 
	reg |= ESAI_RCR_RPR;               /* keep receiver in personal reset */
#ifdef USE_ERRIRQ
	reg |= ESAI_RCR_REIE;
#endif
	__raw_writel(reg, ioaddr+ESAI_RCR);
	
	/* setup the TDM slot masks */
	__raw_writel(0x00ff, ioaddr+ESAI_TSMA);
	__raw_writel(0x0000, ioaddr+ESAI_TSMB);
	__raw_writel(0x00ff, ioaddr+ESAI_RSMA);
	__raw_writel(0x0000, ioaddr+ESAI_RSMB);
	
	/* setup other control registers - appears to be the right place, here according to 27.4.2.2 step 4. */
	
	/* enable sync mode */
	reg = (imxesai->esai_parameters & ESAI_SYNC_MODE)? ESAI_SAICR_SYNC : 0;
	__raw_writel(reg, ioaddr+ESAI_SAICR);
	
	/* setup transmit timing */
	reg  = ESAI_TCCR_TDC(imxesai->esai_slots_per_pin-1);
	// reg |= ESAI_TCCR_THCKP; /* low active TX 256xFS clock */
	if(imxesai->esai_parameters & ESAI_TX_BITCLOCK_LOWACTIVE) reg |= ESAI_TCCR_TCKP;  /* low active TX bit clock */
	if(imxesai->esai_parameters & ESAI_TX_FRAMESYNC_LOWACTIVE) reg |= ESAI_TCCR_TFSP; /* low active TX frame sync */
	if(imxesai->esai_parameters & ESAI_HCKT_OUTPUT) reg |= ESAI_TCCR_THCKD; /* TX high clock is output */
	if(imxesai->esai_parameters & ESAI_SCKT_OUTPUT) reg |= ESAI_TCCR_TCKD;  /* TX bit clock is output */
	if(imxesai->esai_parameters & ESAI_FST_OUTPUT)  reg |= ESAI_TCCR_TFSD;  /* TX frame sync is output */
	if(imxesai->esai_parameters & ESAI_TPSR_BYPASS) reg |= ESAI_TCCR_TPSR_BYPASS;
	reg |= ESAI_TCCR_TFP((imxesai->esai_tfp-1));
	reg |= ESAI_TCCR_TPM((imxesai->esai_tpm-1));

	__raw_writel(reg, ioaddr+ESAI_TCCR);
	
	/* setup receive timing */
	reg  = ESAI_RCCR_RDC(imxesai->esai_slots_per_pin-1);
	// reg |= ESAI_RCCR_RHCKP;
	if(imxesai->esai_parameters & ESAI_RX_BITCLOCK_LOWACTIVE) reg |= ESAI_RCCR_RCKP;  /* low active RX bit clock */
	if(imxesai->esai_parameters & ESAI_RX_FRAMESYNC_LOWACTIVE) reg |= ESAI_RCCR_RFSP; /* low active RX frame sync */
	if(imxesai->esai_parameters & ESAI_HCKR_OUTPUT) reg |= ESAI_RCCR_RHCKD; /* RX high clock is output */
	if(imxesai->esai_parameters & ESAI_SCKR_OUTPUT) reg |= ESAI_RCCR_RCKD;  /* RX bit clock is output */
	if(imxesai->esai_parameters & ESAI_FSR_OUTPUT)  reg |= ESAI_RCCR_RFSD;  /* RX frame sync is output */
	if(imxesai->esai_parameters & ESAI_RPSR_BYPASS) reg |= ESAI_RCCR_RPSR_BYPASS;
	reg |= ESAI_RCCR_RFP((imxesai->esai_rfp-1));
	reg |= ESAI_RCCR_RPM((imxesai->esai_rpm-1));

	__raw_writel(reg, ioaddr+ESAI_RCCR);
	
	
	/* 27.4.1 step 5: Program ESAI FIFOs via TFCR and RFCR. */
	
	/* setup transmitter fifo */
	reg  = ESAI_WORD_LEN_16;
	reg |= ESAI_TFCR_TFWM(64);
	reg |= imxesai->esai_tx_enable_flags<<2;
	reg |= ESAI_TFCR_TIEN;
	__raw_writel(reg, ioaddr+ESAI_TFCR);
	
	/* setup receiver fifo */
	reg  = ESAI_WORD_LEN_16;
	reg |= ESAI_RFCR_RFWM(64);
	reg |= imxesai->esai_rx_enable_flags<<2;
	__raw_writel(reg, ioaddr+ESAI_RFCR);
	
	/* as per 27.4.2.1 step 4, you need to remove personal reset before writing to the fifo */
	
	/* disable transmit personal reset */
	reg = __raw_readl(ioaddr+ESAI_TCR);
	reg &= ~ESAI_TCR_TPR;
	__raw_writel(reg, ioaddr+ESAI_TCR);
	
	/* disable receive personal reset */
	reg = __raw_readl(ioaddr+ESAI_RCR);
	reg &= ~ESAI_RCR_RPR;
	__raw_writel(reg, ioaddr+ESAI_RCR);
	
	
	/* 27.4.1 step 6: Write initial words to ESAI Transmit Data Register  */  
	
	/* initial fifo fill even required for DMA */
	prefill_frames = 128 / imxesai->esai_tx_slots;
	for (i = 0; i < imxesai->esai_tx_slots * prefill_frames; i++)
		__raw_writel(0x0, ioaddr+ESAI_ETDR);

	/* enable transmitter fifo */
	reg = __raw_readl(ioaddr+ESAI_TFCR);
	reg |= ESAI_TFCR_TFEN;
	__raw_writel(reg, ioaddr+ESAI_TFCR);
	
	/* enable receiver fifo */
	reg = __raw_readl(ioaddr+ESAI_RFCR);
	reg |= ESAI_RFCR_RFEN;
	__raw_writel(reg, ioaddr+ESAI_RFCR);

	/* wait for the transmit fifo to initalize the shift registers */
	/* most likely that already happend by the time we come here */
	while(__raw_readl(ioaddr+ESAI_RCR) & ESAI_ESR_TINIT) {
		udelay(1);
		if(timeout-- <= 0) {
			dev_warn(imxesai->card->dev, "TINIT timeout\n");
			break;
		}
	}

	/* 27.4.1 step 7: Remove ESAI personal reset by configuring ESAI_PCRC and ESAI_PRRC  */  
	
	/* connect pins */
	__raw_writel(ESAI_GPIO_ESAI, ioaddr+ESAI_PRRC);
	__raw_writel(ESAI_GPIO_ESAI, ioaddr+ESAI_PCRC);
	
	
	/* 27.4.1 step 8: Enabled Transmitters/Receivers in ESAI_TCR/ESAI_RCR */  
	
#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION

	/* setup expected average period times */
	tx_period_ns = 1000000 * (1000 * imxesai->esai_tx_samplesperperiod / imxesai->esai_tx_framerate);
	rx_period_ns = 1000000 * (1000 * imxesai->esai_rx_samplesperperiod / imxesai->esai_rx_framerate);
	atomic_set(&imxesai->tx_interval_avg, tx_period_ns);
	atomic_set(&imxesai->rx_interval_avg, rx_period_ns);

	/* make sure enabling dma and capturing the start time happens atomically */
	local_irq_save(flags);

#endif

	imxesai->running = 1;

	/* enable transmitters */
	reg = __raw_readl(ioaddr+ESAI_TCR);
	reg |= imxesai->esai_tx_enable_flags;
	__raw_writel(reg, ioaddr+ESAI_TCR);
	
	/* enable receivers */
	reg = __raw_readl(ioaddr+ESAI_RCR);
	reg |= imxesai->esai_rx_enable_flags;
	__raw_writel(reg, ioaddr+ESAI_RCR);

	/* capture start time */
	kt = ktime_get();
	imxesai->trst = kt;

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION

	imxesai->tx_t0 = kt;
	imxesai->tx_expected = kt;
	imxesai->rx_t0 = kt;
	imxesai->rx_expected = kt;

	local_irq_restore(flags);

#endif

}

static void esai_exit_esai(struct snd_imxesai *imxesai)
{
	void __iomem *ioaddr = imxesai->ioaddr;

	/* disable TX & RX */
	__raw_writel(0, ioaddr+ESAI_TCR);
	__raw_writel(0, ioaddr+ESAI_RCR);

	/* disconnect pins */
	__raw_writel(0, ioaddr+ESAI_PRRC);
	__raw_writel(0, ioaddr+ESAI_PCRC);

	/* personal reset */
	__raw_writel(ESAI_TCR_TPR, ioaddr+ESAI_TCR);
	__raw_writel(ESAI_RCR_RPR, ioaddr+ESAI_RCR);

	/* reset FIFOs */
	__raw_writel(ESAI_TFCR_TFR, ioaddr+ESAI_TFCR);
	__raw_writel(ESAI_RFCR_RFR, ioaddr+ESAI_RFCR);

	/* put ESAI into reset */
	__raw_writel(ESAI_ECR_ERST|ESAI_ECR_ESAIEN, ioaddr+ESAI_ECR);
	__raw_writel(ESAI_ECR_ERST, ioaddr+ESAI_ECR);
}

static void esai_exit_sdma(struct snd_imxesai *imxesai)
{
	/* stop and release DMA */
 	dmaengine_terminate_all(imxesai->sdma_txchannel);
 	dmaengine_terminate_all(imxesai->sdma_rxchannel);

	dma_release_channel(imxesai->sdma_txchannel);
	dma_release_channel(imxesai->sdma_rxchannel);
}

static void esai_exit_common(struct snd_imxesai *imxesai)
{
	struct platform_device *pdev = imxesai->pdev;

	kthread_stop(imxesai->resetthread);

	/* remove interrupt service routine */
	free_irq(imxesai->irq, imxesai);

	/* disable clock */
	clk_disable(imxesai->dma_clk);
	devm_clk_put(&pdev->dev, imxesai->dma_clk);
	imxesai->dma_clk = NULL;

	/* disable clock */
	clk_disable(imxesai->core_clk);
	devm_clk_put(&pdev->dev, imxesai->core_clk);
	imxesai->core_clk = NULL;
	
	iounmap(imxesai->ioaddr);

	dma_free_writecombine(imxesai->card->dev, imxesai->esai_rxbuffersize,
			      imxesai->rxvirt_addr, imxesai->rxphys_addr);
	dma_free_writecombine(imxesai->card->dev, imxesai->esai_txbuffersize,
			      imxesai->txvirt_addr, imxesai->txphys_addr);
}

static void esai_reset(struct snd_imxesai *imxesai)
{
	esai_exit_esai(imxesai);
	
	/* don't send anything for a while in order to reset the RAP */
	msleep(100);
	dma_async_issue_pending(imxesai->sdma_txchannel);
	dma_async_issue_pending(imxesai->sdma_rxchannel);

	esai_init_esai(imxesai);

}



/* ---- ALSA interface layer ---- */


static inline void snd_card_imxesai_pcm_stream_start(struct snd_imxesai_pcm_stream *dpcm)
{
	atomic_inc(&dpcm->active);
}

static inline void snd_card_imxesai_pcm_stream_stop(struct snd_imxesai_pcm_stream *dpcm)
{
	atomic_dec(&dpcm->active);
}

static int snd_card_imxesai_pcm_stream_trigger(struct snd_pcm_substream *substream,
					int cmd)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm_stream *dpcm = runtime->private_data;
	int err = 0;
	unsigned long flags;

	spin_lock_irqsave(&dpcm->lock, flags);
	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
		snd_card_imxesai_pcm_stream_start(dpcm);
		break;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
		snd_card_imxesai_pcm_stream_stop(dpcm);
		break;
	default:
		err = -EINVAL;
		break;
	}
	spin_unlock_irqrestore(&dpcm->lock, flags);

	return 0;
}

static int snd_card_imxesai_pcm_stream_prepare(struct snd_pcm_substream *substream)
{
	int ret;
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm_stream *dpcm = runtime->private_data;

	dpcm->sample = 0;
	dpcm->period = 0;
	ret = access_ok(VERIFY_WRITE, runtime->dma_area,
			frames_to_bytes(runtime, runtime->buffer_size));
	if (ret != 0)
		printk("error while access_ok, errno=%i\n", ret);
	return 0;
}

static int snd_card_imxesai_pcm_stream_tx(struct snd_imxesai_pcm_stream *dpcm)
{
	struct snd_pcm_substream *substream = dpcm->substream;
	struct snd_imxesai_pcm* imxesai_pcm = (struct snd_imxesai_pcm*)substream->pcm->private_data;
	struct snd_imxesai *imxesai = substream->pcm->card->private_data;
	struct snd_pcm_runtime *runtime = substream->runtime;
	int i;
	const u8 * const dma_end = runtime->dma_area + runtime->dma_bytes;
	unsigned short *bptr = (unsigned short *)(imxesai->txvirt_addr +
			       imxesai->txperiod * imxesai->esai_txperiodsize +
			       imxesai_pcm->tx_slot_offset * imxesai->esai_bytespersample);

	const u16 *alsabuf = (u16 *)(runtime->dma_area + frames_to_bytes(runtime, dpcm->sample));

	const snd_pcm_sframes_t avail = snd_pcm_playback_avail(runtime) + runtime->buffer_size;
	int increment = imxesai_pcm->tx_slot_increment;
	int elapsed = 0;

	if (avail < imxesai->esai_tx_samplesperperiod) {
		dev_warn(imxesai->card->dev, "TX#%d Not enough data in ALSA buffer (%ld frames)\n",
			 imxesai_pcm->number, avail);
		/* not enough data in the stream - silence the current period and bail out */
		for (i = 0; i < imxesai_pcm->tx_samplesperperiod; i++) {
			int j;
			int slot = 0;
			for ( j = 0; j < runtime->channels; j++) {
				bptr[slot] = 0;
				if ((u8*)alsabuf == dma_end)
					alsabuf = (u16 *)runtime->dma_area;
				slot += increment;
			};
			bptr += imxesai->esai_tx_slots;
		}
		goto done;
	}

	/* Apply separate loops for normal and subchannel slots to reduce cpu cycles */
	if(imxesai->esai_tx_slot_use_count[imxesai_pcm->tx_slot_offset]>1) {
		int div = imxesai->esai_subslotdivider;
		int samplespersubslotperiod = imxesai_pcm->tx_samplesperperiod / div;
		int subslotperiodtrue = imxesai->esai_tx_samplesperperiod / div;
		for (i = 0; i < div; i++) {
			unsigned short *bptr2 = bptr;
			int j;
			for (j = 0; j < samplespersubslotperiod; j++) {
				short sample = *alsabuf++;
				if ((u8*)alsabuf == dma_end)
					alsabuf = (u16 *)runtime->dma_area;
				if(sample == -32768) sample = -32767; /* subchannel clipping */ 
				*bptr2 = sample;
				bptr2 += imxesai->esai_tx_slots;
			}
			bptr += subslotperiodtrue;
		}
	}
	else {
		for (i = 0; i < imxesai_pcm->tx_samplesperperiod; i++) {
			int j;
			int slot = 0;
			for ( j = 0; j < runtime->channels; j++) {
				bptr[slot] = *alsabuf++;
				if ((u8*)alsabuf == dma_end)
					alsabuf = (u16 *)runtime->dma_area;
				slot += increment;
			};
			bptr += imxesai->esai_tx_slots;
		}
	}

done:
	dpcm->sample += imxesai_pcm->tx_samplesperperiod;
	if (dpcm->sample >= runtime->buffer_size)
		dpcm->sample -= runtime->buffer_size;

	dpcm->period += imxesai_pcm->tx_samplesperperiod;
	if (dpcm->period >= runtime->period_size) {
		dpcm->period -= runtime->period_size;
		elapsed = 1;
	}
	return elapsed;
}

static int snd_card_imxesai_pcm_stream_rx(struct snd_imxesai_pcm_stream *dpcm)
{
	struct snd_pcm_substream *substream = dpcm->substream;
	struct snd_imxesai_pcm* imxesai_pcm = (struct snd_imxesai_pcm*)substream->pcm->private_data;
	struct snd_imxesai *imxesai = substream->pcm->card->private_data;
	struct snd_pcm_runtime *runtime = substream->runtime;
	int i;
	const u8 * const dma_end = runtime->dma_area + runtime->dma_bytes;
	const unsigned short *bptr = (unsigned short *)(imxesai->rxvirt_addr +
				     imxesai->rxperiod * imxesai->esai_rxperiodsize +
		                     imxesai_pcm->rx_slot_offset * imxesai->esai_bytespersample);

	u16 *alsabuf = (u16 *)(runtime->dma_area + frames_to_bytes(runtime, dpcm->sample));
	int increment = imxesai_pcm->rx_slot_increment;
	int elapsed = 0;
	int subchannelsamples = 0;

	/* Apply separate loops for normal and subchannel slots to reduce cpu cycles */
	if((imxesai->esai_rx_slot_use_count[imxesai_pcm->rx_slot_offset]>1) &&
	   imxesai_pcm->framerate < imxesai->esai_rx_framerate) {
		/* sweep over the internal buffer */
		for (i = 0; i < imxesai->esai_rx_samplesperperiod; i++) {
			int j;
			for ( j = 0; j < runtime->channels; j++) {
				short sample = bptr[j];
				if((sample == -32768) || (subchannelsamples == imxesai_pcm->rx_samplesperperiod)) {
					continue;
				}
				else {
					subchannelsamples++;
				}
				*alsabuf++ = sample;
				if ((u8*)alsabuf == dma_end)
					alsabuf = (u16 *)runtime->dma_area;
			}
			bptr += imxesai->esai_rx_slots;
		}

		/* top-off the alsa buffer, in case the internal buffer didn't held enough samples */
		for (i = subchannelsamples; i < imxesai_pcm->rx_samplesperperiod; i++) {
			*alsabuf++ = 0;
			if ((u8*)alsabuf == dma_end)
				alsabuf = (u16 *)runtime->dma_area;
		}

	}
	else {
		for (i = 0; i < imxesai_pcm->rx_samplesperperiod; i++) {
			int j;
			int slot = 0;
			for ( j = 0; j < runtime->channels; j++) {
				*alsabuf++ = bptr[slot];
				if ((u8*)alsabuf == dma_end)
					alsabuf = (u16 *)runtime->dma_area;
				slot += increment;
			};
			bptr += imxesai->esai_rx_slots;
		}
	}

	dpcm->sample += imxesai_pcm->rx_samplesperperiod;
	if (dpcm->sample >= runtime->buffer_size)
		dpcm->sample -= runtime->buffer_size;

	dpcm->period += imxesai_pcm->rx_samplesperperiod;
	if (dpcm->period >= runtime->period_size) {
		dpcm->period -= runtime->period_size;
		elapsed = 1;
	}
	return elapsed;
}

static snd_pcm_uframes_t snd_card_imxesai_pcm_stream_pointer(struct snd_pcm_substream
						      *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm_stream *dpcm = runtime->private_data;
	return dpcm->sample;
}


#if 0
static void snd_card_imxesai_runtime_free(struct snd_pcm_runtime *runtime)
{
	kfree(runtime->private_data);
}
#endif

static int snd_card_imxesai_hw_params(struct snd_pcm_substream *substream,
				      struct snd_pcm_hw_params *hw_params)
{
	return snd_pcm_lib_malloc_pages(substream,
					params_buffer_bytes(hw_params));
}

static int snd_card_imxesai_hw_free(struct snd_pcm_substream *substream)
{
	return snd_pcm_lib_free_pages(substream);
}


static int snd_card_imxesai_open(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm* imxesai_pcm = (struct snd_imxesai_pcm*)substream->pcm->private_data;
	struct snd_imxesai *imxesai = substream->pcm->card->private_data;

	struct snd_pcm_hardware snd_pcm_hw = {
		.info		 = (SNDRV_PCM_INFO_MMAP | SNDRV_PCM_INFO_INTERLEAVED |
				    SNDRV_PCM_INFO_RESUME | SNDRV_PCM_INFO_MMAP_VALID),
		.formats		= ESAI_FORMATS,
		.channels_min		= 1,
		.fifo_size		= 128,
	};

	int samplesperperiod;

	/* subslot protection */
	mutex_lock(&imxesai->esai_slotprotection);
	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
		int start = imxesai_pcm->tx_slot_offset;
		int end = start + imxesai_pcm->tx_slots;
		int i;
		for(i=start;i<end;i++)
			if(atomic_read(&imxesai->esai_txslot_active[i])) {
				mutex_unlock(&imxesai->esai_slotprotection);
				return -EBUSY;
			}
		for(i=start;i<end;i++)
			atomic_inc(&imxesai->esai_txslot_active[i]);
	}
	else {
		int start = imxesai_pcm->rx_slot_offset;
		int end = start + imxesai_pcm->rx_slots;
		int i;
		for(i=start;i<end;i++)
			if(atomic_read(&imxesai->esai_rxslot_active[i])) {
				mutex_unlock(&imxesai->esai_slotprotection);
				return -EBUSY;
			}
		for(i=start;i<end;i++)
			atomic_inc(&imxesai->esai_rxslot_active[i]);
	}
	mutex_unlock(&imxesai->esai_slotprotection);

	snd_pcm_hw.periods_min = imxesai->alsa_periods_min;
	snd_pcm_hw.buffer_bytes_max = imxesai->alsa_buffer_size_max;
	snd_pcm_hw.period_bytes_max = imxesai->alsa_buffer_size_max / imxesai->alsa_periods_min;

	switch(imxesai_pcm->framerate) {
	case 44100:
		snd_pcm_hw.rates = SNDRV_PCM_RATE_44100;
		break;
	case 48000:
		snd_pcm_hw.rates = SNDRV_PCM_RATE_48000;
		break;
	};

	snd_pcm_hw.rate_min = imxesai_pcm->framerate;
	snd_pcm_hw.rate_max = imxesai_pcm->framerate;

	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
		imxesai_pcm->txpcm.substream = substream;
		runtime->private_data = &imxesai_pcm->txpcm;
		snd_pcm_hw.channels_max = imxesai_pcm->tx_slots;
		snd_pcm_hw.period_bytes_min	= imxesai->esai_tx_samplesperperiod*imxesai->esai_bytespersample*imxesai_pcm->tx_slots;
		snd_pcm_hw.periods_max		= imxesai->alsa_buffer_size_max / snd_pcm_hw.period_bytes_min;
		samplesperperiod = imxesai_pcm->tx_samplesperperiod;
	}
	else {
		imxesai_pcm->rxpcm.substream = substream;
		runtime->private_data = &imxesai_pcm->rxpcm;
		snd_pcm_hw.channels_max = imxesai_pcm->rx_slots;
		snd_pcm_hw.period_bytes_min	= imxesai->esai_rx_samplesperperiod*imxesai->esai_bytespersample*imxesai_pcm->rx_slots;
		snd_pcm_hw.periods_max		= imxesai->alsa_buffer_size_max / snd_pcm_hw.period_bytes_min;
		samplesperperiod = imxesai_pcm->rx_samplesperperiod;
	};

	/* makes the infrastructure responsible for freeing dpcm */
	// runtime->private_free = snd_card_imxesai_runtime_free; // FIXME check this!
	runtime->hw = snd_pcm_hw;

	snd_pcm_hw_constraint_minmax(runtime, SNDRV_PCM_HW_PARAM_PERIOD_SIZE,
				     samplesperperiod, UINT_MAX);
	/* Only allow periods at are a multiple of the internal period size */
	snd_pcm_hw_constraint_step(runtime, 0, SNDRV_PCM_HW_PARAM_PERIOD_SIZE,
	                           samplesperperiod);

	/* make sure that the alsa buffer size is an integer multiple of the alsa period size */
	snd_pcm_hw_constraint_integer(runtime, SNDRV_PCM_HW_PARAM_PERIODS);

	return 0;
}

static int snd_card_imxesai_close(struct snd_pcm_substream *substream)
{
	struct snd_imxesai_pcm* imxesai_pcm = (struct snd_imxesai_pcm*)substream->pcm->private_data;
	struct snd_imxesai *imxesai = substream->pcm->card->private_data;

	/* subslot protection */
	mutex_lock(&imxesai->esai_slotprotection);
	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
		int start = imxesai_pcm->tx_slot_offset;
		int end = start + imxesai_pcm->tx_slots;
		int i;
		for(i=start;i<end;i++)
			atomic_dec(&imxesai->esai_txslot_active[i]);
	}
	else {
		int start = imxesai_pcm->rx_slot_offset;
		int end = start + imxesai_pcm->rx_slots;
		int i;
		for(i=start;i<end;i++)
			atomic_dec(&imxesai->esai_rxslot_active[i]);
	}
	mutex_unlock(&imxesai->esai_slotprotection);

	return 0;
}

static struct snd_pcm_ops snd_card_imxesai_ops = {
	.open		= snd_card_imxesai_open,
	.close		= snd_card_imxesai_close,
	.ioctl		= snd_pcm_lib_ioctl,
	.hw_params	= snd_card_imxesai_hw_params,
	.hw_free	= snd_card_imxesai_hw_free,
	.prepare	= snd_card_imxesai_pcm_stream_prepare,
	.trigger	= snd_card_imxesai_pcm_stream_trigger,
	.pointer	= snd_card_imxesai_pcm_stream_pointer,
};

static int snd_card_imxesai_get_tx_rx_config(struct snd_imxesai *imxesai)
{
	int ret;
	int i;
	const char * data;

	for (i = 0; i < MAX_ESAI_TRANSMITTERS; i++) {
		ret = of_property_read_string_index(imxesai->pdev->dev.of_node, "tx_rx_config", i, &data);
		if (ret) {
			dev_err(&imxesai->pdev->dev, "Devicetree tx_rx_config error\n");
			return ret;
		}
		if (!strcmp(data,"tx")) {
			imxesai->esai_tx_enable_flags |= (1 << i);
			imxesai->esai_num_tx_enables++;
			imxesai->esai_portc |= (PORTC_TX0 >> i);
		}
		else if (!strcmp(data,"rx")) {
			if (i >= (MAX_ESAI_TRANSMITTERS - MAX_ESAI_RECEIVERS)) {
				imxesai->esai_rx_enable_flags |= (1 << ((MAX_ESAI_TRANSMITTERS - 1) - i));
				imxesai->esai_num_rx_enables++;
				imxesai->esai_portc |= (PORTC_TX0 >> i);
			} else {
				dev_err(&imxesai->pdev->dev, "Value for %s needs to be tx or none\n", data);
			}
		}
	}
	if ((imxesai->esai_num_tx_enables == 0) && (imxesai->esai_num_rx_enables == 0)) {
		dev_err(&imxesai->pdev->dev, "Devicetree tx_rx_config error; no tx or rx data defined\n");
		return -EINVAL;
	}

	return 0;
}

static int snd_card_imxesai_get_property(struct snd_imxesai *imxesai, char* property, u32 *storage) {
	struct platform_device *pdev = imxesai->pdev;
	struct device_node *np = pdev->dev.of_node;
	int ret;

	ret = of_property_read_u32(np, property, storage);
	if(ret<0) {
		dev_err(&pdev->dev, "property %s not found\n",property);
                return -EINVAL;
	}

	return 0;
}

static int snd_card_imxesai_parse_config(struct snd_imxesai *imxesai) {
	struct platform_device *pdev = imxesai->pdev;
	struct device_node *np = pdev->dev.of_node;
	u32 slotsize;
	u32 tx_fsearly;
	u32 tx_fs1bit;
	u32 tx_msbfirst;
	u32 tx_fslowactive;
	u32 tx_bclowactive;
	u32 rx_fsearly;
	u32 rx_fs1bit;
	u32 rx_msbfirst;
	u32 rx_fslowactive;
	u32 rx_bclowactive;
	u32 syn;
	u32 eti;
	u32 eto;
	u32 eri;
	u32 ero;
	u32 hckt;
	u32 sckt;
	u32 fst;
	u32 hckr;
	u32 sckr;
	u32 fsr;
	u32 tpsr_bypass;
	u32 rpsr_bypass;
	struct property *prop;
	u32 iflength;
	u32 *ifdef;
	u32 *ifdefptr;
	int ret;
	int i;

	/* first get all paramters ... */

	if((ret = snd_card_imxesai_get_property(imxesai, "slotsperpin", &imxesai->esai_slots_per_pin)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "slotsize", &slotsize)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "bytespersample", &imxesai->esai_bytespersample)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-samplesperperiod", &imxesai->esai_tx_samplesperperiod)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-slots", &imxesai->esai_tx_slots)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-periods", &imxesai->esai_tx_periods)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-framerate", &imxesai->esai_tx_framerate)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-fsearly", &tx_fsearly)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-fs1bit", &tx_fs1bit)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-msbfirst", &tx_msbfirst)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-fslowactive", &tx_fslowactive)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-bclowactive", &tx_bclowactive)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-samplesperperiod", &imxesai->esai_rx_samplesperperiod)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-slots", &imxesai->esai_rx_slots)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-periods", &imxesai->esai_rx_periods)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-framerate", &imxesai->esai_rx_framerate)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-fsearly", &rx_fsearly)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-fs1bit", &rx_fs1bit)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-msbfirst", &rx_msbfirst)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-fslowactive", &rx_fslowactive)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-bclowactive", &rx_bclowactive)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "syn", &syn)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "eti", &eti)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "eto", &eto)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "eri", &eri)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "ero", &ero)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "hckt", &hckt)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "sckt", &sckt)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "fst", &fst)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tpsr-bypass", &tpsr_bypass)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tfp", &imxesai->esai_tfp)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tpm", &imxesai->esai_tpm)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "hckr", &hckr)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "sckr", &sckr)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "fsr", &fsr)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rpsr-bypass", &rpsr_bypass)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rfp", &imxesai->esai_rfp)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rpm", &imxesai->esai_rpm)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "dmaprefilladjust", &imxesai->esai_dmaprefilladjust)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "buffersizemax", &imxesai->alsa_buffer_size_max)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "periodsmin", &imxesai->alsa_periods_min)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "subslotdivider", &imxesai->esai_subslotdivider)) < 0) return ret;

	if((ret = snd_card_imxesai_get_tx_rx_config(imxesai)) < 0) return ret;


	/* ... then check all paramters */

	if(imxesai->esai_tx_periods<2) {
		dev_err(&pdev->dev, "invalid number of tx periods (%i)\n",imxesai->esai_tx_periods);
                return -EINVAL;
	}

	if(imxesai->esai_rx_periods<2) {
		dev_err(&pdev->dev, "invalid number of tx periods (%i)\n",imxesai->esai_rx_periods);
                return -EINVAL;
	}

	if(imxesai->esai_tx_samplesperperiod<100) {
		dev_err(&pdev->dev, "invalid samples per tx period (%i)\n",imxesai->esai_tx_samplesperperiod);
                return -EINVAL;
	}

	if(imxesai->esai_rx_samplesperperiod<100) {
		dev_err(&pdev->dev, "invalid samples per rx period (%i)\n",imxesai->esai_rx_samplesperperiod);
                return -EINVAL;
	}

	if(imxesai->esai_bytespersample<1) {
		dev_err(&pdev->dev, "invalid bytes per sample (%i)\n",imxesai->esai_bytespersample);
                return -EINVAL;
	}

	switch(slotsize) {
	case 16:
		imxesai->esai_slotsize = ESAI_SLOTSIZE_16BIT;
		break;
	case 32:
		imxesai->esai_slotsize = ESAI_SLOTSIZE_32BIT;
		break;
	default:
		dev_err(&pdev->dev, "invalid slot size (%i)\n",slotsize);
                return -EINVAL;
	}	

	if(tx_fsearly)     imxesai->esai_parameters |= ESAI_TX_FRAMESYNC_EARLY;
	if(tx_fs1bit)      imxesai->esai_parameters |= ESAI_TX_FRAMESYNC_1BIT;
	if(tx_msbfirst)    imxesai->esai_parameters |= ESAI_TX_SLOT_MSB;
	if(tx_fslowactive) imxesai->esai_parameters |= ESAI_TX_FRAMESYNC_LOWACTIVE;
	if(tx_bclowactive) imxesai->esai_parameters |= ESAI_TX_BITCLOCK_LOWACTIVE;
	if(rx_fsearly)     imxesai->esai_parameters |= ESAI_RX_FRAMESYNC_EARLY;
	if(rx_fs1bit)      imxesai->esai_parameters |= ESAI_RX_FRAMESYNC_1BIT;
	if(rx_msbfirst)    imxesai->esai_parameters |= ESAI_RX_SLOT_MSB;
	if(rx_fslowactive) imxesai->esai_parameters |= ESAI_RX_FRAMESYNC_LOWACTIVE;
	if(rx_bclowactive) imxesai->esai_parameters |= ESAI_RX_BITCLOCK_LOWACTIVE;

	if(hckt) imxesai->esai_parameters |= ESAI_HCKT_OUTPUT;
	if(sckt) imxesai->esai_parameters |= ESAI_SCKT_OUTPUT;
	if(fst)  imxesai->esai_parameters |= ESAI_FST_OUTPUT;
	if(hckr) imxesai->esai_parameters |= ESAI_HCKR_OUTPUT;
	if(sckr) imxesai->esai_parameters |= ESAI_SCKR_OUTPUT;
	if(fsr)  imxesai->esai_parameters |= ESAI_FSR_OUTPUT;

	if(tpsr_bypass) imxesai->esai_parameters |= ESAI_TPSR_BYPASS;
	if(rpsr_bypass) imxesai->esai_parameters |= ESAI_RPSR_BYPASS;
	if(syn)         imxesai->esai_parameters |= ESAI_SYNC_MODE;

	if(eti) imxesai->esai_parameters |= ESAI_ETI;
	if(eto) imxesai->esai_parameters |= ESAI_ETO;
	if(eri) imxesai->esai_parameters |= ESAI_ERI;
	if(ero) imxesai->esai_parameters |= ESAI_ERO;

	if(imxesai->alsa_buffer_size_max<4096) {
		dev_err(&pdev->dev, "invalid maximum alsa buffer size (%i)\n",imxesai->alsa_buffer_size_max);
                return -EINVAL;
	}

	if(imxesai->alsa_periods_min<2) {
		dev_err(&pdev->dev, "invalid maximum alsa buffer size (%i)\n",imxesai->alsa_periods_min);
                return -EINVAL;
	}

	prop = of_find_property(np, "interfaces", &iflength);
	if (!prop) {
		dev_err(&pdev->dev, "interface definition missing\n");
		return -EINVAL;
	}

	imxesai->alsa_interfaces = iflength/sizeof(struct esai_alsa_interface_s);
	if((imxesai->alsa_interfaces<1)||(imxesai->alsa_interfaces>8)) {
		dev_err(&pdev->dev, "invalid number of alsa interfaces (%i)\n",imxesai->alsa_interfaces);
                return -EINVAL;
	}

	ifdef = kmalloc(iflength, GFP_KERNEL);
	if(ifdef==0)
		return -ENOMEM;

	ret = of_property_read_u32_array(pdev->dev.of_node,
					 "interfaces", ifdef, iflength / sizeof(u32));
        if (ret) {
                dev_err(&pdev->dev, "could not get interface defintion\n");
                goto err_out;
        }

	imxesai->alsa_interface_list = devm_kzalloc(&pdev->dev, 
						   imxesai->alsa_interfaces * sizeof(struct esai_alsa_interface_s),
						   GFP_KERNEL);
	if(imxesai->alsa_interface_list==0) {
		ret = -ENOMEM;
		goto err_out;
	}

	ifdefptr = ifdef;
	for(i=0;i<imxesai->alsa_interfaces;i++) {
		imxesai->alsa_interface_list[i].tx_slots = *ifdefptr++;
		imxesai->alsa_interface_list[i].tx_slot_offset = *ifdefptr++;
		imxesai->alsa_interface_list[i].tx_slot_increment = *ifdefptr++;
		imxesai->alsa_interface_list[i].rx_slots = *ifdefptr++;
		imxesai->alsa_interface_list[i].rx_slot_offset = *ifdefptr++;
		imxesai->alsa_interface_list[i].rx_slot_increment = *ifdefptr++;
		imxesai->alsa_interface_list[i].framerate = *ifdefptr++;
	}
	ret = 0;

err_out:	
	kfree(ifdef);

	return ret;
}

static int snd_card_imxesai_pcm_stream(struct snd_imxesai *imxesai)
{
	struct snd_pcm *pcm;
	int err;
	int i,j;

	/* transfer some configuration data (speed up processing, later) */
	err = snd_card_imxesai_parse_config(imxesai);
	if(err) return err;

	imxesai->esai_txperiodsize = imxesai->esai_bytespersample * imxesai->esai_tx_samplesperperiod * imxesai->esai_tx_slots;
	imxesai->esai_txbuffersize = imxesai->esai_tx_periods * imxesai->esai_txperiodsize;

	imxesai->esai_rxperiodsize = imxesai->esai_bytespersample * imxesai->esai_rx_samplesperperiod * imxesai->esai_rx_slots;
	imxesai->esai_rxbuffersize = imxesai->esai_rx_periods * imxesai->esai_rxperiodsize;

	imxesai->alsa_playback_interfaces = 0;
	imxesai->alsa_capture_interfaces = 0;

	for(i=0;i<imxesai->alsa_interfaces;i++) {
		struct snd_imxesai_pcm* imxesai_pcm = kzalloc(sizeof(*imxesai_pcm), GFP_KERNEL);
		int playback_present = imxesai->alsa_interface_list[i].tx_slots?1:0;
		int capture_present = imxesai->alsa_interface_list[i].rx_slots?1:0;
		err = snd_pcm_new(imxesai->card, "imxesai PCM", i, playback_present, capture_present, &pcm);
		if (err < 0)
			return err;

		imxesai->imxesai_pcm[i] = imxesai_pcm;
		imxesai_pcm->txpcm.imxesai = imxesai;
		imxesai_pcm->rxpcm.imxesai = imxesai;
		spin_lock_init(&imxesai_pcm->txpcm.lock);
		spin_lock_init(&imxesai_pcm->rxpcm.lock);

		imxesai_pcm->framerate = imxesai->alsa_interface_list[i].framerate;

		if(playback_present) {
			snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_PLAYBACK, &snd_card_imxesai_ops);
			imxesai_pcm->tx_slots = imxesai->alsa_interface_list[i].tx_slots;
			imxesai_pcm->tx_slot_offset = imxesai->alsa_interface_list[i].tx_slot_offset;
			imxesai_pcm->tx_slot_increment = imxesai->alsa_interface_list[i].tx_slot_increment;
			imxesai_pcm->tx_samplesperperiod = imxesai->esai_tx_samplesperperiod * imxesai_pcm->framerate
				/ imxesai->esai_tx_framerate;
			imxesai->alsa_playback_interface_index[imxesai->alsa_playback_interfaces]=i;
			imxesai->alsa_playback_interfaces++;
			for(j=0;j<imxesai_pcm->tx_slots;j++) {
				int incr = imxesai_pcm->tx_slot_increment;
				imxesai->esai_tx_slot_use_count[imxesai_pcm->tx_slot_offset+j*incr]++;
			}
		}
		if(capture_present) {
			snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_CAPTURE, &snd_card_imxesai_ops);
			imxesai_pcm->rx_slots = imxesai->alsa_interface_list[i].rx_slots;
			imxesai_pcm->rx_slot_offset = imxesai->alsa_interface_list[i].rx_slot_offset;
			imxesai_pcm->rx_slot_increment = imxesai->alsa_interface_list[i].rx_slot_increment;
			imxesai_pcm->rx_samplesperperiod = imxesai->esai_rx_samplesperperiod * imxesai_pcm->framerate
				/ imxesai->esai_rx_framerate;
			imxesai->alsa_capture_interface_index[imxesai->alsa_capture_interfaces]=i;
			imxesai->alsa_capture_interfaces++;
			for(j=0;j<imxesai_pcm->rx_slots;j++) {
				int incr = imxesai_pcm->tx_slot_increment;
				imxesai->esai_rx_slot_use_count[imxesai_pcm->rx_slot_offset+j*incr]++;
			}
		};

		imxesai_pcm->number = i;
		imxesai_pcm->pcm = pcm;
		pcm->private_data = imxesai_pcm;
		pcm->info_flags = 0;
		strcpy(pcm->name, "imxesai PCM");

		snd_pcm_lib_preallocate_pages_for_all(pcm, SNDRV_DMA_TYPE_CONTINUOUS,
						      snd_dma_continuous_data
						      (GFP_KERNEL), 0, 64 * 1024);
	};

	return 0;
}

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION

#define ESAI_ATTR_STORE(attrib) \
static ssize_t esai_##attrib##_store(struct device *dev, struct device_attribute *attr, \
			   const char *buf, size_t count) \
{ \
	struct platform_device *pdev = to_platform_device(dev); \
	struct snd_card *card = platform_get_drvdata(pdev); \
	struct snd_imxesai *imxesai = card->private_data; \
	unsigned long val; \
	int status; \
	status = strict_strtoul(buf, 0, &val); \
	if (status) return status; \
	atomic_set(&(imxesai->attrib), (int)val);	\
	return count; \
}

#define ESAI_ATTR_SHOW(attrib) \
static ssize_t esai_##attrib##_show(struct device *dev, struct device_attribute *attr, \
				   char *buf) \
{ \
	struct platform_device *pdev = to_platform_device(dev); \
	struct snd_card *card = platform_get_drvdata(pdev); \
	struct snd_imxesai *imxesai = card->private_data; \
	int val; \
	val = atomic_read(&(imxesai->attrib));	\
	return sprintf(buf, "%i\n", val); \
}

ESAI_ATTR_SHOW(tx_cputime_avg)
ESAI_ATTR_SHOW(tx_cputime_max)
ESAI_ATTR_STORE(tx_cputime_max)
ESAI_ATTR_SHOW(tx_jitter_avg)
ESAI_ATTR_SHOW(tx_jitter_max)
ESAI_ATTR_STORE(tx_jitter_max)
ESAI_ATTR_SHOW(tx_jitter_threshold)
ESAI_ATTR_STORE(tx_jitter_threshold)
ESAI_ATTR_SHOW(tx_interval_avg)
ESAI_ATTR_SHOW(rx_cputime_avg)
ESAI_ATTR_SHOW(rx_cputime_max)
ESAI_ATTR_STORE(rx_cputime_max)
ESAI_ATTR_SHOW(rx_jitter_avg)
ESAI_ATTR_SHOW(rx_jitter_max)
ESAI_ATTR_STORE(rx_jitter_max)
ESAI_ATTR_SHOW(rx_interval_avg)
ESAI_ATTR_SHOW(rx_jitter_threshold)
ESAI_ATTR_STORE(rx_jitter_threshold)
ESAI_ATTR_SHOW(tx_watermark_avg)
ESAI_ATTR_SHOW(tx_watermark_min)
ESAI_ATTR_STORE(tx_watermark_min)
ESAI_ATTR_SHOW(tx_watermark_resetlevel)
ESAI_ATTR_STORE(tx_watermark_resetlevel)
ESAI_ATTR_SHOW(rx_watermark_resetlevel)
ESAI_ATTR_STORE(rx_watermark_resetlevel)
ESAI_ATTR_SHOW(idlemarkercount)
ESAI_ATTR_STORE(idlemarkercount)
ESAI_ATTR_SHOW(idlemarkerdebugstart)
ESAI_ATTR_STORE(idlemarkerdebugstart)
ESAI_ATTR_SHOW(idlemarkerdebugsize)
ESAI_ATTR_STORE(idlemarkerdebugsize)
ESAI_ATTR_SHOW(idlemarkerdebugslotmask)
ESAI_ATTR_STORE(idlemarkerdebugslotmask)
ESAI_ATTR_SHOW(idlemarkerdeadtime)
ESAI_ATTR_STORE(idlemarkerdeadtime)

struct device_attribute esai_attrib[] = {
	__ATTR(tx_cputime_avg     ,         S_IRUGO, esai_tx_cputime_avg_show     , NULL),
	__ATTR(tx_cputime_max     , S_IWUGO|S_IRUGO, esai_tx_cputime_max_show     , esai_tx_cputime_max_store),
	__ATTR(tx_jitter_avg      ,         S_IRUGO, esai_tx_jitter_avg_show      , NULL),
	__ATTR(tx_jitter_max      , S_IWUGO|S_IRUGO, esai_tx_jitter_max_show      , esai_tx_jitter_max_store),
	__ATTR(tx_jitter_threshold, S_IWUGO|S_IRUGO, esai_tx_jitter_threshold_show, esai_tx_jitter_threshold_store),
	__ATTR(tx_interval_avg    ,         S_IRUGO, esai_tx_interval_avg_show    , NULL),
	__ATTR(rx_cputime_avg     ,         S_IRUGO, esai_rx_cputime_avg_show     , NULL),
	__ATTR(rx_cputime_max     , S_IWUGO|S_IRUGO, esai_rx_cputime_max_show     , esai_rx_cputime_max_store),
	__ATTR(rx_jitter_avg      ,         S_IRUGO, esai_rx_jitter_avg_show      , NULL),
	__ATTR(rx_jitter_max      , S_IWUGO|S_IRUGO, esai_rx_jitter_max_show      , esai_rx_jitter_max_store),
	__ATTR(rx_jitter_threshold, S_IWUGO|S_IRUGO, esai_rx_jitter_threshold_show, esai_rx_jitter_threshold_store),
	__ATTR(rx_interval_avg    ,         S_IRUGO, esai_rx_interval_avg_show    , NULL),
	__ATTR(tx_watermark_avg   ,         S_IRUGO, esai_tx_watermark_avg_show   , NULL),
	__ATTR(tx_watermark_min   , S_IWUGO|S_IRUGO, esai_tx_watermark_min_show   , esai_tx_watermark_min_store),
	__ATTR(tx_watermark_resetlevel, S_IWUGO|S_IRUGO, esai_tx_watermark_resetlevel_show, esai_tx_watermark_resetlevel_store),
	__ATTR(rx_watermark_resetlevel, S_IWUGO|S_IRUGO, esai_rx_watermark_resetlevel_show, esai_rx_watermark_resetlevel_store),
	__ATTR(idlemarkercount    , S_IWUGO|S_IRUGO, esai_idlemarkercount_show    , esai_idlemarkercount_store),
	__ATTR(idlemarkerdebugstart,    S_IWUGO|S_IRUGO, esai_idlemarkerdebugstart_show,    esai_idlemarkerdebugstart_store),
	__ATTR(idlemarkerdebugsize,     S_IWUGO|S_IRUGO, esai_idlemarkerdebugsize_show,     esai_idlemarkerdebugsize_store),
	__ATTR(idlemarkerdebugslotmask, S_IWUGO|S_IRUGO, esai_idlemarkerdebugslotmask_show, esai_idlemarkerdebugslotmask_store),
	__ATTR(idlemarkerdeadtime,      S_IWUGO|S_IRUGO, esai_idlemarkerdeadtime_show,      esai_idlemarkerdeadtime_store),
};

#endif

static int snd_imxesai_probe(struct platform_device *pdev)
{
	struct snd_card *card;
	struct snd_imxesai *imxesai;
	int err;
	int dev = pdev->id;
#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	int i;
#endif

	err = snd_card_create(SNDRV_DEFAULT_IDX1, SNDRV_DEFAULT_STR1,
			      THIS_MODULE, sizeof(struct snd_imxesai), &card);
	if (err < 0)
		return err;

	imxesai = card->private_data;
	imxesai->pdev = pdev;
	imxesai->card = card;

	err = snd_card_imxesai_pcm_stream(imxesai);
	if (err < 0)
		goto fail;

	strcpy(card->driver, "imxesai");
	strcpy(card->shortname, "imxesai");
	sprintf(card->longname, "imxesai %i", dev + 1);

	snd_card_set_dev(card, &pdev->dev);

	err = snd_card_register(card);
	if (err)
		goto fail;

	platform_set_drvdata(pdev, card);

#ifdef USE_WATERMARKRESET
	atomic_set(&imxesai->tx_watermark_resetlevel, -1);
	atomic_set(&imxesai->rx_watermark_resetlevel, 129);
#endif

	esai_init_common(imxesai);
	esai_init_sdma(imxesai);
	esai_init_esai(imxesai);

#ifdef CONFIG_SND_IMXESAI_INSTRUMENTATION
	for (i = 0; i < ARRAY_SIZE(esai_attrib); i++)
		device_create_file(&pdev->dev, &esai_attrib[i]);
#endif

	return 0;

fail:
	snd_card_free(card);
	return err;
}

static int snd_imxesai_remove(struct platform_device *pdev)
{
	struct snd_card *card = platform_get_drvdata(pdev);
	struct snd_imxesai *imxesai = card->private_data;

	esai_exit_esai(imxesai);
	esai_exit_sdma(imxesai);
	esai_exit_common(imxesai);

	snd_card_free(card);
	platform_set_drvdata(pdev, NULL);
	return 0;
}

static const struct of_device_id snd_imxesai_ids[] = {
	{ .compatible = "fsl,imx6q-esaitdm", },
	{}
};

static struct platform_driver snd_imxesai_driver = {
	.probe = snd_imxesai_probe,
	.remove = (snd_imxesai_remove),
	.driver = {
		.name = "imxesai_tdm",
		.owner = THIS_MODULE,
		.of_match_table = snd_imxesai_ids,
	},
};

module_platform_driver(snd_imxesai_driver)

MODULE_DESCRIPTION("imxesai soundcard");
MODULE_LICENSE("GPL");
MODULE_SUPPORTED_DEVICE("{{ALSA,imxesai soundcard}}");
