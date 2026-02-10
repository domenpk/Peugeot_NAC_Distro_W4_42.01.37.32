/*
 *	Copyright (C) 2002 Motorola GSG-China
 *
 *	This program is free software; you can redistribute it and/or
 *	modify it under the terms of the GNU General Public License
 *	as published by the Free Software Foundation; either version 2
 *	of the License, or (at your option) any later version.
 *
 *	This program is distributed in the hope that it will be useful,
 *	but WITHOUT ANY WARRANTY; without even the implied warranty of
 *	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *	GNU General Public License for more details.
 *
 *	You should have received a copy of the GNU General Public License
 *	along with this program; if not, write to the Free Software
 *	Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307,
 *	USA.
 *
 * Author:
 *	Darius Augulis, Teltonika Inc.
 *
 * Desc.:
 *	Implementation of I2C Adapter/Algorithm Driver
 *	for I2C Bus integrated in Freescale i.MX/MXC processors
 *
 *	Derived from Motorola GSG China I2C example driver
 *
 *	Copyright (C) 2005 Torsten Koschorrek <koschorrek at synertronixx.de
 *	Copyright (C) 2005 Matthias Blaschke <blaschke at synertronixx.de
 *	Copyright (C) 2007 RightHand Technologies, Inc.
 *	Copyright (C) 2008 Darius Augulis <darius.augulis at teltonika.lt>
 *
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/io.h>
#include <linux/sched.h>
#include <linux/platform_device.h>
#include <linux/clk.h>
#include <linux/slab.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_i2c.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_data/i2c-imx.h>
#include <linux/gpio.h>
#include <linux/time.h>

/*
 * #define BURN_ALL_PERFORMANCE_PLEASE is not set
 */

/* This will be the driver name the kernel reports */
#define DRIVER_NAME "imx-i2c"

/* Default value */
#define IMX_I2C_BIT_RATE	100000	/* 100kHz */
#define IMX_I2C_TIMEOUT_MS      (HZ * 7)

/* maximum number of scheduling while waiting for i2c cell becomes free */
#define IMX_MAX_SCHEDULE_TIMES	300

/* IMX I2C registers */
#define IMX_I2C_IADR	0x00	/* i2c slave address */
#define IMX_I2C_IFDR	0x04	/* i2c frequency divider */
#define IMX_I2C_I2CR	0x08	/* i2c control */
#define IMX_I2C_I2SR	0x0C	/* i2c status */
#define IMX_I2C_I2DR	0x10	/* i2c transfer data */

/* Bits of IMX I2C registers */
#define I2SR_RXAK	0x01
#define I2SR_IIF	0x02
#define I2SR_SRW	0x04
#define I2SR_IAL	0x10
#define I2SR_IBB	0x20
#define I2SR_IAAS	0x40
#define I2SR_ICF	0x80
#define I2CR_TXAK	0x08
#define I2CR_RSTA	0x04
#define I2CR_MTX	0x10
#define I2CR_MSTA	0x20
#define I2CR_IIEN	0x40
#define I2CR_IEN	0x80

/* Shortcuts  */
#define I2SR_VAL readb(i2c_imx->base + IMX_I2C_I2SR)
#define I2SR_SET(val) writeb(val, i2c_imx->base + IMX_I2C_I2SR)
#define I2CR_VAL readb(i2c_imx->base + IMX_I2C_I2CR)
#define I2CR_SET(val) writeb(val, i2c_imx->base + IMX_I2C_I2CR)
#define I2DR_VAL readb(i2c_imx->base + IMX_I2C_I2DR)
#define I2DR_SET(val) writeb(val, i2c_imx->base + IMX_I2C_I2DR)

#ifdef CONFIG_ARCH_MXC

#ifndef TRUE
#define TRUE		1
#endif

#ifndef FALSE
#define FALSE		0
#endif

#define I2C_DELAY_TIME		5
#define I2C_PIN_INPUT		FALSE
#define I2C_PIN_OUTPUT		TRUE

#define I2C_PIN_LOW			FALSE
#define I2C_PIN_HIGH		TRUE

#define I2C_PINFUNC_I2C		FALSE
#define I2C_PINFUNC_GPIO	TRUE

/* defines for i2c core base address */

#define I2C1_BASE	0x021a0000
#define I2C2_BASE	0x021a4000
#define I2C3_BASE	0x021a8000
#define I2C4_BASE	0x021f8000

#define PORT_PIN_TO_GPIO(x, y) (((x-1)*32)+y)

/* defines for IOMUX */
#define GPI_GPIO_32BIT_1_3		PORT_PIN_TO_GPIO(1, 3)		/*GPIO1_IO03*/
#define GPI_GPIO_32BIT_1_5		PORT_PIN_TO_GPIO(1, 5)		/*GPIO1_IO05*/
#define GPI_GPIO_32BIT_1_6		PORT_PIN_TO_GPIO(1, 6)		/*GPIO1_IO06*/
#define GPI_GPIO_32BIT_1_7		PORT_PIN_TO_GPIO(1, 7)		/*GPIO1_IO07*/
#define GPI_GPIO_32BIT_1_8		PORT_PIN_TO_GPIO(1, 8)		/*GPIO1_IO08*/
#define GPI_GPIO_32BIT_1_28		PORT_PIN_TO_GPIO(1, 28)		/*GPIO1_IO28*/
#define GPI_GPIO_32BIT_1_29		PORT_PIN_TO_GPIO(1, 29)		/*GPIO1_IO29*/
#define GPI_GPIO_32BIT_2_30		PORT_PIN_TO_GPIO(2, 30)		/*GPIO2_IO30*/
#define GPI_GPIO_32BIT_3_16		PORT_PIN_TO_GPIO(3, 16)		/*GPIO3_IO16*/
#define GPI_GPIO_32BIT_3_17		PORT_PIN_TO_GPIO(3, 17)		/*GPIO3_IO17*/
#define GPI_GPIO_32BIT_3_18		PORT_PIN_TO_GPIO(3, 18)		/*GPIO3_IO18*/
#define GPI_GPIO_32BIT_3_21		PORT_PIN_TO_GPIO(3, 21)		/*GPIO3_IO21*/
#define GPI_GPIO_32BIT_3_28		PORT_PIN_TO_GPIO(3, 28)		/*GPIO3_IO28*/
#define GPI_GPIO_32BIT_4_12		PORT_PIN_TO_GPIO(4, 12)		/*GPIO4_IO12*/
#define GPI_GPIO_32BIT_4_13		PORT_PIN_TO_GPIO(4, 13)		/*GPIO4_IO13*/
#define GPI_GPIO_32BIT_5_26		PORT_PIN_TO_GPIO(5, 26)		/*GPIO5_IO26*/
#define GPI_GPIO_32BIT_5_27		PORT_PIN_TO_GPIO(5, 27)		/*GPIO5_IO27*/
#define GPI_GPIO_32BIT_6_9		PORT_PIN_TO_GPIO(6, 9)		/*GPIO6_IO09*/
#define GPI_GPIO_32BIT_6_16		PORT_PIN_TO_GPIO(6, 16)		/*GPIO6_IO16*/
#define GPI_GPIO_32BIT_7_11		PORT_PIN_TO_GPIO(7, 11)		/*GPIO7_IO11*/

#define IMX6DL_IOMUXC_I2C1_SCL_IN_SELECT_INPUT		(0x0868)
#define IMX6DL_CSI0_DATA09_ALT4		0
#define IMX6DL_EIM_DATA21_ALT6		1
#define IMX6Q_IOMUXC_I2C1_SCL_IN_SELECT_INPUT		(0x0898)
#define IMX6Q_EIM_DATA21_ALT6		0
#define IMX6Q_CSI0_DATA09_ALT4		1

