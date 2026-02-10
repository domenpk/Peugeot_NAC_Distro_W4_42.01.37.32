/*****************************************************************************

    Copyright (c) 2009-2016 Qualcomm Technologies International, Ltd.
        All rights reserved


*****************************************************************************/

/* Note: this is an auto-generated file. */

#include "csr_synergy.h"

#include "csr_pmem.h"
#include "csr_wifi_router_prim.h"
#include "csr_wifi_router_lib.h"

static void CsrWifiRouterMaPacketIndFreeContents(CsrWifiRouterMaPacketInd *message)
{
    CsrPmemFree(message->frame);
    message->frame = NULL;
}

/*----------------------------------------------------------------------------*
 *  NAME
 *      CsrWifiRouterFreeUpstreamMessageContents
 *
 *  DESCRIPTION
 *
 *
 *  PARAMETERS
 *      eventClass: only the value CSR_WIFI_ROUTER_PRIM will be handled
 *      message:    the message to free
 *----------------------------------------------------------------------------*/
void CsrWifiRouterFreeUpstreamMessageContents(CsrUint16 eventClass, void *message)
{
    CsrWifiFsmEvent *evt = (CsrWifiFsmEvent *) message;
    if (evt && (eventClass == CSR_WIFI_ROUTER_PRIM))
    {
        switch (evt->type)
        {
            case CSR_WIFI_ROUTER_MA_PACKET_IND:
                CsrWifiRouterMaPacketIndFreeContents((CsrWifiRouterMaPacketInd *) message);
                break;
            default:
                break;
        }
    }
}
