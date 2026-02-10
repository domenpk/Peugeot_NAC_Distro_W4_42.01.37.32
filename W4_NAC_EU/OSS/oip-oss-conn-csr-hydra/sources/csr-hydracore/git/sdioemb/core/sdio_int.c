/*
 * Card interrupt management.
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
#include "sdio_internal.h"

static void read_int_pending_async(struct sdioemb_slot *slot);

static void sdioemb_interrupt_unmask(struct sdioemb_dev *fdev)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;
    os_int_status_t istate;
    unsigned int_enabled;

    os_spinlock_lock_intsave(&slotp->lock, &istate);

    int_enabled = slotp->int_enabled | (1 << fdev->function);
    if (slotp->int_enabled == 0) {
        slot->enable_card_int(slot);
    }
    slotp->int_enabled = int_enabled;

    os_spinlock_unlock_intrestore(&slotp->lock, &istate);
}

static void sdioemb_interrupt_mask(struct sdioemb_dev *fdev)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;
    os_int_status_t istate;
    unsigned int_enabled;

    os_spinlock_lock_intsave(&slotp->lock, &istate);

    int_enabled = slotp->int_enabled & ~(1 << fdev->function);
    if (int_enabled == 0) {
        slot->disable_card_int(slot);
    }
    slotp->int_enabled = int_enabled;

    os_spinlock_unlock_intrestore(&slotp->lock, &istate);
}

static int sdioemb_interrupt_write_int_en(struct sdioemb_dev *fdev)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;

    if (fdev->function == SDIOEMB_UIF_FUNC) {
        return 0;
    }

    return sdioemb_f0_write8(fdev, SDIO_CCCR_INT_EN,
                             slotp->int_enabled | SDIO_CCCR_INT_EN_MIE);
}


/**
 * Enable SDIO interrupts for a function.
 *
 * Interrupts are enabled by writing the function's enable bit in the
 * Int Enable CCCR register.
 *
 * Callable from: thread context.
 *
 * @param fdev the SDIO function to enable interrupts for.
 *
 * @return 0 on success.
 * @return -ETIMEDOUT or -EIO if the Int Enable register write failed.
 *
 * @ingroup fdriver
 */
int sdioemb_interrupt_enable(struct sdioemb_dev *fdev)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;
    unsigned bit;
    int ret = 0;

    bit = 1 << fdev->function;

    os_mutex_lock(&slotp->card_mutex);

    if (!(slotp->int_enabled & bit)) {
        sdioemb_interrupt_unmask(fdev);
        ret = sdioemb_interrupt_write_int_en(fdev);
        if (ret < 0) {
            sdioemb_interrupt_mask(fdev);
        }
    }

    os_mutex_unlock(&slotp->card_mutex);

    return ret;
}


/**
 * Disable SDIO interrupts for a function.
 *
 * Interrupts are disable by clearing the function's enable bit in the
 * Int Enable CCCR register.
 *
 * Callable from: thread context.
 *
 * @param fdev the SDIO function to disable interrupts for.
 *
 * @return 0 on success.
 * @return -ETIMEDOUT or -EIO if the Int Enable register write failed.
 *
 * @see sdioemb_interrupt_enable().
 *
 * @ingroup fdriver
 */
int sdioemb_interrupt_disable(struct sdioemb_dev *fdev)
{
    struct sdioemb_dev_priv *fdevp = NULL;
    struct sdioemb_slot *slot = NULL;
    struct sdioemb_slot_priv *slotp = NULL;
    unsigned bit;
    int ret = 0;

	fdevp = fdev->priv;
	/*Adding defensive checks*/
	if(fdevp == NULL)
		return ret;
	slot = fdevp->slot;
	if(slot == NULL)
		return ret;
	slotp = slot->priv;
	if(slotp == NULL)
		return ret;

    bit = 1 << fdev->function;

    os_mutex_lock(&slotp->card_mutex);

    if (slotp->int_enabled & bit) {
        sdioemb_interrupt_mask(fdev);
        ret = sdioemb_interrupt_write_int_en(fdev);
    }

    os_mutex_unlock(&slotp->card_mutex);

    return ret;
}