#define IMX6DL_IOMUXC_I2C1_SDA_IN_SELECT_INPUT		(0x086C)
#define IMX6DL_CSI0_DATA08_ALT4		0
#define IMX6DL_EIM_DATA28_ALT1		1
#define IMX6Q_IOMUXC_I2C1_SDA_IN_SELECT_INPUT		(0x089C)
#define IMX6Q_EIM_DATA28_ALT1		0
#define IMX6Q_CSI0_DATA08_ALT4		1

#define IMX6DL_IOMUXC_I2C2_SCL_IN_SELECT_INPUT		(0x0870)
#define IMX6DL_EIM_EB2_B_ALT6		0
#define IMX6DL_KEY_COL3_ALT4		1
#define IMX6Q_IOMUXC_I2C2_SCL_IN_SELECT_INPUT		(0x08A0)
#define IMX6Q_EIM_EB2_B_ALT6		0
#define IMX6Q_KEY_COL3_ALT4			1

#define IMX6DL_IOMUXC_I2C2_SDA_IN_SELECT_INPUT		(0x0874)
#define IMX6DL_EIM_DATA16_ALT6		0
#define IMX6DL_KEY_ROW3_ALT4		1
#define IMX6Q_IOMUXC_I2C2_SDA_IN_SELECT_INPUT		(0x08A4)
#define IMX6Q_EIM_DATA16_ALT6		0
#define IMX6Q_KEY_ROW3_ALT4			1

#define IMX6DL_IOMUXC_I2C3_SCL_IN_SELECT_INPUT		(0x0878)
#define IMX6DL_EIM_DATA17_ALT6		0
#define IMX6DL_GPIO03_ALT2			1
#define IMX6DL_GPIO05_ALT6			2
#define IMX6Q_IOMUXC_I2C3_SCL_IN_SELECT_INPUT		(0x08A8)
#define IMX6Q_EIM_DATA17_ALT6		0
#define IMX6Q_GPIO03_ALT2			1
#define IMX6Q_GPIO05_ALT6			2

#define IMX6DL_IOMUXC_I2C3_SDA_IN_SELECT_INPUT		(0x087C)
#define IMX6DL_EIM_DATA18_ALT6		0
#define IMX6DL_GPIO16_ALT6			1
#define IMX6DL_GPIO06_ALT2			2
#define IMX6Q_IOMUXC_I2C3_SDA_IN_SELECT_INPUT		(0x08AC)
#define IMX6Q_EIM_DATA18_ALT6		0
#define IMX6Q_GPIO06_ALT2			1
#define IMX6Q_GPIO16_ALT6			2

#define IMX6DL_IOMUXC_I2C4_SCL_IN_SELECT_INPUT		(0x0880)
#define IMX6DL_ENET_TX_EN_ALT9		0
#define IMX6DL_GPIO07_ALT8			1
#define IMX6DL_NAND_WP_B_ALT9		2

#define IMX6DL_IOMUXC_I2C4_SDA_IN_SELECT_INPUT		(0x0884)
#define IMX6DL_ENET_TX_DATA1_ALT9	0
#define IMX6DL_GPIO08_ALT8			1
#define IMX6DL_NAND_CS3_B_ALT9		2

#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA09	(0x0088)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA21		(0x0158)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA28		(0x0174)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA08	(0x0084)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_EB2_B		(0x01CC)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_KEY_COL3		(0x0250)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA16		(0x0144)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_KEY_ROW3		(0x0264)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA17		(0x0148)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO03			(0x0228)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO05			(0x0230)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA18		(0x014C)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO16			(0x0214)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO06			(0x0234)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_ENET_TX_EN		(0x0200)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO07			(0x0238)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_NAND_WP_B		(0x02A8)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_ENET_TX_DATA1	(0x0208)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO08			(0x023C)
#define IMX6DL_IOMUXC_SW_MUX_CTL_PAD_NAND_CS3_B		(0x0280)

#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA09		(0x027C)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA21		(0x00A4)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA28		(0x00C4)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA08		(0x0278)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_EB2_B		(0x008C)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_KEY_COL3		(0x0210)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA16		(0x0090)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_KEY_ROW3		(0x0214)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA17		(0x0094)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO03			(0x022C)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO05			(0x023C)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA18		(0x0098)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO16			(0x0248)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO06			(0x0230)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_ENET_TX_EN		(0x01E8)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO07			(0x0240)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_NAND_WP_B		(0x02DC)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_ENET_TX_DATA1	(0x01EC)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO08			(0x023C)
#define IMX6Q_IOMUXC_SW_MUX_CTL_PAD_NAND_CS3_B		(0x0280)

#define IOMUXC_MUX_MODE_MASK				0xFFFFFFF0
#define IOMUXC_MUX_MODE_ALT5				0x00000005
#define IOMUXC_MUX_MODE_SION				0x00000010

#endif
/*
 * sorted list of clock divider, register value pairs
 * taken from table 26-5, p.26-9, Freescale i.MX
 * Integrated Portable System Processor Reference Manual
 * Document Number: MC9328MXLRM, Rev. 5.1, 06/2007
 *
 * Duplicated divider values removed from list
 */
static const u16 i2c_clk_div[50][2] = {
	{ 22,	0x20 }, { 24,	0x21 }, { 26,	0x22 }, { 28,	0x23 },
	{ 30,	0x00 },	{ 32,	0x24 }, { 36,	0x25 }, { 40,	0x26 },
	{ 42,	0x03 }, { 44,	0x27 },	{ 48,	0x28 }, { 52,	0x05 },
	{ 56,	0x29 }, { 60,	0x06 }, { 64,	0x2A },	{ 72,	0x2B },
	{ 80,	0x2C }, { 88,	0x09 }, { 96,	0x2D }, { 104,	0x0A },
	{ 112,	0x2E }, { 128,	0x2F }, { 144,	0x0C }, { 160,	0x30 },
	{ 192,	0x31 },	{ 224,	0x32 }, { 240,	0x0F }, { 256,	0x33 },
	{ 288,	0x10 }, { 320,	0x34 },	{ 384,	0x35 }, { 448,	0x36 },
	{ 480,	0x13 }, { 512,	0x37 }, { 576,	0x14 },	{ 640,	0x38 },
	{ 768,	0x39 }, { 896,	0x3A }, { 960,	0x17 }, { 1024,	0x3B },
	{ 1152,	0x18 }, { 1280,	0x3C }, { 1536,	0x3D }, { 1792,	0x3E },
	{ 1920,	0x1B },	{ 2048,	0x3F }, { 2304,	0x1C }, { 2560,	0x1D },
	{ 3072,	0x1E }, { 3840,	0x1F }
};

enum imx_i2c_type {
	IMX1_I2C,
	IMX21_I2C,
};

enum imx_i2c_status {
	ST_IDLE,

	ST_WRITE_ADDR_XFER,
	ST_WRITE_DONE,

	ST_READ_ADDR,
	ST_READ_XFER,
	ST_READ_OVERSHOOT,
	ST_READ_DONE,

	ST_BUSERR,
	ST_WRITE_NAK,
};

struct imx_i2c {
	struct i2c_adapter		adapter;
#ifdef CONFIG_ARCH_MXC
	struct i2c_bus_recovery_info	bus_recovery_info;
#endif
	struct clk			*clk;
	void __iomem			*base;
	wait_queue_head_t		queue;
	unsigned int			disable_delay;
	unsigned int			ifdr; /* IMX_I2C_IFDR */
	enum imx_i2c_type		devtype;

	unsigned int			cur_clk;
	unsigned int			bitrate;

	unsigned int			timeout_jiffies;
	uint8_t				*data_ptr;
	uint8_t				cycles_left;
	uint8_t				auto_len;
	int				int_done;
	uint8_t				msg_pos;
	enum				imx_i2c_status status;
	int				core_base_address;
	void __iomem			*iomux_base;
	unsigned int			enable_clock_free;
	unsigned int			enable_clock_free_after_block;
	unsigned int			clock_delay;
	unsigned int			slave_delay;
	unsigned int			slave_delay_address;
	struct timespec			slave_delay_last_stopbit_time;

