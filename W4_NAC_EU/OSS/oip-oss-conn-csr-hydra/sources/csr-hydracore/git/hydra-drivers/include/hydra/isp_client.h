/*
 * Hydra driver -- Isp Client header.
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef HYDRA_ISP_CLIENT_H
#define HYDRA_ISP_CLIENT_H

#include <oska/types.h>
#include <oska/list.h>

/**
 * @defgroup isp_client ISP Client API
 *
 * ISP Client API provide a mechanism to register/unregister a client
 * (for a given port and address) with the ISP Layer allowing the
 * client to send/receive ISP messages to/from other nodes in the ISP
 * networks.
 *
 * ISP Client API are ment to be used on the host.
 *
 * If an ISP client on the host wants to talk to an other ISP client
 * on the host the ISP messages exchange between them will not involve
 * the chip.
 *
 * If a client on the host wants to talk with a node on the chip the
 * ISP messages exchange between them will go througth hostmsg.
 *
 * It can be possible that more than one hydra chip is attached to the
 * host resulting in two or more ISP network to be present. The ISP
 * client api strategy is to call client provided callbacks for every
 * ISP network added or removed passing an ISP network handle.
 *
 * The way ISP Client API work is very simple:
 *
 * ISP client allocates a struct hydra_isp_client and initializes it
 * assigning address, port, callbacks (and optionally, client_data).
 *
 * If the client does not want to specify a particular address and
 * port it can fill the address and port in the structure with
 * ISP_ADDR_WILDCARD and ISP_PORT_WILDCARD so these will be auto
 * assigned from the ISP layer.
 *
 * The registration to the ISP layer happen calling
 * hydra_isp_register(). This function takes the hydra_isp_client as
 * parameter and tries to register with the ISP layer (note thath if
 * address and port are fixed and the ISP layer has already got a
 * client registered with the same combination the function will
 * fail).
 *
 * During the execution of hydra_isp_register() the client provided
 * isp_network_added() callback could be called for any ISP network
 * already available on the ISP layer.
 *
 * After the successfull registration the ISP client can receive
 * callbacks for new network added or removed and for ISP received and
 * will be able to send ISP to others nodes (in order to send ISP the
 * network should have beed added).
 *
 * When the ISP client does not need anymore to send or receive ISP
 * from any network it should unregister itself calling
 * hydra_isp_unregister().
 *
 * During the call to hydra_isp_unregister() the client provided
 * isp_network_removed() callback could be called for any ISP network
 * already available on the ISP layer.
 *
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

#define ISP_HOSTMSG_ADDR_WILDCARD (0xff)
#define ISP_SUBMSG_ADDR_WILDCARD (0xfe)

#define ISP_ADDR_WILDCARD ISP_HOSTMSG_ADDR_WILDCARD
#define ISP_PORT_WILDCARD (0xff)

struct hydra_isp_network;
struct hydra_isp_client;

/**
 * An ISP client.
 */
struct hydra_isp_client {
	/**
	 * List node to put the structure in a list.
	 *
	 * This field is for private use of the ISP layer and should never
	 * be modified from the ISP client
	 */
	struct os_list_node node;

	/**
	 * ISP Address for the client
	 *
	 * This is the ISP address the client would like to have. If the
	 * ISP layer has already got a client registered with the same
	 * address-port combination the hydra_isp_register() will fail.
	 *
	 * If The ISP client wants an automatically assigned address or
	 * port it should set address and port values to ISP_ADDR_WILDCARD
	 * and ISP_PORT_WILDCARD. In case of successfull registration with
	 * automatic address and port assignment, this field will be
	 * overwritten by the ISP layer with the assigned address.
	 */
	uint8_t address;

	/**
	 * ISP Port for the client
	 *
	 * This is the ISP port the client would like to have. If the
	 * ISP layer has already got a client registered with the same
	 * address-port combination the hydra_isp_register() will fail.
	 *
	 * If The ISP client wants an automatically assigned address or
	 * port it should set address and port values to ISP_ADDR_WILDCARD
	 * and ISP_PORT_WILDCARD. In case of successfull registration with
	 * automatic address and port assignment, this field will be
	 * overwritten by the ISP layer with the assigned port.
	 */
	uint8_t port;

