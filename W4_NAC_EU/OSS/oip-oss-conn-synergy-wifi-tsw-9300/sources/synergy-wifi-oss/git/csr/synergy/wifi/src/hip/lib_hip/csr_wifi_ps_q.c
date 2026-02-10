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
#include "csr_wifi_hip_core_trace.h"
#endif
#include "csr_wifi_ps_q.h"
#include "csr_wifi_ps_circ.h"
#include "csr_wifi_ps_qsig.h"

#include "csr_wifi_ps_if.h"
#include "csr_wifi_ps.h"

#ifdef PS_USPACE
#include "csr_wifi_ps_card.h"
#endif

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListInit
 *
 *  Initialise list pointers.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *
 *  Returns:
 *      Nothing.
 * ---------------------------------------------------------------------------
 */
void csrWifiHipPacketSchedulerListInit(CsrWifiHipPacketSchedulerList *list)
{
    CSR_WIFI_HIP_SPINLOCK_CREATE(&list->lock);
    CSR_WIFI_HIP_SPINLOCK_LOCK(&list->lock);
    CSR_WIFI_HIP_LIST_INIT(&(list->list_pointers));
    CSR_WIFI_HIP_LIST_INIT(&(list->list_pointers));

    list->entries = 0;
    list->currentp = 0;
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
}
/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListDeInit
 *
 *  Unitialise list pointers.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *
 *  Returns:
 *      Nothing.
 * ---------------------------------------------------------------------------
 */
