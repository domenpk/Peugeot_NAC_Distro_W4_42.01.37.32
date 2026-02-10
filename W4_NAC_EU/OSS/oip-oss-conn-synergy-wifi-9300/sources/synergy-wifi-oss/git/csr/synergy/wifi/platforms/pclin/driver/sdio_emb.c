/******************************************************************************

* Copyright (c) 2016, The Linux Foundation.
* All rights reserved.
* Redistribution and use in source and binary forms, with or without 
* modification, are permitted (subject to the limitations in the disclaimer 
* below) provided that the following conditions are met : 
*  	Redistributions of source code must retain the above copyright notice,
*	   this list of conditions and the following disclaimer. 
*  	Redistributions in binary form must reproduce the above copyright 
*	   notice, this list of conditions and the following disclaimer in the
*   	   documentation and/or other materials provided with the distribution.
* NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY 
* THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND 
* CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT 
* NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR  
* A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
* OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
* EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
* PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
* OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
* WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR 
* OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF 
* ADVISED OF THE POSSIBILITY OF SUCH DAMAGE

******************************************************************************/

#include "csr_synergy.h"
#include <linux/kmod.h>
#include <linux/init.h>
#include <linux/suspend.h>
#include "csr_wifi_hip_unifi.h"
#include "os_linux_priv.h"

#include "sdioemb/sdio_api.h"

/* The function driver context, i.e the UniFi Driver */
static CsrSdioFunctionDriver *sdio_func_drv;

#ifdef CONFIG_PM
static int uf_sdio_emb_power_event(struct notifier_block *this, unsigned long event, void *ptr);
#endif

/* The Android wakelock is here for completeness. Typically the MMC driver is used
 * instead of sdioemb, but sdioemb may be used for CSPI.
 */
#ifdef ANDROID_BUILD
struct wake_lock unifi_sdio_wake_lock; /* wakelock to prevent suspend while resuming */
#endif

/* sdioemb driver uses POSIX error codes */
static CsrResult ConvertSdioToCsrSdioResult(int r)
{
    CsrResult csrResult = CSR_RESULT_FAILURE;

    switch (r)
    {
        case 0:
            csrResult = CSR_RESULT_SUCCESS;
            break;
        case -EIO:
            csrResult = CSR_SDIO_RESULT_CRC_ERROR;
            break;
        /* Timeout errors */
        case -ETIMEDOUT:
        case -EBUSY:
            csrResult = CSR_SDIO_RESULT_TIMEOUT;
            break;
        case -ENODEV:
        case -ENOMEDIUM:
            csrResult = CSR_SDIO_RESULT_NO_DEVICE;
            break;
        case -EINVAL:
            csrResult = CSR_SDIO_RESULT_INVALID_VALUE;
            break;
        case -ENOMEM:
        case -ENOSYS:
        case -EILSEQ:
        case -ERANGE:
        case -ENXIO:
            csrResult = CSR_RESULT_FAILURE;
            break;
        default:
            CSR_LOG_TEXT_WARNING((CsrWifiOsLto,
                                  CSR_WIFI_OS_LTSO_SDIO,
                                  "unifi : Unrecognised SDIO error code: %d\n", r));
            break;
    }

    return csrResult;
}

CsrResult CsrSdioRead8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 *data)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int err;

    err = sdioemb_read8(fdev, address, data);
    if (err)
    {
        return ConvertSdioToCsrSdioResult(err);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioRead8() */

CsrResult CsrSdioWrite8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 data)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int err;

    err = sdioemb_write8(fdev, address, data);
    if (err)
    {
        return ConvertSdioToCsrSdioResult(err);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioWrite8() */

CsrResult CsrSdioRead16(CsrSdioFunction *function, CsrUint32 address, CsrUint16 *data)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r;

    r = sdioemb_read16(fdev, address, data);
    if (r)
    {
        return ConvertSdioToCsrSdioResult(r);
    }

    return CSR_RESULT_SUCCESS;
} /* CsrSdioRead16() */

