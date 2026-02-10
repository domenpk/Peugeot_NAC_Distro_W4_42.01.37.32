/*
 * Hydra drivers -- skeleton SDIO HIF driver (for Linux).
 *
 * Copyright (c) 2012-2015 The Linux Foundation. All rights reserved.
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
#include <linux/init.h>
#include <linux/kernel.h>

#include <hydra/service_driver.h>
#include <hydra/service.h>
#include <hydra/sdio.h>

#include <oska/trace.h>

static int sdio_function = -1;

module_param_named(function, sdio_function, int, 0444);
MODULE_PARM_DESC(function, "SDIO function, default is WLAN (4)");

#define SKELHIF_STUB_CSR_SDIO
#ifdef SKELHIF_STUB_CSR_SDIO

/*
 * Stub out the CSR SDIO functions, allowing this skeleton SDIO HIF driver to
 * be registered without actually doing any SDIO operations.
 */
#define CsrSdioFunctionEnable __CsrSdioFunctionEnable
#define CsrSdioFunctionDisable __CsrSdioFunctionDisable
#define CsrSdioInsertedAcknowledge __CsrSdioInsertedAcknowledge
#define CsrSdioRemovedAcknowledge __CsrSdioRemovedAcknowledge
#define CsrSdioFunctionDriverRegister __CsrSdioFunctionDriverRegister
#define CsrSdioFunctionDriverUnregister __CsrSdioFunctionDriverUnregister

static CsrSdioFunction sdio_stub_fn;

static CsrResult __CsrSdioFunctionEnable(CsrSdioFunction *function)
{
	os_trace_info("skelhif: CsrSdioFunctionEnable stub F%d enable",
		      function->sdioId.sdioFunction);

	return CSR_RESULT_SUCCESS;
}

static CsrResult __CsrSdioFunctionDisable(CsrSdioFunction *function)
{
	os_trace_info("skelhif: CsrSdioFunctionDisable stub F%d disable",
		      function->sdioId.sdioFunction);

	return CSR_RESULT_SUCCESS;
}

static void __CsrSdioInsertedAcknowledge(CsrSdioFunction *function, CsrResult status)
{
}

static void __CsrSdioRemovedAcknowledge(CsrSdioFunction *function)
{
}

static CsrResult __CsrSdioFunctionDriverRegister(CsrSdioFunctionDriver *funcdrv)
{
	sdio_stub_fn.sdioId.sdioFunction = (sdio_function == -1) ? 4 : sdio_function;

	os_trace_info("skelhif: CsrSdioFunctionDriverRegister stub calling ->inserted()");

	if (funcdrv->inserted)
		funcdrv->inserted(&sdio_stub_fn);

	return CSR_RESULT_SUCCESS;
}

static void __CsrSdioFunctionDriverUnregister(CsrSdioFunctionDriver *funcdrv)
{
	os_trace_info("skelhif: CsrSdioFunctionDriverUnregister stub calling ->removed()");

	if (funcdrv->removed)
		funcdrv->removed(&sdio_stub_fn);
}
#endif

/*
 * SDIO HIF Driver callbacks
 */
static int skelhif_sdio_setup(struct hydra_sdio_func *func, struct hydra_service *service,
			      const uint8_t *hif_info, size_t hif_info_len)
{
	CsrResult result;
	int       ret;

	os_trace_info("skelhif: F%d: setup SID %d", func->function->sdioId.sdioFunction, service->sid);

	if (++func->users > 1)
		return 0;

	/* Perform minimal interaction with subsystem firmware - just enable the SDIO function */
	result = CsrSdioFunctionEnable(func->function);
	if (result != CSR_RESULT_SUCCESS) {
		os_trace_err("skelhif: F%d: unable to enable function", func->function->sdioId.sdioFunction);
		ret = -EIO;
		goto err;
	} else
		os_trace_info("skelhif: F%d: SDIO function enabled", func->function->sdioId.sdioFunction);

	return 0;

err:
	CsrSdioFunctionDisable(func->function);
	func->users--;
	return ret;
}

static void skelhif_sdio_shutdown(struct hydra_sdio_func *func, struct hydra_service *service)
{
	os_trace_info("skelhif: F%d: shutdown SID %d", func->function->sdioId.sdioFunction, service->sid);

	if (--func->users > 0)
		return;

	CsrSdioFunctionDisable(func->function);

	os_trace_info("skelhif: F%d: SDIO function disabled", func->function->sdioId.sdioFunction);
}

static bool skelhif_sdio_enqueue(struct hydra_hif *hif, struct hydra_q *q,
				 struct hydra_mbuf *mbuf)
{
	os_trace_info("skelhif: enqueue %d/%04x %s",
		      q->service->sid, q->conid, hydra_q_dir_string(q));

	return false;
}

