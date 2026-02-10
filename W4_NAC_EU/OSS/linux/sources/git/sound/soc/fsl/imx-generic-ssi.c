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
#include <sound/soc.h>
#include <sound/pcm_params.h>
#include "imx-audmux.h"
#include <linux/clk.h>
#include <linux/of_platform.h>
#include "fsl_ssi.h"
#include "fsl_asrc.h"

MODULE_LICENSE("GPL");

struct imx_generic_ssi_private {
	struct clk* clk;
	int hw_rate;
	int hw_width;
};

static int imx_generic_audio_hw_params(struct snd_pcm_substream *substream,
				   struct snd_pcm_hw_params *params)
{
	struct snd_soc_pcm_runtime *rtd = substream->private_data;
	struct snd_soc_dai *cpu_dai = rtd->cpu_dai;
	struct snd_soc_card *card = cpu_dai->card;
	struct imx_generic_ssi_private *card_private = snd_soc_card_get_drvdata(card);
	struct clk* clk = card_private->clk;
	u32 dai_format = SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_NB_NF | SND_SOC_DAIFMT_CBS_CFS;
	unsigned int channels = params_channels(params);
	unsigned int rate = params_rate(params);
	unsigned int ssi_rate;
	int denominator;
	int pm;
	int ret;

	/* set i.MX active slot mask */
	snd_soc_dai_set_tdm_slot(cpu_dai, 0xfffffffc, 0xfffffffc, 2, 0);

	/* set cpu DAI configuration */
	ret = snd_soc_dai_set_fmt(cpu_dai, dai_format);
	if (ret < 0)
		return ret;

	ssi_rate = clk_get_rate(clk);
	denominator = rate*channels*32*2;
	pm = (ssi_rate+(denominator>>1))/denominator; /* rounded integer division */

	// printk("fs=%i ssi_rate=%i pm=%i\n",rate,ssi_rate,pm);

	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
		snd_soc_dai_set_clkdiv(cpu_dai, FSL_SSI_TX_DIV_2, 0);
		snd_soc_dai_set_clkdiv(cpu_dai, FSL_SSI_TX_DIV_PSR, 0);
		snd_soc_dai_set_clkdiv(cpu_dai, FSL_SSI_TX_DIV_PM, pm);
	}
	else {
		snd_soc_dai_set_clkdiv(cpu_dai, FSL_SSI_RX_DIV_2, 0);
		snd_soc_dai_set_clkdiv(cpu_dai, FSL_SSI_RX_DIV_PSR, 0);
		snd_soc_dai_set_clkdiv(cpu_dai, FSL_SSI_RX_DIV_PM, pm);
	}

	return 0;
}

/*
 * imx_generic audio DAI opserations.
 */
static struct snd_soc_ops imx_generic_ops = {
	.hw_params = imx_generic_audio_hw_params,
};

static const struct snd_soc_dapm_route audio_map[] = {
	{"ssi-Playback",  NULL, "asrc-Playback"},
	{"codec-Playback",  NULL, "ssi-Playback"},
	{"ssi-Capture",  NULL, "codec-Capture"},
	{"asrc-Capture",  NULL, "ssi-Capture"},
};

static int be_hw_params_fixup(struct snd_soc_pcm_runtime *rtd,
				struct snd_pcm_hw_params *params) {

	struct snd_soc_dai *cpu_dai = rtd->cpu_dai;
	struct snd_soc_card *card = cpu_dai->card;
	struct imx_generic_ssi_private *card_private = snd_soc_card_get_drvdata(card);
	hw_param_interval(params, SNDRV_PCM_HW_PARAM_RATE)->min = card_private->hw_rate;
	hw_param_interval(params, SNDRV_PCM_HW_PARAM_RATE)->max = card_private->hw_rate;
	snd_mask_none(hw_param_mask(params, SNDRV_PCM_HW_PARAM_FORMAT));
	if (card_private->hw_width == 16)
		snd_mask_set(hw_param_mask(params, SNDRV_PCM_HW_PARAM_FORMAT),
							SNDRV_PCM_FORMAT_S16_LE);
	else
		snd_mask_set(hw_param_mask(params, SNDRV_PCM_HW_PARAM_FORMAT),
							SNDRV_PCM_FORMAT_S24_LE);
	return 0;
}

