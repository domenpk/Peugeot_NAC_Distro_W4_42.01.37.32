/*
 * Arcom ZEUS SDIO and SDIO-SPI/CSPI controller devices.
 *
 * Copyright (c) 2007-2015 The Linux Foundation. All rights reserved.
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

#include <linux/init.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/spi/spi.h>

#include <asm/arch/hardware.h>
#include <asm/arch/pxa-regs.h>
#include <asm/arch/pxa2xx_spi.h>
#include <asm/arch/zeus.h>

#include <linux/kernel-compat.h>

#include <sdioemb/slot_api.h>
#include "slot_pxa27x.h"
#include "slot_spi.h"

static struct sdio_spi_plat_data zeus_sdio_spi_plat_data;

static int zeus_sdio_card_present(struct device *dev)
{
	return !(GPLR(ZEUS_MMC_CD_GPIO) & GPIO_bit(ZEUS_MMC_CD_GPIO));
}

static int zeus_sdio_card_power(struct device *dev, enum sdioemb_power power)
{
	/* Power is always enabled on the ZEUS. */
	return 0;
}

static void zeus_irq_work(struct work_struct *work)
{
	struct sdio_spi_plat_data *zeus_spdata =
		container_of(work, struct sdio_spi_plat_data, irq_work);
	struct sdioemb_slot       *slot = zeus_spdata->slot;

	sdioemb_interrupt(slot);
}

static int zeus_sdio_spi_enable_int(struct sdioemb_slot *slot)
{
	/* Check if interrupt line is LOW and in case schedule a work queue */
	if (!GPLR(98)) {
		zeus_sdio_spi_plat_data.slot = slot;
		schedule_work(&zeus_sdio_spi_plat_data.irq_work);
	}
	return 0;
}

static struct pxa27x_sdio_plat_data zeus_sdio_plat_data = {
	.card_present = zeus_sdio_card_present,
	.card_power   = zeus_sdio_card_power,
};

static struct sdio_spi_plat_data    zeus_sdio_spi_plat_data = {
	.enable_int = zeus_sdio_spi_enable_int,
};

/*
 * For SDIO-SPI/CSPI use the PXA270's SSP1 SPI controller. The signals
 * for this are available on the camera interface connector (J9).
 *
 * SDIO-SPI  PXA270   PXA270
 * signal    Signal   GPIO    J9 pin
 * ---------------------------------------
 * SCLK      SSPSCLK  23      3 (CIF_MCLK)
 * CS        SSPSFRM  24      6 (CIF_FV)
 * DI        SSPTxD   25      5 (CIF_LV)
 * DO        SSPRxD   26      4 (CIF_PCLK)
 * IRQ       GPIO98   98      7 (CIF_DD0)
 */
#define ZEUS_SDIO_SPI_INT_GPIO 98

/* SSP1 SPI master. */
static struct resource          pxa2xx_spi_ssp1_resources[] = {
	[0] = {
		.start = __PREG(SSCR0_P(1)),
		.end   = __PREG(SSCR0_P(1)) + 0x2c,
		.flags = IORESOURCE_MEM,
	},
	[1] = {
		.start = IRQ_SSP,
		.end   = IRQ_SSP,
		.flags = IORESOURCE_IRQ,
	},
};

static struct pxa2xx_spi_master pxa2xx_spi_ssp1_master_info = {
	.ssp_type       = PXA27x_SSP1,
	.clock_enable   = CKEN3_SSP,
	.num_chipselect = 1,
	.enable_dma     = 1,
};

/* SDIO-SPI/CSPI capable SPI device. */
static struct pxa2xx_spi_chip   sdio_spi_chip_info = {
	.tx_threshold      = 8,
	.rx_threshold      = 8,
	.dma_burst_size    = 8,
	.timeout_microsecs = 64,
};

static struct spi_board_info    zeus_spi_board_info = {
	.modalias        = "slot_spi",
	.max_speed_hz    = 20000000,
	.bus_num         = 1,
	.chip_select     = 0,
	.platform_data   = &zeus_sdio_spi_plat_data,
	.controller_data = &sdio_spi_chip_info,
	.irq             = IRQ_GPIO(ZEUS_SDIO_SPI_INT_GPIO),
};

static struct platform_device   zeus_sdio_devices[] = {
	{
		.name          = "pxa27x-sdio",
		.id            = 0,
		.num_resources = 0,
		.dev           = {
			.platform_data = &zeus_sdio_plat_data,
		},
	},
	{
		.name          = "pxa2xx-spi",
#define SSP1_ID 1
		.id            = SSP1_ID,
		.resource      = pxa2xx_spi_ssp1_resources,
		.num_resources = ARRAY_SIZE(pxa2xx_spi_ssp1_resources),
		.dev = {
			.platform_data = &pxa2xx_spi_ssp1_master_info,
		},
	},
};

static int __init slot_zeus_init(void)
{
	int               i;
	struct spi_master *master = NULL;

	INIT_WORK(&zeus_sdio_spi_plat_data.irq_work, zeus_irq_work);

	/* SPI pins */
	pxa_gpio_mode(GPIO23_SCLK_MD);
	pxa_gpio_mode(GPIO24_SFRM_MD);
	pxa_gpio_mode(GPIO25_STXD_MD);
	pxa_gpio_mode(GPIO26_SRXD_MD);
	pxa_gpio_mode(ZEUS_SDIO_SPI_INT_GPIO | GPIO_IN);
	set_irq_type(IRQ_GPIO(ZEUS_SDIO_SPI_INT_GPIO), IRQT_FALLING);

	for (i = 0; i < ARRAY_SIZE(zeus_sdio_devices); i++)
		platform_device_register(&zeus_sdio_devices[i]);

	master = spi_busnum_to_master(SSP1_ID);
	if (!master) {
		pr_warn("slot_zeus: no SPI master\n");
		goto out;
	}
	spi_new_device(spi_busnum_to_master(SSP1_ID), &zeus_spi_board_info);

out:
	if (master)
		spi_master_put(master);
	return 0;
}

module_init(slot_zeus_init);

MODULE_DESCRIPTION("Arcom ZEUS SDIO and SDIO-SPI/CSPI slot devices.");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");