/*
 * libsdio -- CSR SDIO API implementation.
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <stddef.h>

#include <oska/types.h>
#include <oska/alloc.h>
#include <oska/time.h>
#include <oska/event.h>
#include <oska/mutex.h>
#include <oska/list.h>

#include <sdioemb/libsdio.h>
#include <sdioemb/sdio.h>
#include <csr_sdio.h>

#define IO_EN_TIMEOUT_MS 5000

struct glue_driver {
	struct os_list_node   node;
	CsrSdioFunctionDriver *functionDriver;
};

#define to_glue_driver(n) (struct glue_driver *)(               \
		(uint8_t *)(n) - offsetof(struct glue_driver, node))

struct glue_func {
	CsrSdioFunction     function; /* must be first */
	struct os_list_node node;
	CsrSdioCard         *card;
	sdio_uif_t          sdev;
	struct glue_driver  *glue_driver;
	os_event_t          acknowledge_event;
	CsrResult           acknowledge_result;
};

#define to_glue_func(n) (struct glue_func *)((uint8_t *)(n) - offsetof(struct glue_func, node))

struct CsrSdioCardImpl {
	struct glue_func *func[SDIO_MAX_FUNCTIONS];
	os_mutex_t       mutex;
	CsrUint8         pendingIntAcks;
	sdio_uif_t       sdev;
};

static os_mutex_t     glue_mutex;
static struct os_list glue_drivers;
static struct os_list glue_funcs;

static CsrResult libsdio_status_to_csrresult(int status)
{
	switch (status) {
	case SDIO_SUCCESS:
		return CSR_RESULT_SUCCESS;
	case SDIO_EINVAL:
		return CSR_SDIO_RESULT_INVALID_VALUE;
	case SDIO_ENODEV:
		return CSR_SDIO_RESULT_NO_DEVICE;
	case SDIO_EIO:
		return CSR_SDIO_RESULT_CRC_ERROR;
	case SDIO_ETIMEDOUT:
		return CSR_SDIO_RESULT_TIMEOUT;
	default:
		return CSR_RESULT_FAILURE;
	}
}

