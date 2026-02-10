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
#include <linux/dma/esaisdma-mux.h>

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
	u32 tx_slots, tx_slot_allocation;
	u32 rx_slots, rx_slot_allocation;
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
	struct dma_chan *sdma_txchannel;
	struct dma_chan *sdma_rxchannel;
	int alsa_playback_interfaces;
	int alsa_capture_interfaces;
	int alsa_playback_interface_index[ESAI_SLOTS_MAX];
	int alsa_capture_interface_index[ESAI_SLOTS_MAX];
	struct snd_imxesai_pcm* imxesai_pcm[ESAI_SLOTS_MAX];

	/* configuration */
	u32 esai_slots_per_pin;
	u32 esai_slotsize;
	u32 esai_bytespersample;
	u32 esai_parameters;
	u32 esai_tx_samplesperperiod;
	u32 esai_tx_slots;
	u32 esai_tx_framerate;
	u32 esai_rx_samplesperperiod;
	u32 esai_rx_slots;
	u32 esai_rx_framerate;
	u32 esai_num_tx_enables;
	u32 esai_tx_enable_flags;
	u32 esai_num_rx_enables;
	u32 esai_rx_enable_flags;
	u32 esai_portc_tx;
	u32 esai_portc_rx;
	u32 esai_portc_shadow;
	u32 esai_tfp;
	u32 esai_rfp;
	u32 esai_accurate32k;
	spinlock_t esai_lock;
	u32 alsa_buffer_size_max;
	u32 alsa_periods_min;
	u32 alsa_interfaces;
	struct esai_alsa_interface_s *alsa_interface_list;
	u32 alsa_output_override;

	/* run-time */
	struct esai_cfg_s* esai_tx_cfg;
	struct esai_cfg_s* esai_rx_cfg;
	unsigned int esai_tx_use;
	unsigned int esai_rx_use;
	int esai_tx_active;
	int esai_rx_active;
	int tx_rate;
	int rx_rate;
	int tx_rate_saved;
	unsigned int esai_tx_use_saved;
};

struct snd_imxesai_pcm_stream {
	struct snd_imxesai *imxesai;
	struct snd_pcm_substream *substream;
	unsigned int sample;	/* Modulus buffer_size counter */
	unsigned int sdma_config_number;
	unsigned int active;
};

struct snd_imxesai_pcm {
	int number;
	int tx_slots, tx_slot_allocation;
	int rx_slots, rx_slot_allocation;
	int framerate;
	struct snd_pcm *pcm;
	struct snd_imxesai_pcm_stream txpcm;
	struct snd_imxesai_pcm_stream rxpcm;
};



/* ---- ESAI interface layer ---- */

static void esai_txdma_callback(void *data)
{
	struct snd_imxesai *imxesai = (struct snd_imxesai *)data;
	int i;

	for (i = 0; i < imxesai->alsa_playback_interfaces; i++) {
		int idx;
		struct snd_imxesai_pcm* imxesai_pcm;
		struct snd_imxesai_pcm_stream *dpcm;
		struct snd_pcm_substream * substream;
		unsigned long flags;
		int elapsed = 0;
			
		idx = imxesai->alsa_playback_interface_index[i];
		imxesai_pcm = imxesai->imxesai_pcm[idx];
		dpcm = &imxesai_pcm->txpcm;
		substream = dpcm->substream;

		spin_lock_irqsave(&imxesai->esai_lock, flags);

		if(dpcm->active) {
			struct snd_pcm_runtime *runtime = substream->runtime;
			int iface = imxesai_pcm->txpcm.sdma_config_number;
			int avail = runtime->buffer_size - (imxesai->esai_tx_cfg[iface].in - imxesai->esai_tx_cfg[iface].out);
			while(avail>=runtime->period_size) {
				avail -= runtime->period_size;
				imxesai->esai_tx_cfg[iface].in += runtime->period_size;
				dpcm->sample = (dpcm->sample + runtime->period_size) % runtime->buffer_size;
				elapsed = 1;
			}
		}

		spin_unlock_irqrestore(&imxesai->esai_lock, flags);

		if(elapsed)
			snd_pcm_period_elapsed(substream);
	}

}

static void esai_rxdma_callback(void *data)
{
	struct snd_imxesai *imxesai = (struct snd_imxesai *)data;
	int i;

	for (i = 0; i < imxesai->alsa_capture_interfaces; i++) {
		int idx;
		struct snd_imxesai_pcm* imxesai_pcm;
		struct snd_imxesai_pcm_stream *dpcm;
		struct snd_pcm_substream * substream;
		unsigned long flags;
		int elapsed = 0;

		idx = imxesai->alsa_capture_interface_index[i];
		imxesai_pcm = imxesai->imxesai_pcm[idx];
		dpcm = &imxesai_pcm->rxpcm;
		substream = dpcm->substream;

		spin_lock_irqsave(&imxesai->esai_lock, flags);

		if(dpcm->active) {
			struct snd_pcm_substream * substream = dpcm->substream;
			struct snd_pcm_runtime *runtime = substream->runtime;
			int iface = imxesai_pcm->rxpcm.sdma_config_number;
			int avail = runtime->buffer_size - (imxesai->esai_rx_cfg[iface].in - imxesai->esai_rx_cfg[iface].out);

			while(avail>=runtime->period_size) {
				avail -= runtime->period_size;
				imxesai->esai_rx_cfg[iface].in += runtime->period_size;
				dpcm->sample = (dpcm->sample + runtime->period_size) % runtime->buffer_size;
				elapsed = 1;
			}
		}

		spin_unlock_irqrestore(&imxesai->esai_lock, flags);
		
		if(elapsed)
			snd_pcm_period_elapsed(substream);
	}

}