	struct i2c_gpio_setup_struct {
		int i2c_gpio_sda;		/*  GPIO port of the SDA pin */
		int i2c_iomux_sda;		/*  IOMUX register address for the SDA pin */
		int i2c_iomux_sda_gpio_value;	/*  IOMUX register value for the GPIO mode */
		int i2c_iomux_sda_i2c_value;	/*  IOMUX register value for the I2C mode */
		int i2c_gpio_scl;		/*  GPIO port of the SCL pin */
		int i2c_iomux_scl;		/*  IOMUX register address for the SCL pin */
		int i2c_iomux_scl_gpio_value;	/*  IOMUX register value for the GPIO mode */
		int i2c_iomux_scl_i2c_value;	/*  IOMUX register value for the I2C mode */
	} i2c_gpio_setup;
};

static struct platform_device_id imx_i2c_devtype[] = {
	{
		.name = "imx1-i2c",
		.driver_data = IMX1_I2C,
	}, {
		.name = "imx21-i2c",
		.driver_data = IMX21_I2C,
	}, {
		/* sentinel */
	}
};
MODULE_DEVICE_TABLE(platform, imx_i2c_devtype);

static const struct of_device_id i2c_imx_dt_ids[] = {
	{ .compatible = "fsl,imx1-i2c", .data = &imx_i2c_devtype[IMX1_I2C], },
	{ .compatible = "fsl,imx21-i2c", .data = &imx_i2c_devtype[IMX21_I2C], },
	{ /* sentinel */ }
};

static inline int is_imx1_i2c(struct imx_i2c *i2c_imx)
{
	return i2c_imx->devtype == IMX1_I2C;
}

static inline int is_imx21_i2c(struct imx_i2c *i2c_imx)
{
	return i2c_imx->devtype == IMX21_I2C;
}

/** Functions for IMX I2C Clock Free functionality *****************************
*******************************************************************************/
#ifdef CONFIG_ARCH_MXC
static int mxc_iomux_get_iomux(struct imx_i2c *i2c_imx, int reg)
{
	int value = 0;

	value = readl(i2c_imx->iomux_base+reg);

	return value;
}

static int mxc_iomux_set_iomux(struct imx_i2c *i2c_imx, int reg, int value)
{
	writel(value, i2c_imx->iomux_base+reg);

	return 0;
}

static int i2c_imxdl_determine_iomux_config(struct imx_i2c *i2c_imx)
{
	int ret_val;

	ret_val = 0;

	dev_info(&i2c_imx->adapter.dev, "determine iMX6Q, base address %08X\n", i2c_imx->core_base_address);

	switch (i2c_imx->core_base_address) {
	case I2C1_BASE:
	{
		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C1_SCL_IN_SELECT_INPUT)) {
		case IMX6DL_CSI0_DATA09_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_5_27;	/* GPIO5_IO27 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA09;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_EIM_DATA21_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_3_21;	/* GPIO3_IO21 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA21;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}

		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C1_SDA_IN_SELECT_INPUT)) {
		case IMX6DL_CSI0_DATA08_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_5_26;	/* GPIO5_IO26 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA08;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_EIM_DATA28_ALT1:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_3_28;	/* GPIO3_IO28 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA28;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}
		break;
	}

	case I2C2_BASE:
	{
		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C2_SCL_IN_SELECT_INPUT)) {
		case IMX6DL_EIM_EB2_B_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_2_30;	/* GPIO2_IO30 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_EB2_B;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_KEY_COL3_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_4_12;	/* GPIO4_IO12 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_KEY_COL3;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}

		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C2_SDA_IN_SELECT_INPUT)) {
		case IMX6DL_EIM_DATA16_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_3_16;	/* GPIO3_IO16 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA16;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_KEY_ROW3_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_4_13;	/* GPIO4_IO13 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_KEY_ROW3;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}
		break;
	}

	case I2C3_BASE:
	{
		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C3_SCL_IN_SELECT_INPUT)) {
		case IMX6DL_EIM_DATA17_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_3_17;	/* GPIO3_IO17 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA17;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_GPIO03_ALT2:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_1_3;	/* GPIO1_IO03 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO03;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_GPIO05_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_1_5;	/* GPIO1_IO05 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO05;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}

		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C3_SDA_IN_SELECT_INPUT)) {
		case IMX6DL_EIM_DATA18_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_3_18;	/* GPIO3_IO18 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA18;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_GPIO16_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_7_11;	/* GPIO7_IO11 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO16;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_GPIO06_ALT2:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_1_6;	/* GPIO1_IO06 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO06;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}
		break;
	}

	case I2C4_BASE:
	{
		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C4_SCL_IN_SELECT_INPUT)) {
		case IMX6DL_ENET_TX_EN_ALT9:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_1_28;	/* GPIO1_IO28 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_ENET_TX_EN;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_GPIO07_ALT8:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_1_7;	/* GPIO1_IO07 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO07;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_NAND_WP_B_ALT9:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_6_9;	/* GPIO6_IO09 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_NAND_WP_B;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}

		switch (mxc_iomux_get_iomux(i2c_imx, IMX6DL_IOMUXC_I2C4_SDA_IN_SELECT_INPUT)) {
		case IMX6DL_ENET_TX_DATA1_ALT9:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_1_29;	/* GPIO1_IO29 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_ENET_TX_DATA1;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_GPIO08_ALT8:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_1_8;	/* GPIO1_IO08 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_GPIO08;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6DL_NAND_CS3_B_ALT9:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_6_16;	/* GPIO6_IO16  */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6DL_IOMUXC_SW_MUX_CTL_PAD_NAND_CS3_B;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}
		break;
		}

	default:
	{
		ret_val = -EIO;
		break;
	}
	}

	if (ret_val == 0) {
		dev_info(&i2c_imx->adapter.dev, "determine sda.gpio = %d iomux = %04X i2c = %04X gpio = %04X\n", i2c_imx->i2c_gpio_setup.i2c_gpio_sda,
														i2c_imx->i2c_gpio_setup.i2c_iomux_sda,
														i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value,
														i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value);

		dev_info(&i2c_imx->adapter.dev, "determine scl.gpio = %d iomux = %04X i2c = %04X gpio = %04X\n", i2c_imx->i2c_gpio_setup.i2c_gpio_scl,
														i2c_imx->i2c_gpio_setup.i2c_iomux_scl,
														i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value,
														i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value);
	} else {
		dev_err(&i2c_imx->adapter.dev, ".determine FAILED\n");
	}
	return ret_val;
}

