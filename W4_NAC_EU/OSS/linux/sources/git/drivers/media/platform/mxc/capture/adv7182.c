/*
 * Copyright 2005-2014 Freescale Semiconductor, Inc. All Rights Reserved.
 */

/*
 * The code contained herein is licensed under the GNU General Public
 * License. You may obtain a copy of the GNU General Public License
 * Version 2 or later at the following locations:
 *
 * http://www.opensource.org/licenses/gpl-license.html
 * http://www.gnu.org/copyleft/gpl.html
 */

/*!
 * @file adv7182.c
 *
 * @brief Analog Device ADV7182 video decoder functions
 *
 * @ingroup Camera
 */

#include <linux/clk.h>
#include <linux/delay.h>

#include <linux/device.h>
#include <linux/i2c.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>
#include <linux/regulator/consumer.h>
#include <media/v4l2-chip-ident.h>
#include <media/v4l2-int-device.h>
#include "mxc_v4l2_capture.h"

static int adv7182_probe(struct i2c_client *adapter,
			 const struct i2c_device_id *id);
static int adv7182_detach(struct i2c_client *client);

static const struct i2c_device_id adv7182_id[] = {
	{"adv7182", 0},
	{},
};

MODULE_DEVICE_TABLE(i2c, adv7182_id);

static struct i2c_driver adv7182_i2c_driver = {
	.driver = {
		   .owner = THIS_MODULE,
		   .name = "adv7182",
		   },
	.probe = adv7182_probe,
	.remove = adv7182_detach,
	.id_table = adv7182_id,
};

/*!
 * Maintains the information on the current state of the sensor.
 */
struct sensor {
	struct sensor_data sen;
	v4l2_std_id std_id;
	int allways_powered;
	int simplified_powerup;
	int pwn_gpio;
	int rst_gpio;

	struct mutex mutex; 
	struct mutex sensormutex;
};

/*! List of input video formats supported. The video formats is corresponding
 * with v4l2 id in video_fmt_t
 */
typedef enum {
	ADV7182_NTSC = 0,	/*!< Locked on (M) NTSC video signal. */
	ADV7182_PAL,		/*!< (B, G, H, I, N)PAL video signal. */
	ADV7182_NOT_LOCKED,	/*!< Not locked on a signal. */
} video_fmt_idx;

/*! Number of video standards supported (including 'not locked' signal). */
#define ADV7182_STD_MAX		(ADV7182_PAL + 1)

/*! Video format structure. */
typedef struct {
	int v4l2_id;		/*!< Video for linux ID. */
	char name[16];		/*!< Name (e.g., "NTSC", "PAL", etc.) */
	u16 raw_width;		/*!< Raw width. */
	u16 raw_height;		/*!< Raw height. */
	u16 active_width;	/*!< Active width. */
	u16 active_height;	/*!< Active height. */
} video_fmt_t;

/*! Description of video formats supported.
 *
 *  PAL: raw=720x625, active=720x576.
 *  NTSC: raw=720x525, active=720x480.
 */
static video_fmt_t video_fmts[] = {
	{			/*! NTSC */
	 .v4l2_id = V4L2_STD_NTSC,
	 .name = "NTSC",
	 .raw_width = 720,	/* SENS_FRM_WIDTH */
	 .raw_height = 525,	/* SENS_FRM_HEIGHT */
	 .active_width = 720,	/* ACT_FRM_WIDTH plus 1 */
	 .active_height = 480,	/* ACT_FRM_WIDTH plus 1 */
	 },
	{			/*! (B, G, H, I, N) PAL */
	 .v4l2_id = V4L2_STD_PAL,
	 .name = "PAL",
	 .raw_width = 720,
	 .raw_height = 625,
	 .active_width = 720,
	 .active_height = 576,
	 },
	{			/*! Unlocked standard */
	 .v4l2_id = V4L2_STD_ALL,
	 .name = "Autodetect",
	 .raw_width = 720,
	 .raw_height = 625,
	 .active_width = 720,
	 .active_height = 576,
	 },
};

/*!* Standard index of ADV7182. */
static video_fmt_idx video_idx = ADV7182_PAL;

/*! @brief This mutex is used to provide mutual exclusion.
 *
 *  Create a mutex that can be used to provide mutually exclusive
 *  read/write access to the globally accessible data structures
 *  and variables that were defined above.
 */

#define IF_NAME                    "adv7182"
#define ADV7182_INPUT_CTL              0x00	/* Input Control */
#define ADV7182_OUTPUT_CTL             0x03	/* Output Control */
#define ADV7182_OUTPUT_CTL_EXT         0x04	/* Output Control, Extended */
#define ADV7182_CONTRAST               0x08	/* Contrast */
#define ADV7182_BRIGHTNESS             0x0a	/* Brightness */
#define ADV7182_HUE                    0x0b	/* Hue */
#define ADV7182_DEFAULT_Y              0x0c
#define ADV7182_DEFAULT_C              0x0d
#define ADV7182_ADI_CONTROL_1          0x0e
#define ADV7182_ADI_CONTROL_2          0x1d
#define ADV7182_PWR_MNG                0x0f     /* Power Management */
#define ADV7182_STATUS_1               0x10	/* Status #1 */
#define ADV7182_IDENT                  0x11	/* IDENT */
#define ADV7182_STATUS_2               0x12	/* Status #2 */
#define ADV7182_STATUS_3               0x13	/* Status #3 */
#define ADV7182_SHAPING_FILTER_CTL_1   0x17
#define ADV7182_VSYNC_FIELD_CTL_1      0x31	/* VSYNC Field Control #1 */
#define ADV7182_MANUAL_WIN_CTL         0x3d	/* Manual Window Control */
#define ADV7182_RAW_STATUS_3           0x49
#define ADV7182_UNKNOWN_52             0x52
#define ADV7182_UNKNOWN_5A             0x5a
#define ADV7182_UNKNOWN_5F             0x5f
#define ADV7182_ADC_SWITCH_3           0x60
#define ADV7182_VDP_OUTPUT_SEL         0x9c
#define ADV7182_UNKNOWN_B6             0xb6
#define ADV7182_UNKNOWN_C0             0xc0
#define ADV7182_MIN_MAX_0              0xd9
#define ADV7182_FL_CTL                 0xe0     /* fast lock */
#define ADV7182_SD_SATURATION_CB       0xe3	/* SD Saturation Cb */
#define ADV7182_SD_SATURATION_CR       0xe4	/* SD Saturation Cr */