static bool skelhif_sdio_cancel(struct hydra_hif *hif, struct hydra_q *q,
				struct hydra_mbuf *mbuf, enum hydra_mbuf_status status)
{
	os_trace_info("skelhif: cancel %d/%04x %s",
		      q->service->sid, q->conid, hydra_q_dir_string(q));

	return false;
}

static int skelhif_sdio_map_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	int ret;

	os_trace_info("skelhif: F%d: map %d/%04x %s", func->function->sdioId.sdioFunction,
		      q->service->sid, q->conid, hydra_q_dir_string(q));

	ret = hydra_sdio_func_map_q(func, q);
	if (ret < 0)
		return ret;

	q->enqueue = skelhif_sdio_enqueue;
	q->cancel  = skelhif_sdio_cancel;

	return 0;
}

static void skelhif_sdio_unmap_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	os_trace_info("skelhif: F%d: unmap %d/%04x %s", func->function->sdioId.sdioFunction,
		      q->service->sid, q->conid, hydra_q_dir_string(q));

	hydra_sdio_func_unmap_q(func, q);
}

/*
 * SDIO Function Driver callbacks
 */
static void skelhif_sdio_inserted(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func;
	int                    ret;

	os_trace_info("skelhif: F%d: inserted", function->sdioId.sdioFunction);

	func = hydra_sdio_func_create(function);
	if (func == NULL)
		goto err;

	func->is_curator = false;
	func->setup      = skelhif_sdio_setup;
	func->shutdown   = skelhif_sdio_shutdown;
	func->map_q      = skelhif_sdio_map_q;
	func->unmap_q    = skelhif_sdio_unmap_q;

	func->interrupt_handler = NULL; /* Interrupts managed locally */

	function->driverData = func;

	ret = hydra_sdio_card_add_func(func);
	if (ret < 0)
		goto err;

	CsrSdioInsertedAcknowledge(function, CSR_RESULT_SUCCESS);
	return;

err:
	os_trace_info("skelhif: F%d: inserted error ", function->sdioId.sdioFunction);
	os_free(func);
	CsrSdioInsertedAcknowledge(function, CSR_RESULT_FAILURE);
}

static void skelhif_sdio_removed(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;

	os_trace_info("skelhif: F%d: removed", function->sdioId.sdioFunction);

	hydra_sdio_card_del_func(func);

	/* The HIF callbacks must be cleared as the func object can persist
	 * (due to refcount) after the HIF module has been unloaded.
	 */
	func->map_q = NULL;
	func->unmap_q = NULL;
	func->setup = NULL;
	func->shutdown = NULL;

	hydra_sdio_func_destroy(func);

	CsrSdioRemovedAcknowledge(function);
}

static void skelhif_sdio_dsr(CsrSdioFunction *function)
{
	os_trace_dbg("skelhif: F%d: interrupt", function->sdioId.sdioFunction);
}

static CsrSdioInterruptDsrCallback skelhif_sdio_isr(CsrSdioFunction *function)
{
	return skelhif_sdio_dsr;
}

/* Grab function 4 (Amber WLAN) by default.
 * Note that the Hydra drivers already provide a BT HIF driver for function 2.
 */
static CsrSdioFunctionId     skelhif_sdio_ids[] = {
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_AMBER, 4, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_A7CA, 3, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_CRESCENDO, 4, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_SAMSUNG, SDIO_CARD_ID_SAMSUNG_S5N2230, 4, CSR_SDIO_ANY_SDIO_INTERFACE, },
};

static CsrSdioFunctionDriver skelhif_sdio_driver = {
	skelhif_sdio_inserted,
	skelhif_sdio_removed,
	skelhif_sdio_isr,
	NULL,
	NULL,
	skelhif_sdio_ids,
	sizeof(skelhif_sdio_ids) / sizeof(skelhif_sdio_ids[0]),
};

/*
 * Module initialisation callbacks
 */
static int hydra_skelhif_init(void)
{
	int i;

	os_trace_info("Hydra skeleton SDIO HIF driver");

	if (sdio_function != -1) {
		for (i = 0; i < sizeof(skelhif_sdio_ids) / sizeof(skelhif_sdio_ids[0]); i++)
			skelhif_sdio_ids[i].sdioFunction = sdio_function;
		os_trace_info("claim function %d", sdio_function);
	}

	return CsrSdioFunctionDriverRegister(&skelhif_sdio_driver);
}
module_init(hydra_skelhif_init);

static void hydra_skelhif_exit(void)
{
	os_trace_info("Hydra skeleton SDIO HIF driver exit");

	CsrSdioFunctionDriverUnregister(&skelhif_sdio_driver);
}
module_exit(hydra_skelhif_exit);

MODULE_DESCRIPTION("Qualcomm Hydra skeleton SDIO HIF driver");
MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_LICENSE("Dual BSD/GPL");