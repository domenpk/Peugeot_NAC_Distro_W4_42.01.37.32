/*
 * Synergy SDIO API implementation for Linux MMC stack.
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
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
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/completion.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/pm.h>
#include <linux/delay.h>
#include <linux/mmc/core.h>
#include <linux/mmc/card.h>
#include <linux/mmc/host.h>
#include <linux/mmc/sdio_func.h>
#include <linux/mmc/sdio.h>
#include <linux/slab.h>

#include <csr_sdio.h>
#include <csr_sdio_lib.h>
#include <sdioemb/sdio.h>
#include <sdioemb/sdio_csr.h>
#include <sdioemb/version.h>
#include <oska/all.h>
#include <oska/trace.h>

#define  DBG_TRACE_SDIO_RW 0

#if (DBG_TRACE_SDIO_RW)
	#define os_trace_sdiorw(format, ...) os_trace_dbg(format, ## __VA_ARGS__)
	#define os_trace_sdiolock(format, ...) os_trace_dbg(format, ## __VA_ARGS__)
#else
	#define os_trace_sdiorw(format, ...)
	#define os_trace_sdiolock(format, ...)
#endif
/* From 3.13-rc1 Linux kernel onwards, the INIT_COMPLETION macro has
    been replaced with an inline function, reinit_completion */
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 13, 0))
#  define reinit_completion(x) INIT_COMPLETION(*(x))
#endif

/*
 * Some parts of the Synergy SDIO API do not map well onto the Linux
 * SDIO API.
 *
 * - Host claim/release.
 *
 * Linux requires that the host is claimed (with sdio_claim_host())
 * while performing any SDIO operation.  This implementation claims
 * and releases around each individual SDIO operation.
 *
 * - Interrupts.
 *
 * On Linux, interrupts are threaded so the interrupt handler must
 * call the registered ISR (and DSR if necessary) and then wait until
 * CsrSdioInterruptAcknowledge() is called.  The host shall be
 * released before calling the ISR/DSR and and then reclaimed before
 * returning.
 *
 * - Driver registration.
 *
 * This registers itself with the Linux stack as supporting /all/ CSR
 * chips.  A seperate list of functions and function drivers is kept
 * and additional matching is done.
 */

struct glue_driver {
	struct list_head      node;
	CsrSdioFunctionDriver *functionDriver;
};

enum {
	GLUE_BIT_INT_PENDING = 0,
	GLUE_BIT_INT_ACKED   = 1,
};

struct glue_func {
	CsrSdioFunction    function; /* must be first */
	struct list_head   node;
	struct sdio_func   *func;
	struct glue_driver *glue_driver;
	struct mutex       irq_mutex;
	struct completion  complete;
	unsigned long      bits;
	wait_queue_head_t  wq;
	CsrResult          acknowledge_result;
};

static DEFINE_MUTEX(glue_mutex);
static LIST_HEAD(glue_drivers);
static LIST_HEAD(glue_funcs);

#define IO_EN_TIMEOUT_MS 5000
#define RESET_TIMEOUT_MS 200

CsrStatus CsrSdioResultToStatus(CsrResult result)
{
	switch (result) {
	case CSR_RESULT_SUCCESS:
		return 0;
	case CSR_RESULT_FAILURE:
		return -ENOMEM;
	case CSR_SDIO_RESULT_INVALID_VALUE:
		return -EINVAL;
	case CSR_SDIO_RESULT_NO_DEVICE:
		return -ENODEV;
	case CSR_SDIO_RESULT_CRC_ERROR:
		return -EIO;
	case CSR_SDIO_RESULT_TIMEOUT:
		return -ETIMEDOUT;
	case CSR_SDIO_RESULT_NOT_RESET:
		return 0;
	default:
		return -EIO; /* arbitrary */
	}
}
EXPORT_SYMBOL(CsrSdioResultToStatus);

