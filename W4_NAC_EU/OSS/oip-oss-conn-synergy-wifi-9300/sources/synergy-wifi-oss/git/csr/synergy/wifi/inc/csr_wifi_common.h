/*****************************************************************************

 * Copyright (c) 2010-2016 Qualcomm Technologies International, Ltd.
        All rights reserved


*****************************************************************************/

#ifndef CSR_WIFI_COMMON_H__
#define CSR_WIFI_COMMON_H__

#include "csr_synergy.h"

#include "csr_types.h"
#include "csr_result.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MAC address */
typedef struct
{
    CsrUint8 a[6];
} CsrWifiMacAddress;

/* IPv4 address */
typedef struct
{
    CsrUint8 a[4];
} CsrWifiIp4Address;

/* IPv6 address */
typedef struct
{
    CsrUint8 a[16];
} CsrWifiIp6Address;

typedef struct
{
    CsrUint8 ssid[32];
    CsrUint8 length;
} CsrWifiSsid;

typedef struct
{
    CsrUint32 dataLength;
    CsrUint8 *data;
} CsrWifiDataBlock;

#define CsrWifiDataBlockCopyContents(pDest__, pSrc__) \
    (pDest__)->dataLength = (pSrc__)->dataLength; \
    (pDest__)->data = (pSrc__)->dataLength ? (CsrUint8 *) CsrMemDup((pSrc__)->data, (pSrc__)->dataLength) : NULL;

typedef struct
{
    CsrUint8 channel;
    CsrUint8 globalOpClass;
    CsrUint8 flags;
    CsrUint8 maxTxPower;
} CsrWifiChannelInfo;

/*******************************************************************************

  DESCRIPTION
    Result values used on the Wifi Interfaces

 VALUES
    CSR_RESULT_SUCCESS
                   - The request/procedure succeeded
    CSR_RESULT_FAILURE
                   - The request/procedure did not succeed because of an error
    CSR_WIFI_RESULT_NOT_FOUND
                   - The request did not succeed because some resource was not
                     found.
    CSR_WIFI_RESULT_TIMED_OUT
                   - The request/procedure did not succeed because of a time out
    CSR_WIFI_RESULT_CANCELLED
                   - The request was canceled due to another conflicting
                     request that was issued before this one was completed
    CSR_WIFI_RESULT_INVALID_PARAMETER
                   - The request/procedure did not succeed because it had an
                     invalid parameter
    CSR_WIFI_RESULT_NO_ROOM
                   - The request did not succeed due to a lack of resources,
                     e.g. out of memory problem.
    CSR_WIFI_RESULT_UNSUPPORTED
                   - The request/procedure did not succeed because the feature
                     is not supported yet
    CSR_WIFI_RESULT_UNAVAILABLE
                   - The request cannot be processed at this time
    CSR_WIFI_RESULT_WIFI_OFF
                   - The requested action is not available because Wi-Fi is
                     currently off
    CSR_WIFI_RESULT_SECURITY_ERROR
                   - The request/procedure did not succeed because of a security
                     error
    CSR_WIFI_RESULT_MIB_SET_FAILURE
                   - MIB Set Failure: either the MIB OID to be written to does
                     not exist or the MIB Value is invalid.
    CSR_WIFI_RESULT_INVALID_INTERFACE_TAG
                   - The supplied Interface Tag is not valid.
    CSR_WIFI_RESULT_P2P_NOA_CONFIG_CONFLICT
                   - The new NOA configuration conflicts with the existing NOA configuration
                     hence not accepted"
    CSR_WIFI_RESULT_INTERFACE_IN_USE
                   - The requested Interface Tag is already in use.
    CSR_WIFI_RESULT_INVALID_MIB_PARAMETER
                   - The MIB has an invalid value for the request/procedure
*******************************************************************************/
#define CSR_WIFI_RESULT_NOT_FOUND                 ((CsrResult) 0x0001)
#define CSR_WIFI_RESULT_TIMED_OUT                 ((CsrResult) 0x0002)
#define CSR_WIFI_RESULT_CANCELLED                 ((CsrResult) 0x0003)
#define CSR_WIFI_RESULT_INVALID_PARAMETER         ((CsrResult) 0x0004)
#define CSR_WIFI_RESULT_NO_ROOM                   ((CsrResult) 0x0005)
#define CSR_WIFI_RESULT_UNSUPPORTED               ((CsrResult) 0x0006)
#define CSR_WIFI_RESULT_UNAVAILABLE               ((CsrResult) 0x0007)
#define CSR_WIFI_RESULT_WIFI_OFF                  ((CsrResult) 0x0008)
#define CSR_WIFI_RESULT_SECURITY_ERROR            ((CsrResult) 0x0009)
#define CSR_WIFI_RESULT_MIB_SET_FAILURE           ((CsrResult) 0x000A)
#define CSR_WIFI_RESULT_INVALID_INTERFACE_TAG     ((CsrResult) 0x000B)
#define CSR_WIFI_RESULT_P2P_NOA_CONFIG_CONFLICT   ((CsrResult) 0x000C)
#define CSR_WIFI_RESULT_INTERFACE_IN_USE          ((CsrResult) 0x000D)
#define CSR_WIFI_RESULT_PBC_SESSION_OVERLAP       ((CsrResult) 0x000E)
#define CSR_WIFI_RESULT_INVALID_MIB_PARAMETER     ((CsrResult) 0x000F)
#define CSR_WIFI_RESULT_EXPECTED_SECURITY_ERROR   ((CsrResult) 0x0010)

