/*
 * Linux kernel module support.
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
#include <linux/module.h>
#include <linux/device.h>
#include <sdioemb/version.h>

#include "../core/sdio_internal.h"
#include <csr_sdio.h>
#include <csr_sdio_lib.h>

int sdioemb_card_poll_interval_ms = 500;
module_param_named(card_poll_interval, sdioemb_card_poll_interval_ms, int, 0644);
MODULE_PARM_DESC(card_poll_interval, "interval (in ms) between card detect polls");

int sdioemb_max_bus_freq;
module_param_named(max_bus_freq, sdioemb_max_bus_freq, int, 0444);
MODULE_PARM_DESC(max_bus_freq, "maximum bus frequency (in Hz), or 0 for card's maximum");

uint16_t sdioemb_max_block_size;
module_param_named(max_block_size, sdioemb_max_block_size, ushort, 0444);
MODULE_PARM_DESC(max_block_size, "maximum block size, or 0 for the card's maximum");

int sdioemb_allow_idle = 1;
module_param_named(allow_idle, sdioemb_allow_idle, int, 0644);
MODULE_PARM_DESC(allow_idle, "Allow SDIO controller idle state");

int sdioemb_force_uhs_sdr25;
module_param_named(force_uhs_sdr25, sdioemb_force_uhs_sdr25, int, 0444);
MODULE_PARM_DESC(force_uhs_sdr25, "Always Force UHS Modes to SDR25,(0 = disable, 1 = enable),Default disabled");

#if SDIOEMB_DEBUG_DATA_BUFFER_LEN > 0
module_param_named(debug_event_log_data_len, sdioemb_debug_event_log_data_len, uint, 0644);
MODULE_PARM_DESC(debug_event_log_data_len, "length of data to log from each command with data");
#endif

#define SDIOEMB_EXPORT_SYM EXPORT_SYMBOL

SDIOEMB_EXPORT_SYM(sdioemb_driver_register);
SDIOEMB_EXPORT_SYM(sdioemb_driver_unregister);
SDIOEMB_EXPORT_SYM(sdioemb_set_block_size);
SDIOEMB_EXPORT_SYM(sdioemb_set_max_bus_freq);
SDIOEMB_EXPORT_SYM(sdioemb_force_max_bus_freq);
SDIOEMB_EXPORT_SYM(sdioemb_set_bus_width);
SDIOEMB_EXPORT_SYM(sdioemb_enable_function);
SDIOEMB_EXPORT_SYM(sdioemb_disable_function);
SDIOEMB_EXPORT_SYM(sdioemb_reenable_csr_function);
SDIOEMB_EXPORT_SYM(sdioemb_idle_function);
SDIOEMB_EXPORT_SYM(sdioemb_interrupt_enable);
SDIOEMB_EXPORT_SYM(sdioemb_interrupt_disable);
SDIOEMB_EXPORT_SYM(sdioemb_interrupt_acknowledge);
SDIOEMB_EXPORT_SYM(sdioemb_cis_get_tuple);

SDIOEMB_EXPORT_SYM(sdioemb_read8);
SDIOEMB_EXPORT_SYM(sdioemb_read16);
SDIOEMB_EXPORT_SYM(sdioemb_write8);
SDIOEMB_EXPORT_SYM(sdioemb_write16);
SDIOEMB_EXPORT_SYM(sdioemb_f0_read8);
SDIOEMB_EXPORT_SYM(sdioemb_f0_write8);
SDIOEMB_EXPORT_SYM(sdioemb_read);
SDIOEMB_EXPORT_SYM(sdioemb_write);

SDIOEMB_EXPORT_SYM(sdioemb_slot_alloc);
SDIOEMB_EXPORT_SYM(sdioemb_slot_free);
SDIOEMB_EXPORT_SYM(sdioemb_slot_register);
SDIOEMB_EXPORT_SYM(sdioemb_slot_unregister);
SDIOEMB_EXPORT_SYM(sdioemb_card_inserted);
SDIOEMB_EXPORT_SYM(sdioemb_card_removed);
SDIOEMB_EXPORT_SYM(sdioemb_hard_reset);
SDIOEMB_EXPORT_SYM(sdioemb_interrupt);
SDIOEMB_EXPORT_SYM(sdioemb_cmd_complete);

SDIOEMB_EXPORT_SYM(sdioemb_power_on);
SDIOEMB_EXPORT_SYM(sdioemb_power_off);
SDIOEMB_EXPORT_SYM(sdioemb_suspend);
SDIOEMB_EXPORT_SYM(sdioemb_resume);

/* Only for sdio_uif. */
SDIOEMB_EXPORT_SYM(slot_set_bus_freq);