/* Values for PWR_MNG (0x0F) register */
#define PWR_POWER_DOWN         0x20
#define PWR_POWER_UP           0x00
#define PWR_RESET              0x80

/* supported controls */
/* This hasn't been fully implemented yet.
 * This is how it should work, though. */
static struct v4l2_queryctrl adv7182_qctrl[] = {
	{
	.id = V4L2_CID_BRIGHTNESS,
	.type = V4L2_CTRL_TYPE_INTEGER,
	.name = "Brightness",
	.minimum = 0,		/* check this value */
	.maximum = 255,		/* check this value */
	.step = 1,		/* check this value */
	.default_value = 127,	/* check this value */
	.flags = 0,
	}, {
	.id = V4L2_CID_SATURATION,
	.type = V4L2_CTRL_TYPE_INTEGER,
	.name = "Saturation",
	.minimum = 0,		/* check this value */
	.maximum = 255,		/* check this value */
	.step = 0x1,		/* check this value */
	.default_value = 127,	/* check this value */
	.flags = 0,
	}
};



/***********************************************************************
 * I2C transfert.
 ***********************************************************************/

/*! Read one register from a ADV7182 i2c slave device.
 *
 *  @param *reg		register in the device we wish to access.
 *
 *  @return		       0 if success, an error code otherwise.
 */
static inline int adv7182_read(struct sensor *adv7182_data, u8 reg)
{
	int val;

	mutex_lock(&adv7182_data->sensormutex);
	val = i2c_smbus_read_byte_data(adv7182_data->sen.i2c_client, reg);
	mutex_unlock(&adv7182_data->sensormutex);
	if (val < 0) {
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"%s:read reg error: reg=%2x\n", __func__, reg);
		return -1;
	}
	return val;
}

/*! Write one register of a ADV7182 i2c slave device.
 *
 *  @param *reg		register in the device we wish to access.
 *
 *  @return		       0 if success, an error code otherwise.
 */
static int adv7182_write_reg(struct sensor *adv7182_data, u8 reg, u8 val)
{
	s32 ret;

        mutex_lock(&adv7182_data->sensormutex);
	ret = i2c_smbus_write_byte_data(adv7182_data->sen.i2c_client, reg, val);
        mutex_unlock(&adv7182_data->sensormutex);

	mdelay(1);
	if (ret < 0) {
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"%s:write reg error:reg=%2x,val=%2x\n", __func__,
			reg, val);
		return -1;
	}
	return 0;
}

/*! Read one intmap register from a ADV7182 i2c slave device.
 *
 *  @param *reg		register in the device we wish to access.
 *
 *  @return		       0 if success, an error code otherwise.
 */
static inline int adv7182_read_intmap(struct sensor *adv7182_data, u8 reg)
{
	int retval;

	mutex_lock(&adv7182_data->sensormutex);
	i2c_smbus_write_byte_data(adv7182_data->sen.i2c_client, ADV7182_ADI_CONTROL_1, (0x1<<5));
	retval = i2c_smbus_read_byte_data(adv7182_data->sen.i2c_client, reg);
	i2c_smbus_write_byte_data(adv7182_data->sen.i2c_client, ADV7182_ADI_CONTROL_1, (0x0<<5));
	mutex_unlock(&adv7182_data->sensormutex);
	return retval;
}

/***********************************************************************
 * mxc_v4l2_capture interface.
 ***********************************************************************/

/*!
 * Return attributes of current video standard.
 * Since this device autodetects the current standard, this function also
 * sets the values that need to be changed if the standard changes.
 * There is no set std equivalent function.
 *
 *  @return		None.
 */
static void adv7182_get_std(struct sensor* adv7182_data, v4l2_std_id *std)
{
	int raw_status3, status1;
	int idx;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "In adv7182_get_std\n");

	/* Check SD_V_LOCK */
	raw_status3 = adv7182_read_intmap(adv7182_data, ADV7182_RAW_STATUS_3);

	/* Read the AD_RESULT to get the detected video output standard */
	status1 = adv7182_read(adv7182_data, ADV7182_STATUS_1);

	mutex_lock(&adv7182_data->mutex);

	if(((status1&1)==0)||((raw_status3&2)==0)) {
		*std = V4L2_STD_UNKNOWN;
		idx = ADV7182_NOT_LOCKED;
	}
	else {
		switch((status1>>4)&7) {
		case 0:
		case 1:
			*std = V4L2_STD_NTSC;
			idx = ADV7182_NTSC;
			break;
		case 2:
		case 3:
		case 4:
		case 6:
		default:
			*std = V4L2_STD_PAL;
			idx = ADV7182_PAL;
			break;
		}
	}
	mutex_unlock(&adv7182_data->mutex);

	/* Print out status registers if signal could't locked */
	if ((*std == V4L2_STD_UNKNOWN) &&
	    (printk_ratelimit() ||
	     (adv7182_data->std_id != V4L2_STD_UNKNOWN))) {
		int status3 = adv7182_read(adv7182_data, ADV7182_STATUS_3);
		pr_err("%s: Status1:%02X Raw Status3:%02X Status3:%02X\n",
		       __func__, status1, raw_status3, status3);
	}

	/* This assumes autodetect which this device uses. */
	if (*std != adv7182_data->std_id) {
		video_idx = idx;
		adv7182_data->std_id = *std;
		adv7182_data->sen.pix.width = video_fmts[video_idx].raw_width;
		adv7182_data->sen.pix.height = video_fmts[video_idx].raw_height;
	}
}

/***********************************************************************
 * IOCTL Functions from v4l2_int_ioctl_desc.
 ***********************************************************************/

/*!
 * ioctl_g_ifparm - V4L2 sensor interface handler for vidioc_int_g_ifparm_num
 * s: pointer to standard V4L2 device structure
 * p: pointer to standard V4L2 vidioc_int_g_ifparm_num ioctl structure
 *
 * Gets slave interface parameters.
 * Calculates the required xclk value to support the requested
 * clock parameters in p.  This value is returned in the p
 * parameter.
 *
 * vidioc_int_g_ifparm returns platform-specific information about the
 * interface settings used by the sensor.
 *
 * Called on open.
 */
