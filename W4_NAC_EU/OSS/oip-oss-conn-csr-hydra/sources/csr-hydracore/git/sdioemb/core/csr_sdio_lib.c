/*
 * Synergy compatible API (additional library functions).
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
#include "csr_sdio_internal.h"

CsrResult CsrSdioFunctionReenable(CsrSdioFunction *function)
{
	struct glue_func *glue = function->priv;
	CsrStatus        ret;

	ret = sdioemb_reenable_csr_function(glue->fdev);
	return CsrSdioStatusToResult(ret);
}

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

CsrResult CsrSdioStatusToResult(CsrStatus status)
{
	if (!CSR_STATUS_FAILURE(status))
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
