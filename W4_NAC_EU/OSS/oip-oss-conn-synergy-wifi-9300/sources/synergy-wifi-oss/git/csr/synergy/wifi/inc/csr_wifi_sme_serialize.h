/*****************************************************************************

    Copyright (c) 2009-2016 Qualcomm Technologies International, Ltd.
        All rights reserved


*****************************************************************************/

/* Note: this is an auto-generated file. */

#ifndef CSR_WIFI_SME_SERIALIZE_H__
#define CSR_WIFI_SME_SERIALIZE_H__

#include "csr_synergy.h"

#include "csr_types.h"
#include "csr_pmem.h"
#include "csr_wifi_msgconv.h"

#include "csr_wifi_sme_prim.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void CsrWifiSmePfree(void *ptr);

#define CsrWifiSmeActivateReqSer CsrWifiEventSer
#define CsrWifiSmeActivateReqDes CsrWifiEventDes
#define CsrWifiSmeActivateReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeActivateReqSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeBlacklistReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeBlacklistReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeBlacklistReqSizeof(void *msg);
extern void CsrWifiSmeBlacklistReqSerFree(void *msg);

#define CsrWifiSmeCalibrationDataGetReqSer CsrWifiEventSer
#define CsrWifiSmeCalibrationDataGetReqDes CsrWifiEventDes
#define CsrWifiSmeCalibrationDataGetReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeCalibrationDataGetReqSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeConnectReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeConnectReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeConnectReqSizeof(void *msg);
extern void CsrWifiSmeConnectReqSerFree(void *msg);

#define CsrWifiSmeDeactivateReqSer CsrWifiEventSer
#define CsrWifiSmeDeactivateReqDes CsrWifiEventDes
#define CsrWifiSmeDeactivateReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeDeactivateReqSerFree CsrWifiSmePfree

#define CsrWifiSmeDisconnectReqSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeDisconnectReqDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeDisconnectReqSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeDisconnectReqSerFree CsrWifiSmePfree

#define CsrWifiSmeEventMaskSetReqSer CsrWifiEventCsrUint32Ser
#define CsrWifiSmeEventMaskSetReqDes CsrWifiEventCsrUint32Des
#define CsrWifiSmeEventMaskSetReqSizeof CsrWifiEventCsrUint32Sizeof
#define CsrWifiSmeEventMaskSetReqSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeKeyReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeKeyReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeKeyReqSizeof(void *msg);
#define CsrWifiSmeKeyReqSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeGetReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeGetReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeGetReqSizeof(void *msg);
extern void CsrWifiSmeGetReqSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeSetReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeSetReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeSetReqSizeof(void *msg);
extern void CsrWifiSmeSetReqSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeMulticastAddressReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeMulticastAddressReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeMulticastAddressReqSizeof(void *msg);
extern void CsrWifiSmeMulticastAddressReqSerFree(void *msg);

extern CsrUint8 *CsrWifiSmePmkidReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmePmkidReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmePmkidReqSizeof(void *msg);
extern void CsrWifiSmePmkidReqSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeScanFullReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeScanFullReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeScanFullReqSizeof(void *msg);
extern void CsrWifiSmeScanFullReqSerFree(void *msg);

#define CsrWifiSmeScanResultsFlushReqSer CsrWifiEventSer
#define CsrWifiSmeScanResultsFlushReqDes CsrWifiEventDes
#define CsrWifiSmeScanResultsFlushReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeScanResultsFlushReqSerFree CsrWifiSmePfree

#define CsrWifiSmeScanResultsGetReqSer CsrWifiEventSer
#define CsrWifiSmeScanResultsGetReqDes CsrWifiEventDes
#define CsrWifiSmeScanResultsGetReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeScanResultsGetReqSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeTspecReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeTspecReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeTspecReqSizeof(void *msg);
extern void CsrWifiSmeTspecReqSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeWifiFlightmodeReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeWifiFlightmodeReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeWifiFlightmodeReqSizeof(void *msg);
extern void CsrWifiSmeWifiFlightmodeReqSerFree(void *msg);

#define CsrWifiSmeWifiOffReqSer CsrWifiEventSer
#define CsrWifiSmeWifiOffReqDes CsrWifiEventDes
#define CsrWifiSmeWifiOffReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeWifiOffReqSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeWifiOnReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeWifiOnReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeWifiOnReqSizeof(void *msg);
extern void CsrWifiSmeWifiOnReqSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeCloakedSsidsSetReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeCloakedSsidsSetReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeCloakedSsidsSetReqSizeof(void *msg);
extern void CsrWifiSmeCloakedSsidsSetReqSerFree(void *msg);

#define CsrWifiSmeCloakedSsidsGetReqSer CsrWifiEventSer
#define CsrWifiSmeCloakedSsidsGetReqDes CsrWifiEventDes
#define CsrWifiSmeCloakedSsidsGetReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeCloakedSsidsGetReqSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeInterfaceAddReqSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeInterfaceAddReqDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeInterfaceAddReqSizeof(void *msg);
#define CsrWifiSmeInterfaceAddReqSerFree CsrWifiSmePfree

#define CsrWifiSmeInterfaceDelReqSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeInterfaceDelReqDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeInterfaceDelReqSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeInterfaceDelReqSerFree CsrWifiSmePfree

#define CsrWifiSmeDfsClearNolReqSer CsrWifiEventSer
#define CsrWifiSmeDfsClearNolReqDes CsrWifiEventDes
#define CsrWifiSmeDfsClearNolReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeDfsClearNolReqSerFree CsrWifiSmePfree

#define CsrWifiSmeGetChannelListReqSer CsrWifiEventSer
#define CsrWifiSmeGetChannelListReqDes CsrWifiEventDes
#define CsrWifiSmeGetChannelListReqSizeof CsrWifiEventSizeof
#define CsrWifiSmeGetChannelListReqSerFree CsrWifiSmePfree

#define CsrWifiSmeActivateCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeActivateCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeActivateCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeActivateCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeAssociationCompleteIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeAssociationCompleteIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeAssociationCompleteIndSizeof(void *msg);
extern void CsrWifiSmeAssociationCompleteIndSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeAssociationStartIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeAssociationStartIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeAssociationStartIndSizeof(void *msg);
#define CsrWifiSmeAssociationStartIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeBlacklistCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeBlacklistCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeBlacklistCfmSizeof(void *msg);
extern void CsrWifiSmeBlacklistCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeCalibrationDataGetCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeCalibrationDataGetCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeCalibrationDataGetCfmSizeof(void *msg);
extern void CsrWifiSmeCalibrationDataGetCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeConnectCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeConnectCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeConnectCfmSizeof(void *msg);
extern void CsrWifiSmeConnectCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeConnectionQualityIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeConnectionQualityIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeConnectionQualityIndSizeof(void *msg);
#define CsrWifiSmeConnectionQualityIndSerFree CsrWifiSmePfree

#define CsrWifiSmeDeactivateCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeDeactivateCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeDeactivateCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeDeactivateCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeDisconnectCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeDisconnectCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeDisconnectCfmSizeof(void *msg);
#define CsrWifiSmeDisconnectCfmSerFree CsrWifiSmePfree

#define CsrWifiSmeEventMaskSetCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeEventMaskSetCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeEventMaskSetCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeEventMaskSetCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeIbssStationIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeIbssStationIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeIbssStationIndSizeof(void *msg);
#define CsrWifiSmeIbssStationIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeKeyCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeKeyCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeKeyCfmSizeof(void *msg);
#define CsrWifiSmeKeyCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeMediaStatusIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeMediaStatusIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeMediaStatusIndSizeof(void *msg);
extern void CsrWifiSmeMediaStatusIndSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeGetCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeGetCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeGetCfmSizeof(void *msg);
extern void CsrWifiSmeGetCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeSetCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeSetCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeSetCfmSizeof(void *msg);
extern void CsrWifiSmeSetCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeMicFailureIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeMicFailureIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeMicFailureIndSizeof(void *msg);
#define CsrWifiSmeMicFailureIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeMulticastAddressCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeMulticastAddressCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeMulticastAddressCfmSizeof(void *msg);
extern void CsrWifiSmeMulticastAddressCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmePmkidCandidateListIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmePmkidCandidateListIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmePmkidCandidateListIndSizeof(void *msg);
extern void CsrWifiSmePmkidCandidateListIndSerFree(void *msg);

extern CsrUint8 *CsrWifiSmePmkidCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmePmkidCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmePmkidCfmSizeof(void *msg);
extern void CsrWifiSmePmkidCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeRoamCompleteIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeRoamCompleteIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeRoamCompleteIndSizeof(void *msg);
#define CsrWifiSmeRoamCompleteIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeRoamStartIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeRoamStartIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeRoamStartIndSizeof(void *msg);
#define CsrWifiSmeRoamStartIndSerFree CsrWifiSmePfree

#define CsrWifiSmeScanFullCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeScanFullCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeScanFullCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeScanFullCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeScanResultIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeScanResultIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeScanResultIndSizeof(void *msg);
extern void CsrWifiSmeScanResultIndSerFree(void *msg);

#define CsrWifiSmeScanResultsFlushCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeScanResultsFlushCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeScanResultsFlushCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeScanResultsFlushCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeScanResultsGetCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeScanResultsGetCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeScanResultsGetCfmSizeof(void *msg);
extern void CsrWifiSmeScanResultsGetCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeTspecIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeTspecIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeTspecIndSizeof(void *msg);
extern void CsrWifiSmeTspecIndSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeTspecCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeTspecCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeTspecCfmSizeof(void *msg);
extern void CsrWifiSmeTspecCfmSerFree(void *msg);

#define CsrWifiSmeWifiFlightmodeCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeWifiFlightmodeCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeWifiFlightmodeCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeWifiFlightmodeCfmSerFree CsrWifiSmePfree

#define CsrWifiSmeWifiOffIndSer CsrWifiEventCsrUint8Ser
#define CsrWifiSmeWifiOffIndDes CsrWifiEventCsrUint8Des
#define CsrWifiSmeWifiOffIndSizeof CsrWifiEventCsrUint8Sizeof
#define CsrWifiSmeWifiOffIndSerFree CsrWifiSmePfree

#define CsrWifiSmeWifiOffCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeWifiOffCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeWifiOffCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeWifiOffCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeWifiOnCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeWifiOnCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeWifiOnCfmSizeof(void *msg);
#define CsrWifiSmeWifiOnCfmSerFree CsrWifiSmePfree

#define CsrWifiSmeCloakedSsidsSetCfmSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeCloakedSsidsSetCfmDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeCloakedSsidsSetCfmSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeCloakedSsidsSetCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeCloakedSsidsGetCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeCloakedSsidsGetCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeCloakedSsidsGetCfmSizeof(void *msg);
extern void CsrWifiSmeCloakedSsidsGetCfmSerFree(void *msg);

extern CsrUint8 *CsrWifiSmeWifiOnIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeWifiOnIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeWifiOnIndSizeof(void *msg);
#define CsrWifiSmeWifiOnIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeCoreDumpIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeCoreDumpIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeCoreDumpIndSizeof(void *msg);
extern void CsrWifiSmeCoreDumpIndSerFree(void *msg);

#define CsrWifiSmeAmpStatusChangeIndSer CsrWifiEventCsrUint16CsrUint8Ser
#define CsrWifiSmeAmpStatusChangeIndDes CsrWifiEventCsrUint16CsrUint8Des
#define CsrWifiSmeAmpStatusChangeIndSizeof CsrWifiEventCsrUint16CsrUint8Sizeof
#define CsrWifiSmeAmpStatusChangeIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeInterfaceAddIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeInterfaceAddIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeInterfaceAddIndSizeof(void *msg);
#define CsrWifiSmeInterfaceAddIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeInterfaceAddCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeInterfaceAddCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeInterfaceAddCfmSizeof(void *msg);
#define CsrWifiSmeInterfaceAddCfmSerFree CsrWifiSmePfree

#define CsrWifiSmeInterfaceDelIndSer CsrWifiEventCsrUint16Ser
#define CsrWifiSmeInterfaceDelIndDes CsrWifiEventCsrUint16Des
#define CsrWifiSmeInterfaceDelIndSizeof CsrWifiEventCsrUint16Sizeof
#define CsrWifiSmeInterfaceDelIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeInterfaceDelCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeInterfaceDelCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeInterfaceDelCfmSizeof(void *msg);
#define CsrWifiSmeInterfaceDelCfmSerFree CsrWifiSmePfree

#define CsrWifiSmeSuspendIndSer CsrWifiEventSer
#define CsrWifiSmeSuspendIndDes CsrWifiEventDes
#define CsrWifiSmeSuspendIndSizeof CsrWifiEventSizeof
#define CsrWifiSmeSuspendIndSerFree CsrWifiSmePfree

#define CsrWifiSmeResumeIndSer CsrWifiEventSer
#define CsrWifiSmeResumeIndDes CsrWifiEventDes
#define CsrWifiSmeResumeIndSizeof CsrWifiEventSizeof
#define CsrWifiSmeResumeIndSerFree CsrWifiSmePfree

#define CsrWifiSmeRadarIndSer CsrWifiEventCsrUint16CsrUint8Ser
#define CsrWifiSmeRadarIndDes CsrWifiEventCsrUint16CsrUint8Des
#define CsrWifiSmeRadarIndSizeof CsrWifiEventCsrUint16CsrUint8Sizeof
#define CsrWifiSmeRadarIndSerFree CsrWifiSmePfree

#define CsrWifiSmeDfsClearNolCfmSer CsrWifiEventSer
#define CsrWifiSmeDfsClearNolCfmDes CsrWifiEventDes
#define CsrWifiSmeDfsClearNolCfmSizeof CsrWifiEventSizeof
#define CsrWifiSmeDfsClearNolCfmSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeDfsStatusIndSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeDfsStatusIndDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeDfsStatusIndSizeof(void *msg);
#define CsrWifiSmeDfsStatusIndSerFree CsrWifiSmePfree

extern CsrUint8 *CsrWifiSmeGetChannelListCfmSer(CsrUint8 *ptr, CsrSize *len, void *msg);
extern void *CsrWifiSmeGetChannelListCfmDes(CsrUint8 *buffer, CsrSize len);
extern CsrSize CsrWifiSmeGetChannelListCfmSizeof(void *msg);
extern void CsrWifiSmeGetChannelListCfmSerFree(void *msg);


#ifdef __cplusplus
}
#endif
#endif /* CSR_WIFI_SME_SERIALIZE_H__ */