static int i2c_imxq_determine_iomux_config(struct imx_i2c *i2c_imx)
{
	int ret_val;

	ret_val = 0;

	dev_info(&i2c_imx->adapter.dev, "determine iMX6Q, base address %08X\n", i2c_imx->core_base_address);

	switch (i2c_imx->core_base_address) {
	case I2C1_BASE:
	{
		switch (mxc_iomux_get_iomux(i2c_imx, IMX6Q_IOMUXC_I2C1_SCL_IN_SELECT_INPUT)) {
		case IMX6Q_CSI0_DATA09_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_5_27;	/* GPIO5_IO27 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA09;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_EIM_DATA21_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_3_21;	/* GPIO3_IO21 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA21;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}

		switch (mxc_iomux_get_iomux(i2c_imx, IMX6Q_IOMUXC_I2C1_SDA_IN_SELECT_INPUT)) {
		case IMX6Q_CSI0_DATA08_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_5_26;	/* GPIO5_IO26 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_CSI0_DATA08;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_EIM_DATA28_ALT1:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_3_28;	/* GPIO3_IO28 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA28;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}
		break;
	}

	case I2C2_BASE:
	{
		switch (mxc_iomux_get_iomux(i2c_imx, IMX6Q_IOMUXC_I2C2_SCL_IN_SELECT_INPUT)) {
		case IMX6Q_EIM_EB2_B_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_2_30;	/* GPIO2_IO30 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_EB2_B;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_KEY_COL3_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_4_12;	/* GPIO4_IO12 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_KEY_COL3;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}

		switch (mxc_iomux_get_iomux(i2c_imx, IMX6Q_IOMUXC_I2C2_SDA_IN_SELECT_INPUT)) {
		case IMX6Q_EIM_DATA16_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_3_16;	/* GPIO3_IO16 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA16;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_KEY_ROW3_ALT4:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_4_13;	/* GPIO4_IO13 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_KEY_ROW3;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
	}
	break;
	}

	case I2C3_BASE:
	{
		switch (mxc_iomux_get_iomux(i2c_imx, IMX6Q_IOMUXC_I2C3_SCL_IN_SELECT_INPUT)) {
		case IMX6Q_EIM_DATA17_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_3_17;	/* GPIO3_IO17 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA17;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_GPIO03_ALT2:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_1_3;	/* GPIO1_IO03 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO03;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_GPIO05_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_scl = GPI_GPIO_32BIT_1_5;	/*GPIO1_IO05 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO05;
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl);
			i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}

		switch (mxc_iomux_get_iomux(i2c_imx, IMX6Q_IOMUXC_I2C3_SDA_IN_SELECT_INPUT)) {
		case IMX6Q_EIM_DATA18_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_3_18;	/* GPIO3_IO18 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_EIM_DATA18;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_GPIO16_ALT6:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_7_11;	/* GPIO7_IO11 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO16;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		case IMX6Q_GPIO06_ALT2:
			i2c_imx->i2c_gpio_setup.i2c_gpio_sda = GPI_GPIO_32BIT_1_6;	/* GPIO1_IO06 */
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda = IMX6Q_IOMUXC_SW_MUX_CTL_PAD_GPIO06;
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value = mxc_iomux_get_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda);
			i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value = (i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value & IOMUXC_MUX_MODE_MASK) | IOMUXC_MUX_MODE_ALT5 | IOMUXC_MUX_MODE_SION;
			break;

		default:
			ret_val = -EIO;
			break;
		}
		break;
	}

	default:
	{
		ret_val = -EIO;
		break;
	}
	}

	if (ret_val == 0) {
		dev_info(&i2c_imx->adapter.dev, "determine sda.gpio = %d iomux = %04X i2c = %04X gpio = %04X\n", i2c_imx->i2c_gpio_setup.i2c_gpio_sda,
														i2c_imx->i2c_gpio_setup.i2c_iomux_sda,
														i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value,
														i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value);

		dev_info(&i2c_imx->adapter.dev, "determine scl.gpio = %d iomux = %04X i2c = %04X gpio = %04X\n", i2c_imx->i2c_gpio_setup.i2c_gpio_scl,
														i2c_imx->i2c_gpio_setup.i2c_iomux_scl,
														i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value,
														i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value);
	} else {
		dev_err(&i2c_imx->adapter.dev, "determine FAILED\n");
	}
	return ret_val;
}

static int i2c_imx_set_gpio(struct imx_i2c *i2c_imx, int value)
{
	int ret = 0;

	if (value == TRUE) {
		mxc_iomux_set_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda, i2c_imx->i2c_gpio_setup.i2c_iomux_sda_gpio_value);
		mxc_iomux_set_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl, i2c_imx->i2c_gpio_setup.i2c_iomux_scl_gpio_value);
	} else {
		mxc_iomux_set_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_sda, i2c_imx->i2c_gpio_setup.i2c_iomux_sda_i2c_value);
		mxc_iomux_set_iomux(i2c_imx, i2c_imx->i2c_gpio_setup.i2c_iomux_scl, i2c_imx->i2c_gpio_setup.i2c_iomux_scl_i2c_value);
	}
	return ret;
}

static int i2c_imx_get_scl_value(struct imx_i2c *i2c_imx)
{
	int ret = I2C_PIN_LOW;

	if (gpio_get_value(i2c_imx->i2c_gpio_setup.i2c_gpio_scl) != 0)
		ret = I2C_PIN_HIGH;
	return ret;
}

static int i2c_imx_get_sda_value(struct imx_i2c *i2c_imx)
{
	int ret = I2C_PIN_LOW;

	if (gpio_get_value(i2c_imx->i2c_gpio_setup.i2c_gpio_sda) != 0)
		ret = I2C_PIN_HIGH;
	return ret;
}

static int i2c_imx_set_scl_value(struct imx_i2c *i2c_imx, int value)
{
	if (value == I2C_PIN_HIGH)
		gpio_set_value(i2c_imx->i2c_gpio_setup.i2c_gpio_scl, 1);
	else
		gpio_set_value(i2c_imx->i2c_gpio_setup.i2c_gpio_scl, 0);
	return 0;
}

static int i2c_imx_set_sda_value(struct imx_i2c *i2c_imx, int value)
{
	if (value == I2C_PIN_HIGH)
		gpio_set_value(i2c_imx->i2c_gpio_setup.i2c_gpio_sda, 1);
	else
		gpio_set_value(i2c_imx->i2c_gpio_setup.i2c_gpio_sda, 0);
	return 0;
}

static int i2c_imx_set_scl_dir(struct imx_i2c *i2c_imx, int value)
{
	if (value == I2C_PIN_HIGH)
		gpio_direction_output(i2c_imx->i2c_gpio_setup.i2c_gpio_scl, 1);
	else
		gpio_direction_output(i2c_imx->i2c_gpio_setup.i2c_gpio_scl, 0);
	return 0;
}

static int i2c_imx_set_sda_dir(struct imx_i2c *i2c_imx, int value)
{
	if (value == I2C_PIN_HIGH)
		gpio_direction_output(i2c_imx->i2c_gpio_setup.i2c_gpio_sda, 1);
	else
		gpio_direction_output(i2c_imx->i2c_gpio_setup.i2c_gpio_sda, 0);
	return 0;
}

static int i2c_imx_check_bus(struct imx_i2c *i2c_imx, char *info, struct i2c_msg *msgs, int num, int result)
{
	int ret = 0;

	/* Check if SCL & SDA are High, if not the bus is blocked */
	int dump_message = 0;
	int scl_pin_value;
	int sda_pin_value;
	int sda_value = 1;
	int scl_value = 1;

	scl_pin_value = i2c_imx_get_scl_value(i2c_imx);
	sda_pin_value = i2c_imx_get_sda_value(i2c_imx);

	if (result < 0) {
		dump_message = 1;
		/* Do not dump error message if the slave is just probed and a NACK ist received */
		if ((i2c_imx->status == ST_WRITE_NAK) && (msgs->len == 0))
			dump_message = 0;
	}

	if ((scl_pin_value == I2C_PIN_LOW) || (sda_pin_value == I2C_PIN_LOW) || dump_message) {
		if (scl_pin_value == I2C_PIN_LOW)
			scl_value = 0;

		if (sda_pin_value == I2C_PIN_LOW)
			sda_value = 0;

		if(printk_ratelimit())
			dev_info(&i2c_imx->adapter.dev, "%s %s %08X SCL:%d & SDA:%d\n", __func__, info, result, scl_value, sda_value);
	}

	if (((scl_value == 0) || (sda_value == 0) || dump_message) && ((msgs != NULL) && (num > 0))) {
		int i = 0;
		for (i = 0; i < num; i++) {
			struct i2c_msg *msg;

			/* Obtain a pointer to current message */
			msg = msgs + i;
			if (msg) {
				char tmp_string[128];
				int tmp_counter = 0;
				if(printk_ratelimit())
					dev_info(&i2c_imx->adapter.dev, "%s msg %d/%d %c addr:%02X, flags %04X len:%3d done:%3d\n",
													__func__, (i+1), num, (msg->flags&I2C_M_RD) ? 'R' : 'W',
													msg->addr, msg->flags, msg->len, i2c_imx->msg_pos);
				sprintf(tmp_string, "data %3d: ", tmp_counter);
				for (tmp_counter = 1; tmp_counter <= msg->len; tmp_counter++) {
					char a_string[8];
					if ((msg->len != i2c_imx->msg_pos) && ((msg->flags&I2C_M_RD) == I2C_M_RD))
						sprintf(a_string, "?? ");
					else
						sprintf(a_string, "%02X ", msg->buf[tmp_counter-1]);
					strcat(tmp_string, a_string);
					if ((tmp_counter % 8 == 0) && (tmp_counter > 1)) {
						if(printk_ratelimit())
							dev_info(&i2c_imx->adapter.dev, "%s %s\n", __func__, tmp_string);
						sprintf(tmp_string, "data %3d: ", tmp_counter);
					}
					if(printk_ratelimit())
						dev_info(&i2c_imx->adapter.dev, "%s %s\n", __func__, tmp_string);
				}
				if(printk_ratelimit())
					dev_info(&i2c_imx->adapter.dev, "%s %s\n", __func__, tmp_string);
			}
		}
	}

	if ((scl_pin_value == I2C_PIN_HIGH) && (sda_pin_value == I2C_PIN_HIGH) && ((I2SR_VAL & I2SR_IBB)==1)) {
		dev_info(&i2c_imx->adapter.dev, "%s Reset I2C core\n", __func__);
		/* Shutdown i2c core */
		I2CR_SET(0);
	}

	return ret;

}