static irqreturn_t esai_irq(int irq, void *dev_id);

static int esai_init_common(struct snd_imxesai *imxesai)
{
	struct platform_device *pdev = imxesai->pdev;
	struct resource res;
	int ret;
	int reg;
	void __iomem *ioaddr;

	/* get esai base address */
	of_address_to_resource(pdev->dev.of_node, 0, &res);
	imxesai->base = res.start;

	/* get esai interrupt number */
	of_irq_to_resource(pdev->dev.of_node, 0, &res);
	imxesai->irq = res.start;

	/* map easi registers */
	ioaddr = of_iomap(pdev->dev.of_node,0);
	if(ioaddr==0) {
		dev_err(imxesai->card->dev, "Error while iormap\n");
		ret = -ENOMEM;
		goto fail_ioremap;
	}
	imxesai->ioaddr = ioaddr;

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

	spin_lock_init(&imxesai->esai_lock);

	/* request TX DMA channel */
	imxesai->sdma_txchannel = dma_request_slave_channel(&pdev->dev, "tx");

	if(!imxesai->sdma_txchannel) {
		dev_err(imxesai->card->dev, "Error requesting TX dma channel\n");
		ret = -ENOMEM;
		goto fail_tx_dma_request;
	}

 	/* request RX DMA channel */
	imxesai->sdma_rxchannel = dma_request_slave_channel(&pdev->dev, "rx");

	if(!imxesai->sdma_rxchannel) {
		dev_err(imxesai->card->dev, "Error requesting RX dma channel\n");
		ret = -ENOMEM;
		goto fail_rx_dma_request;
	}

	imxesai->esai_tx_cfg = sdma_esai_tx_init(imxesai->sdma_txchannel, esai_txdma_callback, imxesai);
	imxesai->esai_rx_cfg = sdma_esai_rx_init(imxesai->sdma_rxchannel, esai_rxdma_callback, imxesai);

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

	/* reset the TDM slot masks (errata TKT251104) */
	__raw_writel(0x0000, ioaddr+ESAI_TSMB);
	__raw_writel(0x0000, ioaddr+ESAI_TSMA);
	__raw_writel(0x0000, ioaddr+ESAI_RSMB);
	__raw_writel(0x0000, ioaddr+ESAI_RSMA);

	/* TX & RX personal reset */
	__raw_writel(ESAI_TCR_TPR, ioaddr+ESAI_TCR);
	__raw_writel(ESAI_RCR_RPR, ioaddr+ESAI_RCR);

	/* 27.4.1 step 3: Reset ESAI FIFOs by asserting bit 1 of ESAI_TFCR and ESAI_RFCR. */
	__raw_writel(ESAI_TFCR_TFR, ioaddr+ESAI_TFCR);
	__raw_writel(ESAI_RFCR_RFR, ioaddr+ESAI_RFCR);

	/* enable sync mode */
	reg = (imxesai->esai_parameters & ESAI_SYNC_MODE)? ESAI_SAICR_SYNC : 0;
	__raw_writel(reg, ioaddr+ESAI_SAICR);

	return 0;

fail_rx_dma_request:
	dma_release_channel(imxesai->sdma_txchannel);

fail_tx_dma_request:
	free_irq(imxesai->irq, imxesai);
	
fail_request_irq:
	clk_disable(imxesai->dma_clk);
	devm_clk_put(&pdev->dev, imxesai->dma_clk);

fail_dma_clk_get:
	clk_disable(imxesai->core_clk);
	devm_clk_put(&pdev->dev, imxesai->core_clk);

fail_clk_get:
	iounmap(imxesai->ioaddr);

fail_ioremap:

	return ret;
};

#define AUDIO_MCLK_COMMON 903168000
#define AUDIO_MCLK_44100_FRIENDLY 28224000
#define AUDIO_MCLK_48000_FRIENDLY 18432000


