/*
 * SDIO function control.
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
#include <sdioemb/sdio_csr.h>
#include "sdio_internal.h"

/* Could use timeout value in CIS (on 1.1 cards)? */
#define IO_EN_TIMEOUT_MS 5000

/* The time to wait for a reset to clear when reenabling a
 * function. */
#define RESET_TIMEOUT_MS 200

static int wait_for_io_ready(struct sdioemb_dev *fdev, uint8_t val)
{
    uint8_t bit = 1 << fdev->function;
    uint8_t io_rdy;
    unsigned long end;
    int ret;

    end = os_current_time_ms() + IO_EN_TIMEOUT_MS;
    for (;;) {
        ret = sdioemb_f0_read8(fdev, SDIO_CCCR_IO_READY, &io_rdy);
		if (ret)
            return ret;
		if ((io_rdy & bit) == val)
            return 0;
		if (os_time_after(os_current_time_ms(), end))
            return -ETIMEDOUT;
        os_sleep_ms(10);
    }
}

/**
 * Enable the function.
 *
 * The function's I/O Enable bit is set and I/O Ready is polled until
 * it is set.
 *
 * Callable from: thread context.
 *
 * @param fdev  the SDIO device to enable.
 *
 * @return 0 on success; -ve on error:
 *         -ETIMEDOUT - time out waiting for I/O Ready to be set,
 *         -EIO or -ETIMEDOUT - a register access failed.
 *
 * @ingroup fdriver
 */
int sdioemb_enable_function(struct sdioemb_dev *fdev)
{
    struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;
    uint8_t bit = 1 << fdev->function;
    uint8_t io_en;
    int ret;

    os_mutex_lock(&slotp->card_mutex);

    ret = sdioemb_f0_read8(fdev, SDIO_CCCR_IO_EN, &io_en);
	if (ret)
        goto out_unlock;
    io_en |= bit;
    ret = sdioemb_f0_write8(fdev, SDIO_CCCR_IO_EN, io_en);
	if (ret)
        goto out_unlock;

    /* No need to hold the lock while waiting for I/O Ready. */
    os_mutex_unlock(&slotp->card_mutex);

    return wait_for_io_ready(fdev, bit);

  out_unlock:
    os_mutex_unlock(&slotp->card_mutex);
    return ret;
}

/**
 * Disable the function.
 *
 * The function's I/O Enable bit is cleared.
 *
 * Callable from: thread context.
 *
 * @param fdev  the SDIO device to disable.
 *
 * @return 0 on success; -ve on error:
 *         -EIO or -ETIMEDOUT - a register access failed.
 *
 * @ingroup fdriver
 */
int sdioemb_disable_function(struct sdioemb_dev *fdev)
{
    struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;
    uint8_t bit = 1 << fdev->function;
    uint8_t io_en;
    int ret;

    os_mutex_lock(&slotp->card_mutex);

    ret = sdioemb_f0_read8(fdev, SDIO_CCCR_IO_EN, &io_en);
	if (ret < 0)
        goto out_unlock;
    io_en &= ~bit;
    ret = sdioemb_f0_write8(fdev, SDIO_CCCR_IO_EN, io_en);
	if (ret < 0)
        goto out_unlock;

    /* No need to hold the lock while waiting for I/O Ready. */
    os_mutex_unlock(&slotp->card_mutex);

    return wait_for_io_ready(fdev, 0);

  out_unlock:
    os_mutex_unlock(&slotp->card_mutex);
    return ret;
}

/**
 * Reenable a function on a CSR card.
 *
 * This reenables a function that was disabled due to a watchdog (or
 * similar) reset.
 *
 * @param fdev the SDIO function to reenable.
 *
 * @ingroup fdriver
 *
 * @see [CS-122272-SP] CSPI Specification, section 6.
 */
int sdioemb_reenable_csr_function(struct sdioemb_dev *fdev)
{
    uint8_t bit = 1 << fdev->function;
    uint8_t io_en;
    int timeout = RESET_TIMEOUT_MS;
    int ret;

    /*
     * Write the function's enable bit to Extended I/O Enable.
     *
     * The register must be read and the bit checked as the enable bit
     * will remain cleared if the function is still held in reset.
     */
    while (timeout) {
        io_en = bit;
        ret = sdioemb_f0_write8(fdev, SDIO_CSR_EXT_IO_EN, io_en);
		if (ret)
            return ret;

        ret = sdioemb_f0_read8(fdev, SDIO_CSR_EXT_IO_EN, &io_en);
		if (ret)
            return ret;
		if (io_en & bit)
            return wait_for_io_ready(fdev, bit);

        os_sleep_ms(10);
        timeout -= 10;
    }
    return -ETIMEDOUT;
}