static int i2c_imx_bus_clock_free(struct imx_i2c *i2c_imx)
{
	int pulse_counter;
	int toggle_sda = 1;

	if (i2c_imx->enable_clock_free == 2)
		toggle_sda = 0;

	dev_info(&i2c_imx->adapter.dev, "bus_clock_free start, mode %d\n", i2c_imx->enable_clock_free);

	/* Check if SCL & SDA are High, if not the bus is blocked */
	{
		int scl_pin_value;
		int sda_pin_value;
		int sda_value = 1;
		int scl_value = 1;

		scl_pin_value = i2c_imx_get_scl_value(i2c_imx);
		sda_pin_value = i2c_imx_get_sda_value(i2c_imx);

		if ((scl_pin_value == I2C_PIN_LOW) || (sda_pin_value == I2C_PIN_LOW)) {
			if (scl_pin_value == I2C_PIN_LOW)
				scl_value = 0;

			if (sda_pin_value == I2C_PIN_LOW)
				sda_value = 0;

			dev_info(&i2c_imx->adapter.dev, "bus_clock_free before I2C bus, SCL:%d & SDA:%d\n", scl_value, sda_value);
		}
	}
	/* Set SDA & SCL to GPIO mode */
	i2c_imx_set_gpio(i2c_imx, I2C_PINFUNC_GPIO);	   /* SCL & SDA as GPIO */

	i2c_imx_set_scl_value(i2c_imx, I2C_PIN_HIGH);    /* set SCL High */
	i2c_imx_set_scl_dir(i2c_imx, I2C_PIN_OUTPUT);    /* SCL as output */

	if (toggle_sda == 1) {
		i2c_imx_set_sda_value(i2c_imx, I2C_PIN_HIGH);    /* set SDA High */
		i2c_imx_set_sda_dir(i2c_imx, I2C_PIN_OUTPUT);    /* SDA as output */
	}

	/* Generate 8 SCL pulses */
	for (pulse_counter = 0; pulse_counter < 8; pulse_counter++) {
		i2c_imx_set_scl_value(i2c_imx, I2C_PIN_HIGH);    /* set SCL High */
		udelay(i2c_imx->clock_delay);

		if (toggle_sda == 1)
			i2c_imx_set_sda_value(i2c_imx, I2C_PIN_LOW);	   /* set SDA Low */

		udelay(i2c_imx->clock_delay);

		i2c_imx_set_scl_value(i2c_imx, I2C_PIN_LOW);	   /* set SCL Low */
		udelay(i2c_imx->clock_delay);

		if (toggle_sda == 1)
			i2c_imx_set_sda_value(i2c_imx, I2C_PIN_HIGH);    /* set SDA High */

		udelay(i2c_imx->clock_delay);
	}

	/* Generate start condition */
	i2c_imx_set_scl_value(i2c_imx, I2C_PIN_HIGH);    /* set SCL High */
	udelay(i2c_imx->clock_delay);

	if (toggle_sda == 1)
		i2c_imx_set_sda_value(i2c_imx, I2C_PIN_LOW);	   /* set SDA Low */

	udelay(i2c_imx->clock_delay);

	/* set clock low */
	i2c_imx_set_scl_value(i2c_imx, I2C_PIN_LOW);	   /* set SCL Low */
	udelay(i2c_imx->clock_delay);

	/* Generate stop condition */
	i2c_imx_set_scl_value(i2c_imx, I2C_PIN_HIGH);    /* set SCL High */
	udelay(i2c_imx->clock_delay);

	if (toggle_sda == 1)
		i2c_imx_set_sda_value(i2c_imx, I2C_PIN_HIGH);    /* set SDA High */

	udelay(i2c_imx->clock_delay);

	/* Set SDA & SCL back to I2C mode */
	i2c_imx_set_gpio(i2c_imx, I2C_PINFUNC_I2C);	   /* SCL & SDA( currently GPIO) as SCL & SDA */
	i2c_imx_set_scl_dir(i2c_imx, I2C_PIN_INPUT);	   /* SCL as input */
	i2c_imx_set_sda_dir(i2c_imx, I2C_PIN_INPUT);	   /* SDA as input */

	/* Check if SCL & SDA are High, if not the bus is blocked */
	{
		int scl_pin_value;
		int sda_pin_value;
		int sda_value = 1;
		int scl_value = 1;

		scl_pin_value = i2c_imx_get_scl_value(i2c_imx);
		sda_pin_value = i2c_imx_get_sda_value(i2c_imx);

		if ((scl_pin_value == I2C_PIN_LOW) || (sda_pin_value == I2C_PIN_LOW)) {
			if (scl_pin_value == I2C_PIN_LOW)
				scl_value = 0;

			if (sda_pin_value == I2C_PIN_LOW)
				sda_value = 0;

			dev_info(&i2c_imx->adapter.dev, "bus_clock_free after I2C bus, SCL:%d & SDA:%d\n", scl_value, sda_value);
		}
	}

	dev_info(&i2c_imx->adapter.dev, "bus_clock_free end\n");

	return 0;
}

static int i2c_imx_recover_bus(struct i2c_adapter *adapter)
{
	struct imx_i2c *i2c_imx = i2c_get_adapdata(adapter);

	return i2c_imx_bus_clock_free(i2c_imx);
}

#endif /*  CONFIG_ARCH_MXC */

static void i2c_imx_set_clk(struct imx_i2c *i2c_imx)
{
	unsigned int i2c_clk_rate;
	unsigned int div;
	int i;

	/* Divider value calculation */
	i2c_clk_rate = clk_get_rate(i2c_imx->clk);
	if (i2c_imx->cur_clk == i2c_clk_rate)
		return;
	else
		i2c_imx->cur_clk = i2c_clk_rate;

	div = (i2c_clk_rate + i2c_imx->bitrate - 1) / i2c_imx->bitrate;
	if (div < i2c_clk_div[0][0])
		i = 0;
	else if (div > i2c_clk_div[ARRAY_SIZE(i2c_clk_div) - 1][0])
		i = ARRAY_SIZE(i2c_clk_div) - 1;
	else
		for (i = 0; i2c_clk_div[i][0] < div; i++)
			;

	/* Store divider value */
	i2c_imx->ifdr = i2c_clk_div[i][1];

	/*
	 * There dummy delay is calculated.
	 * It should be about one I2C clock period long.
	 * This delay is used in I2C bus disable function
	 * to fix chip hardware bug.
	 */
	i2c_imx->disable_delay = (500000U * i2c_clk_div[i][0]
		+ (i2c_clk_rate / 2) - 1) / (i2c_clk_rate / 2);

	/* dev_dbg() can't be used, because adapter is not yet registered */

#ifdef CONFIG_I2C_DEBUG_BUS
	dev_info(&i2c_imx->adapter.dev, "<%s> I2C_CLK=%d, REQ DIV=%d\n",
		__func__, i2c_clk_rate, div);
	dev_info(&i2c_imx->adapter.dev, "<%s> IFDR[IC]=0x%x, REAL DIV=%d\n",
		__func__, i2c_clk_div[i][1], i2c_clk_div[i][0]);
#endif
}