static int ioctl_g_ifparm(struct v4l2_int_device *s, struct v4l2_ifparm *p)
{
	struct sensor *adv7182_data = s->priv;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "adv7182:ioctl_g_ifparm\n");

	if (s == NULL) {
		pr_err("   ERROR!! no slave device set!\n");
		return -1;
	}

	/* Initialize structure to 0s then set any non-0 values. */
	memset(p, 0, sizeof(*p));
	p->if_type = V4L2_IF_TYPE_BT656; /* This is the only possibility. */
	p->u.bt656.mode = V4L2_IF_TYPE_BT656_MODE_NOBT_8BIT;
	p->u.bt656.nobt_hs_inv = 1;
	p->u.bt656.bt_sync_correct = 1;

	/* ADV7182 has a dedicated clock so no clock settings needed. */

	return 0;
}

/*!
 * Sets the camera power.
 *
 * s  pointer to the camera device
 * on if 1, power is to be turned on.  0 means power is to be turned off
 *
 * ioctl_s_power - V4L2 sensor interface handler for vidioc_int_s_power_num
 * @s: pointer to standard V4L2 device structure
 * @on: power state to which device is to be set
 *
 * Sets devices power state to requrested state, if possible.
 * This is called on open, close, suspend and resume.
 */
static int ioctl_s_power(struct v4l2_int_device *s, int on)
{
	struct sensor *adv7182_data = s->priv;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "adv7182:ioctl_s_power\n");

	if(!adv7182_data->allways_powered) {

		if (on && !adv7182_data->sen.on) {
			if (adv7182_write_reg(adv7182_data, ADV7182_PWR_MNG,
					      PWR_POWER_UP) != 0)
				return -EIO;
		} else if (!on && adv7182_data->sen.on) {
			if (adv7182_write_reg(adv7182_data, ADV7182_PWR_MNG,
					      PWR_POWER_DOWN) != 0)
				return -EIO;
		}
	}

	adv7182_data->sen.on = on;

	return 0;
}

/*!
 * ioctl_g_parm - V4L2 sensor interface handler for VIDIOC_G_PARM ioctl
 * @s: pointer to standard V4L2 device structure
 * @a: pointer to standard V4L2 VIDIOC_G_PARM ioctl structure
 *
 * Returns the sensor's video CAPTURE parameters.
 */
static int ioctl_g_parm(struct v4l2_int_device *s, struct v4l2_streamparm *a)
{
	struct sensor *adv7182_data = s->priv;
	struct v4l2_captureparm *cparm = &a->parm.capture;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "In adv7182:ioctl_g_parm\n");

	switch (a->type) {
	/* These are all the possible cases. */
	case V4L2_BUF_TYPE_VIDEO_CAPTURE:
		pr_debug("   type is V4L2_BUF_TYPE_VIDEO_CAPTURE\n");
		memset(a, 0, sizeof(*a));
		a->type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		cparm->capability = adv7182_data->sen.streamcap.capability;
		cparm->timeperframe = adv7182_data->sen.streamcap.timeperframe;
		cparm->capturemode = adv7182_data->sen.streamcap.capturemode;
		break;

	case V4L2_BUF_TYPE_VIDEO_OUTPUT:
	case V4L2_BUF_TYPE_VIDEO_OVERLAY:
	case V4L2_BUF_TYPE_VBI_CAPTURE:
	case V4L2_BUF_TYPE_VBI_OUTPUT:
	case V4L2_BUF_TYPE_SLICED_VBI_CAPTURE:
	case V4L2_BUF_TYPE_SLICED_VBI_OUTPUT:
		break;

	default:
		pr_debug("ioctl_g_parm:type is unknown %d\n", a->type);
		break;
	}

	return 0;
}

/*!
 * ioctl_s_parm - V4L2 sensor interface handler for VIDIOC_S_PARM ioctl
 * @s: pointer to standard V4L2 device structure
 * @a: pointer to standard V4L2 VIDIOC_S_PARM ioctl structure
 *
 * Configures the sensor to use the input parameters, if possible.  If
 * not possible, reverts to the old parameters and returns the
 * appropriate error code.
 *
 * This driver cannot change these settings.
 */
static int ioctl_s_parm(struct v4l2_int_device *s, struct v4l2_streamparm *a)
{
	struct sensor *adv7182_data = s->priv;
	dev_dbg(&adv7182_data->sen.i2c_client->dev, "In adv7182:ioctl_s_parm\n");

	switch (a->type) {
	/* These are all the possible cases. */
	case V4L2_BUF_TYPE_VIDEO_CAPTURE:
	case V4L2_BUF_TYPE_VIDEO_OUTPUT:
	case V4L2_BUF_TYPE_VIDEO_OVERLAY:
	case V4L2_BUF_TYPE_VBI_CAPTURE:
	case V4L2_BUF_TYPE_VBI_OUTPUT:
	case V4L2_BUF_TYPE_SLICED_VBI_CAPTURE:
	case V4L2_BUF_TYPE_SLICED_VBI_OUTPUT:
		break;

	default:
		pr_debug("   type is unknown - %d\n", a->type);
		break;
	}

	return 0;
}

/*!
 * ioctl_g_fmt_cap - V4L2 sensor interface handler for ioctl_g_fmt_cap
 * @s: pointer to standard V4L2 device structure
 * @f: pointer to standard V4L2 v4l2_format structure
 *
 * Returns the sensor's current pixel format in the v4l2_format
 * parameter.
 */
static int ioctl_g_fmt_cap(struct v4l2_int_device *s, struct v4l2_format *f)
{
	struct sensor *adv7182_data = s->priv;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "adv7182:ioctl_g_fmt_cap\n");

	switch (f->type) {
	case V4L2_BUF_TYPE_VIDEO_CAPTURE:
		pr_debug("   Returning size of %dx%d\n",
			 adv7182_data->sen.pix.width, adv7182_data->sen.pix.height);
		f->fmt.pix = adv7182_data->sen.pix;
		break;

	case V4L2_BUF_TYPE_PRIVATE: {
		v4l2_std_id std;
		adv7182_get_std(adv7182_data, &std);
		f->fmt.pix.pixelformat = (u32)std;
		}
		break;

	default:
		f->fmt.pix = adv7182_data->sen.pix;
		break;
	}

	return 0;
}

