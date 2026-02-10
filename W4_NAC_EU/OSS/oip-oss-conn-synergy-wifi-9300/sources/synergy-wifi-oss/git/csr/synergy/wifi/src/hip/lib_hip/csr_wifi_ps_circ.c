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

#include "csr_synergy.h"

#ifdef PS_USPACE
#include "csr_wifi_ps_types.h"
#else
#include "csr_wifi_hip_unifi.h"
#include "csr_wifi_hip_conversions.h"
#include "csr_wifi_hip_card.h"
#endif
#include "csr_wifi_ps_q.h"
#include "csr_wifi_ps_circ.h"
#include "csr_wifi_ps_qsig.h"

#include "csr_wifi_ps_if.h"
#include "csr_wifi_ps.h"

#ifdef PS_USPACE
#include "csr_wifi_ps_card.h"
#endif
void ps_circ_take(ps_circ_buffer_t *buf, CsrWifiHipPacketSchedulerQsig *qsig)
{

    CSR_WIFI_HIP_SPINLOCK_LOCK(&buf->lock);

    CSR_WIFI_PS_Q_INC_R(buf);

    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&buf->lock);
}

void ps_circ_init(ps_circ_buffer_t *buf, uint32_t len)
{
    CSR_WIFI_HIP_SPINLOCK_CREATE(&buf->lock);

    CSR_WIFI_PS_Q_INIT(buf, len);
}

void ps_circ_deinit(ps_circ_buffer_t *buf)
{
    CSR_WIFI_HIP_SPINLOCK_DESTROY(&buf->lock);
}

uint32_t ps_circ_len(ps_circ_buffer_t *buf)
{
    uint32_t len;

    CSR_WIFI_HIP_SPINLOCK_LOCK(&buf->lock);

    len = CSR_WIFI_PS_Q_SLOTS_USED(buf);

    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&buf->lock);

    return len;
}

uint32_t ps_circ_free(ps_circ_buffer_t *buf)
{
    uint32_t free_count;

    CSR_WIFI_HIP_SPINLOCK_LOCK(&buf->lock);

    free_count = CSR_WIFI_PS_Q_SLOTS_FREE(buf);

    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&buf->lock);

    return free_count;
}

CsrResult ps_circ_add_tail(ps_circ_buffer_t *buf, CsrWifiHipPacketSchedulerQsig *qsig)
{
    CsrUint16 index;
   
    CSR_WIFI_HIP_SPINLOCK_LOCK(&buf->lock);
    
    if (!(CSR_WIFI_PS_Q_SLOTS_FREE(buf)))
    {
        CSR_WIFI_HIP_SPINLOCK_UNLOCK(&buf->lock);
        return CSR_RESULT_FAILURE;
    }

    index = CSR_WIFI_PS_Q_NEXT_W_SLOT(buf);
    CSR_WIFI_PS_Q_SLOT_DATA(buf, index) = qsig;
    CSR_WIFI_PS_Q_INC_W(buf);
    
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&buf->lock);
    
    return CSR_RESULT_SUCCESS;
}

CsrWifiHipPacketSchedulerQsig *ps_circ_peek(ps_circ_buffer_t *buf)
{
    CsrUint16 index;
    
    CSR_WIFI_HIP_SPINLOCK_LOCK(&buf->lock);
    
    if (CSR_WIFI_PS_Q_SLOTS_USED(buf))
    {
        index = CSR_WIFI_PS_Q_NEXT_R_SLOT(buf);

        CSR_WIFI_HIP_SPINLOCK_UNLOCK(&buf->lock);
        return CSR_WIFI_PS_Q_SLOT_DATA(buf, index);
    }

    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&buf->lock);
    
    return 0;
}