static irqreturn_t i2c_imx_isr(int irq, void *dev_id)
{
	struct imx_i2c *i2c_imx = dev_id;
	unsigned int srval;

	srval = I2SR_VAL;

	/* Handle only our interrupt */
	if (!(srval & I2SR_IIF))
		return IRQ_NONE;

	/* Reset IIF & IAL interrupt flag*/
	I2SR_SET(srval & ~(I2SR_IIF | I2SR_IAL));

	/* Arbitration lost ? */
	if (srval & I2SR_IAL) {
		i2c_imx->status = ST_BUSERR;
		i2c_imx->int_done = 1;
		wake_up(&i2c_imx->queue);
		return IRQ_HANDLED;
	}

	/* Check for acknowledge where needed */
	switch (i2c_imx->status) {
	case ST_WRITE_ADDR_XFER:
	case ST_READ_ADDR:
		if (srval & I2SR_RXAK) { /* No acknowledge! */
			i2c_imx->status = ST_WRITE_NAK;
			i2c_imx->int_done = 1;
			if(i2c_imx->auto_len == 1 ){
				i2c_imx->auto_len = 0;
			}
			wake_up(&i2c_imx->queue);
			return IRQ_HANDLED;
		}
	default:
		break;
	}

	switch (i2c_imx->status) {
	case ST_WRITE_ADDR_XFER:
		if (i2c_imx->cycles_left--) {
			i2c_imx->msg_pos++;
			I2DR_SET(*i2c_imx->data_ptr++);
		} else { /* No data left */
			i2c_imx->status = ST_WRITE_DONE;
			i2c_imx->int_done = 1;
			wake_up(&i2c_imx->queue);
			return IRQ_HANDLED;
		}
		break;

	case ST_READ_ADDR:
	case ST_READ_XFER:
		if (i2c_imx->cycles_left > 1)
			I2CR_SET(I2CR_IEN | I2CR_IIEN | I2CR_MSTA);
		else {
			if (!i2c_imx->cycles_left) /* No further cycle needed */
				I2CR_SET(I2CR_IEN | I2CR_IIEN);
			else if (i2c_imx->cycles_left == 1) /* One byte to go */
				I2CR_SET(I2CR_IEN | I2CR_IIEN |
					 I2CR_MSTA | I2CR_TXAK);
		}

		/* Read or dummy read */
		if (i2c_imx->status == ST_READ_XFER)
			i2c_imx->msg_pos++;

		*i2c_imx->data_ptr = I2DR_VAL;

		/* Handle the auto length feature */
		if (i2c_imx->status == ST_READ_XFER) {
			if (i2c_imx->auto_len) {
				i2c_imx->auto_len = 0;
				i2c_imx->cycles_left = *i2c_imx->data_ptr + 2;
			}
		}

		if (i2c_imx->status == ST_READ_ADDR)
			i2c_imx->status = ST_READ_XFER;
		else
			i2c_imx->data_ptr++;
		if (i2c_imx->cycles_left == 0) {
			i2c_imx->status = ST_READ_DONE;
			i2c_imx->int_done = 1;
			wake_up(&i2c_imx->queue);
			return IRQ_HANDLED;
		}
		i2c_imx->cycles_left--;
		break;

	case ST_READ_OVERSHOOT:
		I2CR_SET(I2CR_IEN | I2CR_IIEN);
		I2DR_VAL;  /* A last dummy read */
		i2c_imx->status = ST_READ_DONE;
		i2c_imx->int_done = 1;
		wake_up(&i2c_imx->queue);
		return IRQ_HANDLED;

	default:
		dev_warn(&i2c_imx->adapter.dev, "Spurious interrupt!\n");
		break;
	}
	return IRQ_HANDLED;
}

static int i2c_imx_xfer(struct i2c_adapter *adapter,
						struct i2c_msg *msgs, int num)
{
	unsigned int i;
	int result = num;
	struct i2c_msg *msg;
	struct imx_i2c *i2c_imx = i2c_get_adapdata(adapter);
	unsigned int counter = 0;
	struct timespec time;
	long elapsed;

#ifdef BURN_ALL_PERFORMANCE_PLEASE
	unsigned long orig_jiffies = jiffies;
#endif

	i2c_imx->msg_pos = 0;

	dev_dbg(&i2c_imx->adapter.dev, "<%s>\n", __func__);

	i2c_imx_check_bus(i2c_imx, "i2c_imx_xfer start", msgs, num, result);

	/* Enable controller */
	I2CR_SET(I2CR_IEN);

	counter = 0;
	while ((I2SR_VAL & I2SR_IBB) && (counter < (2 * IMX_MAX_SCHEDULE_TIMES))) {
		counter++;
		schedule();
	}
	if (counter >= IMX_MAX_SCHEDULE_TIMES)
		dev_err(&i2c_imx->adapter.dev, "<%s> busy counter %d\n", __func__, counter);

	/* Check if bus is currently busy */
	if (I2SR_VAL & I2SR_IBB) {
		result = -EBUSY;
		goto fail_no_stop;
	}

	if (i2c_imx->slave_delay) {
		if (msgs->addr == i2c_imx->slave_delay_address) {
			/* compute elapsed time since last stop bit */
			getnstimeofday(&time);
			time = timespec_sub(time , i2c_imx->slave_delay_last_stopbit_time);
			elapsed = time.tv_sec * USEC_PER_SEC + time.tv_nsec / NSEC_PER_USEC;
			if (elapsed < 0) {
				dev_err(&i2c_imx->adapter.dev, "<%s> slave 0x%02X delay error\n", __func__, i2c_imx->slave_delay_address);
				elapsed = 0;
			}
			if (elapsed < i2c_imx->slave_delay) {
			/* apply the delay */
				dev_dbg(&i2c_imx->adapter.dev, "<%s> Adding delay (%ldµs) for slave 0x%02X\n", __func__,
												i2c_imx->slave_delay - elapsed, i2c_imx->slave_delay_address);
				udelay(i2c_imx->slave_delay - elapsed);
			} else {
				/* there is more than I2C_JACINTO2_DELAY µs since last stop bit so delay is not needed */
				dev_dbg(&i2c_imx->adapter.dev, "<%s> delay not needed (elapsed = %ldµs) for slave 0x%02X\n",
												__func__, elapsed, i2c_imx->slave_delay_address);
			}
		}
	}

#ifdef BURN_ALL_PERFORMANCE_PLEASE
	/* Send start condition */
	I2CR_SET(I2CR_MSTA | I2CR_IEN);

	/* Sleep a bit until bus is busy. */
	while (!(I2SR_VAL & I2SR_IBB)) {
		if (time_after(jiffies, orig_jiffies + msecs_to_jiffies(500))) {
			result = -ETIMEDOUT;
			goto fail_stop;
		}
		schedule();
	}
#endif