/*!
 * ioctl_queryctrl - V4L2 sensor interface handler for VIDIOC_QUERYCTRL ioctl
 * @s: pointer to standard V4L2 device structure
 * @qc: standard V4L2 VIDIOC_QUERYCTRL ioctl structure
 *
 * If the requested control is supported, returns the control information
 * from the video_control[] array.  Otherwise, returns -EINVAL if the
 * control is not supported.
 */
static int ioctl_queryctrl(struct v4l2_int_device *s,
			   struct v4l2_queryctrl *qc)
{
	int i;
	struct sensor *adv7182_data = s->priv;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "adv7182:ioctl_queryctrl\n");

	for (i = 0; i < ARRAY_SIZE(adv7182_qctrl); i++)
		if (qc->id && qc->id == adv7182_qctrl[i].id) {
			memcpy(qc, &(adv7182_qctrl[i]),
				sizeof(*qc));
			return 0;
		}

	return -EINVAL;
}

/*!
 * ioctl_g_ctrl - V4L2 sensor interface handler for VIDIOC_G_CTRL ioctl
 * @s: pointer to standard V4L2 device structure
 * @vc: standard V4L2 VIDIOC_G_CTRL ioctl structure
 *
 * If the requested control is supported, returns the control's current
 * value from the video_control[] array.  Otherwise, returns -EINVAL
 * if the control is not supported.
 */
static int ioctl_g_ctrl(struct v4l2_int_device *s, struct v4l2_control *vc)
{
	int ret = 0;
	struct sensor *adv7182_data = s->priv;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "In adv7182:ioctl_g_ctrl\n");

	switch (vc->id) {
	case V4L2_CID_BRIGHTNESS:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_BRIGHTNESS\n");
		adv7182_data->sen.brightness = adv7182_read(adv7182_data, ADV7182_BRIGHTNESS);
		vc->value = adv7182_data->sen.brightness;
		break;
	case V4L2_CID_CONTRAST:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_CONTRAST\n");
		adv7182_data->sen.contrast = adv7182_read(adv7182_data, ADV7182_CONTRAST);
		vc->value = adv7182_data->sen.contrast;
		break;
	case V4L2_CID_SATURATION:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_SATURATION\n");
		adv7182_data->sen.saturation = adv7182_read(adv7182_data, ADV7182_SD_SATURATION_CB);
		vc->value = adv7182_data->sen.saturation;
		break;
	case V4L2_CID_HUE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_HUE\n");
		adv7182_data->sen.hue = adv7182_read(adv7182_data, ADV7182_HUE);
		vc->value = adv7182_data->sen.hue;
		break;
	case V4L2_CID_AUTO_WHITE_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_AUTO_WHITE_BALANCE\n");
		break;
	case V4L2_CID_DO_WHITE_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_DO_WHITE_BALANCE\n");
		break;
	case V4L2_CID_RED_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_RED_BALANCE\n");
		vc->value = adv7182_data->sen.red;
		break;
	case V4L2_CID_BLUE_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_BLUE_BALANCE\n");
		vc->value = adv7182_data->sen.blue;
		break;
	case V4L2_CID_GAMMA:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_GAMMA\n");
		break;
	case V4L2_CID_EXPOSURE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_EXPOSURE\n");
		vc->value = adv7182_data->sen.ae_mode;
		break;
	case V4L2_CID_AUTOGAIN:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_AUTOGAIN\n");
		break;
	case V4L2_CID_GAIN:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_GAIN\n");
		break;
	case V4L2_CID_HFLIP:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_HFLIP\n");
		break;
	case V4L2_CID_VFLIP:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_VFLIP\n");
		break;
	default:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   Default case\n");
		vc->value = 0;
		ret = -EPERM;
		break;
	}

	return ret;
}

/*!
 * ioctl_s_ctrl - V4L2 sensor interface handler for VIDIOC_S_CTRL ioctl
 * @s: pointer to standard V4L2 device structure
 * @vc: standard V4L2 VIDIOC_S_CTRL ioctl structure
 *
 * If the requested control is supported, sets the control's current
 * value in HW (and updates the video_control[] array).  Otherwise,
 * returns -EINVAL if the control is not supported.
 */
static int ioctl_s_ctrl(struct v4l2_int_device *s, struct v4l2_control *vc)
{
	int retval = 0;
	u8 tmp;
	struct sensor *adv7182_data = s->priv;

	dev_dbg(&adv7182_data->sen.i2c_client->dev, "In adv7182:ioctl_s_ctrl\n");

	switch (vc->id) {
	case V4L2_CID_BRIGHTNESS:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_BRIGHTNESS\n");
		tmp = vc->value;
		adv7182_write_reg(adv7182_data, ADV7182_BRIGHTNESS, tmp);
		adv7182_data->sen.brightness = vc->value;
		break;
	case V4L2_CID_CONTRAST:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_CONTRAST\n");
		tmp = vc->value;
		adv7182_write_reg(adv7182_data, ADV7182_CONTRAST, tmp);
		adv7182_data->sen.contrast = vc->value;
		break;
	case V4L2_CID_SATURATION:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_SATURATION\n");
		tmp = vc->value;
		adv7182_write_reg(adv7182_data, ADV7182_SD_SATURATION_CB, tmp);
		adv7182_write_reg(adv7182_data, ADV7182_SD_SATURATION_CR, tmp);
		adv7182_data->sen.saturation = vc->value;
		break;
	case V4L2_CID_HUE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_HUE\n");
		tmp = vc->value;
		adv7182_write_reg(adv7182_data, ADV7182_HUE, tmp);
		adv7182_data->sen.hue = vc->value;
		break;
	case V4L2_CID_AUTO_WHITE_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_AUTO_WHITE_BALANCE\n");
		break;
	case V4L2_CID_DO_WHITE_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_DO_WHITE_BALANCE\n");
		break;
	case V4L2_CID_RED_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_RED_BALANCE\n");
		break;
	case V4L2_CID_BLUE_BALANCE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_BLUE_BALANCE\n");
		break;
	case V4L2_CID_GAMMA:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_GAMMA\n");
		break;
	case V4L2_CID_EXPOSURE:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_EXPOSURE\n");
		break;
	case V4L2_CID_AUTOGAIN:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_AUTOGAIN\n");
		break;
	case V4L2_CID_GAIN:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_GAIN\n");
		break;
	case V4L2_CID_HFLIP:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_HFLIP\n");
		break;
	case V4L2_CID_VFLIP:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   V4L2_CID_VFLIP\n");
		break;
	case V4L2_CID_INPUT:
		switch(vc->value) {
		case V4L2_SENSOR_INPUT_DCVBS0:
			adv7182_write_reg(adv7182_data, ADV7182_INPUT_CTL, 0x0e);
			break;
		case V4L2_SENSOR_INPUT_DCVBS1:
			adv7182_write_reg(adv7182_data, ADV7182_INPUT_CTL, 0x0f);
			break;
		}
		adv7182_data->sen.input = vc->value;
		break;
	default:
		dev_dbg(&adv7182_data->sen.i2c_client->dev,
			"   Default case\n");
		retval = -EPERM;
		break;
	}

	return retval;
}