/* Synergy compatible API. */
SDIOEMB_EXPORT_SYM(CsrSdioFunctionDriverRegister);
SDIOEMB_EXPORT_SYM(CsrSdioFunctionDriverUnregister);
SDIOEMB_EXPORT_SYM(CsrSdioInsertedAcknowledge);
SDIOEMB_EXPORT_SYM(CsrSdioRemovedAcknowledge);
SDIOEMB_EXPORT_SYM(CsrSdioSuspendAcknowledge);
SDIOEMB_EXPORT_SYM(CsrSdioResumeAcknowledge);
SDIOEMB_EXPORT_SYM(CsrSdioFunctionEnable);
SDIOEMB_EXPORT_SYM(CsrSdioFunctionDisable);
SDIOEMB_EXPORT_SYM(CsrSdioInterruptEnable);
SDIOEMB_EXPORT_SYM(CsrSdioInterruptDisable);
SDIOEMB_EXPORT_SYM(CsrSdioInterruptAcknowledge);
SDIOEMB_EXPORT_SYM(CsrSdioBlockSizeSet);
SDIOEMB_EXPORT_SYM(CsrSdioMaxBusClockFrequencySet);
SDIOEMB_EXPORT_SYM(CsrSdioRead8);
SDIOEMB_EXPORT_SYM(CsrSdioRead16);
SDIOEMB_EXPORT_SYM(CsrSdioWrite8);
SDIOEMB_EXPORT_SYM(CsrSdioWrite16);
SDIOEMB_EXPORT_SYM(CsrSdioF0Read8);
SDIOEMB_EXPORT_SYM(CsrSdioF0Write8);
SDIOEMB_EXPORT_SYM(CsrSdioRead);
SDIOEMB_EXPORT_SYM(CsrSdioWrite);
SDIOEMB_EXPORT_SYM(CsrSdioPowerOn);
SDIOEMB_EXPORT_SYM(CsrSdioPowerOff);
SDIOEMB_EXPORT_SYM(CsrSdioHardReset);
SDIOEMB_EXPORT_SYM(CsrSdioFunctionActive);
SDIOEMB_EXPORT_SYM(CsrSdioFunctionIdle);

SDIOEMB_EXPORT_SYM(CsrSdioFunctionReenable);

SDIOEMB_EXPORT_SYM(CsrSdioResultToStatus);
SDIOEMB_EXPORT_SYM(CsrSdioStatusToResult);

struct sdioe_dev {
	struct device dev;
};

struct bus_type sdioe_bus_type = {
	.name   = "sdioemb",
	/* Seems we can we get away with these being NULL since no drivers
	 * are ever added to the bus. */
	.match  = NULL,
	.probe  = NULL,
	.remove = NULL,
};

/*
 * cfg80211_get_drvinfo() refers dev->driver field.
 * This dummy driver is created for that reason.
 */
static struct device_driver sdioe_device_driver = {
	.name   = "sdiodrv",
	.bus    = &sdioe_bus_type,
};

static void sdioe_device_release(struct device *dev)
{
	struct sdioe_dev *sdev = container_of(dev, struct sdioe_dev, dev);

	kfree(sdev);
}

static struct sdioe_dev *sdioe_device_create(struct sdioemb_dev *fdev)
{
	struct sdioemb_slot *slot = fdev->priv->slot;
	struct sdioe_dev    *sdev;

	sdev = kzalloc(sizeof(struct sdioe_dev), GFP_KERNEL);
	if (sdev) {
		dev_set_name(&sdev->dev, "%s.%d", slot->name, fdev->function);
		sdev->dev.parent  = NULL;
		sdev->dev.bus     = &sdioe_bus_type;
		sdev->dev.release = sdioe_device_release;
		sdev->dev.driver = &sdioe_device_driver;
	}
	return sdev;
}

static int sdioemb_linux_add_func(struct sdioemb_slot *slot, struct sdioemb_dev *fdev)
{
	struct sdioe_dev *sdev;
	int              ret = -ENOMEM;
	OS_UNUSED_PARAMETER(slot);

	sdev = sdioe_device_create(fdev);
	if (sdev) {
		ret = device_register(&sdev->dev);
		if (ret < 0)
			kfree(sdev);
		else
			fdev->os_device = &sdev->dev;
	}
	return ret < 0 ? ret : SDIOEMB_ADD_FUNC_NOW;
}

static void sdioemb_linux_del_func(struct sdioemb_slot *slot, struct sdioemb_dev *fdev)
{
	OS_UNUSED_PARAMETER(slot);
	if (fdev->os_device) {
		device_unregister(fdev->os_device);
		fdev->os_device = NULL;
	}
}

int sdioemb_linux_slot_register(struct sdioemb_slot *slot)
{
	slot->notifs.add_function = sdioemb_linux_add_func;
	slot->notifs.del_function = sdioemb_linux_del_func;

	return sdioemb_slot_register(slot);
}
SDIOEMB_EXPORT_SYM(sdioemb_linux_slot_register);

static int __init sdio_init(void)
{
	int err;

	err = bus_register(&sdioe_bus_type);
	if (err)
		return err;

	err = driver_register(&sdioe_device_driver);

	sdio_core_init();
	return 0;
}
module_init(sdio_init);

static void __exit sdio_exit(void)
{
	sdio_core_clean_up();
	driver_unregister(&sdioe_device_driver);
	bus_unregister(&sdioe_bus_type);
}
module_exit(sdio_exit);

MODULE_DESCRIPTION("Embedded SDIO device driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");
MODULE_VERSION(SDIOEMB_RELEASE_STR);