	/* read/write data */
	for (i = 0; i < num; i++) {

		dev_dbg(&i2c_imx->adapter.dev,
			"<%s> transfer message: %d\n", __func__, i);

		/* Obtain a pointer to current message */
		msg = msgs + i;

		/* Initialize all the stuff the ISR must know */
		i2c_imx->data_ptr = msg->buf;
		i2c_imx->cycles_left = msg->len;
		i2c_imx->int_done = 0;
		i2c_imx->auto_len = 0;

		if (msg->len == 0) {
			i2c_imx->cycles_left = 77;
			i2c_imx->auto_len = 1;
		}

		i2c_imx->msg_pos = 0;
		/*
		 * Send repeated start if this is not the first segment in the
		 * transaction
		 */
		if (i) {
			I2CR_SET(I2CR_MSTA | I2CR_IEN |
				 I2CR_IIEN | I2CR_MTX | I2CR_RSTA);
#ifdef BURN_ALL_PERFORMANCE_PLEASE
			udelay(1);
#endif
		} else {
			I2CR_SET(I2CR_MSTA | I2CR_IEN | I2CR_IIEN | I2CR_MTX);
		}

		/*
		 * Start the transfer.
		 */
		if (msg->flags & I2C_M_RD) {
			i2c_imx->status = ST_READ_ADDR;
			I2DR_SET(msg->addr << 1 | 0x01);
		} else {
			i2c_imx->status = ST_WRITE_ADDR_XFER;
			I2DR_SET(msg->addr << 1);
		}

		/*
		 * The first cycle (always sending address) has now been
		 * kicked off. Everything else is done in interrupt context.
		 * We only wait for it to finish.
		 * The timeout is only for very odd cases where we don't
		 * get interrupts at all.
		 */
		result = wait_event_timeout(i2c_imx->queue,
					    i2c_imx->int_done == 1,
					    i2c_imx->timeout_jiffies);
		if (!result) { /* No jiffies left, timeout! */
			dev_err(&i2c_imx->adapter.dev, "Timeout!\n");
			result = -EIO;
			goto fail_stop;
		}

		/*
		 * The interrupt handler is done in some way.
		 * Check what happened.
		 */
		switch (i2c_imx->status) {
		case ST_WRITE_DONE:
		case ST_READ_DONE:
			result = num;
			break;

		case ST_WRITE_NAK:
			dev_dbg(&i2c_imx->adapter.dev,
				 "Received NAK!\n");
			result = -EIO;
			goto fail_stop;

		case ST_BUSERR:
			dev_err(&i2c_imx->adapter.dev,
				"Lost arbitration\n");
			result = -EBUSY;
			goto fail_no_stop;

		default:
			dev_err(&i2c_imx->adapter.dev, "Internal error!\n");
			result = -EIO;
			goto fail_stop;
		}
	} /* for(...num..) */

 fail_stop:

	/* Stop I2C transfer */
	I2CR_SET(I2CR_IEN);

	if (is_imx1_i2c(i2c_imx) || is_imx21_i2c(i2c_imx)) {
		/*
		 * This delay caused by an i.MXL hardware bug.
		 * If no (or too short) delay, no "STOP" bit will be generated.
		 */
		udelay(i2c_imx->disable_delay);
	}

	if (is_imx21_i2c(i2c_imx)) {
		counter = 0;

		while ((I2SR_VAL & I2SR_IBB) && (counter < (2 * IMX_MAX_SCHEDULE_TIMES))) {
			counter++;
			schedule();
		}
		if (counter >= IMX_MAX_SCHEDULE_TIMES)
			dev_info(&i2c_imx->adapter.dev, "<%s> bus busy counter %d\n", __func__, counter);

		/* Check if bus is busy try bus clock free */
		if ((I2SR_VAL & I2SR_IBB) && (i2c_imx->enable_clock_free_after_block))
			i2c_imx_bus_clock_free(i2c_imx);

		/* Check if bus is currently busy */
		if (I2SR_VAL & I2SR_IBB) {
			dev_err(&i2c_imx->adapter.dev, "<%s> bus still busy\n", __func__);
			result = -EBUSY;
		}
	}
 fail_no_stop:

	if (i2c_imx->slave_delay) {
		/* store time stamp from last stop bit */
		getnstimeofday(&(i2c_imx->slave_delay_last_stopbit_time));
	}

	i2c_imx_check_bus(i2c_imx, "i2c_imx_xfer end", msgs, num, result);

#ifdef SHUTDOWN_CORE
	/* Shutdown i2c core */
	I2CR_SET(0);
#endif

	dev_dbg(&i2c_imx->adapter.dev, "<%s> exit with: %s: %d\n", __func__,
		(result < 0) ? "error" : "success msg", result);

	return result;
}

static u32 i2c_imx_func(struct i2c_adapter *adapter)
{
	return I2C_FUNC_I2C | I2C_FUNC_SMBUS_EMUL;
}

static struct i2c_algorithm i2c_imx_algo = {
	.master_xfer	= i2c_imx_xfer,
	.functionality	= i2c_imx_func,
};

static int __init i2c_imx_probe(struct platform_device *pdev)
{
	const struct of_device_id *of_id = of_match_device(i2c_imx_dt_ids,
							   &pdev->dev);
	struct imx_i2c *i2c_imx;
	struct resource *res;
	struct imxi2c_platform_data *pdata = pdev->dev.platform_data;
	struct pinctrl *pinctrl;
	void __iomem *base;
	void __iomem *iomux_base;
	int irq, ret, det_ret;
	unsigned int timeout_ms, clock_free_mode, enable_clock_free_after_block;
	unsigned int slave_delay, slave_delay_address;

	dev_dbg(&pdev->dev, "<%s>\n", __func__);

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		dev_err(&pdev->dev, "can't get device resources\n");
		return -ENOENT;
	}
	irq = platform_get_irq(pdev, 0);
	if (irq < 0) {
		dev_err(&pdev->dev, "can't get irq number\n");
		return -ENOENT;
	}

	base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(base))
		return PTR_ERR(base);
#ifdef CONFIG_ARCH_MXC
	iomux_base = devm_ioremap_nocache(&pdev->dev, 0x020E0000UL, 0x4000);
	if (IS_ERR(iomux_base))
		return PTR_ERR(iomux_base);
#endif /* CONFIG_ARCH_MXC */

	i2c_imx = devm_kzalloc(&pdev->dev, sizeof(struct imx_i2c),
				GFP_KERNEL);
	if (!i2c_imx) {
		dev_err(&pdev->dev, "can't allocate interface\n");
		return -ENOMEM;
	}

	if (of_id)
		pdev->id_entry = of_id->data;
	i2c_imx->devtype = pdev->id_entry->driver_data;

	/* Setup i2c_imx driver structure */
	strlcpy(i2c_imx->adapter.name, pdev->name, sizeof(i2c_imx->adapter.name));
	i2c_imx->adapter.owner		= THIS_MODULE;
	i2c_imx->adapter.algo		= &i2c_imx_algo;
	i2c_imx->adapter.dev.parent	= &pdev->dev;
	i2c_imx->adapter.nr		= pdev->id;
	i2c_imx->adapter.dev.of_node	= pdev->dev.of_node;
	i2c_imx->base			= base;
	i2c_imx->iomux_base		= iomux_base;
	i2c_imx->core_base_address	= (int)res->start;

#ifdef CONFIG_ARCH_MXC
	/* Setup bus-recovery */
	i2c_imx->bus_recovery_info.recover_bus = i2c_imx_recover_bus;
	i2c_imx->adapter.bus_recovery_info = &i2c_imx->bus_recovery_info;