/*
 * Does an SDIO function driver work with this SDIO function?
 *
 * FIXME: move this generic code elsewhere?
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
		    (a->sdioInterface == CSR_SDIO_ANY_SDIO_INTERFACE || a->sdioInterface == b->sdioInterface))
			return TRUE;
	}
	return FALSE;
}

static CsrResult wait_for_acknowledge(struct glue_func *glue_func)
{
	os_event_wait(&glue_func->acknowledge_event);
	return glue_func->acknowledge_result;
}

static CsrResult try_insert(struct glue_driver *glue_driver, struct glue_func *glue_func)
{
	CsrResult result = CSR_SDIO_RESULT_NO_DEVICE;

	if (CsrSdioFunctionDriverMatch(glue_driver->functionDriver, &glue_func->function)) {
		glue_func->glue_driver = glue_driver;
		glue_driver->functionDriver->inserted(&glue_func->function);
		result = wait_for_acknowledge(glue_func);
		if (result)
			glue_func->glue_driver = NULL;
	}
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
	struct os_list_node *node;
	CsrResult           result;

	os_mutex_lock(&glue_mutex);

	os_list_add_tail(&glue_funcs, &glue_func->node);

	for (node = os_list_head(&glue_drivers); node != os_list_end(&glue_drivers);
	     node = node->next) {
		struct glue_driver *glue_driver = to_glue_driver(node);

		result = try_insert(glue_driver, glue_func);
		if (result == CSR_RESULT_SUCCESS)
			break;
	}

	os_mutex_unlock(&glue_mutex);
}

static void del_func(struct glue_func *glue_func)
{
	os_mutex_lock(&glue_mutex);

	os_list_del(&glue_func->node);
	try_remove(glue_func->glue_driver, glue_func);

	os_mutex_unlock(&glue_mutex);
}

static void add_driver(struct glue_driver *glue_driver)
{
	struct os_list_node *node;

	os_mutex_lock(&glue_mutex);

	os_list_add_tail(&glue_drivers, &glue_driver->node);

	for (node = os_list_head(&glue_funcs); node != os_list_end(&glue_funcs); node = node->next) {
		struct glue_func *glue_func = to_glue_func(node);
		try_insert(glue_driver, glue_func);
	}

	os_mutex_unlock(&glue_mutex);
}

static void del_driver(struct glue_driver *glue_driver)
{
	struct os_list_node *node;

	os_mutex_lock(&glue_mutex);

	os_list_del(&glue_driver->node);

	for (node = os_list_head(&glue_funcs); node != os_list_end(&glue_funcs); node = node->next) {
		struct glue_func *glue_func = to_glue_func(node);
		try_remove(glue_driver, glue_func);
	}

	os_mutex_unlock(&glue_mutex);
}

CsrResult CsrSdioFunctionDriverRegister(CsrSdioFunctionDriver *functionDriver)
{
	struct glue_driver *glue_driver;

	glue_driver = os_alloc(sizeof(*glue_driver));
	if (glue_driver == NULL)
		return CSR_RESULT_FAILURE;
	functionDriver->priv = glue_driver;

	glue_driver->functionDriver = functionDriver;

	add_driver(glue_driver);

	return CSR_RESULT_SUCCESS;
}

void CsrSdioFunctionDriverUnregister(CsrSdioFunctionDriver *functionDriver)
{
	struct glue_driver *glue_driver = functionDriver->priv;

	del_driver(glue_driver);
	os_free(glue_driver);
}

void CsrSdioInsertedAcknowledge(CsrSdioFunction *function, CsrResult result)
{
	struct glue_func *glue_func = function->priv;

	glue_func->acknowledge_result = result;
	os_event_raise(&glue_func->acknowledge_event, 1);
}

void CsrSdioRemovedAcknowledge(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;

	os_event_raise(&glue_func->acknowledge_event, 1);
}

CsrResult CsrSdioRead8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 *data)
{
	struct glue_func *glue_func = function->priv;
	int              status;

	status = sdio_read8(glue_func->sdev, function->sdioId.sdioFunction, address, data);
	return libsdio_status_to_csrresult(status);
}

CsrResult CsrSdioF0Read8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 *data)
{
	struct glue_func *glue_func = function->priv;
	int              status;

	status = sdio_read8(glue_func->sdev, 0, address, data);
	return libsdio_status_to_csrresult(status);
}

CsrResult CsrSdioWrite8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 data)
{
	struct glue_func *glue_func = function->priv;
	int              status;

	status = sdio_write8(glue_func->sdev, function->sdioId.sdioFunction, address, data);
	return libsdio_status_to_csrresult(status);
}

CsrResult CsrSdioF0Write8(CsrSdioFunction *function, CsrUint32 address, CsrUint8 data)
{
	struct glue_func *glue_func = (struct glue_func *)function->priv;
	int              status;

	status = sdio_write8(glue_func->sdev, 0, address, data);
	return libsdio_status_to_csrresult(status);
}

CsrResult CsrSdioRead16(CsrSdioFunction *function, CsrUint32 address, CsrUint16 *data)
{
	CsrResult csrResult;
	CsrUint8  b0, b1;

	csrResult = CsrSdioRead8(function, address, &b0);
	if (csrResult != CSR_RESULT_SUCCESS)
		return csrResult;

	csrResult = CsrSdioRead8(function, address + 1, &b1);
	if (csrResult != CSR_RESULT_SUCCESS)
		return csrResult;

	*data = ((CsrUint16)b1 << 8) | b0;

	return CSR_RESULT_SUCCESS;
}

CsrResult CsrSdioWrite16(CsrSdioFunction *function, CsrUint32 address, CsrUint16 data)
{
	CsrResult csrResult;
	CsrUint8  b0, b1;

	b1 = (CsrUint8)((data >> 8) & 0xFF);
	csrResult = CsrSdioWrite8(function, address + 1, b1);
	if (csrResult != CSR_RESULT_SUCCESS)
		return csrResult;

	b0 = (CsrUint8)(data & 0xFF);
	csrResult = CsrSdioWrite8(function, address, b0);
	if (csrResult != CSR_RESULT_SUCCESS)
		return csrResult;
	return CSR_RESULT_SUCCESS;
}

CsrResult CsrSdioRead(CsrSdioFunction *function, CsrUint32 address, void *data, CsrUint32 length)
{
	CsrInt32         rc;
	struct glue_func *glue_func = (struct glue_func *)function->priv;

	rc = sdio_read(glue_func->sdev, function->sdioId.sdioFunction, address, data, length,
		       function->blockSize);
	if (rc)
		return CSR_RESULT_FAILURE;
	return CSR_RESULT_SUCCESS;
}

CsrResult CsrSdioWrite(CsrSdioFunction *function, CsrUint32 address,
		       const void *data, CsrUint32 length)
{
	CsrInt32         rc;
	struct glue_func *glue_func = (struct glue_func *)function->priv;

	rc = sdio_write(glue_func->sdev, function->sdioId.sdioFunction, address, data, length,
			function->blockSize);
	if (rc)
		return CSR_RESULT_FAILURE;
	return CSR_RESULT_SUCCESS;
}

static CsrResult wait_for_io_ready(CsrSdioFunction *function, CsrUint8 val)
{
	CsrUint8  bit = 1 << function->sdioId.sdioFunction;
	CsrUint32 end;
	CsrUint8  io_ready;
	CsrResult result;

	end = os_current_time_ms() + IO_EN_TIMEOUT_MS;
	for (;; ) {
		result = CsrSdioF0Read8(function, SDIO_CCCR_IO_READY, &io_ready);
		if (result != CSR_RESULT_SUCCESS)
			return result;
		if ((io_ready & bit) == val)
			return CSR_RESULT_SUCCESS;
		if (os_time_after(os_current_time_ms(), end))
			return CSR_RESULT_FAILURE;
		os_sleep_ms(10);
	}
}

CsrResult CsrSdioFunctionEnable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = (struct glue_func *)function->priv;
	CsrUint8         bit = 1 << function->sdioId.sdioFunction;
	CsrUint8         io_en;
	CsrResult        result;

	os_mutex_lock(&glue_func->card->mutex);

	result = CsrSdioF0Read8(function, SDIO_CCCR_IO_EN, &io_en);
	if (result != CSR_RESULT_SUCCESS)
		goto out;
	io_en |= bit;
	result = CsrSdioF0Write8(function, SDIO_CCCR_IO_EN, io_en);
	if (result != CSR_RESULT_SUCCESS)
		goto out;
	result = wait_for_io_ready(function, bit);
out:
	os_mutex_unlock(&glue_func->card->mutex);
	return result;
}

CsrResult CsrSdioFunctionDisable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = (struct glue_func *)function->priv;
	CsrUint8         bit = 1 << function->sdioId.sdioFunction;
	CsrUint8         io_en;
	CsrResult        result;

	os_mutex_lock(&glue_func->card->mutex);

	result = CsrSdioF0Read8(function, SDIO_CCCR_IO_EN, &io_en);
	if (result != CSR_RESULT_SUCCESS)
		goto out;
	io_en &= ~bit;
	result = CsrSdioF0Write8(function, SDIO_CCCR_IO_EN, io_en);
	if (result != CSR_RESULT_SUCCESS)
		goto out;
	result = wait_for_io_ready(function, 0);
out:
	os_mutex_unlock(&glue_func->card->mutex);
	return result;
}

CsrResult CsrSdioInterruptEnable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = (struct glue_func *)function->priv;
	CsrUint32        bit = 1 << function->sdioId.sdioFunction;
	CsrUint8         int_en;
	CsrResult        result;

	os_mutex_lock(&glue_func->card->mutex);

	result = CsrSdioF0Read8(function, SDIO_CCCR_INT_EN, &int_en);
	if (result == CSR_RESULT_SUCCESS) {
		int_en |= bit | SDIO_CCCR_INT_EN_MIE;
		result = CsrSdioF0Write8(function, SDIO_CCCR_INT_EN, int_en);
	}

	os_mutex_unlock(&glue_func->card->mutex);
	return result;
}


CsrResult CsrSdioInterruptDisable(CsrSdioFunction *function)
{
	struct glue_func *glue_func = (struct glue_func *)function->priv;
	CsrUint32        bit = 1 << function->sdioId.sdioFunction;
	CsrUint8         int_en;
	CsrResult        result;

	os_mutex_lock(&glue_func->card->mutex);

	result = CsrSdioF0Read8(function, SDIO_CCCR_INT_EN, &int_en);
	if (result == CSR_RESULT_SUCCESS) {
		int_en &= ~bit;
		result = CsrSdioF0Write8(function, SDIO_CCCR_INT_EN, int_en);
	}

	os_mutex_unlock(&glue_func->card->mutex);
	return result;
}


void CsrSdioInterruptAcknowledge(CsrSdioFunction *function)
{
	struct glue_func *glue_func = (struct glue_func *)function->priv;

	os_mutex_lock(&glue_func->card->mutex);

	glue_func->card->pendingIntAcks &= ~(1 << function->sdioId.sdioFunction);

	if (glue_func->card->pendingIntAcks == 0)
		sdio_interrupt_unmask(glue_func->sdev);

	os_mutex_unlock(&glue_func->card->mutex);
}


void CsrSdioSuspendAcknowledge(CsrSdioFunction *function, CsrResult result)
{
	/* No-op as suspend/resume is not supported. */
}