/*!
 * ioctl_enum_framesizes - V4L2 sensor interface handler for
 *			   VIDIOC_ENUM_FRAMESIZES ioctl
 * @s: pointer to standard V4L2 device structure
 * @fsize: standard V4L2 VIDIOC_ENUM_FRAMESIZES ioctl structure
 *
 * Return 0 if successful, otherwise -EINVAL.
 */
static int ioctl_enum_framesizes(struct v4l2_int_device *s,
				 struct v4l2_frmsizeenum *fsize)
{
	if (fsize->index >= 1)
		return -EINVAL;

	fsize->discrete.width = video_fmts[video_idx].active_width;
	fsize->discrete.height  = video_fmts[video_idx].active_height;

	return 0;
}

/*!
 * ioctl_g_chip_ident - V4L2 sensor interface handler for
 *			VIDIOC_DBG_G_CHIP_IDENT ioctl
 * @s: pointer to standard V4L2 device structure
 * @id: pointer to int
 *
 * Return 0.
 */
static int ioctl_g_chip_ident(struct v4l2_int_device *s, int *id)
{
	((struct v4l2_dbg_chip_ident *)id)->match.type =
					V4L2_CHIP_MATCH_I2C_DRIVER;
	strcpy(((struct v4l2_dbg_chip_ident *)id)->match.name,
						"adv7182_decoder");
	((struct v4l2_dbg_chip_ident *)id)->ident = V4L2_IDENT_ADV7182;

	return 0;
}

/*!
 * ioctl_init - V4L2 sensor interface handler for VIDIOC_INT_INIT
 * @s: pointer to standard V4L2 device structure
 */
static int ioctl_init(struct v4l2_int_device *s)
{
	struct sensor *adv7182_data = s->priv;
	dev_dbg(&adv7182_data->sen.i2c_client->dev, "In adv7182:ioctl_init\n");
	return 0;
}

/*!
 * ioctl_dev_init - V4L2 sensor interface handler for vidioc_int_dev_init_num
 * @s: pointer to standard V4L2 device structure
 *
 * Initialise the device when slave attaches to the master.
 */
static int ioctl_dev_init(struct v4l2_int_device *s)
{
	struct sensor *adv7182_data = s->priv;
	dev_dbg(&adv7182_data->sen.i2c_client->dev, "adv7182:ioctl_dev_init\n");
	return 0;
}

/*!
 * This structure defines all the ioctls for this module.
 */
static struct v4l2_int_ioctl_desc adv7182_ioctl_desc[] = {

	{vidioc_int_dev_init_num, (v4l2_int_ioctl_func*)ioctl_dev_init},

	/*!
	 * Delinitialise the dev. at slave detach.
	 * The complement of ioctl_dev_init.
	 */
/*	{vidioc_int_dev_exit_num, (v4l2_int_ioctl_func *)ioctl_dev_exit}, */

	{vidioc_int_s_power_num, (v4l2_int_ioctl_func*)ioctl_s_power},
	{vidioc_int_g_ifparm_num, (v4l2_int_ioctl_func*)ioctl_g_ifparm},
/*	{vidioc_int_g_needs_reset_num,
				(v4l2_int_ioctl_func *)ioctl_g_needs_reset}, */
/*	{vidioc_int_reset_num, (v4l2_int_ioctl_func *)ioctl_reset}, */
	{vidioc_int_init_num, (v4l2_int_ioctl_func*)ioctl_init},

	/*!
	 * VIDIOC_ENUM_FMT ioctl for the CAPTURE buffer type.
	 */
/*	{vidioc_int_enum_fmt_cap_num,
				(v4l2_int_ioctl_func *)ioctl_enum_fmt_cap}, */

	/*!
	 * VIDIOC_TRY_FMT ioctl for the CAPTURE buffer type.
	 * This ioctl is used to negotiate the image capture size and
	 * pixel format without actually making it take effect.
	 */
/*	{vidioc_int_try_fmt_cap_num,
				(v4l2_int_ioctl_func *)ioctl_try_fmt_cap}, */

	{vidioc_int_g_fmt_cap_num, (v4l2_int_ioctl_func*)ioctl_g_fmt_cap},

	/*!
	 * If the requested format is supported, configures the HW to use that
	 * format, returns error code if format not supported or HW can't be
	 * correctly configured.
	 */
/*	{vidioc_int_s_fmt_cap_num, (v4l2_int_ioctl_func *)ioctl_s_fmt_cap}, */

	{vidioc_int_g_parm_num, (v4l2_int_ioctl_func*)ioctl_g_parm},
	{vidioc_int_s_parm_num, (v4l2_int_ioctl_func*)ioctl_s_parm},
	{vidioc_int_queryctrl_num, (v4l2_int_ioctl_func*)ioctl_queryctrl},
	{vidioc_int_g_ctrl_num, (v4l2_int_ioctl_func*)ioctl_g_ctrl},
	{vidioc_int_s_ctrl_num, (v4l2_int_ioctl_func*)ioctl_s_ctrl},
	{vidioc_int_enum_framesizes_num,
				(v4l2_int_ioctl_func *) ioctl_enum_framesizes},
	{vidioc_int_g_chip_ident_num,
				(v4l2_int_ioctl_func *)ioctl_g_chip_ident},
};

