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

#ifndef CSR_WIFI_PS_QSIG_H__
#define CSR_WIFI_PS_QSIG_H__

#include "csr_synergy.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UNIFI_QSIG_BUF 1500

#ifdef PS_USPACE
#define UNIFI_MAX_DATA_REFERENCES 2
#define UNIFI_PACKED_SIGBUF_SIZE   64

typedef struct card_signal
{
    CsrUint8 sigbuf[UNIFI_PACKED_SIGBUF_SIZE];

    /* Length of the SIGNAL inside sigbuf */
    CsrUint16 signal_length;

    CsrWifiHipBulkDataDesc bulkdata[UNIFI_MAX_DATA_REFERENCES];

    CsrInt16 cfm;
} card_signal_t;
#endif


struct csrWifiPacketSchedulerCommonPart;
typedef struct csrWifiHipPacketSchedulerQsig
{
    CsrWifiHipPacketSchedulerListEntry       qptr;
    card_signal_t                            signal;
    struct csrWifiPacketSchedulerCommonPart *cp;
    CsrUint16                                data_len;
    enum
    {
        SIGNAL_CTRL = 0,
        SIGNAL_MGMT = 1,
        SIGNAL_UNICAST = 2,
        SIGNAL_MULTICAST = 3
    } type;
    CsrUint16 pri;
    CsrUint16 ref;
} CsrWifiHipPacketSchedulerQsig;

#define qsig_get_signal_ptr(qsig) (&(qsig->signal))
#define qsig_set_signal_copy(qsig, signal) (qsig->signal = *signal)
#define qsig_get_signal_raw_datalen(qsig) (qsig->signal.bulkdata[0].data_length + qsig->signal.bulkdata[1].data_length)
#define qsig_get_signal_datalen(qsig) (qsig->data_len)
#define qsig_set_signal_datalen(qsig, len) (qsig->data_len = len)
#define qsig_get_signal_type(qsig) (qsig->type)
#define qsig_set_signal_type(qsig, typ) (qsig->type = typ)
#define qsig_set_signal_pri(qsig, pr) (qsig->pri = pr)
#define qsig_get_signal_pri(qsig) (qsig->pri)

#ifdef __cplusplus
}
#endif
#endif