CsrResult CsrSdioStatusToResult(CsrStatus status)
{
	if (status >= 0)
		return CSR_RESULT_SUCCESS;

	switch (status) {
	case -EIO:
		return CSR_SDIO_RESULT_CRC_ERROR;
	case -ETIMEDOUT:
		return CSR_SDIO_RESULT_TIMEOUT;
	case -ENODEV:
	case -ENOMEDIUM:
		return CSR_SDIO_RESULT_NO_DEVICE;
	case -ENOMEM:
		return CSR_RESULT_FAILURE; /* There is no CSR_RESULT_NO_MEMORY. */
	case -EINVAL:
		return CSR_SDIO_RESULT_INVALID_VALUE;
	default:
		return CSR_RESULT_FAILURE;
	}
}
EXPORT_SYMBOL(CsrSdioStatusToResult);

/*
 * Does an SDIO function driver work with this SDIO function?
 */
CsrBool CsrSdioFunctionDriverMatch(CsrSdioFunctionDriver *functionDriver, CsrSdioFunction *function)
{
	int               i;
	CsrSdioFunctionId *a, *b;

	b = &function->sdioId;

	for (i = 0; i < functionDriver->idsCount; i++) {
		a = &functionDriver->ids[i];

		if ((a->manfId == CSR_SDIO_ANY_MANF_ID || a->manfId == b->manfId) &&
		    (a->cardId == CSR_SDIO_ANY_CARD_ID || a->cardId == b->cardId) &&
		    (a->sdioFunction == CSR_SDIO_ANY_SDIO_FUNCTION || a->sdioFunction == b->sdioFunction) &&
		    (a->sdioInterface == CSR_SDIO_ANY_SDIO_INTERFACE || a->sdioInterface == b->sdioInterface)) {
			os_trace_dbg("csr_sdio_mmc: Matched function: manfId=0x%04X, cardId=0x%04x, func=%d, interface=%d", b->manfId, b->cardId, b->sdioFunction, b->sdioInterface);
			return TRUE;
		}
	}
	os_trace_dbg("csr_sdio_mmc: no found function: manfId=0x%04X, cardId=0x%04x, func=%d, interface=%d", b->manfId, b->cardId, b->sdioFunction, b->sdioInterface);
	return FALSE;
}


static CsrResult wait_for_acknowledge(struct glue_func *glue_func)
{
	wait_for_completion(&glue_func->complete);
	reinit_completion(&glue_func->complete);
	return glue_func->acknowledge_result;
}

static CsrResult try_insert(struct glue_driver *glue_driver, struct glue_func *glue_func)
{
	CsrResult result = CSR_SDIO_RESULT_NO_DEVICE;

	if (CsrSdioFunctionDriverMatch(glue_driver->functionDriver, &glue_func->function)) {
		glue_func->glue_driver = glue_driver;
		glue_driver->functionDriver->inserted(&glue_func->function);
		result = wait_for_acknowledge(glue_func);
		if (result) {
			os_trace_err("csr_sdio_mmc:%s: Failed to register functionDriver", __func__);
			glue_func->glue_driver = NULL;
		}
	}
	os_trace_dbg("csr_sdio_mmc:%s: result=%d, glue_driver=%p", __func__, result, glue_func->glue_driver);
	return result;
}

static void try_remove(struct glue_driver *glue_driver, struct glue_func *glue_func)
{
	if (glue_driver && glue_func->glue_driver == glue_driver) {
		glue_driver->functionDriver->removed(&glue_func->function);
		glue_func->glue_driver = NULL;
		wait_for_acknowledge(glue_func);
	}
}

static void add_func(struct glue_func *glue_func)
{
	struct glue_driver *glue_driver;
	CsrResult          result;

	mutex_lock(&glue_mutex);

	list_add_tail(&glue_func->node, &glue_funcs);

	list_for_each_entry(glue_driver, &glue_drivers, node) {
		result = try_insert(glue_driver, glue_func);
		if (result == CSR_RESULT_SUCCESS)
			break;
	}

	mutex_unlock(&glue_mutex);
}

static void del_func(struct glue_func *glue_func)
{
	mutex_lock(&glue_mutex);

	list_del(&glue_func->node);
	try_remove(glue_func->glue_driver, glue_func);

	mutex_unlock(&glue_mutex);
}