/**
 * Set a function's block size without taking the card mutex.
 *
 * @see sdioemb_set_block_size()
 */
int sdio_func_set_block_size(struct sdioemb_dev *fdev, uint16_t blksz)
{
    int ret;

    if (blksz == 0) {
        blksz = fdev->max_blocksize < 512 ? fdev->max_blocksize : 512;
		if (sdioemb_max_block_size && blksz > sdioemb_max_block_size)
            blksz = sdioemb_max_block_size;
        }

    if (fdev->function != SDIOEMB_UIF_FUNC && blksz != fdev->blocksize) {
        /* Ignore -EINVAL (OUT_OF_RANGE in R5) on the first byte as
		 * the block size may be invalid until both bytes are written. */
        ret = sdioemb_f0_write8(fdev, SDIO_FBR_BLK_SIZE(fdev->function),blksz & 0xff);
		if (ret && ret != -EINVAL)
            return ret;
        ret = sdioemb_f0_write8(fdev, SDIO_FBR_BLK_SIZE(fdev->function)+1, (blksz >> 8) & 0xff);
		if (ret)
            return ret;
        }
    fdev->blocksize = blksz;

    return 0;
}

/**
 * Set a function's block size.
 *
 * The default block size is the largest supported by both the
 * function and the host, with a maximum of 512 to ensure that
 * arbitrarily sized data transfers use the optimal (least) number of
 * commands.
 *
 * A driver may call this to override the default block size set by
 * the core. This can be used to set a block size greater than the
 * maximum that reported by the card; it is the driver's
 * responsibility to ensure it uses a value that the card supports.
 *
 * Callable from: thread context.
 *
 * @param fdev  the SDIO device.
 * @param blksz new block size or 0 to use the default.
 *
 * @return 0 on success; -ve on error:
 *         -EIO or -ETIMEDOUT - a register access failed.
 *
 * @ingroup fdriver
 */
int sdioemb_set_block_size(struct sdioemb_dev *fdev, uint16_t blksz)
{
    struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;
    int ret;

    os_mutex_lock(&slotp->card_mutex);
    ret = sdio_func_set_block_size(fdev, blksz);
    os_mutex_unlock(&slotp->card_mutex);

    return ret;
}


void sdioemb_active_function(struct sdioemb_dev * fdev)
{
   struct sdioemb_dev_priv *fdevp = fdev->priv;
   struct sdioemb_slot *slot = fdevp->slot;
   struct sdioemb_slot_priv *slotp = slot->priv;
   os_int_status_t istate;

   os_spinlock_lock_intsave(&slotp->lock, &istate);
   slotp->active |= (1 << fdev->function);
   os_spinlock_unlock_intrestore(&slotp->lock, &istate);
}

/**
 * Set the function as idle.
 *
 * When all functions are idle the SD bus will be idled.
 *
 * Functions are set as active (non-idle) when a command is started.
 *
 * @param fdev the SDIO device to set as idle.
 *
 * @see slot_driver::idle_bus.
 *
 * @ingroup fdriver
 */
void sdioemb_idle_function(struct sdioemb_dev *fdev)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;
    bool do_idle = false;

    os_int_status_t istate;

    os_spinlock_lock_intsave(&slotp->lock, &istate);

    slotp->active &= ~(1 << fdev->function);
    if ((!(slotp->active & 0xFE)) && (slotp->can_idle))
        do_idle = true;

    os_spinlock_unlock_intrestore(&slotp->lock, &istate);

    if (do_idle)
        slot_idle(slot);
}

/**
 * Limit the bus frequency supported by a function.
 *
 * slotp->card_mutex must be held.
 *
 * @see sdioemb_set_max_bus_freq
 */