static void esai_init_tx_esai(struct snd_imxesai *imxesai, int rate)
{
	void __iomem *ioaddr = imxesai->ioaddr;
	int i;
	int reg;
	int timeout = 1000;
	int slotsize;
	int prefill_frames;
	int esai_clk_root;
	int tbypass = 8;
	int tpm;

	if(imxesai->alsa_output_override) {
		switch(rate) {
		case 8000:
		case 16000:
		case 32000:
		case 48000:
			esai_clk_root = AUDIO_MCLK_48000_FRIENDLY;
			break;
		case 11025:
		case 22050:
		case 44100:
			esai_clk_root = AUDIO_MCLK_44100_FRIENDLY;
			break;
		}
		
		printk("RNC %s spin lock\n", __func__);
		spin_unlock_irq(&imxesai->esai_lock);
		clk_set_rate(imxesai->core_clk, esai_clk_root);
		spin_lock_irq(&imxesai->esai_lock);
	}
	else {
		esai_clk_root = clk_get_rate(imxesai->core_clk);
	}

	if(imxesai->esai_slotsize==ESAI_SLOTSIZE_32BIT) {
		slotsize = 32;
		if(imxesai->alsa_output_override)
			if(imxesai->esai_accurate32k && (rate==32000))
				slotsize = 24; /* special hack for accurate 32 KHz support */
	}
	else
		slotsize = 16;

	
	if(imxesai->esai_parameters & ESAI_TPSR_BYPASS) tbypass = 1;

	tpm = esai_clk_root / ( 2 * imxesai->esai_slots_per_pin * slotsize * imxesai->esai_tfp * tbypass * rate);
	imxesai->tx_rate = rate;


	/* 27.4.1 step 4: Program ESAI control and time slot registers. */

	/* setup transmit control register */
	reg  = ESAI_TCR_TMOD_NETWORK;
	if(imxesai->esai_parameters & ESAI_TX_SLOT_MSB) reg |= ESAI_TCR_TSHFD_MSB;
	if(slotsize==16)
		reg |= ESAI_TCR_TSWS_STL16_WDL16;  /* 16 bit data in 16 bit slot */
	else if(slotsize==24)
		reg |= ESAI_TCR_TSWS_STL24_WDL16;  /* 16 bit data in 24 bit slot */
	else
		reg |= ESAI_TCR_TSWS_STL32_WDL16;  /* 16 bit data in 32 bit slot */
	if(imxesai->esai_parameters & ESAI_TX_FRAMESYNC_EARLY) reg |= ESAI_TCR_TFSR; /* early frame sync */
	if(imxesai->esai_parameters & ESAI_TX_FRAMESYNC_1BIT) reg |= ESAI_TCR_TFSL;  /* bit length frame sync (always early?) */ 
	reg |= ESAI_TCR_PADC;              /* pad trailing bits */
	reg |= ESAI_TCR_TPR;               /* keep transmitter in personal reset */
	reg |= ESAI_TCR_TEIE;
	__raw_writel(reg, ioaddr+ESAI_TCR);
		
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
	reg |= ESAI_TCCR_TPM((tpm-1));
	__raw_writel(reg, ioaddr+ESAI_TCCR);
		
	
	/* 27.4.1 step 5: Program ESAI FIFOs via TFCR and RFCR. */
	
	/* setup transmitter fifo */
	reg  = ESAI_WORD_LEN_16;
	reg |= ESAI_TFCR_TFWM(64);
	reg |= imxesai->esai_tx_enable_flags<<2;
	reg |= ESAI_TFCR_TIEN;
	__raw_writel(reg, ioaddr+ESAI_TFCR);
		
	/* as per 27.4.2.1 step 4, you need to remove personal reset before writing to the fifo */
	
	/* disable transmit personal reset */
	reg = __raw_readl(ioaddr+ESAI_TCR);
	reg &= ~ESAI_TCR_TPR;
	__raw_writel(reg, ioaddr+ESAI_TCR);
	
	/* 27.4.1 step 6: Write initial words to ESAI Transmit Data Register  */  
	
	/* initial fifo fill even required for DMA */
	prefill_frames = 64 / imxesai->esai_tx_slots;
	prefill_frames *= imxesai->esai_tx_slots;
	for (i = 0; i < prefill_frames; i++)
		__raw_writel(0x0, ioaddr+ESAI_ETDR);

	/* enable transmitter fifo */
	reg = __raw_readl(ioaddr+ESAI_TFCR);
	reg |= ESAI_TFCR_TFEN;
	__raw_writel(reg, ioaddr+ESAI_TFCR);
	
	/* wait for the transmit fifo to initalize the shift registers */
	/* most likely that already happend by the time we come here */
	while(__raw_readl(ioaddr+ESAI_ESR) & ESAI_ESR_TINIT) {
		udelay(1);
		if(timeout-- <= 0) {
			dev_warn(imxesai->card->dev, "TINIT timeout\n");
			break;
		}
	}

	/* 27.4.1 step 7: Remove ESAI personal reset by configuring ESAI_PCRC and ESAI_PRRC  */  
	imxesai->esai_portc_shadow |= (imxesai->esai_portc_tx | PORTC_TX_BIT_CLK | PORTC_TX_FRAME_SYNC | PORTC_TX_HIGH_FREQ_CLK);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PRRC);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PCRC);

	/* 27.4.1 step 8: Enabled Transmitters/Receivers in ESAI_TCR/ESAI_RCR */  
	
	/* enable transmitters */
	reg = __raw_readl(ioaddr+ESAI_TCR);
	reg |= imxesai->esai_tx_enable_flags;
	__raw_writel(reg, ioaddr+ESAI_TCR);

	udelay(100); /* (errata TKT251104) */

	/* setup the TDM slot masks (errata TKT251104) */
	__raw_writel(0x0000, ioaddr+ESAI_TSMB);
	__raw_writel(0x0003, ioaddr+ESAI_TSMA);
}