static void add_driver(struct glue_driver *glue_driver)
{
	struct glue_func *glue_func;

	mutex_lock(&glue_mutex);

	list_add_tail(&glue_driver->node, &glue_drivers);

	list_for_each_entry(glue_func, &glue_funcs, node) {
		try_insert(glue_driver, glue_func);
	}

	mutex_unlock(&glue_mutex);
}

static void del_driver(struct glue_driver *glue_driver)
{
	struct glue_func *glue_func;

	mutex_lock(&glue_mutex);

	list_del(&glue_driver->node);

	list_for_each_entry(glue_func, &glue_funcs, node) {
		try_remove(glue_driver, glue_func);
	}

	mutex_unlock(&glue_mutex);
}


static int glue_probe(struct sdio_func *func, const struct sdio_device_id *id)
{
	struct glue_func *glue_func;
	OS_UNUSED_PARAMETER(id);

	if (func) {
		os_trace_info("csr_sdio_mmc: ==> %s Enter", __func__);
		os_trace_info("csr_sdio_mmc: func->class  = 0x%08X", func->class);
		os_trace_info("csr_sdio_mmc: func->vendor = 0x%04X", func->vendor);
		os_trace_info("csr_sdio_mmc: func->device = 0x%04X", func->device);
		os_trace_info("csr_sdio_mmc: Function#:	    0x%04X", func->num);

		glue_func = kzalloc(sizeof(*glue_func), GFP_KERNEL);
		if (glue_func == NULL) {
			os_trace_err("csr_sdio_mmc:[E]: Out of memory: glue_func");
			return -ENOMEM;
		}
		sdio_set_drvdata(func, glue_func);

		glue_func->function.sdioId.manfId        = func->vendor;
		glue_func->function.sdioId.cardId        = func->device;
		glue_func->function.sdioId.sdioFunction  = func->num;
		glue_func->function.sdioId.sdioInterface = func->class;
		glue_func->function.blockSize            = func->cur_blksize;
		glue_func->function.features             = CSR_SDIO_FEATURE_BYTE_MODE
							| CSR_SDIO_FEATURE_DMA_CAPABLE_MEM_REQUIRED;
		glue_func->function.cardHandle           = func->card;
		glue_func->function.osDevice             = &func->dev;
		glue_func->function.priv                 = glue_func;

		func->card->quirks |= MMC_QUIRK_LENIENT_FN0;

		glue_func->func = func;
		mutex_init(&glue_func->irq_mutex);
		init_completion(&glue_func->complete);
		init_waitqueue_head(&glue_func->wq);

		add_func(glue_func);
	} else
		os_trace_err("csr_sdio_mmc:[E]: Invalid func pointer in %s", __func__);
	return 0;
}

static void glue_remove(struct sdio_func *func)
{
	if (func) {
		struct glue_func *glue_func = sdio_get_drvdata(func);

		del_func(glue_func);
		kfree(glue_func);
	} else
		os_trace_err("csr_sdio_mmc:[E]: Invalid func pointer in %s", __func__);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 32)
#ifdef CONFIG_PM

static int glue_suspend(struct device *dev)
{
	struct sdio_func *func = dev_to_sdio_func(dev);
	struct glue_func *glue_func = sdio_get_drvdata(func);
	CsrResult        result = CSR_RESULT_SUCCESS;

	if (glue_func->glue_driver->functionDriver->suspend) {
		glue_func->glue_driver->functionDriver->suspend(&glue_func->function);
		result = wait_for_acknowledge(glue_func);
	}

	return CsrSdioResultToStatus(result);
}

static int glue_resume(struct device *dev)
{
	struct sdio_func *func = dev_to_sdio_func(dev);
	struct glue_func *glue_func = sdio_get_drvdata(func);
	CsrResult        result = CSR_RESULT_SUCCESS;

	if (glue_func->glue_driver->functionDriver->resume) {
		glue_func->glue_driver->functionDriver->resume(&glue_func->function);
		result = wait_for_acknowledge(glue_func);
	}

	return CsrSdioResultToStatus(result);
}

#endif /* CONFIG_PM */
#endif /* kernel >= 2.6.32 */


