/*
 * Slot driver management.
 *
 * Copyright (c) 2006-2015 The Linux Foundation. All rights reserved.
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
#include "sdio_config.h"
#include "sdio_internal.h"

#ifdef OS_TRACE_INCLUDE_TMH
#include "sdio_slot.tmh"
#endif

/*
 * A list of registered slots is kept so that: sdioemb_slot_unregister()
 * can be called with an unregistered slot; and the slot's position in
 * the slot list is the slot ID.
 */
struct sdioemb_slot *registered_slots[SDIOEMB_SLOTS_MAX];

/*
 * Add slot to registered slot list.
 */
static int slot_add(struct sdioemb_slot *slot)
{
    int i;

    os_mutex_lock(&sdio_core_mutex);
    for (i = 0; i < SDIOEMB_SLOTS_MAX; i++) {
        if (registered_slots[i] == NULL) {
            registered_slots[i] = slot;
            slot->priv->id = i;
            break;
        }
    }
    os_mutex_unlock(&sdio_core_mutex);

    if (i == SDIOEMB_SLOTS_MAX) {
        return -EINVAL;
    }
    return 0;
}

/*
 * Remove slot from registered slot list.
 */
static int slot_del(struct sdioemb_slot *slot)
{
    int i;

    os_mutex_lock(&sdio_core_mutex);
    for (i = 0; i < SDIOEMB_SLOTS_MAX; i++) {
        if (registered_slots[i] == slot) {
            registered_slots[i] = NULL;
            break;
        }
    }
    os_mutex_unlock(&sdio_core_mutex);

    if (i == SDIOEMB_SLOTS_MAX) {
        return -EINVAL;
    }
    return 0;
}

/**
 * Allocate and initialize and SDIO slot driver structure.
 *
 * Callable from: thread context.
 *
 * @param drv_data_size size of slot driver's drv_data.
 *
 * @return the allocated structure; or NULL if no memory could be
 * allocated.
 *
 * @ingroup sdriver
 */
struct sdioemb_slot *sdioemb_slot_alloc(size_t drv_data_size)
{
    struct sdioemb_slot *slot;
    struct sdioemb_slot_priv *slotp;

    slot = os_alloc(sizeof(struct sdioemb_slot)
                    + sizeof(struct sdioemb_slot_priv)
                    + drv_data_size);
    if (!slot)
        return NULL;

    slotp = slot->priv = (struct sdioemb_slot_priv *)&slot[1];
    slot->drv_data = (uint8_t *)slot->priv + sizeof(struct sdioemb_slot_priv);

    os_spinlock_init(&slotp->lock);
    os_mutex_init(&slotp->card_mutex);

    /* Sensible defaults for some capabilities. */
    slot->caps.max_bus_freq = SDIO_CLOCK_FREQ_NORMAL_SPD;

    return slot;
}

/**
 * Free a slot_driver allocated with sdioemb_slot_alloc().
 *
 * Callable from: thread context.
 *
 * @param slot the slot driver to free.
 *
 * @ingroup sdriver
 */
void sdioemb_slot_free(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    sdio_event_log_deinit(slot);
    os_mutex_destroy(&slotp->card_mutex);
    os_spinlock_destroy(&slotp->lock);
    os_free(slot);
}


/**
 * Register a slot driver with the SDIO layer.
 *
 * Callable from: thread context.
 *
 * @param slot the slot driver to register.
 *
 * @return 0 on success; -ve on error: -ENOMEM - maximum number of
 * slots are already registered.
 *
 * @see SDIOEMB_SLOTS_MAX
 *
 * @ingroup sdriver
 */
int sdioemb_slot_register(struct sdioemb_slot *slot)
{
    int ret;

    ret = slot_add(slot);
    if (ret < 0)
        return ret;

    if (!slot->name[0]) {
        snprintf(slot->name, sizeof(slot->name), "slot%d", slot->priv->id);
    }

    sdio_event_log_init(slot);

    ret = sdio_card_detect_init(slot);
    if (ret) {
        slot_del(slot);
        sdio_event_log_deinit(slot);
        return ret;
    }

    os_trace_info("registered slot '%s'", slot->name);

    return 0;
}