static void esai_init_rx_esai(struct snd_imxesai *imxesai, int rate)
{
	void __iomem *ioaddr = imxesai->ioaddr;
	int reg;
	int slotsize;
	int esai_clk_root;
	int rbypass = 8;
	int rpm;

	esai_clk_root = clk_get_rate(imxesai->core_clk);

	if(imxesai->esai_slotsize==ESAI_SLOTSIZE_32BIT)
		slotsize = 32;
	else
		slotsize = 16;

	if(imxesai->esai_parameters & ESAI_RPSR_BYPASS) rbypass = 1;

	rpm = esai_clk_root / ( 2 * imxesai->esai_slots_per_pin * slotsize * imxesai->esai_rfp * rbypass * rate);
	imxesai->rx_rate = rate;

	/* 27.4.1 step 4: Program ESAI control and time slot registers. */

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
	reg |= ESAI_RCR_REIE;
	__raw_writel(reg, ioaddr+ESAI_RCR);
	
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
	reg |= ESAI_RCCR_RPM((rpm-1));
	__raw_writel(reg, ioaddr+ESAI_RCCR);
	
	
	/* 27.4.1 step 5: Program ESAI FIFOs via TFCR and RFCR. */
	
	/* setup receiver fifo */
	reg  = ESAI_WORD_LEN_16;
	reg |= ESAI_RFCR_RFWM(64);
	reg |= imxesai->esai_rx_enable_flags<<2;
	__raw_writel(reg, ioaddr+ESAI_RFCR);
	
	/* as per 27.4.2.1 step 4, you need to remove personal reset before writing to the fifo */
	
	/* disable receive personal reset */
	reg = __raw_readl(ioaddr+ESAI_RCR);
	reg &= ~ESAI_RCR_RPR;
	__raw_writel(reg, ioaddr+ESAI_RCR);
	
	
	/* 27.4.1 step 6: Write initial words to ESAI Transmit Data Register  */  
	
	/* enable receiver fifo */
	reg = __raw_readl(ioaddr+ESAI_RFCR);
	reg |= ESAI_RFCR_RFEN;
	__raw_writel(reg, ioaddr+ESAI_RFCR);


	/* 27.4.1 step 7: Remove ESAI personal reset by configuring ESAI_PCRC and ESAI_PRRC  */  
	imxesai->esai_portc_shadow |= (imxesai->esai_portc_rx | PORTC_RX_BIT_CLK | PORTC_RX_FRAME_SYNC | PORTC_RX_HIGH_FREQ_CLK);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PRRC);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PCRC);
	
	
	/* 27.4.1 step 8: Enabled Transmitters/Receivers in ESAI_TCR/ESAI_RCR */  
	
	/* enable receivers */
	reg = __raw_readl(ioaddr+ESAI_RCR);
	reg |= imxesai->esai_rx_enable_flags;
	__raw_writel(reg, ioaddr+ESAI_RCR);

	udelay(100); /* (errata TKT251104) */

	/* setup the TDM slot masks (errata TKT251104) */
	__raw_writel(0x0000, ioaddr+ESAI_RSMB);
	__raw_writel(0x0003, ioaddr+ESAI_RSMA);
}

static void esai_exit_tx_esai(struct snd_imxesai *imxesai)
{
	void __iomem *ioaddr = imxesai->ioaddr;

	/* disable TX */
	__raw_writel(ESAI_TCR_TPR, ioaddr+ESAI_TCR);

	/* disconnect pins */
	imxesai->esai_portc_shadow &= ~(imxesai->esai_portc_tx | PORTC_TX_BIT_CLK | PORTC_TX_FRAME_SYNC | PORTC_TX_HIGH_FREQ_CLK);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PRRC);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PCRC);

	/* reset the TDM slot masks (errata TKT251104) */
	__raw_writel(0x0000, ioaddr+ESAI_TSMB);
	__raw_writel(0x0000, ioaddr+ESAI_TSMA);

	/* reset TCCR */
	__raw_writel(0, ioaddr+ESAI_TCCR);

	/* reset FIFO */
	__raw_writel(ESAI_TFCR_TFR|ESAI_TFCR_TFEN, ioaddr+ESAI_TFCR);
	__raw_writel(0, ioaddr+ESAI_TFCR);
}

static void esai_exit_rx_esai(struct snd_imxesai *imxesai)
{
	void __iomem *ioaddr = imxesai->ioaddr;

	/* disable RX */
	__raw_writel(ESAI_RCR_RPR, ioaddr+ESAI_RCR);

	/* disconnect pins */
	imxesai->esai_portc_shadow &= ~(imxesai->esai_portc_rx | PORTC_RX_BIT_CLK | PORTC_RX_FRAME_SYNC | PORTC_RX_HIGH_FREQ_CLK);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PRRC);
	__raw_writel(imxesai->esai_portc_shadow, ioaddr+ESAI_PCRC);

	/* reset the TDM slot masks (errata TKT251104) */
	__raw_writel(0x0000, ioaddr+ESAI_RSMB);
	__raw_writel(0x0000, ioaddr+ESAI_RSMA);

	/* reset RCCR */
	__raw_writel(0, ioaddr+ESAI_RCCR);

	/* reset FIFOs */
	__raw_writel(ESAI_RFCR_RFR|ESAI_RFCR_RFEN, ioaddr+ESAI_RFCR);
	__raw_writel(ESAI_RFCR_RFR, ioaddr+ESAI_RFCR);
}