CsrResult CsrSdioWrite16(CsrSdioFunction *function, CsrUint32 address, CsrUint16 data)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r;

    r = sdioemb_write16(fdev, address, data);
    if (r)
    {
        return ConvertSdioToCsrSdioResult(r);
    }

    return CSR_RESULT_SUCCESS;
} /* CsrSdioWrite16() */

CsrResult CsrSdioF0Read8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 *data)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int err;

    err = sdioemb_f0_read8(fdev, address, data);
    if (err)
    {
        return ConvertSdioToCsrSdioResult(err);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioF0Read8() */

CsrResult CsrSdioF0Write8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 data)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int err;

    err = sdioemb_f0_write8(fdev, address, data);
    if (err)
    {
        return ConvertSdioToCsrSdioResult(err);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioF0Write8() */

CsrResult CsrSdioRead(CsrSdioFunction *function, CsrUint32 address, void *data, CsrUint32 length)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int err;

    err = sdioemb_read(fdev, address, data, length);
    if (err)
    {
        return ConvertSdioToCsrSdioResult(err);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioRead() */

CsrResult CsrSdioWrite(CsrSdioFunction *function, CsrUint32 address, const void *data, CsrUint32 length)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int err;

    err = sdioemb_write(fdev, address, data, length);
    if (err)
    {
        return ConvertSdioToCsrSdioResult(err);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioWrite() */

CsrResult CsrSdioBlockSizeSet(CsrSdioFunction *function, CsrUint16 blockSize)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r = 0;

    /* Module parameter overrides */
    if (sdio_block_size > -1)
    {
        blockSize = sdio_block_size;
    }

    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO,
                       "unifi : Set SDIO function block size to %d\n", blockSize));

    r = sdioemb_set_block_size(fdev, blockSize);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CsrWifiOsLto,
                               CSR_WIFI_OS_LTSO_SDIO,
                               "unifi : Error %d setting block size\n", r));
    }

    /* Determine the achieved block size to report to the core */
    function->blockSize = fdev->blocksize;

    return ConvertSdioToCsrSdioResult(r);
} /* CsrSdioBlockSizeSet() */

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioMaxBusClockFrequencySet
 *
 *      Set the maximum SDIO bus clock speed to use.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 *      maxFrequency         maximum clock speed in Hz
 *
 *  Returns:
 *      an error code.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrSdioMaxBusClockFrequencySet(CsrSdioFunction *function, CsrUint32 maxFrequency)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    CsrUint32 max_khz = maxFrequency / 1000;

    if (!max_khz || (max_khz > sdio_clock))
    {
        max_khz = sdio_clock;
    }
    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO,
                       "unifi : Setting SDIO bus clock to %d kHz\n", max_khz));
    sdioemb_set_max_bus_freq(fdev, 1000 * max_khz);

    return CSR_RESULT_SUCCESS;
} /* CsrSdioMaxBusClockFrequencySet() */

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioInterruptEnable
 *  CsrSdioInterruptDisable
 *
 *      Enable or disable the SDIO interrupt.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 *
 *  Returns:
 *      Zero on success or a UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrSdioInterruptEnable(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r;

    r = sdioemb_interrupt_enable(fdev);
    if (r)
    {
        return ConvertSdioToCsrSdioResult(r);
    }

    return CSR_RESULT_SUCCESS;
} /* CsrSdioInterruptEnable() */

CsrResult CsrSdioInterruptDisable(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r;

    r = sdioemb_interrupt_disable(fdev);
    if (r)
    {
        return ConvertSdioToCsrSdioResult(r);
    }

    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "unifi : CsrSdioInterruptDisable: *********\n"));
    return CSR_RESULT_SUCCESS;
} /* CsrSdioInterruptDisable() */

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioInterruptAcknowledge
 *
 *      Acknowledge an SDIO interrupt.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 *
 *  Returns:
 *      Zero on success or a UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