static int imx_generic_ssi_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	struct device_node *ssi_np, *codec_np;
	struct device_node *asrc_np;
	struct platform_device *ssi_pdev;
	struct platform_device *asrc_pdev = NULL;
	int ret = 0;
	struct clk* clk;
	struct snd_soc_card *card = 0;
	struct snd_soc_dai_link *dai_link = 0;
	struct imx_generic_ssi_private *card_private = 0;
	int num_links;

#if IS_MODULE(CONFIG_SND_SOC_FSL_SSI)
	ret = request_module("snd-soc-fsl-ssi");
	if (ret) {
		dev_err(&pdev->dev,
			"failed to load module \"snd-soc-fsl-ssi\": %d\n", ret);
		return ret;
	}
#endif

	card = devm_kzalloc(&pdev->dev, sizeof(struct snd_soc_card), GFP_KERNEL);
	if (!card) {
		dev_err(&pdev->dev, "Can't allocate memory for card\n");
		ret = -ENOMEM;
		goto mem_fail;
	}

	card_private = devm_kzalloc(&pdev->dev, sizeof(struct imx_generic_ssi_private), GFP_KERNEL);
	if (!card_private) {
		dev_err(&pdev->dev, "Can't allocate memory for card_private\n");
		ret = -ENOMEM;
		goto mem_fail;
	}

	dai_link = devm_kzalloc(&pdev->dev, sizeof(struct snd_soc_dai_link) * 3, GFP_KERNEL);
	if (!dai_link) {
		dev_err(&pdev->dev, "Can't allocate memory for dai_link\n");
		ret = -ENOMEM;
		goto mem_fail;
	}

	ssi_np = of_parse_phandle(pdev->dev.of_node, "ssi-controller", 0);
	codec_np = of_parse_phandle(pdev->dev.of_node, "audio-codec", 0);
	if (!ssi_np || !codec_np) {
		dev_err(&pdev->dev, "phandle missing or invalid\n");
		ret = -EINVAL;
		goto of_fail;
	}

	ssi_pdev = of_find_device_by_node(ssi_np);
	if (!ssi_pdev) {
		dev_err(&pdev->dev, "failed to find SSI platform device\n");
		ret = -EINVAL;
		goto of_fail;
	}
	
	asrc_np = of_parse_phandle(pdev->dev.of_node, "asrc-controller", 0);
	if (asrc_np) {
		asrc_pdev = of_find_device_by_node(asrc_np);
		if (asrc_pdev) {
			struct fsl_asrc_p2p *asrc_p2p;
			u32 ssi;

			if (of_property_read_u32(asrc_np, "fsl,ssi", &ssi)) {
				pr_err("Missing ssi property in the DT\n");
				ret = -EINVAL;
				goto of_fail;
			}

			asrc_p2p = platform_get_drvdata(asrc_pdev);
			if (!asrc_p2p) {
				ret = -EPROBE_DEFER;
				goto mem_fail;
			}

			asrc_p2p->per_dev = SSI1 + ssi;
			card_private->hw_rate = asrc_p2p->output_rate;
			card_private->hw_width = asrc_p2p->output_width;
		}
	}

	clk = devm_clk_get(&ssi_pdev->dev, "baud");
	if (IS_ERR(clk)) {
		int ret = PTR_ERR(clk);
		dev_err(&pdev->dev, "could not get boud clock: %d\n", ret);
		goto of_fail;
	}
	card_private->clk = clk;
	snd_soc_card_set_drvdata(card, card_private);

	dai_link[0].name = np->name;
	dai_link[0].stream_name = np->name;
	dai_link[0].cpu_dai_name = dev_name(&ssi_pdev->dev);
	dai_link[0].platform_of_node = ssi_np;
	dai_link[0].codec_dai_name = codec_np->name;
	dai_link[0].codec_of_node = codec_np;
	dai_link[0].ops = &imx_generic_ops;
	num_links = 1;

	if(asrc_pdev) {
		dai_link[1].name = "HiFi-ASRC-FE";
		dai_link[1].stream_name = "HiFi-ASRC-FE";
		dai_link[1].cpu_dai_name = dev_name(&asrc_pdev->dev);
		dai_link[1].platform_name = "imx-pcm-asrc";
		dai_link[1].codec_name = "snd-soc-dummy";
		dai_link[1].codec_dai_name = "snd-soc-dummy-dai";
		dai_link[1].dynamic = 1;

		dai_link[2].name = "HiFi-ASRC-BE";
		dai_link[2].stream_name = "HiFi-ASRC-BE";
		dai_link[2].cpu_dai_name = dev_name(&ssi_pdev->dev);
		dai_link[2].platform_name = "snd-soc-dummy",
		dai_link[2].codec_dai_name = codec_np->name;
		dai_link[2].codec_of_node = codec_np;
		dai_link[2].ops = &imx_generic_ops;
		dai_link[2].be_hw_params_fixup = be_hw_params_fixup;
		dai_link[2].no_pcm = 1;

		num_links = 3;
	}

	card->dev = &pdev->dev;
	card->name = np->name;
	card->num_links = num_links;
	card->dai_link = dai_link;
	if(asrc_pdev) {
		card->dapm_routes = audio_map;
		card->num_dapm_routes = ARRAY_SIZE(audio_map);
	}
	platform_set_drvdata(pdev, card);

	ret = snd_soc_register_card(card);
	if (ret) {
		dev_err(&pdev->dev, "snd_soc_register_card failed (%d)\n",
			ret);
	} else {
		return 0;
	}

