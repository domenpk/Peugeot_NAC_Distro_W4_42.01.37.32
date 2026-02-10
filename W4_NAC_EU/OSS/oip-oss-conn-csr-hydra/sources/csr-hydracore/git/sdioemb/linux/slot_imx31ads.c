/*
 * Freescale i.MX27 ADS SDHC driver.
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
#include <linux/device.h>
#include <linux/platform_device.h>
#include "../drivers/mxc/mc13783_legacy/module/mc13783_power.h"

#include "slot_imx31.h"

extern unsigned int sdhc_get_card_det_status(struct device *dev);

#define SD_3_0V 7

static int imx31ads_sdio_card_present(struct platform_device *pdev)
{
	return pdev->id == 0 ? 1 : 0;
}

static int imx31ads_sdio_card_power(struct platform_device *pdev, enum sdioemb_power power)
{
	switch (power) {
	case SDIOEMB_POWER_OFF:
		if (pdev->id == 0) {
			mc13783_power_conf_regu(REGU_VMMC1, false, true);
			mc13783_power_regu_en(REGU_VMMC1, false);
		} else {
			mc13783_power_conf_regu(REGU_VMMC2, false, true);
			mc13783_power_regu_en(REGU_VMMC2, false);
		}
		dev_dbg(&pdev->dev, "power off\n");
		break;
	case SDIOEMB_POWER_3V3:
		if (pdev->id == 0) {
			mc13783_power_set_regu(REGU_VMMC1,
					       SD_3_0V);
			mc13783_power_conf_regu(REGU_VMMC1, false, false);
			mc13783_power_regu_en(REGU_VMMC1, true);
		} else {
			mc13783_power_set_regu(REGU_VMMC2,
					       SD_3_0V);
			mc13783_power_conf_regu(REGU_VMMC2, false, false);
			mc13783_power_regu_en(REGU_VMMC2, true);
		}
		dev_dbg(&pdev->dev, "power on\n");
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

static void imx31ads_sdio_release(struct device *dev)
{
	/* No resources have been allocated. */
}

static struct resource           sdhc1_resources[] = {
	{
		.start = MMC_SDHC1_BASE_ADDR,
		.end   = MMC_SDHC1_BASE_ADDR + SZ_16K - 1,
		.flags = IORESOURCE_MEM,
	},
	{
		.start = INT_MMC_SDHC1,
		.end   = INT_MMC_SDHC1,
		.flags = IORESOURCE_IRQ,
	},
};

static struct imx_sdio_plat_data sdhc1_plat_data = {
	.max_bus_width = 4,
	.card_present  = imx31ads_sdio_card_present,
	.card_power    = imx31ads_sdio_card_power,
};

static struct resource           sdhc2_resources[] = {
	{
		.start = MMC_SDHC2_BASE_ADDR,
		.end   = MMC_SDHC2_BASE_ADDR + SZ_16K - 1,
		.flags = IORESOURCE_MEM,
	},
	{
		.start = INT_MMC_SDHC2,
		.end   = INT_MMC_SDHC2,
		.flags = IORESOURCE_IRQ,
	},
};

static struct imx_sdio_plat_data sdhc2_plat_data = {
	.max_bus_width = 4,
	.card_present  = imx31ads_sdio_card_present,
	.card_power    = imx31ads_sdio_card_power,
};

static struct platform_device    imx31ads_sdio_devices[] = {
	{
		.name          = "imx31-sdio",
		.id            = 0,
		.num_resources = ARRAY_SIZE(sdhc1_resources),
		.resource      = sdhc1_resources,
		.dev           = {
			.platform_data = &sdhc1_plat_data,
			.release       = imx31ads_sdio_release,
		},
	},
	{
		.name          = "imx31-sdio",
		.id            = 1,
		.num_resources = ARRAY_SIZE(sdhc2_resources),
		.resource      = sdhc2_resources,
		.dev           = {
			.platform_data = &sdhc2_plat_data,
			.release       = imx31ads_sdio_release,
		},
	},
};

static int __init slot_imx31ads_init(void)
{
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(imx31ads_sdio_devices); i++) {
		ret = platform_device_register(&imx31ads_sdio_devices[i]);
		if (ret) {
			while (--i >= 0)
				platform_device_unregister(&imx31ads_sdio_devices[i]);
			break;
		}
	}
	return ret;
}

static void __exit slot_imx31ads_exit(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(imx31ads_sdio_devices); i++)
		platform_device_unregister(&imx31ads_sdio_devices[i]);
}

module_init(slot_imx31ads_init);
module_exit(slot_imx31ads_exit);

MODULE_DESCRIPTION("Freescale i.MX31 ADS SDIO slot driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");