static void esai_exit_common(struct snd_imxesai *imxesai)
{
	struct platform_device *pdev = imxesai->pdev;
	void __iomem *ioaddr = imxesai->ioaddr;

	/* put ESAI into reset */
	__raw_writel(ESAI_ECR_ERST|ESAI_ECR_ESAIEN, ioaddr+ESAI_ECR);
	__raw_writel(ESAI_ECR_ERST, ioaddr+ESAI_ECR);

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
}

static void esai_tx_reset(struct snd_imxesai *imxesai)
{
	unsigned long flags;

	spin_lock_irqsave(&imxesai->esai_lock, flags);

	if(imxesai->esai_tx_active!=0) {

		esai_exit_tx_esai(imxesai);
		dmaengine_terminate_all(imxesai->sdma_txchannel);
		
		sdma_esai_tx_start(imxesai->sdma_txchannel, imxesai->esai_tx_slots, imxesai->esai_tx_use);
		esai_init_tx_esai(imxesai, imxesai->tx_rate);

	}

	spin_unlock_irqrestore(&imxesai->esai_lock, flags);

	dev_warn(imxesai->card->dev, "TUE\n");
}

static void esai_rx_reset(struct snd_imxesai *imxesai)
{
	unsigned long flags;

	spin_lock_irqsave(&imxesai->esai_lock, flags);

	if(imxesai->esai_rx_active!=0) {

		esai_exit_rx_esai(imxesai);
		dmaengine_terminate_all(imxesai->sdma_rxchannel);
		
		sdma_esai_rx_start(imxesai->sdma_rxchannel, imxesai->esai_rx_slots, imxesai->esai_rx_use);
		esai_init_rx_esai(imxesai, imxesai->rx_rate);

	}

	spin_unlock_irqrestore(&imxesai->esai_lock, flags);

	dev_warn(imxesai->card->dev, "ROE\n");
}

static irqreturn_t esai_irq(int irq, void *dev_id)
{
	struct snd_imxesai *imxesai = (struct snd_imxesai *)(dev_id);
	unsigned int sr;
	void __iomem *ioaddr = imxesai->ioaddr;

	sr = __raw_readl(ioaddr+ESAI_SAISR);

	if (sr & ESAI_SAISR_TUE) {
		/* reset TUE */
		__raw_writel(ESAI_TCR_TPR, ioaddr+ESAI_TCR);
		__raw_writel(0, ioaddr+ESAI_TX0);
		__raw_writel(0, ioaddr+ESAI_TX1);
		__raw_writel(0, ioaddr+ESAI_TX2);
		__raw_writel(0, ioaddr+ESAI_TX3);
		__raw_writel(0, ioaddr+ESAI_TX4);
		__raw_writel(0, ioaddr+ESAI_TX5);
		esai_tx_reset(imxesai);
	}

	if (sr & ESAI_SAISR_ROE) {
		/* reset ROE */
		__raw_writel(ESAI_RCR_RPR, ioaddr+ESAI_RCR);	
		__raw_readl(ioaddr+ESAI_RX0);
		__raw_readl(ioaddr+ESAI_RX1);
		__raw_readl(ioaddr+ESAI_RX2);
		__raw_readl(ioaddr+ESAI_RX3);
		esai_rx_reset(imxesai);
	}

	return IRQ_HANDLED;
}



/* ---- ALSA interface layer ---- */

static int snd_card_imxesai_pcm_stream_prepare(struct snd_pcm_substream *substream)
{
	int ret;
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm_stream *dpcm = runtime->private_data;
	struct snd_imxesai_pcm* imxesai_pcm = (struct snd_imxesai_pcm*)substream->pcm->private_data;
	struct snd_imxesai *imxesai = substream->pcm->card->private_data;
	int iface;

        if (imxesai->alsa_output_override==2)
                if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK)
                        if(imxesai_pcm->framerate==0)
                                if(imxesai->esai_tx_active!=0)
                                        return -EBUSY;

	dpcm->sample = 0;
	ret = access_ok(VERIFY_WRITE, runtime->dma_area,
			frames_to_bytes(runtime, runtime->buffer_size));
	if (ret != 0)
		dev_err(&imxesai->pdev->dev, "error while access_ok");

	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
		iface = imxesai_pcm->txpcm.sdma_config_number;
		imxesai->esai_tx_cfg[iface].base = runtime->dma_addr;
		imxesai->esai_tx_cfg[iface].size = runtime->dma_bytes;
		imxesai->esai_tx_cfg[iface].pos = 0;
		imxesai->esai_tx_cfg[iface].fpp = runtime->period_size;
		imxesai->esai_tx_cfg[iface].fcnt = runtime->period_size;
		imxesai->esai_tx_cfg[iface].in = runtime->buffer_size;
		imxesai->esai_tx_cfg[iface].out = 0;
		imxesai->esai_tx_cfg[iface].res0 = imxesai_pcm->tx_slot_allocation;
		sdma_esai_update_tx_config(imxesai->sdma_txchannel, iface);
	}
	else {
		iface = imxesai_pcm->rxpcm.sdma_config_number;
		imxesai->esai_rx_cfg[iface].base = runtime->dma_addr;
		imxesai->esai_rx_cfg[iface].size = runtime->dma_bytes;
		imxesai->esai_rx_cfg[iface].pos = 0;
		imxesai->esai_rx_cfg[iface].fpp = runtime->period_size;
		imxesai->esai_rx_cfg[iface].fcnt = runtime->period_size;
		imxesai->esai_rx_cfg[iface].in = runtime->buffer_size;
		imxesai->esai_rx_cfg[iface].out = 0;
		imxesai->esai_rx_cfg[iface].res0 = imxesai_pcm->rx_slot_allocation;
		sdma_esai_update_rx_config(imxesai->sdma_rxchannel, iface);
	}

	return 0;
}