void CsrSdioResumeAcknowledge(CsrSdioFunction *function, CsrResult result)
{
	/* No-op as suspend/resume is not supported. */
}


CsrResult CsrSdioMaxBusClockFrequencySet(CsrSdioFunction *function, CsrUint32 maxFrequency)
{
	struct glue_func *glue_func = (struct glue_func *)function->priv;

	sdio_set_max_bus_freq(glue_func->sdev, (int)maxFrequency);
	return CSR_RESULT_SUCCESS;
}


CsrResult CsrSdioPowerOn(CsrSdioFunction *function)
{
	return CSR_SDIO_RESULT_NOT_RESET;
}

void CsrSdioPowerOff(CsrSdioFunction *function)
{
}

void CsrSdioFunctionActive(CsrSdioFunction *function)
{
}

void CsrSdioFunctionIdle(CsrSdioFunction *function)
{
}

CsrResult CsrSdioHardReset(CsrSdioFunction *function)
{
	struct glue_func *glue_func = function->priv;
	int              status;

	status = sdio_hard_reset(glue_func->sdev);
	return libsdio_status_to_csrresult(status);
}

CsrResult CsrSdioBlockSizeSet(CsrSdioFunction *function, CsrUint16 blockSize)
{
	struct glue_func *glue_func = function->priv;
	int              status;

	status = sdio_set_block_size(glue_func->sdev, (int)function->sdioId.sdioFunction, blockSize);
	if (status == SDIO_SUCCESS)
		function->blockSize = sdio_block_size(glue_func->sdev, (int)function->sdioId.sdioFunction);

	return libsdio_status_to_csrresult(status);
}