CsrResult CsrSdioFunctionDriverRegister(CsrSdioFunctionDriver *functionDriver)
{
	struct glue_driver *glue_driver;

	os_trace_info("csr_sdio_mmc:%s: Enter => %p", __func__, functionDriver);

	glue_driver = kzalloc(sizeof(*glue_driver), GFP_KERNEL);
	if (glue_driver == NULL) {
		os_trace_err("csr_sdio_mmc:%s: error in kzalloc", __func__);
		return CSR_RESULT_FAILURE;
	}
	functionDriver->priv = glue_driver;

	glue_driver->functionDriver = functionDriver;

	add_driver(glue_driver);

	os_trace_dbg("csr_sdio_mmc:%s: Leave", __func__);

	return CSR_RESULT_SUCCESS;
}
EXPORT_SYMBOL(CsrSdioFunctionDriverRegister);

void CsrSdioFunctionDriverUnregister(CsrSdioFunctionDriver *functionDriver)
{
	struct glue_driver *glue_driver = functionDriver->priv;

	del_driver(glue_driver);
	kfree(glue_driver);
}
EXPORT_SYMBOL(CsrSdioFunctionDriverUnregister);

void CsrSdioInsertedAcknowledge(CsrSdioFunction *function, CsrResult result)
{
	struct glue_func *glue_func = function->priv;

	glue_func->acknowledge_result = result;
	complete(&glue_func->complete);
}
EXPORT_SYMBOL(CsrSdioInsertedAcknowledge);

void CsrSdioRemovedAcknowledge(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;

	complete(&glue_func->complete);
}
EXPORT_SYMBOL(CsrSdioRemovedAcknowledge);

void CsrSdioSuspendAcknowledge(CsrSdioFunction *function, CsrResult result)
{
	struct glue_func *glue_func = function->priv;

	glue_func->acknowledge_result = result;
	complete(&glue_func->complete);
}
EXPORT_SYMBOL(CsrSdioSuspendAcknowledge);

void CsrSdioResumeAcknowledge(CsrSdioFunction *function, CsrResult result)
{
	struct glue_func *glue_func = function->priv;

	glue_func->acknowledge_result = result;
	complete(&glue_func->complete);
}
EXPORT_SYMBOL(CsrSdioResumeAcknowledge);


void glue_irq_handler(struct sdio_func *func)
{
	struct glue_func            *glue_func = sdio_get_drvdata(func);
	CsrSdioInterruptDsrCallback dsr;

	set_bit(GLUE_BIT_INT_PENDING, &glue_func->bits);
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);
	sdio_release_host(func);

	if (glue_func->glue_driver->functionDriver->intr) {
		dsr = glue_func->glue_driver->functionDriver->intr(&glue_func->function);
		if (dsr)
			dsr(&glue_func->function);
	}

	wait_event(glue_func->wq, test_and_clear_bit(GLUE_BIT_INT_ACKED, &glue_func->bits));

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	clear_bit(GLUE_BIT_INT_PENDING, &glue_func->bits);
	wake_up(&glue_func->wq);
}

CsrResult CsrSdioInterruptEnable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              ret;

	mutex_lock(&glue_func->irq_mutex);

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	ret = sdio_claim_irq(func, glue_irq_handler);
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);
	sdio_release_host(func);

	mutex_unlock(&glue_func->irq_mutex);

	return CsrSdioStatusToResult(ret);
}
EXPORT_SYMBOL(CsrSdioInterruptEnable);