/***********************************************************************
 * I2C client and driver.
 ***********************************************************************/

static inline void adv7182_hardware_reset(struct sensor *adv7182_data)
{
	/* adv reset */
	gpio_set_value(adv7182_data->rst_gpio, 0);

	/* adv power down */
	gpio_set_value(adv7182_data->pwn_gpio, 0);
	msleep(5);

	/* adv power up */
	gpio_set_value(adv7182_data->pwn_gpio, 1);
	msleep(5);

	/* adv disable reset */
	gpio_set_value(adv7182_data->rst_gpio, 1);
	msleep(5);
}

/*
 * The following functions are extracted/extrapolated from, both
 * 1) ADV7182CUST-VER.5.0.txt entry "05_CVBS DIFFERENTIAL FAST SWITCH":
 *    "FAST SWITCH CVBS Differential In Ain1,2, YPbPr Out"
 *    dated December 2014.
 * and
 * 2) "ADV7182 RSD_revC.pdf": Register Settings Recommendations Revision C
 *    dated December 2014.
 * These are available at https://ez.analog.com/docs/DOC-2633
 */

/*
 * Performs a software reset, currently unused as GPIO lines are being
 * used for a hardware reset.
 */
#ifdef UNUSED
static void adv7182_software_reset(struct sensor *adv7182_data)
{
	/* Reset ADV7182 */
	adv7182_write_reg(adv7182_data, ADV7182_PWR_MNG, PWR_RESET);

	msleep(10);
}
#endif

/*
 * Sets input to differential CVBS.
 * The cvbs argument toggles between input1/2 and input3/4.
 */
static void adv7182_input_select_diff_cvbs(struct sensor *adv7182_data,
					   int cvbs)
{
	/* INSEL =unconnected input [INSEL Switch] */
	adv7182_write_reg(adv7182_data, ADV7182_INPUT_CTL, 0x10);

	if (!cvbs)
		/* INSEL = CVBS_P in on Ain 1, CVBS_N in on Ain2 */
		adv7182_write_reg(adv7182_data, ADV7182_INPUT_CTL, 0x0E);
	else
		adv7182_write_reg(adv7182_data, ADV7182_INPUT_CTL, 0x0F);
}

/*
 * Needs to be run immediately after setting input select.
 */
static void adv7182_current_clamp_reset(struct sensor *adv7182_data)
{
	/* ADI Required Write  */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_1, 0x80);

	/* Reset Current Clamp Circuitry [step1]  */
	adv7182_write_reg(adv7182_data, ADV7182_VDP_OUTPUT_SEL, 0x00);

	/* Reset Current Clamp Circuitry [step2]  */
	adv7182_write_reg(adv7182_data, ADV7182_VDP_OUTPUT_SEL, 0xFF);

	/* Enter User Sub Map */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_1, 0x00);
}

/*
 *
 */
static void adv7182_diff_cvbs_common_mode_clamp_setup(struct sensor
						      *adv7182_data)
{
	/* ADI Required Write [common mode clamp setup] */
	adv7182_write_reg(adv7182_data, ADV7182_UNKNOWN_5A, 0x90);

	/* ADI Required Write [common mode clamp setup] */
	adv7182_write_reg(adv7182_data, ADV7182_ADC_SWITCH_3, 0xA0);

	/* Force common mode clamps on for 25 ms */
	msleep(25);

	/* ADI Required Writes [common mode clamp setup] */
	adv7182_write_reg(adv7182_data, ADV7182_ADC_SWITCH_3, 0xB0);
}

/*
 * Set front end bias to differential CVBS.
 */
static void adv7182_diff_cvbs_analog_frontend_bias(struct sensor *adv7182_data)
{
	/* Diff_CVBS AFE IBIAS   */
	adv7182_write_reg(adv7182_data, ADV7182_UNKNOWN_52, 0xC0);
}

/*
 * Documented analog front-end setup routine for differential CVBS.
 */
static void adv7182_diff_cvbs_analog_frontend_setup(struct sensor
						    *adv7182_data)
{
	/* SHA gain for Div4 */
	adv7182_write_reg(adv7182_data, ADV7182_UNKNOWN_5F, 0xA8);

	/* ADI Required Writes */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_1, 0x80);

	/* ADI Required Writes [differential CVBS required write] */
	adv7182_write_reg(adv7182_data, ADV7182_UNKNOWN_B6, 0x08);

	/* ADI Required Writes [differential CVBS required write] */
	adv7182_write_reg(adv7182_data, ADV7182_UNKNOWN_C0, 0xA0);

	/* Enter User Sub Map [Fast Switch] */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_1, 0x00);
}

/*
 *
 */
static void adv7182_cvbs_fast_switch_enable(struct sensor *adv7182_data)
{
	/* ADI Required Writes */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_1, 0x80);

	/* ADI Required Write [Fast Switch] */
	adv7182_write_reg(adv7182_data, ADV7182_MIN_MAX_0, 0x44);

	/* Enter User Sub Map 2 [Fast Switch] */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_1, 0x40);

	/* Enable Fast Switch Mode [Fast Switch] */
	adv7182_write_reg(adv7182_data, ADV7182_FL_CTL, 0x01);

	/* Enter User Sub Map [Fast Switch] */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_1, 0x00);
}

/*
 * Enable chroma shaping filter 1.
 */
static void adv7182_cvbs_chroma_shaping_filter_mode(struct sensor
						    *adv7182_data)
{
	/* Select SH1 */
	adv7182_write_reg(adv7182_data, ADV7182_SHAPING_FILTER_CTL_1, 0x41);
}

/*
 * Select crystal instead of oscillator as the clock input.
 */
static void adv7182_clock_input_crystal(struct sensor *adv7182_data)
{
	/* Enable ADV7182 for 28_63636MHz crystal  */
	adv7182_write_reg(adv7182_data, ADV7182_STATUS_3, 0x00);
}

/*
 *
 */
