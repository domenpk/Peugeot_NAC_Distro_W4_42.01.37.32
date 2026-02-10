/*
 * Copyright (C) 2012-2014 Freescale
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <linux/delay.h>

#define MAX_CONF_STRING_LEN 256

#define OVIP_USB_HUB_ACT(flags)   (((flags) & OF_GPIO_ACTIVE_LOW) ? 0 : 1)
#define OVIP_USB_HUB_INACT(flags) (((flags) & OF_GPIO_ACTIVE_LOW) ? 1 : 0)

static int ovip_usb_hub_reset_gpio = -EINVAL;
static enum of_gpio_flags ovip_usb_hub_reset_flag;
static int ovip_usb_hub_user_chen_gpio = -EINVAL;
static enum of_gpio_flags ovip_usb_hub_user_chen_flag;
static int ovip_usb_hub_otg_chen_gpio = -EINVAL;
static enum of_gpio_flags ovip_usb_hub_otg_chen_flag;
static int ovip_usb_hub_user_notify_gpio = -EINVAL;
static enum of_gpio_flags ovip_usb_hub_user_notify_flag;

/* The function requests the Hub reset, User CHEN and OTG CHEN pins */
static void ovip_usb_hub_request_pins(struct device *dev)
{
	int gpio;
	enum of_gpio_flags flags;
	struct device_node *np = dev->of_node;

	gpio = of_get_named_gpio_flags(np, "hub-reset-gpios", 0, &flags);
	if (gpio_is_valid(gpio)) {
		if (gpio_request(gpio, "OVIP USB Hub reset") == 0) {
			ovip_usb_hub_reset_gpio = gpio;
			ovip_usb_hub_reset_flag = flags;
		} else {
			dev_err(dev, "failed to request USB Hub reset pin!\n");
		}
	} else {
		dev_info(dev, "USB Hub reset pin not configured!\n");
	}

	gpio = of_get_named_gpio_flags(np, "user-chen-gpios", 0, &flags);
	if (gpio_is_valid(gpio)) {
		if (gpio_request(gpio, "USB User CHEN")) {
			dev_err(dev, "failed to request User CHEN pin!\n");
		} else {
			ovip_usb_hub_user_chen_gpio = gpio;
			ovip_usb_hub_user_chen_flag = flags;
		}
	} else {
		dev_info(dev, "USB User CHEN pin not configured!\n");
	}

	gpio = of_get_named_gpio_flags(np, "otg-chen-gpios", 0, &flags);
	if (gpio_is_valid(gpio)) {
		if (gpio_request(gpio, "USB OTG CHEN")) {
			dev_err(dev, "failed to request OTG CHEN pin!\n");
		} else {
			ovip_usb_hub_otg_chen_gpio = gpio;
			ovip_usb_hub_otg_chen_flag = flags;
		}
	} else {
		dev_info(dev, "USB OTG CHEN pin not configured!\n");
	}

	gpio = of_get_named_gpio_flags(np, "user-notify-gpios", 0, &flags);
	if (gpio_is_valid(gpio)) {
		if (gpio_request(gpio, "USB Hub user notify")) {
			dev_err(dev, "failed to request user notify pin!\n");
		} else {
			ovip_usb_hub_user_notify_gpio = gpio;
			ovip_usb_hub_user_notify_flag = flags;
		}
	} else {
		dev_info(dev, "USB Hub user notify pin not configured!\n");
	}
}

static void ovip_usb_hub_reset(unsigned int time)
{
	if (gpio_is_valid(ovip_usb_hub_reset_gpio)) {
		gpio_set_value(ovip_usb_hub_reset_gpio,
			       OVIP_USB_HUB_ACT(ovip_usb_hub_reset_flag));
		msleep(time);
		gpio_set_value(ovip_usb_hub_reset_gpio,
			       OVIP_USB_HUB_INACT(ovip_usb_hub_reset_flag));
		pr_info("USB Hub was reset!\n");
	}
}

static void ovip_usb_hub_set_chen_pins(void)
{
	if (gpio_is_valid(ovip_usb_hub_user_chen_gpio))
		gpio_set_value(ovip_usb_hub_user_chen_gpio,
			       OVIP_USB_HUB_ACT(ovip_usb_hub_user_chen_flag));
	if (gpio_is_valid(ovip_usb_hub_otg_chen_gpio))
		gpio_set_value(ovip_usb_hub_otg_chen_gpio,
			       OVIP_USB_HUB_ACT(ovip_usb_hub_otg_chen_flag));
}

static void ovip_usb_hub_set_user_notify_pin(void)
{
	if (gpio_is_valid(ovip_usb_hub_user_notify_gpio))
		gpio_set_value(ovip_usb_hub_user_notify_gpio,
			       OVIP_USB_HUB_ACT(ovip_usb_hub_user_notify_flag));
}