static inline int snd_card_imxesai_pcm_stream_start(struct snd_imxesai_pcm_stream *dpcm)
{
	struct snd_imxesai *imxesai = dpcm->imxesai;
	struct snd_pcm_substream *substream = dpcm->substream;
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm* imxesai_pcm = (struct snd_imxesai_pcm*)substream->pcm->private_data;
	unsigned int use;

	if(dpcm->active==1)
		return 0;

	/* alsa output override mode */
	if ((substream->stream == SNDRV_PCM_STREAM_PLAYBACK) && imxesai->alsa_output_override) {

		use = runtime->channels << (imxesai_pcm->txpcm.sdma_config_number*4);

		if(imxesai->esai_tx_active!=0) {
			if(imxesai_pcm->framerate==1) { 
				esai_exit_tx_esai(imxesai);
				dmaengine_terminate_all(imxesai->sdma_txchannel);

				imxesai->esai_tx_use_saved = imxesai->esai_tx_use;
				imxesai->tx_rate_saved = imxesai->tx_rate;
				imxesai->esai_tx_use = use;

				sdma_esai_tx_start(imxesai->sdma_txchannel, imxesai->esai_tx_slots, imxesai->esai_tx_use);
				esai_init_tx_esai(imxesai, runtime->rate);
			}
			else {
				imxesai->esai_tx_use_saved = use;
				imxesai->tx_rate_saved = runtime->rate;
			}
		}
		else {
			imxesai->esai_tx_use = use;

			sdma_esai_tx_start(imxesai->sdma_txchannel, imxesai->esai_tx_slots, imxesai->esai_tx_use);
			esai_init_tx_esai(imxesai, runtime->rate);
		}
		imxesai->esai_tx_active++;

		goto out;
	}

	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {

		use = runtime->channels << (imxesai_pcm->txpcm.sdma_config_number*4);
		imxesai->esai_tx_use |= use;
		
		if(imxesai->esai_tx_active==0) {
			sdma_esai_tx_start(imxesai->sdma_txchannel, imxesai->esai_tx_slots, imxesai->esai_tx_use);
			esai_init_tx_esai(imxesai, runtime->rate);
		}
		else {
			sdma_esai_update_use(imxesai->sdma_txchannel, imxesai->esai_tx_use);
		}
		imxesai->esai_tx_active++;

	}
	else {

		use = runtime->channels << (imxesai_pcm->rxpcm.sdma_config_number*4);
		imxesai->esai_rx_use |= use;

		if(imxesai->esai_rx_active==0) {
			sdma_esai_rx_start(imxesai->sdma_rxchannel, imxesai->esai_rx_slots, imxesai->esai_rx_use);
			esai_init_rx_esai(imxesai, runtime->rate);
		}
		else {
			sdma_esai_update_use(imxesai->sdma_rxchannel, imxesai->esai_rx_use);
		}
		imxesai->esai_rx_active++;

	}
	
out:
	dpcm->active = 1;

	return 0;
}

static inline int snd_card_imxesai_pcm_stream_stop(struct snd_imxesai_pcm_stream *dpcm)
{
	struct snd_imxesai *imxesai = dpcm->imxesai;
	struct snd_pcm_substream *substream = dpcm->substream;
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm* imxesai_pcm = (struct snd_imxesai_pcm*)substream->pcm->private_data;
	unsigned int use;

	if(dpcm->active==0)
		return 0;

	dpcm->active = 0;

	/* alsa output override mode */
	if ((substream->stream == SNDRV_PCM_STREAM_PLAYBACK) && imxesai->alsa_output_override) {
		
		imxesai->esai_tx_active--;
		if(imxesai->esai_tx_active==0) {
			esai_exit_tx_esai(imxesai);
			dmaengine_terminate_all(imxesai->sdma_txchannel);
			imxesai->tx_rate = 0;
			imxesai->tx_rate_saved = 0;
			imxesai->esai_tx_use = 0;
			imxesai->esai_tx_use_saved = 0;
		}
		else {
			if(imxesai_pcm->framerate==1) {
				esai_exit_tx_esai(imxesai);
				dmaengine_terminate_all(imxesai->sdma_txchannel);
				imxesai->esai_tx_use = imxesai->esai_tx_use_saved;
				sdma_esai_tx_start(imxesai->sdma_txchannel, imxesai->esai_tx_slots, imxesai->esai_tx_use);
				esai_init_tx_esai(imxesai, imxesai->tx_rate_saved);
			}
		}

		goto out;
	}

	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {

		use = runtime->channels << (imxesai_pcm->txpcm.sdma_config_number*4);
		imxesai->esai_tx_use &= ~use;

		imxesai->esai_tx_active--;
		if(imxesai->esai_tx_active==0) {
			esai_exit_tx_esai(imxesai);
			dmaengine_terminate_all(imxesai->sdma_txchannel);
		}
		else {
			sdma_esai_update_use(imxesai->sdma_txchannel, imxesai->esai_tx_use);
		}

	}
	else {

		use = runtime->channels << (imxesai_pcm->rxpcm.sdma_config_number*4);
		imxesai->esai_rx_use &= ~use;

		imxesai->esai_rx_active--;
		if(imxesai->esai_rx_active==0) {
			esai_exit_rx_esai(imxesai);
			dmaengine_terminate_all(imxesai->sdma_rxchannel);
		}
		else {
			sdma_esai_update_use(imxesai->sdma_rxchannel, imxesai->esai_rx_use);
		}

	}

out:
	return 0;
}