static void adv7182_digital_pads_power_up(struct sensor *adv7182_data)
{
	/* Enable Pixel & Sync output drivers */
	adv7182_write_reg(adv7182_data, ADV7182_OUTPUT_CTL, 0x0C);

	/* Power-up INTRQ, HS & VS pads */
	adv7182_write_reg(adv7182_data, ADV7182_OUTPUT_CTL_EXT, 0x07);

	/* Enable LLC output driver [ADV7182 writes finished] */
	adv7182_write_reg(adv7182_data, ADV7182_ADI_CONTROL_2, 0x40);
}

/*
 *
 */
static void adv7182_initialize(struct sensor *adv7182_data,
			       int cvbs, int bgnd_y, int bgnd_c)
{

	/* reset adv7182 by optimal or simplified powerup sequence */
	if (adv7182_data->simplified_powerup) {
#ifdef UNUSED
		adv7182_software_reset(adv7182_data);
#endif
	} else
		adv7182_hardware_reset(adv7182_data);

	/*
	 * The following set of writes now follows the procedure as
	 * recommended by Analog Devices. Apart from setting the clock input,
	 * this was moved a few writes up to not break the digital pads power
	 * up routine.
	 */

	/*  Exit Power Down Mode */
	adv7182_write_reg(adv7182_data, ADV7182_PWR_MNG, PWR_POWER_UP);
	mdelay(10);

	adv7182_diff_cvbs_analog_frontend_bias(adv7182_data);

	adv7182_input_select_diff_cvbs(adv7182_data, cvbs);

	adv7182_current_clamp_reset(adv7182_data);

	adv7182_diff_cvbs_common_mode_clamp_setup(adv7182_data);

	adv7182_diff_cvbs_analog_frontend_setup(adv7182_data);

	adv7182_cvbs_fast_switch_enable(adv7182_data);

	adv7182_cvbs_chroma_shaping_filter_mode(adv7182_data);

	adv7182_clock_input_crystal(adv7182_data);

	adv7182_digital_pads_power_up(adv7182_data);

	if (bgnd_y >= 0)
		adv7182_write_reg(adv7182_data, ADV7182_DEFAULT_Y, bgnd_y);
	if (bgnd_c >= 0)
		adv7182_write_reg(adv7182_data, ADV7182_DEFAULT_C, bgnd_c);
}

/*! ADV7182 I2C attach function.
 *
 *  @param *adapter	struct i2c_adapter *.
 *
 *  @return		Error code indicating success or failure.
 */

/*!
 * ADV7182 I2C probe function.
 * Function set in i2c_driver struct.
 * Called by insmod.
 *
 *  @param *adapter	I2C adapter descriptor.
 *
 *  @return		Error code indicating success or failure.
 */
