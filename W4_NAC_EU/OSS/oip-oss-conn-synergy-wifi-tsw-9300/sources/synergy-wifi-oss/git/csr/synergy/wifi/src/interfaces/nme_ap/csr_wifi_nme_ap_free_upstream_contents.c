/*****************************************************************************

    Copyright (c) 2009-2016 Qualcomm Technologies International, Ltd.
        All rights reserved


*****************************************************************************/

/* Note: this is an auto-generated file. */

#include "csr_synergy.h"

#include "csr_pmem.h"
#include "csr_wifi_nme_ap_prim.h"
#include "csr_wifi_nme_ap_lib.h"

static void CsrWifiNmeApStartCfmFreeContents(CsrWifiNmeApStartCfm *message)
{
    CsrPmemFree(message->errorValues);
    message->errorValues = NULL;
}

static void CsrWifiNmeApBlackListCfmFreeContents(CsrWifiNmeApBlackListCfm *message)
{
    CsrPmemFree(message->getAddresses);
    message->getAddresses = NULL;
}

/*----------------------------------------------------------------------------*
 *  NAME
 *      CsrWifiNmeApFreeUpstreamMessageContents
 *
 *  DESCRIPTION
 *
 *
 *  PARAMETERS
 *      eventClass: only the value CSR_WIFI_NME_AP_PRIM will be handled
 *      message:    the message to free
 *----------------------------------------------------------------------------*/
void CsrWifiNmeApFreeUpstreamMessageContents(CsrUint16 eventClass, void *message)
{
    CsrWifiFsmEvent *evt = (CsrWifiFsmEvent *) message;
    if (evt && (eventClass == CSR_WIFI_NME_AP_PRIM))
    {
        switch (evt->type)
        {
            case CSR_WIFI_NME_AP_START_CFM:
                CsrWifiNmeApStartCfmFreeContents((CsrWifiNmeApStartCfm *) message);
                break;
            case CSR_WIFI_NME_AP_BLACK_LIST_CFM:
                CsrWifiNmeApBlackListCfmFreeContents((CsrWifiNmeApBlackListCfm *) message);
                break;
            default:
                break;
        }
    }
}