void CsrSdioInterruptAcknowledge(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;

    sdioemb_interrupt_acknowledge(fdev);
} /* CsrSdioInterruptAcknowledge() */

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipCheckInterrupt
 *
 *      Check for an interrupt on the Wi-Fi SDIO function.
 *
 *      This implemented in the glue layer to allow optimisation for the
 *      platform - some implementations (e.g. Linux SDIO/MMC) will have already
 *      checked the source by the time the Wi-Fi function driver's
 *      interrupt handler function has been called.
 *
 *  Arguments:
 *      function            SDIO context pointer
 *      pending             Location into which 1 will be written if an interrupt
 *                          was pending, 0 if not.
 *
 *  Returns:
 *      Zero on success or a UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrWifiHipCheckInterrupt(CsrSdioFunction *function, CsrUint8 *pending)
{
    *pending = 1;               /* INT_PENDING was already checked by sdioemb */
    return CSR_RESULT_SUCCESS;
}

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioFunctionEnable
 *
 *      Enable i/o on this function.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 *
 * Returns:
 *      UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrSdioFunctionEnable(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r;

    /* Enable UniFi function (the 802.11 part). */
    r = sdioemb_enable_function(fdev);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CsrWifiOsLto,
                               CSR_WIFI_OS_LTSO_SDIO,
                               "unifi : Failed to enable SDIO function %d\n", fdev->function));
        return ConvertSdioToCsrSdioResult(r);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioFunctionEnable() */

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioFunctionDisable
 *
 *      Disable i/o on this function.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 *
 * Returns:
 *      UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrSdioFunctionDisable(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r;

    /* Disable UniFi function (the 802.11 part). */
    r = sdioemb_disable_function(fdev);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CsrWifiOsLto,
                               CSR_WIFI_OS_LTSO_SDIO,
                               "unifi : Failed to disable SDIO function %d\n", fdev->function));
        return ConvertSdioToCsrSdioResult(r);
    }
    return CSR_RESULT_SUCCESS;
} /* CsrSdioFunctionDisable() */

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioFunctionActive
 *
 *      No-op as the bus goes to an active state at the start of every
 *      command.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 * ---------------------------------------------------------------------------
 */
void CsrSdioFunctionActive(CsrSdioFunction *function)
{
} /* CsrSdioFunctionActive() */

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioFunctionIdle
 *
 *      Set the function as idle.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 * ---------------------------------------------------------------------------
 */
void CsrSdioFunctionIdle(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;

    sdioemb_idle_function(fdev);
} /* CsrSdioFunctionIdle() */

CsrResult CsrSdioPowerOn(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;

    if (disable_power_control != 1)
    {
        sdioemb_power_on(fdev);
    }

    return CSR_RESULT_SUCCESS;
} /* CsrSdioPowerOn() */

void CsrSdioPowerOff(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    if (disable_power_control != 1)
    {
        sdioemb_power_off(fdev);
    }
} /* CsrSdioPowerOff() */

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioHardReset
 *
 *      Hard Resets UniFi is possible.
 *
 *  Arguments:
 *      sdio            SDIO context pointer
 *
 * Returns:
 *      1       if the SDIO driver is not capable of doing a hard reset.
 *      0       if a hard reset was successfully performed.
 *      -CSR_EIO if an I/O error occured while re-initializing the card.
 *              This is a fatal, non-recoverable error.
 *      -CSR_ENODEV if the card is no longer present.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrSdioHardReset(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;
    int r;

    /* Hard reset can be disabled by a module parameter */
    r = 1;
    if (disable_hw_reset != 1)
    {
        r = sdioemb_hard_reset(fdev); /* may return 1 if can't reset */
        if (r < 0)
        {
            return ConvertSdioToCsrSdioResult(r);   /* fatal error */
        }
    }

    /* Set the SDIO bus width after a hard reset */
    if (buswidth == 1)
    {
        CSR_LOG_TEXT_DEBUG((CsrWifiOsLto,
                            CSR_WIFI_OS_LTSO_SDIO,
                            "unifi : Setting SDIO bus width to 1\n"));
        sdioemb_set_bus_width(fdev, buswidth);
    }
    else if (buswidth == 4)
    {
        CSR_LOG_TEXT_DEBUG((CsrWifiOsLto,
                            CSR_WIFI_OS_LTSO_SDIO,
                            "unifi : Setting SDIO bus width to 4\n"));
        sdioemb_set_bus_width(fdev, buswidth);
    }

    if (r == 1)
    {
        return CSR_SDIO_RESULT_NOT_RESET;
    }

    return ConvertSdioToCsrSdioResult(r);
} /* CsrSdioHardReset() */

