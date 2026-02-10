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
#include "csr_wifi_hip_log_text.h"
#include <linux/inetdevice.h>
#include <linux/notifier.h>

#include "os_linux_priv.h"
#include "csr_wifi_hip_conversions.h"

/*
 * The inet notifier is global and not per-netdev.  To avoid having a
 * notifier registered when there are no unifi devices present, it's
 * registered after the first unifi network device is registered, and
 * unregistered when the last unifi network device is unregistered.
 */

static atomic_t inet_notif_refs = ATOMIC_INIT(0);

static int uf_inetaddr_event(struct notifier_block *notif, unsigned long event, void *ifa)
{
    struct net_device *ndev;
    os_linux_priv_t *priv;
    struct in_ifaddr *if_addr;
    netInterface_priv_t *InterfacePriv = (netInterface_priv_t *) NULL;

    if (!ifa || !((struct in_ifaddr *) ifa)->ifa_dev)
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG1, "unifi : uf_inetaddr_event (%lu) ifa=%p\n", event, ifa));
        return NOTIFY_DONE;
    }

    ndev = ((struct in_ifaddr *) ifa)->ifa_dev->dev;
    InterfacePriv = (netInterface_priv_t *) netdev_priv(ndev);

    /* As the notifier is global, the call may be for a non-UniFi netdev.
     * Therefore check the netdev_priv to make sure it's a known UniFi one.
     */
    if (uf_find_netdev_priv(InterfacePriv))
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG1, "unifi : uf_inetaddr_event (%lu) ndev=%p, other netdev_priv=%p\n",
                              event, ndev, InterfacePriv));
        return NOTIFY_DONE;
    }

    if (!InterfacePriv->privPtr)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF,
                               "unifi : uf_inetaddr_event null priv (%lu) ndev=%p, InterfacePriv=%p\n",
                               event, ndev, InterfacePriv));
        return NOTIFY_DONE;
    }

    priv = InterfacePriv->privPtr;
    if_addr = (struct in_ifaddr *) ifa;

    /* If this event is for a UniFi device, notify the SME that an IP
     * address has been added or removed. */
    if (uf_find_priv(priv) != -1)
    {
        switch (event)
        {
            case NETDEV_UP:
                CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,
                                    CSR_WIFI_HIP_LOG_DEF, "unifi%d: IP address assigned for %s\n",
                                    priv ? priv->instance : 0,  priv->netdev[InterfacePriv->InterfaceTag]->name));
                InterfacePriv->sta_ip_address = if_addr->ifa_address;
#ifdef CSR_SUPPORT_WEXT
                sme_mgt_packet_filter_set(priv, InterfacePriv->InterfaceTag);
#endif
                break;
            case NETDEV_DOWN:
                CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,
                                    CSR_WIFI_HIP_LOG_DEF, "unifi%d: IP address removed for %s\n",
                                    priv ? priv->instance : 0,  priv->netdev[InterfacePriv->InterfaceTag]->name));
                InterfacePriv->sta_ip_address = 0xFFFFFFFF;
#ifdef CSR_SUPPORT_WEXT
                sme_mgt_packet_filter_set(priv, InterfacePriv->InterfaceTag);
#endif
                break;
        }
    }

    return NOTIFY_DONE;
}

static struct notifier_block uf_inetaddr_notifier =
{
    .notifier_call = uf_inetaddr_event,
};

void uf_register_inet_notifier(void)
{
    if (atomic_inc_return(&inet_notif_refs) == 1)
    {
        register_inetaddr_notifier(&uf_inetaddr_notifier);
    }
}

void uf_unregister_inet_notifier(void)
{
    if (atomic_dec_return(&inet_notif_refs) == 0)
    {
        unregister_inetaddr_notifier(&uf_inetaddr_notifier);
    }
}
