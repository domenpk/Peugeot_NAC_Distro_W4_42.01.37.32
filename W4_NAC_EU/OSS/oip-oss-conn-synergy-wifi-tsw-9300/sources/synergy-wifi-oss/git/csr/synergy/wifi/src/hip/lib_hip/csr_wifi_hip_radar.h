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

/*
 * ---------------------------------------------------------------------------
 *
 * FILE : csr_wifi_hip_radar.h
 *
 * PURPOSE : RDM (Radar Dection Module) interface to the Wifi HIP driver
 *
  * ---------------------------------------------------------------------------
 */

#ifndef CSR_WIFI_HIP_RADAR_H__
#define CSR_WIFI_HIP_RADAR_H__

#include "csr_types.h"
#include "csr_result.h"
#include "csr_wifi_hip_sigs.h"
        /* For defintion of CSR_RADAR_LOG_ENTRY, CSR_CHANNEL_FREQUENCY */

#ifdef __cplusplus
extern "C" {
#endif

/* The bitfields defined in hip_signals.xml are not auto-generated in csr_wifi_hip_sigs.h.
*   So we define radar related bitfields here.
*/

typedef enum
{
    CSR_HIP_RADAR_SIGNAL_PULSE = 0,
    CSR_HIP_RADAR_SIGNAL_CHIRP = 1,
    CSR_HIP_RADAR_SIGNAL_GEN = 2
}CsrHipRadarSignalType;

typedef enum
{
    CSR_HIP_RADAR_UNKNOWN = 0,
    CSR_HIP_RADAR_DETECTED = 1,
    CSR_HIP_RADAR_LOG_ENTRY_AVAIL = 2,
    CSR_HIP_RADAR_HW_OVERFLOW = 3,
    CSR_HIP_RADAR_SW_OVERFLOW = 4,
    CSR_HIP_RADAR_ERROR = 5
}CsrHipRadarStatus;

#define CSR_GET_RADAR_SIGNAL_TYPE(__radar_signal)   ( (CsrHipRadarSignalType)((__radar_signal>>8) & 0x0003) )
#define CSR_GET_RADAR_BURST_START(__radar_signal)   ( ((__radar_signal)>>14) & 0x0001)
#define CSR_GET_RADAR_BURST_END(__radar_signal)     ( ((__radar_signal)>>15) & 0x0001)
#define CSR_GET_RADAR_STATUS(__radar_status)        ( (CsrHipRadarStatus)((__radar_status)&0x00FF) )
#define CSR_SET_RADAR_STATUS(__radar_status, __new_status)      __radar_status = ((__radar_status)&0xFF00) | ((__new_status)&0x00FF)


/* Interface for RDM */

typedef enum
{
    CSR_RADAR_COMMAND_NONE = 0,
    CSR_RADAR_SET_OPTIONS = 1
}CsrWifiHipRadarCommand; 


typedef struct
{
    void *                      hip_handle;
    void    *                   rdm_priv_reserved;
                /* Set to NULL if the driver let the RDM to allocate its private data structure.
                 * Set to non-NULL if the driver passes the reserved private RDM data of type
                 * CsrWifiHipRdmPriv declared in csr_wifi_hip_radar_priv.h.
                */
} CsrWifiHipRadarModuleInit;

typedef struct
{
    CsrWifiHipRadarCommand  command;
    CsrInt32                option;
} CsrWifiHipRadarOption;

typedef struct
{
    CSR_RADAR_LOG_ENTRY *   log_entries;
    CsrUint32               num_entries;
    CSR_CHANNEL_FREQUENCY   frequency;
    CsrUint16               radar_signal;
    CsrUint8 *              ptr_to_packed_radar_status;
} CsrWifiHipRadarInd;


/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipRadarCreate
 *
 *      Initialise an RDM instance and allocate resoueces on card insertion.
 *
 *  Arguments:
 *      list            Head of the list to initialise.
 *
 *  Returns:
 *      The pointer to RDM private data structure.
 *      NULL, if allocation fails.
 *
 * ---------------------------------------------------------------------------
 */
void* CsrWifiHipRadarCreate(CsrWifiHipRadarModuleInit *radarModuleInit);

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipRadarFree
 *
 *      Free an RDM instance.
 *
 *  Arguments:
 *      rdmHandle       The RDM handle returned by CsrWifiHipRadarCreate().
 *
 *  Returns:
 *      CSR_SUCCESS\CSR_FAILURE
 *
 * ---------------------------------------------------------------------------
 */
CsrResult CsrWifiHipRadarFree(void *rdmHandle);

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipRadarStart
 *
 *      Start radar-detection operation on device start/restart.
 *
 *  Arguments:
 *      rdmHandle       The RDM handle returned by CsrWifiHipRadarCreate().
 *      DrvInstance     The driver instance for debug print
 *
 *  Returns:
 *      CSR_SUCCESS\CSR_FAILURE
 *
 * ---------------------------------------------------------------------------
 */
CsrResult CsrWifiHipRadarStart(void *rdmHandle, CsrInt16 DrvInstance);

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipRadarStop
 *
 *      Stop radar-detection operation on device reset.
 *
 *  Arguments:
 *      rdmHandle       The RDM handle returned by CsrWifiHipRadarCreate().
 *
 *  Returns:
 *      CSR_SUCCESS\CSR_FAILURE
 *
 * ---------------------------------------------------------------------------
 */
CsrResult CsrWifiHipRadarStop(void *rdmHandle);

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipRadarControl
 *
 *      Set the options radar-detection operation.
 *
 *  Arguments:
 *      rdmHandle       The RDM handle returned by CsrWifiHipRadarCreate().
 *      radarOption     The radra options to set.
 *
 *  Returns:
 *      CSR_SUCCESS\CSR_FAILURE
 *
 * ---------------------------------------------------------------------------
 */
CsrResult CsrWifiHipRadarControl(void *rdmHandle, CsrWifiHipRadarOption *radarOption);

/*
 * ---------------------------------------------------------------------------
 *  CsrWifiHipRadarProcessLog
 *
 *      Process  radar log sent by the device.
 *
 *  Arguments:
 *      rdmHandle      The RDM handle returned by CsrWifiHipRadarCreate().
 *      radarLog        The radar log sent by the device
 *
 *  Returns:
 *      CSR_SUCCESS\CSR_FAILURE
 *
 *  Note:
 *      The driver registered callback may be called if RDM has reached a verdict.
 *
 * ---------------------------------------------------------------------------
 */
CsrResult CsrWifiHipRadarProcessInd(void *rdmHandle, CsrWifiHipRadarInd *radarInd);

#ifdef __cplusplus
}
#endif

#endif /* __CSR_WIFI_HIP_RADAR_H__ */