CsrResult CsrSdioInterruptDisable(CsrSdioFunction *function)
{
	struct glue_func   *glue_func = function->priv;
	struct sdio_func   *func = glue_func->func;
	struct mmc_host    *host = func->card->host;
	sdio_irq_handler_t *irq_handler;
	int                ret;

	/*
	 * Since we release and reclaim the host in this function use an
	 * additional mutex to prevent races between interrupt enable and
	 * disable.
	 */
	mutex_lock(&glue_func->irq_mutex);

	/*
	 * Ug, this is messy.
	 *
	 * If this is the last function with an interrupt handler then
	 * sdio_release_irq() will deadlock if we're currently inside the
	 * interrupt handler.  To avoid this we unclaim the host,
	 * acknowledge the interrupt and wait for the interrupt handler to
	 * reclaim the host and then try to reclaim it.
	 *
	 * Since the interrupt is not actually cleared, a livelock may
	 * occur with the interrupt handler constantly being
	 * re-entered. The irq thread sleeps for a bit (allowing us to
	 * claim the host) if process_sdio_pending_irqs() returns an
	 * error.  func->irq_handler is set to NULL to cause this.
	 *
	 * Note that kernel 3.0 addded a single function optimisation
	 * where the handler is called via card->sdio_single_irq->irq_handler
	 * with no check of irq_handler != NULL. This must be disabled to
	 * prevent a null pointer deref.
	 *
	 * func->irq_handler must be restored before calling
	 * sdio_release_irq() or it won't correctly stop the irq thread.
	 */
	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	irq_handler = func->irq_handler;
	func->irq_handler = NULL;
	while (host->sdio_irqs == 1 && test_bit(GLUE_BIT_INT_PENDING, &glue_func->bits)) {
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 0, 0)
		func->card->sdio_single_irq = NULL; /* Disable the single function optimisation */
#endif
		os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);
		sdio_release_host(func);
		CsrSdioInterruptAcknowledge(function);
		wait_event(glue_func->wq, test_bit(GLUE_BIT_INT_PENDING, &glue_func->bits) == 0);
		sdio_claim_host(func);
		os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num,  __func__);
	}
	func->irq_handler = irq_handler;
	os_trace_sdiolock("<==[%d] sdio_release_irq: %s", func->num, __func__);
	ret = sdio_release_irq(func);
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);
	sdio_release_host(func);

	mutex_unlock(&glue_func->irq_mutex);

	return CsrSdioStatusToResult(ret);
}
EXPORT_SYMBOL(CsrSdioInterruptDisable);

void CsrSdioInterruptAcknowledge(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;

	set_bit(GLUE_BIT_INT_ACKED, &glue_func->bits);
	wake_up(&glue_func->wq);
}
EXPORT_SYMBOL(CsrSdioInterruptAcknowledge);


CsrResult CsrSdioRead8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 *data)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err = 0;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address = 0x%08X", func->num, __func__, address);
	*data = sdio_readb(func, address, &err);
	os_trace_sdiolock("<==[%d] sdio_release: %s, data=0x%02X", func->num, __func__, *data);
	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioRead8);

CsrResult CsrSdioRead16(CsrSdioFunction *function, CsrUint32 address, CsrUint16 *data)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	uint8_t          h, l;
	int              err = 0;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address=0x%08X", func->num, __func__, address);
	l = sdio_readb(func, address, &err);
	if (err < 0) {
		goto out;
		os_trace_err("csr_sdio_mmc:%s:[E], read err=%d", __func__, err);
	}
	h = sdio_readb(func, address + 1, &err);
	if (err < 0) {
		os_trace_err("csr_sdio_mmc:%s:[E], read err=%d", __func__, err);
		goto out;
	}
	*data = (h << 8) | l;
out:
	os_trace_sdiolock("<==[%d] sdio_release: %s, data=0x%04X", func->num, __func__, *data);
	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioRead16);

CsrResult CsrSdioWrite8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 data)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err = 0;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address=0x%08X, data=0x%02X", func->num, __func__, address, data);
	sdio_writeb(func, data, address, &err);
	os_trace_sdiolock("<==[%d] sdio_release: %s, err=%d", func->num, __func__, err);
	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioWrite8);

CsrResult CsrSdioWrite16(CsrSdioFunction *function, CsrUint32 address, CsrUint16 data)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	uint8_t          h, l;
	int              err = 0;

	h = (data >> 8) & 0xff;
	l = (data >> 0) & 0xff;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address=0x%08X, data=0x%04X", func->num, __func__, address, data);
	sdio_writeb(func, h, address + 1, &err);
	if (err < 0)
		goto out;
	sdio_writeb(func, l, address, &err);
out:
	os_trace_sdiolock("<==[%d] sdio_release: %s, err=%d", func->num, __func__, err);
	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioWrite16);

CsrResult CsrSdioF0Read8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 *data)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err = 0;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address=0x%08X", func->num, __func__, address);
	*data = sdio_f0_readb(func, address, &err);
	os_trace_sdiolock("<==[%d] sdio_release: %s, data=0x%02X, err=%d", func->num, __func__, *data, err);
	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioF0Read8);

