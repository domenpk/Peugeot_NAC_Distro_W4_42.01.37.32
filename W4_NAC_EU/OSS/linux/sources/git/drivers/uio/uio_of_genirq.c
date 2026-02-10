/*
 * OF wrapper to make use of the uio_pdrv_genirq-driver.
 *
 * Copyright (C) 2009 Wolfram Sang, Pengutronix
 * Copyright (C) 2013 Pavel Machek, Denx
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published by
 * the Free Software Foundation.
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/uio_driver.h>
#include <linux/of_device.h>
#include <linux/of_platform.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/of.h>
#include "uio_pdrv_genirq.h"

#define OF_DRIVER_VERSION "1"

static int uio_of_genirq_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *pnode = dev->of_node;
	struct uio_info *uioinfo;
	struct resource resources[MAX_UIO_MAPS];
	int i, ret;

	uioinfo = kzalloc(sizeof(*uioinfo), GFP_KERNEL);
	if (!uioinfo)
		return -ENOMEM;

	uioinfo->name = pnode->name;
	uioinfo->version = OF_DRIVER_VERSION;
	uioinfo->irq = irq_of_parse_and_map(pnode, 0);
	if (!uioinfo->irq)
		uioinfo->irq = UIO_IRQ_NONE;

	for (i = 0; i < MAX_UIO_MAPS; ++i)
		if (of_address_to_resource(pnode, i, &resources[i]))
			break;
		else
			dev_dbg(&pdev->dev, "map[%d]: name=\"%s\" @ %p...%p\n", i,
			        resources[i].name, resources[i].start, resources[i].end);

	ret = __uio_pdrv_genirq_probe(dev, uioinfo, resources, i);
	if (ret)
		goto err_cleanup;

	return 0;

err_cleanup:
	if (uioinfo->irq != UIO_IRQ_NONE)
		irq_dispose_mapping(uioinfo->irq);

	kfree(uioinfo);
	return ret;
}

static int uio_of_genirq_remove(struct platform_device *pdev)
{
	struct uio_pdrv_genirq_platdata *priv = dev_get_drvdata(&pdev->dev);

	uio_unregister_device(priv->uioinfo);

	if (priv->uioinfo->irq != UIO_IRQ_NONE)
		irq_dispose_mapping(priv->uioinfo->irq);

	kfree(priv->uioinfo);
	kfree(priv);
	return 0;
}

/* Match table for of_platform binding */
static const struct of_device_id uio_of_genirq_match[] = {
	{ .compatible = "generic-uio", },
	{},
};
MODULE_DEVICE_TABLE(of, uio_of_genirq_match);

static struct platform_driver uio_of_genirq_driver = {
	.driver = {
		.owner = THIS_MODULE,
		.name = "uio-of-genirq",
		.of_match_table = uio_of_genirq_match,
	},
	.probe = uio_of_genirq_probe,
	.remove = uio_of_genirq_remove,
};

module_platform_driver(uio_of_genirq_driver);

MODULE_AUTHOR("Wolfram Sang");
MODULE_DESCRIPTION("Userspace I/O OF driver with generic IRQ handling");
MODULE_LICENSE("GPL v2");