	/**
	 * An ISP for the client has been received.
	 *
	 * This callback will be called in thread context. Data for the
	 * ISP can be found in mbuf->data and ISP length can be found in
	 * mbuf->length.
	 *
	 * The isp_network, src_add and src_port can be used to send ISP
	 * back to the right node using hydra_isp_from_host_send();
	 *
	 * @param isp_network The ISP network from which the ISP is coming.
	 * @param isp_client This ISP client.
	 * @param src_addr ISP source address.
	 * @param src_port ISP source port.
	 * @param mbuf The mbuf containing the ISP data
	 */
	void (*isp_received)(struct hydra_isp_network *isp_network,
			     struct hydra_isp_client *isp_client,
			     uint8_t src_addr, uint8_t src_port,
			     struct hydra_mbuf *mbuf);

	/**
	 * An ISP network has been added to the ISP layer.
	 *
	 * This callback will be called in thread context. After receiving
	 * this call the ISP client can start sending ISPs to this new
	 * network using hydra_isp_from_host_send().
	 *
	 * @param isp_network The ISP network just added to the ISP layer.
	 * @param isp_client This ISP client.
	 */
	void (*isp_network_added)(struct hydra_isp_network *isp_network,
				  struct hydra_isp_client  *isp_client);

	/**
	 * An ISP network has been removed from the ISP layer.
	 *
	 * This callback will be called in thread context. After receiving
	 * this call the ISP client should stop sending ISPs to this
	 * network.
	 *
	 * @param isp_network The ISP network just removed from the ISP layer.
	 * @param isp_client This ISP client.
	 */
	void (*isp_network_removed)(struct hydra_isp_network *isp_network,
				    struct hydra_isp_client  *isp_client);

	/**
	 * Client data pointer.
	 *
	 * This field could be used from the ISP client to save a private
	 * client data structure.
	 *
	 * The field can be initialised or changed at any point, or even
	 * be left initialised.
	 */
	void *client_data;

	/**
	 * Private pointer.
	 *
	 * This field is for private use of the ISP layer and should never
	 * be used or modified from the ISP client.
	 */
	void *priv;
};

/**
 * Register the hydra ISP client to the ISP layer.
 *
 * This function needs a properly initialised ISP client structure and
 * should be called in thread context.
 *
 * After this call succeeds the combination of address/port provided
 * by the client or assigned by the ISP layer will not be available
 * for any other client, until hydra_isp_unregister() will be called.
 *
 * @param isp_client This ISP client.
 *
 * @return 0 on succes; less than 0 otherwise;
 */
int  hydra_isp_register(struct hydra_isp_client *isp_client);

/**
 * Unregister the hydra ISP client from the ISP layer.
 *
 * This function needs a properly initialised ISP client structure and
 * should be called in thread context.
 *
 * After this call returns the combination of address/port provided by
 * the client or assigned by the ISP layer will be available for any
 * other client to use.
 *
 * @param isp_client This ISP client.
 */
void  hydra_isp_unregister(struct hydra_isp_client *isp_client);

/**
 * Send an ISP from the host.
 *
 * This function needs an ISP network already added to the client, the
 * isp client itself, a destination address and port.
 *
 * This function needs to be called in thread context.
 *
 * The mbuf passed to this function should be:
 * - should be allocated using hydra_mbuf_alloc()
 * - the mbuf->complete should not be initialised because it will be
 *   initialised inside hydra_isp_from_host_send()
 * - data go in mbuf->data
 *
 * If wrong parameters are passed (isp_network, dst_addr or dst_port)
 * the ISP message will be silently discarded from the ISP layer.
 *
 * @param isp_network The ISP network from which the ISP is coming.
 * @param isp_client This ISP client.
 * @param dst_addr ISP destination address.
 * @param dst_port ISP destination port.
 * @param mbuf The mbuf containing the ISP data
 */
void  hydra_isp_from_host_send(struct hydra_isp_network *isp_network,
			       struct hydra_isp_client *isp_client,
			       uint8_t dst_addr, uint8_t dst_port,
			       struct hydra_mbuf *mbuf);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_ISP_CLIENT_H */