static int adv7182_probe(struct i2c_client *client,
			 const struct i2c_device_id *id)
{
	int rev_id;
	int ret = 0;
	u32 cvbs = 0;
	struct pinctrl *pinctrl;
	struct device *dev = &client->dev;
	struct sensor *adv7182_data;
	struct v4l2_int_device *adv7182_int_device;
	struct v4l2_int_slave *adv7182_int_slave;
	int bgnd_y = -1;
	int bgnd_c = -1;

	adv7182_data = kzalloc(sizeof(struct sensor), GFP_KERNEL);
	if(adv7182_data==0) goto adv7182_probe_out0;

	adv7182_int_device = kzalloc(sizeof(struct v4l2_int_device), GFP_KERNEL);
	if(adv7182_int_device==0) goto adv7182_probe_out1;

	adv7182_int_slave = kzalloc(sizeof(struct v4l2_int_device), GFP_KERNEL);
	if(adv7182_int_slave==0) goto adv7182_probe_out2;

	printk(KERN_ERR"DBG sensor data is at %p\n", adv7182_data);

	/* ov5640 pinctrl */
	pinctrl = devm_pinctrl_get_select_default(dev);
	if (IS_ERR(pinctrl)) {
		dev_err(dev, "setup pinctrl failed\n");
		ret = PTR_ERR(pinctrl);
		goto adv7182_probe_out3;
	}

	ret = of_property_read_u32(dev->of_node, "simplified-powerup",
				   &adv7182_data->simplified_powerup);
	if (ret)
		adv7182_data->simplified_powerup = 0;

	if (!adv7182_data->simplified_powerup) {
		/*
		* The ADV7182 should be started by the "optimal power-up
		* sequence" by power-up with a delay 3.3V supply, 1.8V supply,
		* PWRDWN pin and RESET pin.
		* pwn-gpios (PWRDWN) and rst-gpios (RESET) needs to be defined
		* in DTS.
		*/

		/* request power down pin */
		adv7182_data->pwn_gpio = of_get_named_gpio(dev->of_node,
							   "pwn-gpios", 0);
		if (!gpio_is_valid(adv7182_data->pwn_gpio)) {
			dev_err(dev, "invalid pwn-gpios\n");
			return -ENODEV;
		}
		ret = devm_gpio_request_one(dev, adv7182_data->pwn_gpio,
					   GPIOF_OUT_INIT_LOW, "adv7182_pwdn");
		if (ret < 0)
			return ret;

		/* request reset pin */
		adv7182_data->rst_gpio = of_get_named_gpio(dev->of_node,
							   "rst-gpios", 0);
		if (!gpio_is_valid(adv7182_data->rst_gpio)) {
			dev_err(dev, "invalid rst-gpios\n");
			return -EINVAL;
		}
		ret = devm_gpio_request_one(dev, adv7182_data->rst_gpio,
					   GPIOF_OUT_INIT_LOW, "adv7182_reset");
		if (ret < 0)
			return ret;

		adv7182_data->sen.io_init = (void *) adv7182_hardware_reset;
		dev_dbg(dev, "using optimal powerup strategy\n");
	} else
		dev_dbg(dev, "using simplified powerup strategy\n");

	/* Set initial values for the sensor struct. */
	mutex_init(&adv7182_data->mutex);
	mutex_init(&adv7182_data->sensormutex);
	adv7182_data->sen.i2c_client = client;
	adv7182_data->sen.streamcap.timeperframe.denominator = 30;
	adv7182_data->sen.streamcap.timeperframe.numerator = 1;
	adv7182_data->std_id = V4L2_STD_ALL;
	video_idx = ADV7182_NOT_LOCKED;
	adv7182_data->sen.pix.width = video_fmts[video_idx].raw_width;
	adv7182_data->sen.pix.height = video_fmts[video_idx].raw_height;
	adv7182_data->sen.pix.pixelformat = V4L2_PIX_FMT_UYVY;  /* YUV422 */
	adv7182_data->sen.pix.priv = 1;  /* 1 is used to indicate TV in */
	adv7182_data->sen.on = true;

	adv7182_data->sen.sensor_clk = devm_clk_get(dev, "csi_mclk");
	if (IS_ERR(adv7182_data->sen.sensor_clk)) {
		dev_err(dev, "get mclk failed\n");
		ret = PTR_ERR(adv7182_data->sen.sensor_clk);
		goto adv7182_probe_out3;
	}

	ret = of_property_read_u32(dev->of_node, "mclk",
					&adv7182_data->sen.mclk);
	if (ret) {
		dev_err(dev, "mclk frequency is invalid\n");
		goto adv7182_probe_out3;
	}

	ret = of_property_read_u32(
		dev->of_node, "mclk_source",
		(u32 *) &(adv7182_data->sen.mclk_source));
	if (ret) {
		dev_err(dev, "mclk_source invalid\n");
		goto adv7182_probe_out3;
	}

	ret = of_property_read_u32(dev->of_node, "csi_id",
					&(adv7182_data->sen.csi));
	if (ret) {
		dev_err(dev, "csi_id invalid\n");
		goto adv7182_probe_out3;
	}

	clk_prepare_enable(adv7182_data->sen.sensor_clk);

	dev_dbg(&adv7182_data->sen.i2c_client->dev,
		"%s:adv7182 probe i2c address is 0x%02X\n",
		__func__, adv7182_data->sen.i2c_client->addr);

	ret = of_property_read_u32(dev->of_node, "cvbs", &(cvbs));
	if (ret) {
		dev_err(dev, "cvbs setting is not found\n");
		cvbs = 0;
	}

	ret = of_property_read_u32(dev->of_node, "allways-powered",
				   &adv7182_data->allways_powered);

	/*
	 * Enable allways-powered per default
	 * because the power-down mode of the adv7182 is unreliable.
	 * After several powerdown/powerup cycles the adv7182 is in an
	 * undetermined state. Only a reset together with a complete new
	 * initialization will recover from this state.
	 */
	if (ret) {
		dev_err(dev, "allways-powered setting is not found\n");
		adv7182_data->allways_powered = 1;
	}

	of_property_read_u32(dev->of_node, "bgnd-y", &bgnd_y);
	of_property_read_u32(dev->of_node, "bgnd-c", &bgnd_c);

	adv7182_initialize(adv7182_data, cvbs, bgnd_y, bgnd_c);

	/*! Read the revision ID of the tvin chip */
	rev_id = adv7182_read(adv7182_data, ADV7182_IDENT);
	dev_dbg(dev,
		"%s:Analog Device adv7%2X0 detected!\n", __func__, rev_id);

	adv7182_int_slave->ioctls = adv7182_ioctl_desc;
	adv7182_int_slave->num_ioctls = ARRAY_SIZE(adv7182_ioctl_desc);

	pr_debug("   type is %d (expect %d)\n",
		 adv7182_int_device->type, v4l2_int_type_slave);
	pr_debug("   num ioctls is %d\n",
		 adv7182_int_device->u.slave->num_ioctls);

	/* This function attaches this structure to the /dev/video0 device.
	 * The pointer in priv points to the adv7182_data structure here.*/
	adv7182_int_device->module = THIS_MODULE,
	strcpy(adv7182_int_device->name, "adv7182");
	adv7182_int_device->type = v4l2_int_type_slave,
	adv7182_int_device->u.slave = adv7182_int_slave,
	adv7182_int_device->priv = adv7182_data;
	ret = v4l2_int_device_register(adv7182_int_device);
	i2c_set_clientdata(client, adv7182_int_device);

	clk_disable_unprepare(adv7182_data->sen.sensor_clk);

	return ret;

adv7182_probe_out3:
	kfree(adv7182_int_slave);

adv7182_probe_out2:
	kfree(adv7182_int_device);

adv7182_probe_out1:
	kfree(adv7182_data);

adv7182_probe_out0:
	return ret;
}

/*!
 * ADV7182 I2C detach function.
 * Called on rmmod.
 *
 *  @param *client	struct i2c_client*.
 *
 *  @return		Error code indicating success or failure.
 */
static int adv7182_detach(struct i2c_client *client)
{
	struct v4l2_int_device *adv7182_int_device = i2c_get_clientdata(client);
	struct v4l2_int_slave *adv7182_int_slave = adv7182_int_device->u.slave;
	struct sensor *adv7182_data = adv7182_int_device->priv;

	dev_dbg(&adv7182_data->sen.i2c_client->dev,
		"%s:Removing %s video decoder @ 0x%02X from adapter %s\n",
		__func__, IF_NAME, client->addr << 1, client->adapter->name);

	/* Power down via i2c */
	adv7182_write_reg(adv7182_data, ADV7182_PWR_MNG, PWR_POWER_DOWN);

	v4l2_int_device_unregister(adv7182_int_device);

	kfree(adv7182_int_slave);
	kfree(adv7182_int_device);
	kfree(adv7182_data);

	return 0;
}

/*!
 * ADV7182 init function.
 * Called on insmod.
 *
 * @return    Error code indicating success or failure.
 */
static __init int adv7182_init(void)
{
	u8 err = 0;

	pr_debug("In adv7182_init\n");

	/* Tells the i2c driver what functions to call for this driver. */
	err = i2c_add_driver(&adv7182_i2c_driver);
	if (err != 0)
		pr_err("%s:driver registration failed, error=%d\n",
			__func__, err);

	return err;
}

/*!
 * ADV7182 cleanup function.
 * Called on rmmod.
 *
 * @return   Error code indicating success or failure.
 */
static void __exit adv7182_clean(void)
{
	pr_debug("In adv7182_clean\n");
	i2c_del_driver(&adv7182_i2c_driver);
}

module_init(adv7182_init);
module_exit(adv7182_clean);

MODULE_AUTHOR("Freescale Semiconductor");
MODULE_DESCRIPTION("Anolog Device ADV7182 video decoder driver");
MODULE_LICENSE("GPL");