static void read_int_pending_callback(struct sdioemb_cmd *cmd)
{
    struct sdioemb_slot *slot = cmd->priv;
    struct sdioemb_slot_priv *slotp = slot->priv;
    uint8_t int_pending;
    int f;
    int ret;
    os_int_status_t istate;

    ret = sdioemb_read8_result(cmd, &int_pending);
    if (ret < 0) {
        /* Retry failed reads (unless the card has been removed). */
        if (ret != -ENODEV) {
            read_int_pending_async(slot);
        }
        return;
    }

    /* If there is a pending interrupt, allow the userspace
       interface's handler to be called. */
    if (int_pending) {
        int_pending |= 1 << SDIOEMB_UIF_FUNC;
    }

    /*
     * Call the interrupt handlers if the function has a pending
     * interrupt and interrupts are enabled.
     *
     * If no handlers were called, reenable card interrupts in the
     * expectation that the spurious interrupt was transient.
     */
    os_spinlock_lock_intsave(&slotp->lock, &istate);

    slotp->int_not_acked = int_pending & slotp->int_enabled;
    if (slotp->int_not_acked) {
        for (f = 0; f < SDIOEMB_MAX_FUNCTIONS; f++) {
            if (slotp->int_not_acked & (1 << f)) {
                struct sdioemb_dev *fdev = slotp->functions[f];
                fdev->driver->card_int_handler(fdev);
            }
        }
    } else {
        if (slotp->int_enabled) {
            slot->enable_card_int(slot);
        }
    }

    os_spinlock_unlock_intrestore(&slotp->lock, &istate);
}

static void read_int_pending_async(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;
    struct sdioemb_cmd *cmd = &slotp->int_pending_cmd;

    if (slotp->functions[0] == NULL) {
        return;
    }

    sdioemb_read8_prepare(slotp->functions[0], SDIO_CCCR_INT_PENDING, cmd);

    cmd->callback = read_int_pending_callback;
    cmd->priv = slot;

    sdioemb_start_cmd(slotp->functions[0], cmd);
}

/**
 * Notify the SDIO layer that the card interrupt is asserted.
 *
 * Callable from: interrupt context.
 *
 * @param slot the slot with the asserted interrupt.
 *
 * @ingroup sdriver
 */
void sdioemb_interrupt(struct sdioemb_slot *slot)
{
    struct sdioemb_slot_priv *slotp = slot->priv;

    sdio_event_log(slot, SDIOEMB_EVENT_CARD_INT, slotp->int_enabled);

    slot->disable_card_int(slot);

    read_int_pending_async(slot);
}

/**
 * Acknowledge an SDIO interrupt.
 *
 * Function drivers should acknowledge interrupts when they have either:
 *
 * 1. Cleared the interrupt source.
 *
 * 2. Disabled interrupts with sdioemb_interrupt_disable().
 *
 * 3. Determined that the interrupt was for a different function.
 *
 * Callable from: thread context.
 *
 * @param fdev the function acknowledging the interrupt.
 *
 * @ingroup fdriver
 */
void sdioemb_interrupt_acknowledge(struct sdioemb_dev *fdev)
{
    struct sdioemb_dev_priv *fdevp = fdev->priv;
    struct sdioemb_slot *slot = fdevp->slot;
    struct sdioemb_slot_priv *slotp = slot->priv;
    os_int_status_t istate;
    unsigned bit;

    bit = 1 << fdev->function;

    os_spinlock_lock_intsave(&slotp->lock, &istate);

    if (slotp->int_not_acked & bit) {
        sdio_event_log(slot, SDIOEMB_EVENT_INT_ACKED, bit);

        slotp->int_not_acked &= ~bit;
        if (slotp->int_enabled && slotp->int_not_acked == 0) {
            slot->enable_card_int(slot);
        }
    }

    os_spinlock_unlock_intrestore(&slotp->lock, &istate);
}