int csr_sdio_linux_remove_irq(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;

    return sdioemb_interrupt_disable(fdev);
}

int csr_sdio_linux_install_irq(CsrSdioFunction *function)
{
    struct sdioemb_dev *fdev = (struct sdioemb_dev *) function->priv;

    return sdioemb_interrupt_enable(fdev);
}

/*
 * ---------------------------------------------------------------------------
 *  uf_glue_sdio_int_handler
 *      Card interrupt callback.
 *
 * Arguments:
 *      fdev            SDIO context pointer
 *
 * Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
static void uf_glue_sdio_int_handler(struct sdioemb_dev *fdev)
{
    CsrSdioFunction *sdio_ctx = fdev->drv_data;
    CsrSdioInterruptDsrCallback func_dsr_callback;

    /* If the function driver has registered a handler, call it */
    if (sdio_func_drv && sdio_func_drv->intr)
    {
        /* The function driver may return a DSR. */
        func_dsr_callback = sdio_func_drv->intr(sdio_ctx);
        /* If it did return a DSR handle, call it */
        if (func_dsr_callback)
        {
            func_dsr_callback(sdio_ctx);
        }
    }
}

#ifdef CONFIG_PM

/*
 * Power Management notifier
 */
struct uf_sdio_emb_pm_notifier
{
    struct list_head list;

    CsrSdioFunction      *sdio_ctx;
    struct notifier_block pm_notifier;
    wait_queue_head_t     pm_request_wq;
    CsrBool               pm_request_pending;
    struct semaphore      pm_sem;
};

/* PM notifier list head */
static struct uf_sdio_emb_pm_notifier uf_sdio_emb_pm_notifiers =
{
    .sdio_ctx = NULL,
};

/*
 * ---------------------------------------------------------------------------
 * uf_sdio_emb_register_pm_notifier
 * uf_sdio_emb_unregister_pm_notifier
 * uf_sdio_emb_find_pm_notifier
 *
 *      Register/unregister/finder for power management events. A list is used to
 *      allow multiple card instances to be supported.
 *
 *  Arguments:
 *      sdio_ctx - CSR SDIO context to associate PM notifier to
 *
 *  Returns:
 *      Register function returns NULL on error
 * ---------------------------------------------------------------------------
 */
static struct uf_sdio_emb_pm_notifier *uf_sdio_emb_register_pm_notifier(CsrSdioFunction *sdio_ctx)
{
    /* Allocate notifier context for this card instance */
    struct uf_sdio_emb_pm_notifier *notifier_ctx = kmalloc(sizeof(struct uf_sdio_emb_pm_notifier), GFP_KERNEL);

    if (notifier_ctx)
    {
        notifier_ctx->sdio_ctx = sdio_ctx;
        notifier_ctx->pm_notifier.notifier_call = uf_sdio_emb_power_event;

        init_waitqueue_head(&notifier_ctx->pm_request_wq);
        sema_init(&notifier_ctx->pm_sem, 1);

        list_add(&notifier_ctx->list, &uf_sdio_emb_pm_notifiers.list);

        if (register_pm_notifier(&notifier_ctx->pm_notifier))
        {
            CSR_LOG_TEXT_ERROR((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "unifi : register_pm_notifier failed\n"));
        }
    }

    return notifier_ctx;
}

