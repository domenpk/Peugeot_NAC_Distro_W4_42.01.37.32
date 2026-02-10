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
 * FILE : csr_wifi_hip_radar_priv.h
 *
 * PURPOSE : Internal defintions for RDM (Radar Dection Module).
 *
 * Externa use: The structure type CsrWifiHipRdmPriv can be used by the HIP driver to reserve
 * RDM private data structure if the driver choose to pass the pointer to reserved RDM data
 * rather than letting RDM to allocate.
 * ---------------------------------------------------------------------------
 */

#ifndef CSR_WIFI_HIP_RADAR_PRIV_H__
#define CSR_WIFI_HIP_RADAR_PRIV_H__

#include "csr_types.h"
#include "csr_wifi_hip_radar.h"

#ifdef __cplusplus
extern "C" {
#endif


/* Defined the RDM private data structure CsrWifiHipRdmPriv here.
*   It is optinally for the HIP driver to include this header to reserve the RDM private data outside RDM.
*/



typedef struct
{
    CsrInt16                state;   
    CsrInt16                drv_instance;
    void *                  hip_handle;
    void *                  drv_rdm_priv_reserved;
}CsrWifiHipRdmPriv;


#ifdef __cplusplus
}
#endif

#endif /* __CSR_WIFI_HIP_RADAR_PRIV_H__ */
