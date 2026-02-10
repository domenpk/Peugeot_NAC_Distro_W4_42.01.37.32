/*
 * ovipbt.c  --  OVIPBT ALSA SoC Audio driver
 *
 * Copyright 2012 Freescale Semiconductor, Inc. All Rights Reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/soc.h>

static struct snd_soc_dai_ops ovipbt_ops = {
};

static struct snd_soc_dai_driver ovipbt_dai = {
	.name = "ovipbt",
	.playback = {
		.stream_name = "Playback",
		.channels_min = 2,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_8000_48000,
		.formats = SNDRV_PCM_FMTBIT_S16_LE,
	},
	.capture = {
		.stream_name = "Capture",
		.channels_min = 2,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_8000_48000,
		.formats = SNDRV_PCM_FMTBIT_S16_LE,
	},
	.ops = &ovipbt_ops,
	.symmetric_rates = 1,
};

static int ovipbt_probe(struct snd_soc_codec *codec)
{
	return 0;
}

static int ovipbt_remove(struct snd_soc_codec *codec)
{
	return 0;
}

static struct snd_soc_codec_driver soc_codec_dev_ovipbt = {
	.probe = ovipbt_probe,
	.remove = ovipbt_remove,
};

static int ovipbt_codec_probe(struct platform_device *pdev)
{
	return snd_soc_register_codec(&pdev->dev, &soc_codec_dev_ovipbt, &ovipbt_dai, 1);
}

static int ovipbt_codec_remove(struct platform_device *pdev)
{
	snd_soc_unregister_codec(&pdev->dev);
	return 0;
}

static const struct of_device_id ovipbt_dt_ids[] = {
	{ .compatible = "fsl,ovipbt", },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, ovipbt_dt_ids);

static struct platform_driver ovipbt_codec_driver = {
	.probe		= ovipbt_codec_probe,
	.remove		= ovipbt_codec_remove,
	.driver		= {
		.name	= "ovipbt",
		.owner	= THIS_MODULE,
		.of_match_table = ovipbt_dt_ids,
	},
};

static int __init ovipbt_modinit(void)
{
	return platform_driver_register(&ovipbt_codec_driver);
}
module_init(ovipbt_modinit);

static void __exit ovipbt_exit(void)
{
	platform_driver_unregister(&ovipbt_codec_driver);
}
module_exit(ovipbt_exit);

MODULE_DESCRIPTION("ASoC OVIPBT driver");
MODULE_DESCRIPTION("ASoC OVIPBT codec driver");
MODULE_LICENSE("GPL");