static void ovip_usb_hub_release_pins(void)
{
	if (gpio_is_valid(ovip_usb_hub_user_chen_gpio))
		gpio_free(ovip_usb_hub_user_chen_gpio);
	if (gpio_is_valid(ovip_usb_hub_otg_chen_gpio))
		gpio_free(ovip_usb_hub_otg_chen_gpio);
	if (gpio_is_valid(ovip_usb_hub_reset_gpio))
		gpio_free(ovip_usb_hub_reset_gpio);
	if (gpio_is_valid(ovip_usb_hub_user_notify_gpio))
		gpio_free(ovip_usb_hub_user_notify_gpio);
}


static int ovip_usb_hub_probe(struct i2c_client *client,
                              const struct i2c_device_id *id)
{
	struct device_node *np = client->dev.of_node;
	struct device_node *tnp, *iter;
	unsigned int rst_pulse_len = 0;
	unsigned int hub_rdy_time = 0;
	int ret = 0, i;
	u16 i2c_addr_parent = 0xFFFF;
	u32 addr;
	u8 message[MAX_CONF_STRING_LEN];
	struct i2c_msg xfer = {
		.flags = 0,
	};

	if (!np) {
		ret = -1;
		goto fail;
	}

	ovip_usb_hub_request_pins(&client->dev);

	ret = of_property_read_u32(np, "reset-pulse-length", &rst_pulse_len);
	if (ret == 0) {
		ovip_usb_hub_reset(rst_pulse_len);

		ret = of_property_read_u32(np, "hub-ready-time", &hub_rdy_time);
		if (ret == 0)
			msleep(hub_rdy_time);
		else
			dev_warn(&client->dev,
				 "USB hub ready time not configured!\n");
	} else {
		dev_info(&client->dev, "USB Hub reset time not configured!\n");
	}

	/* Send I2C config string */
	ret = of_property_read_u32(np, "reg", &addr);
	if (ret == 0)
		i2c_addr_parent = (u16)addr;

	tnp = of_node_get(np);

	if (!tnp) {
		ret = -1;
		goto fail;
	}

	for_each_child_of_node(tnp, iter) {

		xfer.addr = i2c_addr_parent;

		ret = of_property_read_u32(iter, "slave-address", &addr);
		if (ret && (i2c_addr_parent == 0xFFFF)) {
			dev_err(&client->dev, "no slave-address in %s\n",
			        iter->full_name);
			ret = -1;
			goto malformed_dtb;
		} else if (ret == 0)
			xfer.addr = (u16)addr;

		xfer.len = of_property_count_u8_elems(iter, "i2c-data");
		if ((xfer.len<=0)||(xfer.len>MAX_CONF_STRING_LEN)) {
			dev_err(&client->dev,
			        "malformed i2c-data property in %s\n",
			        iter->full_name);
			ret = -1;
			goto malformed_dtb;
		}

		ret = of_property_read_u8_array(iter, "i2c-data",
		                                message,
		                                (size_t)xfer.len);
		if (ret) {
			dev_err(&client->dev,
			        "malformed i2c-data property in %s\n",
			         iter->full_name);
			ret = -1;
			goto malformed_dtb;
		}

		xfer.buf = message;

		dev_info(&client->dev, "%s (addr=%02x len=%d):\n",
		         iter->full_name, xfer.addr, xfer.len);
		for (i = 0; i < xfer.len; i++)
			dev_info(&client->dev, "  data: 0x%02X\n", xfer.buf[i]);

		ret = i2c_transfer(client->adapter, &xfer, 1);
		if (ret != 1) {
			dev_err(&client->dev,
			        "error sending i2c message in %s\n",
			         iter->full_name);
			ret = -1;
			goto malformed_dtb;
		} else
			ret = 0;
	}

	ovip_usb_hub_set_chen_pins();
	ovip_usb_hub_set_user_notify_pin();
	ovip_usb_hub_release_pins();

malformed_dtb:

	of_node_put(tnp);

fail:
	return ret;
}

static int ovip_usb_hub_remove(struct i2c_client *client)
{
	return 0;
}

static const struct i2c_device_id ovip_usb_hub_id[] = {
	{ "ovipusbhub", 0 },
	{ }
};

static const struct of_device_id ovipusbhub_dt_ids[] = {
	{ .compatible = "fsl,ovipusbhub", },
	{ /* sentinel */ }
};

MODULE_DEVICE_TABLE(of, ovipusbhub_dt_ids);

static struct i2c_driver ovip_usb_hub_driver = {
	.probe          = ovip_usb_hub_probe,
	.remove         = ovip_usb_hub_remove,
	.id_table       = ovip_usb_hub_id,
	.driver = {
		.name   = "ovipusbhub",
		.owner  = THIS_MODULE,
		.of_match_table = ovipusbhub_dt_ids,
	},
};

module_i2c_driver(ovip_usb_hub_driver);

MODULE_DESCRIPTION("OVIPUSB USB hub initialisation");
MODULE_AUTHOR("Freescale");
MODULE_LICENSE("GPL");