/*******************************************************************************

  DESCRIPTION
    Channel flags used in the

  VALUES
    CSR_WIFI_CHANNEL_FLAGS_NO_OUTDOOR_MASK
                   - The channel is not used in outdoor, indoor use only
    CSR_WIFI_CHANNEL_FLAGS_DFS_MASK
                   - The channel is a DFS channel
    CSR_WIFI_CHANNEL_FLAGS_RADAR_MASK
                   - The channel radar status is not cleared,
                     NOP has not expired
    CSR_WIFI_CHANNEL_FLAGS_NOT_FOR_AP_MASK
                   - The channel shall not used for AP/P2P-GO
    CSR_WIFI_CHANNEL_FLAGS_EXT_CAC_MASK
                   - The channel uses extended CAC time (10 minutes)
*******************************************************************************/
#define CSR_WIFI_CHANNEL_FLAGS_NO_OUTDOOR_MASK          ((CsrUint8) 0x01)
#define CSR_WIFI_CHANNEL_FLAGS_DFS_MASK                 ((CsrUint8) 0x02)
#define CSR_WIFI_CHANNEL_FLAGS_RADAR_MASK               ((CsrUint8) 0x04)
#define CSR_WIFI_CHANNEL_FLAGS_NOT_FOR_AP_MASK          ((CsrUint8) 0x08)
#define CSR_WIFI_CHANNEL_FLAGS_EXT_CAC_MASK             ((CsrUint8) 0x10)


/* Create a CsrUint16 ChannelInfo value from a Global Operating Class and channel */
#define CsrWifiChannelInfoCreate(globalOperatingClass, channel) ((CsrUint16) (((globalOperatingClass) << 8) | ((CsrUint8) (channel))))

/* Extract the Channel Number from a ChannelInfo value */
#define CsrWifiChannelInfoGetChannel(channelInfo) ((CsrUint8) ((channelInfo) & 0xFF))

/* Extract the Global Operating Class from a ChannelInfo value */
#define CsrWifiChannelInfoGetGlobalOperatingClass(channelInfo) ((CsrUint8) (((channelInfo) >> 8) & 0xFF))

/* Function Pointer Proto for Pretty Printing Signals */
typedef CsrSize (CsrWifiMsgSnprintfFunc)(void *msg, CsrCharString *str, CsrSize strLength);

#ifdef __cplusplus
}
#endif

#endif