static void glue_int_handler(sdio_uif_t sdev, void *arg)
{
	CsrSdioCard                 *card = arg;
	CsrSdioInterruptDsrCallback dsr;
	uint8_t                     int_pending;
	int                         f;
	int                         status;

	status = sdio_read8(sdev, 0, SDIO_CCCR_INT_PENDING, &int_pending);
	if (status != SDIO_SUCCESS)
		return;

	os_mutex_lock(&card->mutex);

	for (f = 1; f < SDIO_MAX_FUNCTIONS; f++) {
		struct glue_func *glue_func = card->func[f];
		int              bit = 1 << f;

		if (int_pending & bit && card->func[f]) {
			card->pendingIntAcks |= bit;

			dsr = glue_func->glue_driver->functionDriver->intr(&glue_func->function);
			if (dsr)
				dsr(&glue_func->function);
		}
	}

	if (card->pendingIntAcks)
		sdio_interrupt_mask(sdev);

	os_mutex_unlock(&card->mutex);
}

CsrSdioCard *CsrSdioCardAdd(const char *device)
{
	CsrSdioCard      *card;
	struct glue_func *glue_func;
	int              f = 0;

	card = os_alloc(sizeof(*card));
	if (card == NULL)
		return NULL;

	card->sdev = sdio_open(device, glue_int_handler, card);
	if (!card->sdev)
		goto err;

	for (f = 1; f <= sdio_num_functions(card->sdev); f++) {
		glue_func = card->func[f] = os_alloc(sizeof(*glue_func));
		if (glue_func == NULL)
			goto err;

		glue_func->function.sdioId.manfId        = sdio_manf_id(card->sdev);
		glue_func->function.sdioId.cardId        = sdio_card_id(card->sdev);
		glue_func->function.sdioId.sdioFunction  = f;
		glue_func->function.sdioId.sdioInterface = sdio_std_if(card->sdev, f);
		glue_func->function.blockSize = sdio_block_size(card->sdev, f);
		glue_func->function.priv      = glue_func;
		glue_func->card = card;
		glue_func->sdev = card->sdev;

		add_func(glue_func);
	}

	return card;

err:
	if (card) {
		for (; f > 0; f--)
			os_free(card->func[f]);
		if (card->sdev)
			sdio_close(card->sdev);
		os_free(card);
	}
	return NULL;
}

void CsrSdioCardDel(CsrSdioCard *card)
{
	int f;

	if (card == NULL)
		return;

	for (f = 1; f < SDIO_MAX_FUNCTIONS; f++)
		if (card->func[f]) {
			del_func(card->func[f]);
			os_free(card->func[f]);
		}
	sdio_close(card->sdev);
	os_free(card);
}

void CsrSdioModuleInit(void)
{
	os_mutex_init(&glue_mutex);
	os_list_init(&glue_drivers);
	os_list_init(&glue_funcs);
}

void CsrSdioModuleCleanup(void)
{
	os_mutex_destroy(&glue_mutex);
}