void sdio_func_set_max_bus_freq(struct sdioemb_dev *fdev, int max_freq, bool force)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;
    int freq;
    int f;

    if(max_freq > slotp->max_card_freq) {
        max_freq = slotp->max_card_freq;
    }

    if(max_freq == SDIO_CLOCK_FREQ_UHS_SPD)
    {
        freq = max_freq;
    }
    else
    {
        if (max_freq == SDIOEMB_BUS_FREQ_DEFAULT)
        {
            /* Set Default Frequency to 50MHz (HIGH SPEED),
               if UHS supported by Card */
            if(slotp->max_card_freq > SDIO_CLOCK_FREQ_HIGH_SPD)
            {
                max_freq = SDIO_CLOCK_FREQ_HIGH_SPD;
            }
            else max_freq = slotp->max_card_freq;
        }
        freq = slotp->max_card_freq;
    }
    fdevp->max_freq = max_freq;

    /* The force flag allows the limit to override
     * stricter limits set in other functions.
     * Only the UIF debug tool should be allowed
     * to override like this
     */
    if (!force) {
        for (f = 0; f < SDIOEMB_MAX_FUNCTIONS; f++)
        {
            if (slotp->functions[f]) {
                fdevp = slotp->functions[f]->priv;
                if (fdevp->max_freq != 0 && fdevp->max_freq < freq)
                    freq = fdevp->max_freq;
            }
        }
    }
    else {
        freq = max_freq;
    }
    slot_set_max_bus_freq(slot, freq);
}

/**
 * Limit the bus frequency supported by a function.
 *
 * The bus frequency used will be the minimum of:
 *   - the speed reported by the card,
 *   - the maximum the slot can support,
 *   - the value set by this function for any of the card's functions.
 *
 * If the frequency to be used is high speed (> 25 MHz), high speed
 * mode will be enabled on the card.
 *
 * Callable from: thread context.
 *
 * @param fdev     the SDIO device.
 * @param max_freq maximum frequency in Hz, or 0 for the maximum
 *                 reported by the card.
 * @ingroup fdriver
 */
void sdioemb_set_max_bus_freq(struct sdioemb_dev *fdev, int max_freq)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;

    os_mutex_lock(&slotp->card_mutex);
    sdio_func_set_max_bus_freq(fdev, max_freq, false);
    os_mutex_unlock(&slotp->card_mutex);
}

/**
 * Set the bus frequency, ignoring limits imposed by other functions.
 * This should be used with care, only by debug tools
 *
 * The bus frequency used will be the minimum of:
 *   - the speed reported by the card,
 *   - the maximum the slot can support,
 *   - the value set by this function
 *
 * If the frequency to be used is high speed (> 25 MHz), high speed
 * mode will be enabled on the card.
 *
 * Callable from: thread context.
 *
 * @param fdev     the SDIO device.
 * @param max_freq maximum frequency in Hz, or 0 for the maximum
 *                 reported by the card.
 * @ingroup fdriver
 */
void sdioemb_force_max_bus_freq(struct sdioemb_dev *fdev, int max_freq)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;

    os_mutex_lock(&slotp->card_mutex);
    sdio_func_set_max_bus_freq(fdev, max_freq, true);
    os_mutex_unlock(&slotp->card_mutex);
}

/**
 * Set the SDIO bus to 1 bit or 4 bit mode.
 *
 * Callable from: thread context.
 *
 * @param fdev      the SDIO device.
 * @param bus_width the bus width (1 or 4).
 *
 * @return 0 on success (or if the slot is in SPI mode).
 * @return -EINVAL if the slot doesn't support the requested mode.
 * @return -EIO, -ETIMEDOUT if an I/O error occured when writing the
 *         mode to the card.
 *
 * @ingroup fdriver
 */
int sdioemb_set_bus_width(struct sdioemb_dev *fdev, int bus_width)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;
    int ret;

    if (bus_width != 1 && bus_width != 4)
        return -EINVAL;
    if (bus_width > slot->caps.max_bus_width)
        return -EINVAL;
    if ((slot->type != SDIOEMB_SLOT_TYPE_SD) && (slot->type != SDIOEMB_SLOT_TYPE_SDIOV3))
        return 0;

    os_mutex_lock(&slotp->card_mutex);

    ret = slot_set_bus_width(slot, bus_width);

    os_mutex_unlock(&slotp->card_mutex);

    return ret;
}
