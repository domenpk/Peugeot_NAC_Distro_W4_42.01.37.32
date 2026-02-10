/*
 * Copyright 2014 Delphi, Inc. All Rights Reserved.
 * Copyright 2014-2015 Freescale
 */

/*
 * The code contained herein is licensed under the GNU General Public
 * License. You may obtain a copy of the GNU General Public License
 * Version 2 or later at the following locations:
 *
 * http://www.opensource.org/licenses/gpl-license.html
 * http://www.gnu.org/copyleft/gpl.html
 */

#include <linux/module.h>
#include <linux/slab.h>
#include <linux/of_platform.h>
#include <sound/soc.h>

#define GENERIC_CODEC_PLAYBACK_FORMATS		(SNDRV_PCM_FMTBIT_S16_LE)
#define GENERIC_CODEC_CAPTURE_FORMATS		(SNDRV_PCM_FMTBIT_S16_LE)

static unsigned int generic_codec_checkrate(u32 val) {
	switch(val) {
	case 5512:
		return SNDRV_PCM_RATE_5512;
	case 8000:
		return SNDRV_PCM_RATE_8000;
	case 11025:
		return SNDRV_PCM_RATE_11025;
	case 16000:
		return SNDRV_PCM_RATE_16000;
	case 22050:
		return SNDRV_PCM_RATE_22050;
	case 32000:
		return SNDRV_PCM_RATE_32000;
	case 44100:
		return SNDRV_PCM_RATE_44100;
	case 48000:
		return SNDRV_PCM_RATE_48000;
	case 64000:
		return SNDRV_PCM_RATE_64000;
	case 88200:
		return SNDRV_PCM_RATE_88200;
	case 96000:
		return SNDRV_PCM_RATE_96000;
	case 176400:
		return SNDRV_PCM_RATE_176400;
	case 192000:
		return SNDRV_PCM_RATE_192000;	
	}
	return 0;
}

static int generic_codec_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	int ret;
	struct property *prop;
	const __be32 *cur;
	u32 val;
	unsigned int playback_rates = 0;
	unsigned int playback_channels_min = 1;
	unsigned int playback_channels_max = 2;
	unsigned int capture_rates = 0;
	unsigned int capture_channels_min = 1;
	unsigned int capture_channels_max = 2;
	struct snd_soc_codec_driver *driver;
	struct snd_soc_dai_driver *dai;

	of_property_for_each_u32(np, "playback-rates", prop, cur, val)
		playback_rates |= generic_codec_checkrate(val);

	of_property_read_u32(np, "playback-channels_min", &playback_channels_min);
	of_property_read_u32(np, "playback-channels_max", &playback_channels_max);

	of_property_for_each_u32(np, "capture-rates", prop, cur, val)
		capture_rates |= generic_codec_checkrate(val);

	of_property_read_u32(np, "capture-channels_min", &capture_channels_min);
	of_property_read_u32(np, "capture-channels_max", &capture_channels_max);

	dai = devm_kzalloc(&pdev->dev, sizeof(*dai), GFP_KERNEL);
	if (!dai) {
                dev_err(&pdev->dev, "Can't allocate dai memory for codec %s\n", np->name);
                return -ENOMEM;
        }

	dai->name = np->name;
	if(playback_rates) {
		dai->playback.stream_name = "codec-Playback";
		dai->playback.channels_min = playback_channels_min;
		dai->playback.channels_max = playback_channels_max;
		dai->playback.rates = playback_rates;
		dai->playback.formats = GENERIC_CODEC_PLAYBACK_FORMATS;
	}
	if(capture_rates) {
		dai->capture.stream_name = "codec-Capture";
		dai->capture.channels_min = capture_channels_min;
		dai->capture.channels_max = capture_channels_max;
		dai->capture.rates = capture_rates;
		dai->capture.formats = GENERIC_CODEC_CAPTURE_FORMATS;
	}

	driver = devm_kzalloc(&pdev->dev, sizeof(*driver), GFP_KERNEL);
	if (!driver) {
                dev_err(&pdev->dev, "Can't allocate driver memory for codec %s\n", np->name);
                return -ENOMEM;
        }

	ret = snd_soc_register_codec(&pdev->dev, driver, dai, 1);
	if (ret) {
		dev_err(&pdev->dev, "failed to register codec\n");
		return ret;
	}

	return 0;
}

static int generic_codec_remove(struct platform_device *pdev)
{
	snd_soc_unregister_codec(&pdev->dev);
	return 0;
}

static const struct of_device_id imx_generic_codec_ids[] = {
	{ .compatible = "fsl,generic-codec", },
	{ }
};
MODULE_DEVICE_TABLE(of, imx_generic_codec_ids);

static struct platform_driver generic_codec_driver = {
	.probe = generic_codec_probe,
	.remove = generic_codec_remove,
	.driver = {
		.name = "generic-ssi-codec",
		.owner = THIS_MODULE,
		.of_match_table = imx_generic_codec_ids
	}
};

module_platform_driver(generic_codec_driver);

MODULE_DESCRIPTION("generic SSI codec driver");
MODULE_AUTHOR("Delphi, Inc.");
MODULE_LICENSE("GPL");