void csrWifiHipPacketSchedulerListDeinit(CsrWifiHipPacketSchedulerList *list)
{
    CSR_WIFI_HIP_SPINLOCK_DESTROY(&list->lock);
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListAddTail
 *
 *  Add entry to tail of list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *      entry             Pointer entry structure.
 *
 *  Returns:
 *      Nothing.
 * ---------------------------------------------------------------------------
 */
void csrWifiHipPacketSchedulerListAddTail(CsrWifiHipPacketSchedulerList *list, CsrWifiHipPacketSchedulerListEntry *entry)
{
    CSR_WIFI_HIP_SPINLOCK_LOCK(&list->lock);

    CSR_WIFI_HIP_LIST_ADD_TAIL_ENTRY((&(entry->list_pointers)), (&(list->list_pointers)));
    if (!list->currentp)
    {
        list->currentp = list->list_pointers.next;
    }
    entry->list = list;
    list->entries++;
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListRemoveEntry
 *
 *  Remove entry from list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *      entry             Pointer entry structure.
 *
 *  Returns:
 *      Nothing.
 * ---------------------------------------------------------------------------
 */
void csrWifiHipPacketSchedulerListRemoveEntry(CsrWifiHipPacketSchedulerList *list, CsrWifiHipPacketSchedulerListEntry *entry)
{
    list->currentp = entry->list_pointers.next;
    CSR_WIFI_HIP_LIST_DELETE_ENTRY(&entry->list_pointers);
    if (!list->list_pointers.next)
    {
        CSR_LOG_TEXT_ERROR((CsrWifiHipLto, CSR_WIFI_HIP_LTSO_PS,
                            "csrWifiHipPacketSchedulerListRemoveEntry: after delete, list_pointers.next=0, list_entries=%d\n",
                            list->entries - 1));
    }
    list->entries--;
    entry->list = 0;
    if (CSR_WIFI_HIP_LIST_IS_LIST_EMPTY(&list->list_pointers))
    {
        list->currentp = 0;
        if (list->entries > 1)
        {
            CSR_LOG_TEXT_ERROR((CsrWifiHipLto, CSR_WIFI_HIP_LTSO_PS,
                                "csrWifiHipPacketSchedulerListRemoveEntry: list=0x%p is empty, but entries=%d\n",
                                list, list->entries - 1));
        }
    }
    else
    {
        if (list->currentp == &(list->list_pointers))
        {
            list->currentp = list->list_pointers.next;
        }
    }
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListTakeFirst
 *
 *  Remove first entry from list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *      entry             Pointer entry structure.
 *
 *  Returns:
 *      Nothing.
 * ---------------------------------------------------------------------------
 */
CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListTakeFirst(CsrWifiHipPacketSchedulerList *list)
{
    CsrWifiHipPacketSchedulerListEntry *entry = 0;

    CSR_WIFI_HIP_SPINLOCK_LOCK(&list->lock);
    if (!CSR_WIFI_HIP_LIST_IS_LIST_EMPTY(&(list->list_pointers)))
    {
        entry = CSR_WIFI_HIP_LIST_LIST_ENTRY(list->list_pointers.next, CsrWifiHipPacketSchedulerListEntry, list_pointers);
    }
    if (entry)
    {
        if (entry->list != list)
        {
            CSR_LOG_TEXT_ERROR((CsrWifiHipLto, CSR_WIFI_HIP_LTSO_PS, "csrWifiHipPacketSchedulerListTakeFirst: entry=0x%p has list pointer 0x%p when taken from list 0x%p\n", entry, entry->list, list));
            CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
            return 0;
        }
        csrWifiHipPacketSchedulerListRemoveEntry(list, entry);
    }
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
    return entry;
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListGetFirst
 *
 *  Reset current pointer to first in list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *
 *  Returns:
 *      First in list.
 * ---------------------------------------------------------------------------
 */
CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListGetFirst(CsrWifiHipPacketSchedulerList *list)
{
    CsrWifiHipPacketSchedulerListEntry *entry;
    CSR_WIFI_HIP_SPINLOCK_LOCK(&list->lock);
    if (CSR_WIFI_HIP_LIST_IS_LIST_EMPTY(&(list->list_pointers)))
    {
        if (list->currentp)
        {
            CSR_LOG_TEXT_ERROR((CsrWifiHipLto, CSR_WIFI_HIP_LTSO_PS, "csrWifiHipPacketSchedulerListGetFirst: list is empty yet currentp != 0\n"));
            CSR_LOG_TEXT_ERROR((CsrWifiHipLto, CSR_WIFI_HIP_LTSO_PS, " list=0x%p currentp=0x%p\n", list, list->currentp));
            list->currentp = 0;
        }
        CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
        return 0;
    }
    list->currentp = list->list_pointers.next;
    if (!list->currentp)
    {
        CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
        return 0;
    }
    entry = CSR_WIFI_HIP_LIST_LIST_ENTRY(list->currentp, CsrWifiHipPacketSchedulerListEntry, list_pointers);
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
    return entry;
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListGetNext
 *
 *  Returns current pointer and then moves current pointer to next in list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *
 *  Returns:
 *      Current pointer.
 * ---------------------------------------------------------------------------
 */
CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListGetNext(CsrWifiHipPacketSchedulerList *list)
{
    CsrWifiHipPacketSchedulerListEntry *cur = 0;
    CSR_WIFI_HIP_SPINLOCK_LOCK(&list->lock);
    if (!list->currentp)
    {
        CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
        return 0;
    }
    cur = CSR_WIFI_HIP_LIST_LIST_ENTRY(list->currentp, CsrWifiHipPacketSchedulerListEntry, list_pointers);
    list->currentp = list->currentp->next;
    if (list->currentp == &(list->list_pointers))
    {
        list->currentp = list->list_pointers.next;
    }
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
    return cur;
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListPeek
 *
 *  Returns first entry in list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *
 *  Returns:
 *      First entry.
 * ---------------------------------------------------------------------------
 */
CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListPeek(CsrWifiHipPacketSchedulerList *list)
{
    CsrWifiHipPacketSchedulerListEntry *entry;
    CSR_WIFI_HIP_SPINLOCK_LOCK(&list->lock);
    if (CSR_WIFI_HIP_LIST_IS_LIST_EMPTY(&(list->list_pointers)))
    {
        CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
        return 0;
    }
    entry = CSR_WIFI_HIP_LIST_LIST_ENTRY(list->list_pointers.next, CsrWifiHipPacketSchedulerListEntry, list_pointers);
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
    return entry;
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListNext
 *
 *  Returns first entry in list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *
 *  Returns:
 *      First entry.
 * ---------------------------------------------------------------------------
 */
CsrWifiHipPacketSchedulerListEntry *csrWifiHipPacketSchedulerListNext(CsrWifiHipPacketSchedulerListEntry *entry)
{
    CsrWifiHipPacketSchedulerListEntry *list;
    CsrWifiHipPacketSchedulerListEntry *next;
    CSR_WIFI_HIP_SPINLOCK_LOCK(&entry->list->lock);
    list = (CsrWifiHipPacketSchedulerListEntry *) entry->list;


    if (entry->list_pointers.next == &(list->list_pointers))
    {
        CSR_WIFI_HIP_SPINLOCK_UNLOCK(&entry->list->lock);
        return 0;
    }
    next = CSR_WIFI_HIP_LIST_LIST_ENTRY(entry->list_pointers.next, CsrWifiHipPacketSchedulerListEntry, list_pointers);
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&entry->list->lock);
    return next;
}

/*
 * ---------------------------------------------------------------------------
 *  csrWifiHipPacketSchedulerListTake
 *
 *  Returns first entry in list.
 *
 *  Arguments:
 *      list              Pointer list structure.
 *
 *  Returns:
 *      First entry.
 * ---------------------------------------------------------------------------
 */
void csrWifiHipPacketSchedulerListTake(CsrWifiHipPacketSchedulerList *list, CsrWifiHipPacketSchedulerListEntry *entry)
{
    CSR_WIFI_HIP_SPINLOCK_LOCK(&list->lock);
    csrWifiHipPacketSchedulerListRemoveEntry(list, entry);
    CSR_WIFI_HIP_SPINLOCK_UNLOCK(&list->lock);
}
