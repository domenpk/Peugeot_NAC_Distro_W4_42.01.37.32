/*
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef CSR_SDIO_WDF_H__
#define CSR_SDIO_WDF_H__

#include <wdf.h>

NTSTATUS CsrSdioWdfDeviceInit(WDFDEVICE device);
void CsrSdioWdfDeviceCleanup(WDFDEVICE device);

NTSTATUS CsrSdioWdfDeviceAdd(WDFDEVICE device);
void CsrSdioWdfDeviceDel(WDFDEVICE device);

NTSTATUS CsrSdioWdfDeviceSuspend(WDFDEVICE device);
NTSTATUS CsrSdioWdfDeviceResume(WDFDEVICE device);

#endif /* #ifndef CSR_SDIO_WDF_H__ */