#endif

	/* Setup i2c_imx delay feature structure, per default it is deactivated */
	i2c_imx->slave_delay = 0;
	i2c_imx->slave_delay_address = 0xFF;

	pinctrl = devm_pinctrl_get_select_default(&pdev->dev);
	if (IS_ERR(pinctrl)) {
		dev_err(&pdev->dev, "can't get/select pinctrl\n");
		return PTR_ERR(pinctrl);
	}

	/* Get I2C clock */
	i2c_imx->clk = devm_clk_get(&pdev->dev, NULL);
	if (IS_ERR(i2c_imx->clk)) {
		dev_err(&pdev->dev, "can't get I2C clock\n");
		return PTR_ERR(i2c_imx->clk);
	}

	/* Request IRQ */
	ret = devm_request_irq(&pdev->dev, irq, i2c_imx_isr, 0,
				pdev->name, i2c_imx);
	if (ret) {
		dev_err(&pdev->dev, "can't claim irq %d\n", irq);
		return ret;
	}

	/* Init queue */
	init_waitqueue_head(&i2c_imx->queue);

	/* Set up adapter data */
	i2c_set_adapdata(&i2c_imx->adapter, i2c_imx);

	/* Set up clock divider */
	i2c_imx->bitrate = IMX_I2C_BIT_RATE;
	ret = of_property_read_u32(pdev->dev.of_node,
				   "clock-frequency", &i2c_imx->bitrate);
	if (ret < 0 && pdata && pdata->bitrate)
		i2c_imx->bitrate = pdata->bitrate;
	i2c_imx_set_clk(i2c_imx);

	/* Obtain transfer timeout from device tree */
	timeout_ms = IMX_I2C_TIMEOUT_MS;
	ret = of_property_read_u32(pdev->dev.of_node,
				   "timeout-ms", &timeout_ms);
	i2c_imx->timeout_jiffies = (timeout_ms * HZ) / 1000;

	/* Set up chip registers to defaults */
	writeb(0, i2c_imx->base + IMX_I2C_I2CR);
	writeb(0, i2c_imx->base + IMX_I2C_I2SR);

	/* Enable I2C controller's clock */
	i2c_imx_set_clk(i2c_imx);
	clk_prepare_enable(i2c_imx->clk);
	writeb(i2c_imx->ifdr, i2c_imx->base + IMX_I2C_IFDR);
	writeb(0, i2c_imx->base + IMX_I2C_I2SR);
	/* Wait controller to be stable */
	udelay(50);

	/* Add I2C adapter */
	ret = i2c_add_numbered_adapter(&i2c_imx->adapter);
	if (ret < 0) {
		dev_err(&pdev->dev, "registration failed\n");
		return ret;
	}

	of_i2c_register_devices(&i2c_imx->adapter);

	/* Set up platform driver data */
	platform_set_drvdata(pdev, i2c_imx);
#ifdef CONFIG_ARCH_MXC
	/* Determine i2c pin configuration for bus clockfree */
	i2c_imx->enable_clock_free = 0;

	i2c_imx->clock_delay = I2C_DELAY_TIME;

	if (of_machine_is_compatible("fsl,imx6dl"))
		det_ret = i2c_imxdl_determine_iomux_config(i2c_imx);
	else if (of_machine_is_compatible("fsl,imx6q"))
		det_ret = i2c_imxq_determine_iomux_config(i2c_imx);
	else
		dev_err(&i2c_imx->adapter.dev, "bus clockfree cpu not supported\n");

	if (det_ret < 0) {
		dev_err(&i2c_imx->adapter.dev, "bus clockfree NOT enabled\n");
	} else {
		/* Obtain i2c clock free mode from device tree */
		timeout_ms = IMX_I2C_TIMEOUT_MS;
		ret = of_property_read_u32(pdev->dev.of_node,
					   "clock-free-mode", &clock_free_mode);
		if (ret < 0) {
			i2c_imx->enable_clock_free = 1;
			dev_info(&i2c_imx->adapter.dev, "configuration key 'clock-free-mode' is missing using default value, mode %d\n", i2c_imx->enable_clock_free);
		} else {
			i2c_imx->enable_clock_free = clock_free_mode;
		}

		dev_info(&i2c_imx->adapter.dev, "bus clockfree enabled, mode %d\n", i2c_imx->enable_clock_free);
	}

	ret = of_property_read_u32(pdev->dev.of_node,
				   "clock-free-after-block", &enable_clock_free_after_block);
	if (ret < 0)
		i2c_imx->enable_clock_free_after_block = 0;
	else
		i2c_imx->enable_clock_free_after_block = enable_clock_free_after_block;

	dev_info(&i2c_imx->adapter.dev, "bus clockfree after bus blocked detected %s\n",
									(i2c_imx->enable_clock_free_after_block ? "enabled" : "disabled"));

	ret = gpio_request(i2c_imx->i2c_gpio_setup.i2c_gpio_scl, DRIVER_NAME);
	if (ret) {
		dev_err(&i2c_imx->adapter.dev, "i2c_imx_set_gpio gpio.request failed scl.gpio = %d\n", i2c_imx->i2c_gpio_setup.i2c_gpio_scl);
		i2c_imx->enable_clock_free = 0;
	}
	ret |= gpio_request(i2c_imx->i2c_gpio_setup.i2c_gpio_sda, DRIVER_NAME);
	if (ret) {
		dev_err(&i2c_imx->adapter.dev, "i2c_imx_set_gpio gpio.request failed sda.gpio = %d\n", i2c_imx->i2c_gpio_setup.i2c_gpio_sda);
		i2c_imx->enable_clock_free = 0;
	}

	if (i2c_imx->enable_clock_free > 0)
		i2c_imx_bus_clock_free(i2c_imx);

	/* Setup i2c_imx delay feature structure, per default it is deactivated */
	ret = of_property_read_u32(pdev->dev.of_node,
				   "stop-start-minimum-time", &slave_delay);
	if (ret < 0)
		i2c_imx->slave_delay = 0;
	else
		i2c_imx->slave_delay = slave_delay;

	ret = of_property_read_u32(pdev->dev.of_node,
				   "stop-start-minimum-time-slave-address", &slave_delay_address);
	if (ret < 0)
		i2c_imx->slave_delay_address = 0xFF;
	else
		i2c_imx->slave_delay_address = slave_delay_address;

	dev_info(&i2c_imx->adapter.dev, "minimum delay(%d us) between stop and start for slave 0x%02X %s\n",
									i2c_imx->slave_delay, i2c_imx->slave_delay_address,
									(i2c_imx->slave_delay ? "enabled" : "disabled"));

#endif /* CONFIG_ARCH_MXC */

	dev_dbg(&i2c_imx->adapter.dev, "claimed irq %d\n", irq);
	dev_dbg(&i2c_imx->adapter.dev, "device resources from 0x%x to 0x%x\n",
		res->start, res->end);
	dev_dbg(&i2c_imx->adapter.dev, "allocated %d bytes at 0x%x\n",
		resource_size(res), res->start);
	dev_dbg(&i2c_imx->adapter.dev, "adapter name: \"%s\"\n",
		i2c_imx->adapter.name);
	dev_info(&i2c_imx->adapter.dev, "IMX I2C adapter registered\n");

	return 0;   /* Return OK */
}

static int __exit i2c_imx_remove(struct platform_device *pdev)
{
	struct imx_i2c *i2c_imx = platform_get_drvdata(pdev);

	gpio_free(i2c_imx->i2c_gpio_setup.i2c_gpio_scl);
	gpio_free(i2c_imx->i2c_gpio_setup.i2c_gpio_sda);

	/* remove adapter */
	dev_dbg(&i2c_imx->adapter.dev, "adapter removed\n");
	i2c_del_adapter(&i2c_imx->adapter);

	/* Disable i2c controller */
	writeb(0, i2c_imx->base + IMX_I2C_I2CR);
	clk_disable_unprepare(i2c_imx->clk);

	/* setup chip registers to defaults */
	writeb(0, i2c_imx->base + IMX_I2C_IADR);
	writeb(0, i2c_imx->base + IMX_I2C_IFDR);
	writeb(0, i2c_imx->base + IMX_I2C_I2CR);
	writeb(0, i2c_imx->base + IMX_I2C_I2SR);

	return 0;
}

static struct platform_driver i2c_imx_driver = {
	.remove		= __exit_p(i2c_imx_remove),
	.driver	= {
		.name	= DRIVER_NAME,
		.owner	= THIS_MODULE,
		.of_match_table = i2c_imx_dt_ids,
	},
	.id_table	= imx_i2c_devtype,
};

static int __init i2c_adap_imx_init(void)
{
	return platform_driver_probe(&i2c_imx_driver, i2c_imx_probe);
}
subsys_initcall(i2c_adap_imx_init);

static void __exit i2c_adap_imx_exit(void)
{
	platform_driver_unregister(&i2c_imx_driver);
}
module_exit(i2c_adap_imx_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Darius Augulis");
MODULE_DESCRIPTION("I2C adapter driver for IMX I2C bus");
MODULE_ALIAS("platform:" DRIVER_NAME);