static struct uf_sdio_emb_pm_notifier *uf_sdio_emb_find_pm_notifier(CsrSdioFunction *sdio_ctx)
{
    struct uf_sdio_emb_pm_notifier *notifier_ctx;
    struct list_head *node, *q;

    /* Search the list of PM notifiers for the one belonging to this instance */
    list_for_each_safe(node, q, &uf_sdio_emb_pm_notifiers.list)
    {
        notifier_ctx = list_entry(node, struct uf_sdio_emb_pm_notifier, list);

        if (notifier_ctx && (notifier_ctx->sdio_ctx == sdio_ctx))
        {
            return notifier_ctx;
        }
    }

    CSR_LOG_TEXT_ERROR((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "unifi : PM notifier not found\n"));
    return NULL;
}

static void uf_sdio_emb_unregister_pm_notifier(CsrSdioFunction *sdio_ctx)
{
    struct uf_sdio_emb_pm_notifier *notifier_ctx = uf_sdio_emb_find_pm_notifier(sdio_ctx);

    if (notifier_ctx)
    {
        if (unregister_pm_notifier(&notifier_ctx->pm_notifier))
        {
            CSR_LOG_TEXT_ERROR((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "unifi : unregister_pm_notifier failed\n"));
        }

        /* Remove from list */
        notifier_ctx->sdio_ctx = NULL;
        list_del(&notifier_ctx->list);
        kfree(notifier_ctx);
    }
}