static int snd_card_imxesai_pcm_stream_trigger(struct snd_pcm_substream *substream,
					int cmd)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_imxesai_pcm_stream *dpcm = runtime->private_data;
	struct snd_imxesai *imxesai = dpcm->imxesai;
	unsigned long flags;
	int err = 0;

	spin_lock_irqsave(&imxesai->esai_lock, flags);

	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
		err = snd_card_imxesai_pcm_stream_start(dpcm);
		break;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
		err = snd_card_imxesai_pcm_stream_stop(dpcm);
		break;
	default:
		err = -EINVAL;
		break;
	}

	spin_unlock_irqrestore(&imxesai->esai_lock, flags);

	return err;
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
	int ret;
	ret = snd_pcm_lib_malloc_pages(substream,
					params_buffer_bytes(hw_params));

	substream->runtime->dma_addr = __pa(substream->runtime->dma_area);

	return ret;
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

	snd_pcm_hw.periods_min = imxesai->alsa_periods_min;
	snd_pcm_hw.buffer_bytes_max = imxesai->alsa_buffer_size_max;
	snd_pcm_hw.period_bytes_max = imxesai->alsa_buffer_size_max / imxesai->alsa_periods_min;

	switch(imxesai_pcm->framerate) {
	case 0:
	case 1:
		snd_pcm_hw.rates =
			SNDRV_PCM_RATE_8000|
			SNDRV_PCM_RATE_11025|
			SNDRV_PCM_RATE_16000|
			SNDRV_PCM_RATE_22050|
			SNDRV_PCM_RATE_32000|
			SNDRV_PCM_RATE_44100|
			SNDRV_PCM_RATE_48000;
		break;
	case 44100:
		snd_pcm_hw.rates = SNDRV_PCM_RATE_44100;
		break;
	case 48000:
		snd_pcm_hw.rates = SNDRV_PCM_RATE_48000;
		break;
	}

	if(imxesai_pcm->framerate>1) {
		snd_pcm_hw.rate_min = imxesai_pcm->framerate;
		snd_pcm_hw.rate_max = imxesai_pcm->framerate;
	}
	else {
		snd_pcm_hw.rate_min = 8000;
		snd_pcm_hw.rate_max = 48000;
	}

	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
		imxesai_pcm->txpcm.substream = substream;
		runtime->private_data = &imxesai_pcm->txpcm;
		snd_pcm_hw.channels_max = imxesai_pcm->tx_slots;
		snd_pcm_hw.period_bytes_min	= imxesai->esai_tx_samplesperperiod*imxesai->esai_bytespersample*imxesai_pcm->tx_slots;
		snd_pcm_hw.periods_max		= imxesai->alsa_buffer_size_max / snd_pcm_hw.period_bytes_min;
	}
	else {
		imxesai_pcm->rxpcm.substream = substream;
		runtime->private_data = &imxesai_pcm->rxpcm;
		snd_pcm_hw.channels_max = imxesai_pcm->rx_slots;
		snd_pcm_hw.period_bytes_min	= imxesai->esai_rx_samplesperperiod*imxesai->esai_bytespersample*imxesai_pcm->rx_slots;
		snd_pcm_hw.periods_max		= imxesai->alsa_buffer_size_max / snd_pcm_hw.period_bytes_min;
	}

	/* makes the infrastructure responsible for freeing dpcm */
	// runtime->private_free = snd_card_imxesai_runtime_free; // FIXME check this!
	runtime->hw = snd_pcm_hw;

	/* make sure that the alsa buffer size is an integer multiple of the alsa period size */
	snd_pcm_hw_constraint_integer(runtime, SNDRV_PCM_HW_PARAM_PERIODS);

	return 0;
}