/**
 * Unregister a slot driver from the SDIO layer.
 *
 * Callable from: thread context.
 *
 * @param slot the slot driver to unregister.
 *
 * @ingroup sdriver
 */
void sdioemb_slot_unregister(struct sdioemb_slot *slot)
{
    if (slot_del(slot) < 0) {
        return;
    }
    os_trace_info("unregister slot '%s'", slot->name);

    sdio_card_detect_exit(slot);
}


/**
 * Set the slot to an idle (low power) mode.
 *
 * This turns off (or reduces) the SDCLK.  Because some controllers
 * cannot detect interrupts if SDCLK is off when in 4-bit mode we set
 * the controller to 1 bit mode.
 *
 * @param slot the slot to idle.
 *
 * @see slot_active().
 */
void slot_idle(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    if (slotp->is_active) {
        slot->set_bus_width(slot, 1);
        slotp->is_active = false;
        slot_set_bus_freq(slot, SDIOEMB_BUS_FREQ_IDLE);
    }
}

/**
 * Set the slot to an active (operational) mode.
 *
 * This restores the bus width of the controller and restores the
 * configured SDCLK frequency.
 *
 * @param slot the slot to activate.
 *
 * @see slot_idle().
 */
static void slot_active(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    if (!slotp->is_active) {
        slot->set_bus_width(slot, slot->bus_width);
        slotp->is_active = true;
    }
    /* Always try setting the SDCLK frequency in case a frequency
     * change request was deferred.  See slot_set_max_bus_freq(). */
    slot_set_bus_freq(slot, slot->clock_freq);
    slot->clock_freq = slotp->current_clock_freq;
}

/**
 * Start a command after setting the bus to the active frequency (if necessary).
 *
 * @param slot the slot to perform the command.
 * @param cmd  the command to start.
 */
void slot_start_cmd(struct sdioemb_slot *slot, struct sdioemb_cmd *cmd)
{
    int ret, retry;

    cmd->status = SDIOEMB_CMD_IN_PROGRESS;
    sdio_event_log(slot, SDIOEMB_EVENT_CMD, cmd);

    slot_active(slot);

    ret = slot->start_cmd(slot, cmd);
    if(ret == SDIOEMB_TUNING_CMD_IN_PROGRESS)
    {
        for(retry = 0; retry<10; retry++)
        {
            /* Re Tuning In Progess, try sending cmd again later */
            os_trace_info("Retune CMD's in progress, busy, try again\n");
            os_sleep_ms(100);
            ret = slot->start_cmd(slot, cmd);
            if(ret != SDIOEMB_TUNING_CMD_IN_PROGRESS)
                break;
        }
        if(retry == 10)
        {
            os_trace_err("Retune CMD sequence didnot complete!!!\n");
            cmd->status = SDIOEMB_CMD_ERR_OTHER;
            sdioemb_cmd_complete(slot, cmd);
        }
    }
    if (ret < 0) {
        cmd->status = SDIOEMB_CMD_ERR_NO_CARD;
        sdioemb_cmd_complete(slot, cmd);
    }
}

/**
 * Set the maximum bus frequency for this slot.
 *
 * High speed mode is enabled (or disabled) on the card if required.
 *
 * @param slot the slot.
 * @param max_freq maximum bus frequency in Hz.
 */
