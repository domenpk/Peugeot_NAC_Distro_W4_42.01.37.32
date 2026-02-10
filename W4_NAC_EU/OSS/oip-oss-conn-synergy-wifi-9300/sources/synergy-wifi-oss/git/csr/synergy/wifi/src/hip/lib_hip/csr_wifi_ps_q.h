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

#ifndef CSR_WIFI_PS_Q_H__
#define CSR_WIFI_PS_Q_H__

#include "csr_synergy.h"
#include "csr_wifi_hip_list.h"
#include "csr_framework_ext.h"
#include "csr_wifi_hip_spinlock.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * This structure must be placed first in a structure to be added
 * to a list so that the address of the structure and the address
 * of this structure coincide.
 */
struct csrWifiHipPacketSchedulerList;

typedef struct csrWifiHipPacketSchedulerListEntry
{
    struct listHeader                     list_pointers;
    struct csrWifiHipPacketSchedulerList *list;
} CsrWifiHipPacketSchedulerListEntry;

typedef struct csrWifiHipPacketSchedulerList
{
    struct listHeader  list_pointers;
    struct listHeader *currentp;
    CsrInt32           entries;
    CsrWifiHipSpinlock lock;
} CsrWifiHipPacketSchedulerList;

extern void csrWifiHipPacketSchedulerListAddTail(CsrWifiHipPacketSchedulerList *list, CsrWifiHipPacketSchedulerListEntry *q);
extern void ps_list_del(CsrWifiHipPacketSchedulerList *list, CsrWifiHipPacketSchedulerListEntry *q);
extern CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListTakeFirst(CsrWifiHipPacketSchedulerList *list);
extern CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListGetFirst(CsrWifiHipPacketSchedulerList *list);
extern CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListGetNext(CsrWifiHipPacketSchedulerList *list);
extern CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListPeek(CsrWifiHipPacketSchedulerList *list);
extern CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListNext(CsrWifiHipPacketSchedulerListEntry *entry);
extern void csrWifiHipPacketSchedulerListTake(CsrWifiHipPacketSchedulerList *list, CsrWifiHipPacketSchedulerListEntry *ptr);
extern void csrWifiHipPacketSchedulerListInit(CsrWifiHipPacketSchedulerList *list);
extern void csrWifiHipPacketSchedulerListDeinit(CsrWifiHipPacketSchedulerList *list);

#ifdef __cplusplus
}
#endif
#endif