CsrResult CsrSdioF0Write8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 data)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err = 0;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address=0x%08X, data=0x%02X", func->num, __func__, address, data);
	sdio_f0_writeb(func, data, address, &err);
	os_trace_sdiolock("<==[%d] sdio_release: %s, err=%d", func->num, __func__, err);

	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioF0Write8);

CsrResult CsrSdioRead(CsrSdioFunction *function, CsrUint32 address, void *data, CsrUint32 length)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address=0x%08X, length=%d", func->num, __func__, address, length);
	err = sdio_readsb(func, data, address, length);
	os_trace_sdiolock("<==[%d] sdio_release: %s, err=%d", func->num, __func__, err);

	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioRead);

CsrResult CsrSdioWrite(CsrSdioFunction *function, CsrUint32 address,
		       const void *data, CsrUint32 length)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s, address=0x%08X, length=%d", func->num, __func__, address, length);
	err = sdio_writesb(func, address, (void *)data, length);
	os_trace_sdiolock("<==[%d] sdio_release: %s, err=%d", func->num, __func__, err);

	sdio_release_host(func);

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioWrite);

#define SDIOEMB_ENABLE_WAIT_TIME_MS 5000
#define SDIOEMB_ENABLE_POLL_TIME_MS 10

static int wait_for_io_ready(struct sdio_func *func, bool enable)
{
	uint8_t       io_rdy;
	unsigned long timeout;
	int           ret;

	timeout = jiffies + msecs_to_jiffies(SDIOEMB_ENABLE_WAIT_TIME_MS);

	for (;; ) {
		io_rdy = sdio_f0_readb(func, SDIO_CCCR_IO_READY, &ret);
		if (ret == -ENODEV)
			return CsrSdioStatusToResult(ret);
		else if (ret)
			goto loop;
		if (enable && (io_rdy & (1 << func->num)))
			return CSR_RESULT_SUCCESS;	/* Enabled */
		if (!enable && ((io_rdy & (1 << func->num)) == 0))
			return CSR_RESULT_SUCCESS;	/* Disabled */
loop:
		if (time_after(jiffies, timeout))
			break;
		msleep(SDIOEMB_ENABLE_POLL_TIME_MS);
	}
	return CSR_RESULT_FAILURE;
}

CsrResult CsrSdioFunctionEnable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err;
	CsrResult        res;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	err = sdio_enable_func(func);
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);

	sdio_release_host(func);

	if (!err) {
		sdio_claim_host(func);
		res = wait_for_io_ready(func, true);
		sdio_release_host(func);
		if (res != CSR_RESULT_SUCCESS)
			pr_err("%s: F%d IO not ready %d\n", __func__, func->num, res);
	}

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioFunctionEnable);

CsrResult CsrSdioFunctionDisable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              err;
	CsrResult        res;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	err = sdio_disable_func(func);
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);

	sdio_release_host(func);

	if (!err) {
		sdio_claim_host(func);
		res = wait_for_io_ready(func, false);
		sdio_release_host(func);
		if (res != CSR_RESULT_SUCCESS)
			pr_err("%s: F%d IO not disabled %d\n", __func__, func->num, res);
	}

	return CsrSdioStatusToResult(err);
}
EXPORT_SYMBOL(CsrSdioFunctionDisable);


CsrResult CsrSdioFunctionReenable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	uint8_t          io_en;
	unsigned long    timeout;
	int              ret;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	/*
	 * Write the function's enable bit to Extended I/O Enable.
	 *
	 * The register must be read and the bit checked as the enable bit
	 * will remain cleared if the function is still held in reset.
	 */
	timeout = jiffies + msecs_to_jiffies(RESET_TIMEOUT_MS);
	for (;; ) {
		io_en = 1 << func->num;
		sdio_f0_writeb(func, io_en, SDIO_CSR_EXT_IO_EN, &ret);
		if (ret)
			goto out;

		io_en = sdio_f0_readb(func, SDIO_CSR_EXT_IO_EN, &ret);
		if (ret)
			goto out;
		if (io_en & (1 << func->num))
			break;

		if (time_after(jiffies, timeout)) {
			ret = -ETIMEDOUT;
			goto out;
		}
		msleep(SDIOEMB_ENABLE_POLL_TIME_MS);
	}
	ret = wait_for_io_ready(func, true);