static int snd_card_imxesai_close(struct snd_pcm_substream *substream)
{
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
			imxesai->esai_portc_tx |= (PORTC_TX0 >> i);
		}
		else if (!strcmp(data,"rx")) {
			if (i >= (MAX_ESAI_TRANSMITTERS - MAX_ESAI_RECEIVERS)) {
				imxesai->esai_rx_enable_flags |= (1 << ((MAX_ESAI_TRANSMITTERS - 1) - i));
				imxesai->esai_num_rx_enables++;
				imxesai->esai_portc_rx |= (PORTC_TX0 >> i);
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
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-framerate", &imxesai->esai_tx_framerate)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-fsearly", &tx_fsearly)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-fs1bit", &tx_fs1bit)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-msbfirst", &tx_msbfirst)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-fslowactive", &tx_fslowactive)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "tx-bclowactive", &tx_bclowactive)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-samplesperperiod", &imxesai->esai_rx_samplesperperiod)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rx-slots", &imxesai->esai_rx_slots)) < 0) return ret;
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
	if((ret = snd_card_imxesai_get_property(imxesai, "hckr", &hckr)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "sckr", &sckr)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "fsr", &fsr)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rpsr-bypass", &rpsr_bypass)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "rfp", &imxesai->esai_rfp)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "accurate32k", &imxesai->esai_accurate32k)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "buffersizemax", &imxesai->alsa_buffer_size_max)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "periodsmin", &imxesai->alsa_periods_min)) < 0) return ret;
	if((ret = snd_card_imxesai_get_property(imxesai, "override", &imxesai->alsa_output_override)) < 0) return ret;

	if((ret = snd_card_imxesai_get_tx_rx_config(imxesai)) < 0) return ret;


	/* ... then check all paramters */

	if(imxesai->esai_tx_samplesperperiod<10) {
		dev_err(&pdev->dev, "invalid samples per tx period (%i)\n",imxesai->esai_tx_samplesperperiod);
                return -EINVAL;
	}

	if(imxesai->esai_rx_samplesperperiod<10) {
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
		imxesai->alsa_interface_list[i].tx_slot_allocation = *ifdefptr++;
		imxesai->alsa_interface_list[i].rx_slots = *ifdefptr++;
		imxesai->alsa_interface_list[i].rx_slot_allocation = *ifdefptr++;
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
	int i;

	/* transfer some configuration data (speed up processing, later) */
	err = snd_card_imxesai_parse_config(imxesai);
	if(err) return err;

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

		imxesai_pcm->framerate = imxesai->alsa_interface_list[i].framerate;

		if(playback_present) {
			snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_PLAYBACK, &snd_card_imxesai_ops);
			imxesai_pcm->tx_slots = imxesai->alsa_interface_list[i].tx_slots;
			imxesai_pcm->tx_slot_allocation = imxesai->alsa_interface_list[i].tx_slot_allocation;
			imxesai_pcm->txpcm.sdma_config_number = imxesai->alsa_playback_interfaces;
			imxesai->alsa_playback_interface_index[imxesai->alsa_playback_interfaces]=i;
			imxesai->alsa_playback_interfaces++;
		}
		if(capture_present) {
			snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_CAPTURE, &snd_card_imxesai_ops);
			imxesai_pcm->rx_slots = imxesai->alsa_interface_list[i].rx_slots;
			imxesai_pcm->rx_slot_allocation = imxesai->alsa_interface_list[i].rx_slot_allocation;
			imxesai_pcm->rxpcm.sdma_config_number = imxesai->alsa_capture_interfaces;
			imxesai->alsa_capture_interface_index[imxesai->alsa_capture_interfaces]=i;
			imxesai->alsa_capture_interfaces++;
		}

		imxesai_pcm->number = i;
		imxesai_pcm->pcm = pcm;
		pcm->private_data = imxesai_pcm;
		pcm->info_flags = 0;
		strcpy(pcm->name, "imxesai PCM");

		snd_pcm_lib_preallocate_pages_for_all(pcm, SNDRV_DMA_TYPE_DEV,
						      &imxesai->pdev->dev,
						      4*1024*1024, 4*1024*1024);
	}

	return 0;
}

static int snd_imxesai_probe(struct platform_device *pdev)
{
	struct snd_card *card;
	struct snd_imxesai *imxesai;
	int err;
	int dev = pdev->id;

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

	platform_set_drvdata(pdev, card);

	err = esai_init_common(imxesai);
	if (err)
		goto fail;

	err = snd_card_register(card);
	if (err)
		goto deinit;

	return 0;

deinit:
	esai_exit_common(imxesai);
fail:
	snd_card_free(card);

	return err;
}

static int snd_imxesai_remove(struct platform_device *pdev)
{
	struct snd_card *card = platform_get_drvdata(pdev);
	struct snd_imxesai *imxesai = card->private_data;

	esai_exit_common(imxesai);

	snd_card_free(card);
	platform_set_drvdata(pdev, NULL);
	return 0;
}

static const struct of_device_id snd_imxesai_ids[] = {
	{ .compatible = "fsl,imx6q-esaisdmamux", },
	{}
};

static struct platform_driver snd_imxesai_driver = {
	.probe = snd_imxesai_probe,
	.remove = (snd_imxesai_remove),
	.driver = {
		.name = "imxesai_sdmamux",
		.owner = THIS_MODULE,
		.of_match_table = snd_imxesai_ids,
	},
};

module_platform_driver(snd_imxesai_driver)

MODULE_DESCRIPTION("imxesai soundcard");
MODULE_LICENSE("GPL");
MODULE_SUPPORTED_DEVICE("{{ALSA,imxesai soundcard}}");
MODULE_DEVICE_TABLE(of, snd_imxesai_ids);