mem_fail:
	if(card)
		devm_kfree(&pdev->dev, card);
	if(card_private)
		devm_kfree(&pdev->dev, card_private);
	if(dai_link)
		devm_kfree(&pdev->dev, dai_link);

of_fail:
	if (ssi_np)
		of_node_put(ssi_np);
	if (codec_np)
		of_node_put(codec_np);

	return ret;
}

static int imx_generic_ssi_remove(struct platform_device *pdev)
{
	struct snd_soc_card *card = platform_get_drvdata(pdev);
	struct imx_generic_ssi_private *card_private = snd_soc_card_get_drvdata(card);
	struct device_node *ssi_np = (struct device_node *)card->dai_link->platform_of_node;
	struct device_node *codec_np = (struct device_node *)card->dai_link->codec_of_node;
	snd_soc_unregister_card(card);
	of_node_put(ssi_np);
	of_node_put(codec_np);
	devm_clk_put(&pdev->dev, card_private->clk);
	devm_kfree(&pdev->dev, card_private);
	devm_kfree(&pdev->dev, card->dai_link);
	devm_kfree(&pdev->dev, card);
	return 0;
}

static const struct of_device_id imx_generic_ssi_audio_ids[] = {
	{ .compatible = "fsl,generic-ssi-audio", },
	{ }
};
MODULE_DEVICE_TABLE(of, imx_generic_ssi_audio_ids);

static struct platform_driver imx_generic_ssi_audio_driver = {
	.probe = imx_generic_ssi_probe,
	.remove = imx_generic_ssi_remove,
	.driver = {
		.name = "imx-generic-ssi",
		.owner = THIS_MODULE,
		.of_match_table = imx_generic_ssi_audio_ids
	}
};

module_platform_driver(imx_generic_ssi_audio_driver);

MODULE_AUTHOR("Delphi, Inc.");
MODULE_DESCRIPTION("generic SSI platform driver");
MODULE_LICENSE("GPL");