void slot_set_max_bus_freq(struct sdioemb_slot *slot, int freq)
{
    struct sdioemb_slot_priv *slotp = slot->priv;
    struct sdioemb_dev *f0 = slotp->functions[0];

    if(slotp->supports_ultra_high_speed && slot->caps.uhs) {
        if((freq <= SDIO_CLOCK_FREQ_NORMAL_SPD) && (slotp->supports_uhs_SDR12)){
            if(sdioemb_force_uhs_sdr25) {
                os_trace_info("freq = %d, But Forcing UHS Mode to SDR25",freq);
                sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_UHS_SDR25);
            }
            else {
                os_trace_info("Setting CCCR for 25MHZ SDR12");
                sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_UHS_SDR12);
            }
        }
        else if((freq <= SDIO_CLOCK_FREQ_HIGH_SPD) && (slotp->supports_uhs_SDR25)){
            os_trace_info("Setting CCCR for 50MHZ SDR25");
            sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_UHS_SDR25);
        }
        else if((freq <= SDIO_CLOCK_FREQ_UHS_SPD) && (slotp->supports_uhs_SDR50)) {
            if(sdioemb_force_uhs_sdr25) {
                os_trace_info("freq = %d, But Forcing UHS Mode to SDR25",freq);
                sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_UHS_SDR25);
            }
            else {
                os_trace_info("Setting CCCR for 100MHZ SDR50");
                sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_UHS_SDR50);
            }
        }
        else if((freq > SDIO_CLOCK_FREQ_UHS_SPD) && (slotp->supports_uhs_SDR104)) {
            if(sdioemb_force_uhs_sdr25) {
                os_trace_info("freq = %d, But Forcing UHS Mode to SDR25",freq);
                sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_UHS_SDR25);
            }
            else {
                os_trace_info("Setting CCCR for 208MHZ SDR104");
                sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_UHS_SDR104);
            }
        }
        sdioemb_idle_function(f0);
    }
    else if (slotp->supports_high_speed) {
        if (freq > SDIO_CLOCK_FREQ_NORMAL_SPD
            && slot->clock_freq <= SDIO_CLOCK_FREQ_NORMAL_SPD) {
            sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, SDIO_CCCR_HIGH_SPEED_EHS);
        }
        else if (freq <= SDIO_CLOCK_FREQ_NORMAL_SPD
            && slot->clock_freq > SDIO_CLOCK_FREQ_NORMAL_SPD) {
            sdioemb_f0_write8(f0, SDIO_CCCR_HIGH_SPEED, 0x00);
        }
        sdioemb_idle_function(f0);
    }

    sdio_event_log(slot, SDIOEMB_EVENT_CLOCK_FREQ, freq);

    /*
     * To reduce power consumption on the card we reduce the clock
     * immediately and defer increases until the next command.
     */
    if (freq < slot->clock_freq) {
        slot_set_bus_freq(slot, freq);
        slot->clock_freq = slotp->current_clock_freq;
    } else {
        slot->clock_freq = freq;
    }
}

/**
 * Set the bus frequency.
 *
 * @param slot the slot to perform the command.
 * @param freq frequence value.
 */
void slot_set_bus_freq(struct sdioemb_slot *slot, int freq)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    /* set clock rate and start it if it isn't already running at the
     * correct speed. */

    if (slotp->current_clock_freq != freq) {
        if (slot->set_bus_freq != NULL) {
            slotp->current_clock_freq = slot->set_bus_freq(slot, freq);
            sdio_event_log(slot, SDIOEMB_EVENT_CLOCK_FREQ_SET, slotp->current_clock_freq);
        }
    }
}


/**
 * Set a slot's bus width.
 *
 * The requested width is set on both the host and the card.
 *
 * @param slot the slot.
 * @param bus_width the new bus width.
 *
 * @return 0 on success
 * @return -ve on failure.
 */
int slot_set_bus_width(struct sdioemb_slot *slot, int bus_width)
{
    struct sdioemb_slot_priv *slotp = slot->priv;
    struct sdioemb_dev *f0 = slotp->functions[0];
    int ret;
    uint8_t bus_iface_cntl;

    ret = sdioemb_f0_read8(f0, SDIO_CCCR_BUS_IFACE_CNTL, &bus_iface_cntl);
    if (ret < 0) {
        goto out;
    }
    if (bus_width == 4) {
        bus_iface_cntl |= SDIO_CCCR_BUS_IFACE_CNTL_4BIT_BUS;
    } else {
        bus_iface_cntl &= ~SDIO_CCCR_BUS_IFACE_CNTL_4BIT_BUS;
    }
    ret = sdioemb_f0_write8(f0, SDIO_CCCR_BUS_IFACE_CNTL, bus_iface_cntl);
    if (ret < 0) {
        goto out;
    }

    if (slot->set_bus_width) {
        ret = slot->set_bus_width(slot, bus_width);
        if (ret < 0) {
            goto out;
        }
    }

  out:
    sdioemb_idle_function(f0);
    if (ret < 0) {
        /* Try to recover from errors by restoring the old bus width. */
        if (slot->set_bus_width) {
            slot->set_bus_width(slot, slot->bus_width);
        }
    } else {
        slot->bus_width = bus_width;
    }
    return ret;
}