static int uf_sdio_emb_await_pm_ack(struct uf_sdio_emb_pm_notifier *notifier_ctx)
{
#define UNIFI_SDIO_EMB_PM_ACK_TIMEOUT_MS 20000
    long r;

    CSR_LOG_TEXT_DEBUG((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO,  "unifi: uf_sdio_emb_await_pm_ack: sleep\n"));

    r = wait_event_interruptible_timeout(notifier_ctx->pm_request_wq,
                                         (notifier_ctx->pm_request_pending == FALSE),
                                         msecs_to_jiffies(UNIFI_SDIO_EMB_PM_ACK_TIMEOUT_MS));

    CSR_LOG_TEXT_DEBUG((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi: uf_sdio_emb_await_pm_ack: awake\n"));

    if (r == -ERESTARTSYS)
    {
        /* The thread was killed */
        CSR_LOG_TEXT_DEBUG((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi: uf_sdio_emb_await_pm_ack: interrupted\n"));
        return r;
    }
    if ((r == 0) && (notifier_ctx->pm_request_pending == TRUE))
    {
        CSR_LOG_TEXT_ERROR((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "unifi : uf_sdio_emb_await_pm_ack: acknowledge timed out"));
        return -ETIMEDOUT;
    }
    if (r >= 0)
    {
        CSR_LOG_TEXT_DEBUG((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi: uf_sdio_emb_await_pm_ack: occurred\n"));
    }

    return r < 0 ? r : 0;
} /* uf_sdio_emb_await_pm_ack() */

/*
 * ---------------------------------------------------------------------------
 * uf_sdio_emb_power_event
 *
 *      Handler for power management events.
 *
 *      We need to handle suspend/resume events while the userspace is unsuspended
 *      to allow the SME to run its suspend/resume state machines.
 *
 *  Arguments:
 *      event   event ID
 *
 *  Returns:
 *      Status of the event handling
 * ---------------------------------------------------------------------------
 */
static int uf_sdio_emb_power_event(struct notifier_block *this, unsigned long event, void *ptr)
{
    struct uf_sdio_emb_pm_notifier *notifier_ctx = container_of(this,
                                                                struct uf_sdio_emb_pm_notifier,
                                                                pm_notifier);

    /* Call the CSR SDIO function driver's suspend/resume method
     * while the userspace is unsuspended.
     */
    switch (event)
    {
        case PM_POST_HIBERNATION:
        case PM_POST_SUSPEND:
            CSR_LOG_TEXT_INFO((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi : power management resume event"));
            if (sdio_func_drv && sdio_func_drv->resume)
            {
                if (down_interruptible(&notifier_ctx->pm_sem) == 0)
                {
                    notifier_ctx->pm_request_pending = TRUE;
                    sdio_func_drv->resume(notifier_ctx->sdio_ctx);

                    /* Wait for CsrSdioSuspendAcknowledge() */
                    uf_sdio_emb_await_pm_ack(notifier_ctx);
                    up(&notifier_ctx->pm_sem);

                    CSR_LOG_TEXT_INFO((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi : resume done"));
                }
            }
            break;

        case PM_HIBERNATION_PREPARE:
        case PM_SUSPEND_PREPARE:
            CSR_LOG_TEXT_INFO((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi : power management suspend event"));
            if (sdio_func_drv && sdio_func_drv->suspend)
            {
                if (down_interruptible(&notifier_ctx->pm_sem) == 0)
                {
                    notifier_ctx->pm_request_pending = TRUE;
                    sdio_func_drv->suspend(notifier_ctx->sdio_ctx);

                    /* Wait for CsrSdioResumeAcknowledge() */
                    uf_sdio_emb_await_pm_ack(notifier_ctx);
                    up(&notifier_ctx->pm_sem);

                    CSR_LOG_TEXT_INFO((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi : suspend done"));
                }
            }
            break;
    }
    return NOTIFY_DONE;
}

static void uf_emb_sdio_complete_pm_ack(struct uf_sdio_emb_pm_notifier *notifier_ctx, const char *msg)
{
    if (!notifier_ctx)
    {
        return;
    }

    CSR_LOG_TEXT_INFO((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO,  "unifi: uf_emb_sdio_complete_pm_ack: %s", msg));

    if (notifier_ctx->pm_request_pending)
    {
        notifier_ctx->pm_request_pending = FALSE;
        wake_up_interruptible(&notifier_ctx->pm_request_wq);
    }
    else
    {
        CSR_LOG_TEXT_ERROR((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO, "unifi : Unexpected PM ack with [%s]", msg));
    }
}

/*
 * ---------------------------------------------------------------------------
 *  CsrSdioSuspendAcknowledge
 *  CsrSdioResumeAcknowledge
 *
 *      Acknowledge a suspend/resume event. After CsrSdioSuspendAcknowledge(),
 *      no further SDIO activity should happen on this function until a resume
 *      event has occurred.
 *
 *  Arguments:
 *      function            SDIO context pointer
 *      result              CSR_RESULT_SUCCESS/FAILURE
 *
 *  Returns:
 *      None
 *
 * ---------------------------------------------------------------------------
 */
void CsrSdioSuspendAcknowledge(CsrSdioFunction *function, CsrResult result)
{
    struct uf_sdio_emb_pm_notifier *notifier_ctx = uf_sdio_emb_find_pm_notifier(function);

    uf_emb_sdio_complete_pm_ack(notifier_ctx, __FUNCTION__);
}

void CsrSdioResumeAcknowledge(CsrSdioFunction *function, CsrResult result)
{
    struct uf_sdio_emb_pm_notifier *notifier_ctx = uf_sdio_emb_find_pm_notifier(function);

    uf_emb_sdio_complete_pm_ack(notifier_ctx, __FUNCTION__);
}

#endif /* CONFIG_PM */

/*
 * ---------------------------------------------------------------------------
 *  uf_glue_sdio_probe
 *
 *      Card insert callback.
 *
 * Arguments:
 *      fdev            SDIO context pointer
 *
 * Returns:
 *      UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
static int uf_glue_sdio_probe(struct sdioemb_dev *fdev)
{
    CsrSdioFunction *sdio_ctx;

    CSR_LOG_TEXT_INFO((CsrWifiOsLto,
                       CSR_WIFI_OS_LTSO_SDIO,
                       "unifi : UniFi card inserted\n"));

    /* Allocate context and private in one lump */
    sdio_ctx = (CsrSdioFunction *) kmalloc(sizeof(CsrSdioFunction),
                                           GFP_KERNEL);
    if (sdio_ctx == NULL)
    {
        return -ENOMEM;
    }


    sdio_ctx->sdioId.manfId = fdev->vendor_id;
    sdio_ctx->sdioId.cardId = fdev->device_id;
    sdio_ctx->sdioId.sdioFunction = fdev->function;
    sdio_ctx->sdioId.sdioInterface = 0;
    sdio_ctx->blockSize = fdev->blocksize;
    sdio_ctx->priv = (void *) fdev;
    sdio_ctx->features = 0;

    /* Module parameter enables byte mode */
    if (sdio_byte_mode)
    {
        sdio_ctx->features |= CSR_SDIO_FEATURE_BYTE_MODE;
    }

    /* Set up pointer to func_priv in middle of lump */
    fdev->drv_data = sdio_ctx;

    /* Always override default SDIO bus clock */
    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO,
                       "unifi : Setting SDIO bus clock to %d kHz\n", sdio_clock));
    sdioemb_set_max_bus_freq(fdev, 1000 * sdio_clock);

#ifdef CONFIG_PM
    /* Register to get PM events */
    if (uf_sdio_emb_register_pm_notifier(sdio_ctx) == NULL)
    {
        CSR_LOG_TEXT_ERROR((CsrWifiOsLto,  CSR_WIFI_OS_LTSO_SDIO, "unifi : Failed to register for PM events"));
    }
#endif

    /* Call the main UniFi driver inserted handler */
    if (sdio_func_drv && sdio_func_drv->inserted)
    {
        uf_add_os_device(fdev->slot_id, fdev->os_device);
        sdio_func_drv->inserted(sdio_ctx);
    }

#ifdef ANDROID_BUILD
    /* Take the wakelock */
    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "emb probe: take wake lock\n"));
    wake_lock(&unifi_sdio_wake_lock);
#endif

    return 0;
} /* uf_glue_sdio_probe() */

/*
 * ---------------------------------------------------------------------------
 *  uf_sdio_remove
 *
 *      Card removal callback.
 *
 * Arguments:
 *      fdev            SDIO device
 *
 * Returns:
 *      UniFi driver error code.
 * ---------------------------------------------------------------------------
 */
static void uf_sdio_remove(struct sdioemb_dev *fdev)
{
    CsrSdioFunction *sdio_ctx = fdev->drv_data;

    CSR_LOG_TEXT_DEBUG((CsrWifiOsLto,
                        CSR_WIFI_OS_LTSO_SDIO,
                        "unifi : UniFi card removed\n"));

    /* Clean up the SDIO function driver */
    if (sdio_func_drv && sdio_func_drv->removed)
    {
        sdio_func_drv->removed(sdio_ctx);
    }

#ifdef CONFIG_PM
    /* Unregister for PM events */
    uf_sdio_emb_unregister_pm_notifier(sdio_ctx);
#endif

    kfree(sdio_ctx);
} /* uf_sdio_remove */

/*
 * ---------------------------------------------------------------------------
 *  uf_glue_sdio_suspend
 *
 *      System suspend callback.
 *
 * Arguments:
 *      fdev            SDIO device
 *
 * Returns:
 *
 * ---------------------------------------------------------------------------
 */
static void uf_glue_sdio_suspend(struct sdioemb_dev *fdev)
{
    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "Suspending...\n"));
} /* uf_glue_sdio_suspend() */

/*
 * ---------------------------------------------------------------------------
 *  uf_glue_sdio_resume
 *
 *      System resume callback.
 *
 * Arguments:
 *      fdev            SDIO device
 *
 * Returns:
 *
 * ---------------------------------------------------------------------------
 */
static void uf_glue_sdio_resume(struct sdioemb_dev *fdev)
{
    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "Resuming...\n"));

#ifdef ANDROID_BUILD
    CSR_LOG_TEXT_INFO((CsrWifiOsLto, CSR_WIFI_OS_LTSO_SDIO, "emb resume: take wakelock\n"));
    wake_lock(&unifi_sdio_wake_lock);
#endif
} /* uf_glue_sdio_resume() */

static struct sdioemb_func_driver unifi_sdioemb =
{
    .name = "unifi",
    .id_table = NULL,           /* Filled in when main driver registers */

    .probe = uf_glue_sdio_probe,
    .remove = uf_sdio_remove,
    .card_int_handler = uf_glue_sdio_int_handler,
    .suspend = uf_glue_sdio_suspend,
    .resume = uf_glue_sdio_resume,
};


/*
 * ---------------------------------------------------------------------------
 *  CsrSdioFunctionDriverRegister
 *  CsrSdioFunctionDriverUnregister
 *
 *      These functions are called from the main module load and unload
 *      functions. They perform the appropriate operations for the
 *      SDIOemb driver.
 *
 *  Arguments:
 *      None.
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
CsrResult CsrSdioFunctionDriverRegister(CsrSdioFunctionDriver *sdio_drv)
{
    int r;
    int i;

    printk("Unifi: Using CSR embedded SDIO driver\n");

    if (sdio_func_drv)
    {
        CSR_LOG_TEXT_CRITICAL((CsrWifiOsLto,
                               CSR_WIFI_OS_LTSO_SDIO,
                               "unifi : sdio_emb: UniFi driver already registered\n"));
        return CSR_SDIO_RESULT_INVALID_VALUE;
    }

    /* Build ID table to pass to sdioemb */
    unifi_sdioemb.id_table = CsrPmemAlloc(sizeof(struct sdioemb_id_table) * (sdio_drv->idsCount + 1));
    if (unifi_sdioemb.id_table == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CsrWifiOsLto,
                               CSR_WIFI_OS_LTSO_SDIO,
                               "unifi : sdio_emb: Failed to allocate memory for ID table (%d IDs)\n", sdio_drv->idsCount));
        return CSR_RESULT_FAILURE;
    }
    for (i = 0; i < sdio_drv->idsCount; i++)
    {
        unifi_sdioemb.id_table[i].vendor_id = sdio_drv->ids[i].manfId;
        unifi_sdioemb.id_table[i].device_id = sdio_drv->ids[i].cardId;
        unifi_sdioemb.id_table[i].function = sdio_drv->ids[i].sdioFunction;
        unifi_sdioemb.id_table[i].interface = sdio_drv->ids[i].sdioInterface;
    }
    unifi_sdioemb.id_table[i].vendor_id = 0;
    unifi_sdioemb.id_table[i].device_id = 0;
    unifi_sdioemb.id_table[i].function = 0;
    unifi_sdioemb.id_table[i].interface = 0;

    /* Save the registered driver description */
    sdio_func_drv = sdio_drv;

#ifdef CONFIG_PM
    /* Initialise PM notifier list */
    INIT_LIST_HEAD(&uf_sdio_emb_pm_notifiers.list);
#endif

#ifdef ANDROID_BUILD
    wake_lock_init(&unifi_sdio_wake_lock, WAKE_LOCK_SUSPEND, "unifi_sdio_work");
#endif

    /* Register ourself with sdioemb */
    r = sdioemb_driver_register(&unifi_sdioemb);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CsrWifiOsLto,
                               CSR_WIFI_OS_LTSO_SDIO,
                               "unifi : Failed to register UniFi SDIO driver: %d\n", r));
        return ConvertSdioToCsrSdioResult(r);
    }

    return CSR_RESULT_SUCCESS;
} /* CsrSdioFunctionDriverRegister() */

void CsrSdioFunctionDriverUnregister(CsrSdioFunctionDriver *sdio_drv)
{
    sdioemb_driver_unregister(&unifi_sdioemb);

#ifdef ANDROID_BUILD
    wake_lock_destroy(&unifi_sdio_wake_lock);
#endif

    sdio_func_drv = NULL;

    CsrPmemFree(unifi_sdioemb.id_table);
    unifi_sdioemb.id_table = NULL;
} /* CsrSdioFunctionDriverUnregister() */