out:
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);
	sdio_release_host(func);
	return CsrSdioStatusToResult(ret);
}
EXPORT_SYMBOL(CsrSdioFunctionReenable);


/*
 * With the Linux MMC stack, it's up to the host controller driver to
 * manage the clocks to reduce power consumption so
 * CsrSdioFunctionIdle() and CsrSdioFunctionActive() do nothing.
 */
void CsrSdioFunctionIdle(CsrSdioFunction *function)
{
	OS_UNUSED_PARAMETER(function);
}
EXPORT_SYMBOL(CsrSdioFunctionIdle);

void CsrSdioFunctionActive(CsrSdioFunction *function)
{
	OS_UNUSED_PARAMETER(function);
}
EXPORT_SYMBOL(CsrSdioFunctionActive);

void CsrSdioPowerOff(CsrSdioFunction *function)
{
	OS_UNUSED_PARAMETER(function);
}
EXPORT_SYMBOL(CsrSdioPowerOff);

CsrResult CsrSdioPowerOn(CsrSdioFunction *function)
{
	OS_UNUSED_PARAMETER(function);
	return CSR_SDIO_RESULT_NOT_RESET;
}
EXPORT_SYMBOL(CsrSdioPowerOn);

CsrResult CsrSdioHardReset(CsrSdioFunction *function)
{
	OS_UNUSED_PARAMETER(function);
	return CSR_SDIO_RESULT_NOT_RESET;
}
EXPORT_SYMBOL(CsrSdioHardReset);

static int csr_io_rw_direct(struct mmc_card *card, int write, uint8_t fn,
			    uint32_t addr, uint8_t in, uint8_t *out)
{
	struct mmc_command cmd;
	int                err;

	BUG_ON(!card);
	BUG_ON(fn > 7);

	memset(&cmd, 0, sizeof(struct mmc_command));

	cmd.opcode = SD_IO_RW_DIRECT;
	cmd.arg = write ? 0x80000000 : 0x00000000;
	cmd.arg |= fn << 28;
	cmd.arg |= (write && out) ? 0x08000000 : 0x00000000;
	cmd.arg |= addr << 9;
	cmd.arg |= in;
	cmd.flags = MMC_RSP_SPI_R5 | MMC_RSP_R5 | MMC_CMD_AC;

	err = mmc_wait_for_cmd(card->host, &cmd, 0);
	if (err)
		return err;

	if (mmc_host_is_spi(card->host)) {
		/* host driver already reported errors */
	} else {
		if (cmd.resp[0] & R5_ERROR) {
			pr_err("%s: r5 error 0x%02x\n",
			       __func__, cmd.resp[0]);
			return -EIO;
		}
		if (cmd.resp[0] & R5_FUNCTION_NUMBER)
			return -EINVAL;
		if (cmd.resp[0] & R5_OUT_OF_RANGE)
			return -ERANGE;
	}

	if (out) {
		if (mmc_host_is_spi(card->host))
			*out = (cmd.resp[0] >> 8) & 0xFF;
		else
			*out = cmd.resp[0] & 0xFF;
	}

	return CSR_RESULT_SUCCESS;
}

static int sdio_set_block_size_ignore_first_error(struct sdio_func *func, unsigned blksz)
{
	int ret;

	if (blksz > func->card->host->max_blk_size)
		return -EINVAL;

	if (blksz == 0) {
		blksz = min(func->max_blksize, func->card->host->max_blk_size);
		blksz = min(blksz, 512u);
	}

	/*
	 * Ignore -ERANGE (OUT_OF_RANGE in R5) on the first byte as
	 * the block size may be invalid until both bytes are written.
	 */
	ret = csr_io_rw_direct(func->card, 1, 0,
			       SDIO_FBR_BASE(func->num) + SDIO_FBR_BLKSIZE,
			       blksz & 0xff, NULL);
	if (ret && ret != -ERANGE)
		return ret;
	ret = csr_io_rw_direct(func->card, 1, 0,
			       SDIO_FBR_BASE(func->num) + SDIO_FBR_BLKSIZE + 1,
			       (blksz >> 8) & 0xff, NULL);
	if (ret)
		return ret;
	func->cur_blksize = blksz;

	return 0;
}

CsrResult CsrSdioBlockSizeSet(CsrSdioFunction *function, CsrUint16 block_size)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	int              ret;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	ret = sdio_set_block_size(func, block_size);
	if (ret >= 0)
		function->blockSize = func->cur_blksize;
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);
	sdio_release_host(func);

	/* The block size occupies two bytes, meaning that the
	 * configured size can be temporarily invalid after the first
	 * write. Some CSR chips may return OUT_OF_RANGE in the R5 response
	 * to the first write, and so the the Linux MMC/SDIO driver
	 * fails the whole request with -ERANGE. If that happens, retry
	 * with a local version of sdio_set_block_size() that ignores
	 * the first error.
	 */
	if (ret == -ERANGE) {
		sdio_claim_host(func);
		os_trace_err("==>[%d] sdio_claim: %s", func->num, __func__);
		ret = sdio_set_block_size_ignore_first_error(func, block_size);
		if (ret >= 0)
			function->blockSize = func->cur_blksize;
		os_trace_err("<==[%d] sdio_release: %s", func->num, __func__);
		sdio_release_host(func);
	}

	return CsrSdioStatusToResult(ret);
}
EXPORT_SYMBOL(CsrSdioBlockSizeSet);

CsrResult CsrSdioMaxBusClockFrequencySet(CsrSdioFunction *function, CsrUint32 max_hz)
{
	struct glue_func *glue_func = function->priv;
	struct sdio_func *func = glue_func->func;
	struct mmc_host  *host = func->card->host;
	struct mmc_ios   *ios = &host->ios;

	sdio_claim_host(func);
	os_trace_sdiolock("==>[%d] sdio_claim: %s", func->num, __func__);
	if (max_hz > host->f_max)
		max_hz = host->f_max;
	ios->clock = max_hz;
	host->ops->set_ios(host, ios);
	os_trace_sdiolock("<==[%d] sdio_release: %s", func->num, __func__);
	sdio_release_host(func);

	return CSR_RESULT_SUCCESS;
}
EXPORT_SYMBOL(CsrSdioMaxBusClockFrequencySet);


/*
 * Any chip supported by CSR Synergy SDIO API.
 */
static const struct sdio_device_id csr_ids[] = {
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_UNIFI_3) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_UNIFI_4) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_BC6) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_BC7) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_DASH) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_WALDO) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_AMBER) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_A7CA) },
	{ SDIO_DEVICE(SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_CRESCENDO) },
	{ SDIO_DEVICE(SDIO_MANF_ID_SAMSUNG, SDIO_CARD_ID_SAMSUNG_S5N2230) },
	{ 0 },
};
MODULE_DEVICE_TABLE(sdio, csr_ids);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 32)
#ifdef CONFIG_PM

static const struct dev_pm_ops unifi_pm_ops = {
	.suspend = glue_suspend,
	.resume  = glue_resume,
};

#define UNIFI_PM_OPS  (&unifi_pm_ops)

#else

#define UNIFI_PM_OPS  NULL

#endif /* CONFIG_PM */
#endif /* kernel >= 2.6.32 */

static struct sdio_driver synergy_driver = {
	.probe      = glue_probe,
	.remove     = glue_remove,
	.name       = "synergy",
	.id_table   = csr_ids,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 32)
	.drv.pm     = UNIFI_PM_OPS,
#endif  /* kernel >= 2.6.32 */
};

static int __init synergy_mmc_init(void)
{
	return sdio_register_driver(&synergy_driver);
}
module_init(synergy_mmc_init);

static void __exit synergy_mmc_exit(void)
{
	sdio_unregister_driver(&synergy_driver);
}
module_exit(synergy_mmc_exit);

MODULE_DESCRIPTION("Qualcomm Synergy SDIO for the Linux MMC stack");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");
MODULE_VERSION(SDIOEMB_RELEASE_STR);
