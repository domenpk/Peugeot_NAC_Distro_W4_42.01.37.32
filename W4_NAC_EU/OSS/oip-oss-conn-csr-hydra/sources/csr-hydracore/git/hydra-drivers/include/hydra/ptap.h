/*
 * Hydra drivers -- packet taps.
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
#ifndef HYDRA_PTAP_H
#define HYDRA_PTAP_H

#include <oska/refcount.h>

#include <hydra/mbuf.h>
#include <hydra/packet_tap.h>

struct hydra_q_pair;
struct kernel_user_isp_client;
struct kernel_user_service_driver_api;
struct hydra_service_additional_info;
/**
 * @defgroup ptap Packet Taps
 *
 * A <em>packet tap</em> (<em>ptap</em>) is used by test or diagnostic
 * software, and debug or configuration tools to access a chip's
 * services.
 *
 * Packet taps can be used to:
 *
 * - Monitor (sniff) packets flowing between a service and its service
 *   driver.
 *
 * - Send packets to a service or a service driver.
 *
 * - Manage services within the system (e.g., to emulate the chip
 *   manager).
 *
 * Each platform provides a <em>packet tap interface</em>.  The test
 * software or tools use this interface to send and receive packet tap
 * messages.
 *
 * Each packet tap can have one or more queue pairs attached to it.  A
 * queue pair can only be attached to one packet tap at a time.  Queue
 * pairs are considered to be either sniffed or controlled.  Sniffed
 * queue pairs are used to monitor the packets flowing between a
 * service and its driver.  A packet tap intercepts packets on
 * controlled queue pairs.
 *
 * Packets from services or service drivers that are sent or received
 * on a queue pair are sent out of the packet tap interface
 * (encapsulated in #PTAP_DATA_UP or #PTAP_DATA_DOWN messages).
 *
 * When a data packets received on the packet tap interface, the
 * attached queue pair is identified and the packet is forwarded to
 * the service (if they're #PTAP_DATA_DOWN messages) or the service
 * driver (if they're #PTAP_DATA_UP messages).  Packets to unattached
 * queues or 'up' packets where there is no service driver are
 * discarded.
 *
 * The platform's packet tap interface should be initialized by the
 * platform-specific part of the chip driver.  The packet tap
 * interface should create one or more packet taps with
 * hydra_ptap_create().
 *
 * @note Security permissions for the packet tap interface \em must be
 * suitably restricted on production systems because it allows a user
 * to capture \em any packets going to or from the chip. It may also
 * allow the user to read/write \em any location in host's system
 * memory. For example, a user could capture private security keys or
 * write to system memory by programming a PCIe Hydra chip with
 * suitable DMA requests.
 *
 * <h3>Data Flow</h3>
 *
 * If a queue pair is UNATTACHED, the data flows through the queue
 * pair's to-host and from-host queues.
 *
 * \image html queue_pair_mbuf_flow_unattached.png "UNATTACHED queue pair"
 *
 * If a queue pair is SNIFFED, the mbufs flowing through a queue pair
 * are copied in a new mbuf which is then placed onto the packet tap's
 * send queue as PTAP_DATA_DOWN or PTAP_DATA_UP messages.  From-host
 * mbufs are copied in hydra_service_enqueue().  To-host mbufs are
 * copied just before the mbuf's complete callback is called (in
 * hydra_complete_all()).
 *
 * \image html queue_pair_mbuf_flow_sniffed.png "SNIFFED queue pair"
 *
 * If a queue pair is CONTROLLED, two additional queues are used for
 * the data transfers between the service driver and the packet tap
 * (the from-ptap and to-ptap queues).
 *
 * \image html queue_pair_mbuf_flow_controlled.png "CONTROLLED queue pair"
 *
 * When a queue pair becomes CONTROLLED, any mbufs on the to-host
 * queue are cancelled and then requeued onto the from-ptap queue.  A
 * new pool of to-host mbufs are then allocated by the packet tap and
 * queued onto the to-host queue.  When a queue pair is no longer
 * CONTROLLED the to-host mbufs are cancelled and freed and the mbufs
 * on the from-ptap queue are cancelled and requeued onto the to-host
 * queue.
 *
 * Packets from the service driver and placed on the to-ptap queue
 * which enqueues the mbufs onto the packet tap's send queue as
 * #PTAP_DATA_DOWN messages.  When these mbufs are read by the test
 * software they are completed.
 *
 * Packets from the HIF driver are copied into the to-host mbufs as
 * usual, the complete callback on these mbufs places the mbuf onto
 * the send queue as #PTAP_DATA_UP messages.  The mbuf is not requeued
 * until the test software has received it (this trottles to-host data
 * from the chip to the rate that the test software can process it).
 *
 * Packets from the test software for the service driver are copied
 * into the from-ptap mbufs and the mbufs are completed.  If no
 * from-ptap mbuf is available, an error response is sent to the test
 * software and the packet is discarded.
 *
 * Packets from the test software for the HIF driver are placed onto
 * the from-host queue.  When these are completed the mbufs are freed.
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The maximum amount of memory a CONTROLLED queue pair is allowed to
 * use for to-host mbufs.
 */
#define HYDRA_PTAP_TO_HOST_MAX_MEMORY (1024 * 1024)

/**
 * A packet tap.
 *
 * The packet tap interface may put this structure as the first member
 * of a platform-specific function and allocate and initialize the
 * packet tap with hydra_ptap_create().
 *
 * Packet tap interfaces either a) use the packet tap's internal send
 * queue; or b) manage their own queues.
 */
struct hydra_ptap {
	/**
	 * A list node for use by the packet tap interface.
	 */
	struct os_list_node node;
	os_refcount_t       refs;

	/**
	 * Send a message from the packet tap interface.
	 *
	 * If the packet tap interface is using the internal send queue,
	 * call hydra_ptap_send_enqueue() to put the mbuf onto the queue.
	 *
	 * If the packet tap interface is managing its own send queue,
	 * this should put the mbuf onto the queue and (once the mbuf has
	 * been sent) it should call hydra_ptap_send_complete() to return
	 * the mbuf to the chip or service driver (for it to be reused or
	 * freed etc.).
	 *
	 * To avoid deadlocks when called by hydra_ptap_received(), the
	 * should not take any locks the packet tap interface holds when
	 * calling hydra_ptap_received().
	 *
	 * @param ptap The packet tap sending the message.
	 * @param mbuf The message to send.
	 */
	void (*send)(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf);

	/**
	 * Cancel mbufs in the packet tap interface's send queue.
	 *
	 * If the packet tap interface is using the internal send queue,
	 * this should be set to #hydra_ptap_send_cancel.
	 *
	 * If the packet tap interface has managing its own send queue,
	 * this function must complete (with the provided status) all
	 * matching mbufs.
	 *
	 * The caller may:
	 *
	 * - Cancel all mbufs on a queue.
	 * - Cancel a single mbuf.
	 *
	 * Cancelled mbufs must be completed by calling
	 * hydra_ptap_send_cancelled().
	 *
	 * @param ptap   The packet tap.
	 * @param q      The queue whose mbuf or mbufs are to be cancelled.
	 * @param mbuf   Non-NULL to cancel a single mbuf; otherwise all
	 *               mbufs on the queue are cancelled.
	 * @param status Status to complete the cancelled mbufs with.
	 *
	 * @return true if at least one mbuf was cancelled.
	 * @return false if no mbufs were cancelled.
	 */
	bool                                  (*cancel)(struct hydra_ptap *ptap,
							struct hydra_q *q, struct hydra_mbuf *mbuf, enum hydra_mbuf_status status);

	struct os_list                        q_pairs;

	struct os_list                        send_q;
	os_spinlock_t                         lock;
	struct hydra_mbuf                     *sending;
	struct kernel_user_isp_client         *ku_isp_client;
	struct kernel_user_service_driver_api *us_da;
};

enum hydra_ptap_q_state {
	HYDRA_PTAP_Q_UNATTACHED,
	HYDRA_PTAP_Q_SNIFFED,
	HYDRA_PTAP_Q_CONTROLLED
};

struct hydra_ptap *hydra_ptap_create(size_t size);
void hydra_ptap_destroy(struct hydra_ptap *ptap);
void hydra_ptap_ref(struct hydra_ptap *ptap);
void hydra_ptap_unref(struct hydra_ptap *ptap);

enum ptap_status_code hydra_ptap_err_to_status(int ret);

struct hydra_q_pair   *hydra_ptap_find_q_pair_by_sid_conid(struct hydra_ptap *ptap,
							   uint16_t sid, uint16_t conid);
struct hydra_q_pair   *hydra_ptap_find_q_pair_by_class_conid(struct hydra_ptap *ptap,
							     uint16_t class, uint16_t conid);

void hydra_ptap_add_q_pair(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair);
void hydra_ptap_detach_and_del(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair);

int hydra_ptap_attach(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair);
void hydra_ptap_detach(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair);
int hydra_ptap_set_controlled(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair,
			      uint16_t to_host_count, size_t to_host_size);
void hydra_ptap_clear_controlled(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair);

void hydra_ptap_send_data(struct hydra_ptap *ptap, struct hydra_q *q, struct hydra_mbuf *mbuf);
void hydra_ptap_copy_and_send(struct hydra_ptap *ptap, struct hydra_q *q, struct hydra_mbuf *mbuf);
void hydra_ptap_received(struct hydra_ptap *ptap, struct hydra_mbuf *req);

void hydra_ptap_send_enqueue(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf);
bool hydra_ptap_send_ready(struct hydra_ptap *ptap);
void hydra_ptap_send_complete(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf,
			      enum hydra_mbuf_status status);
void hydra_ptap_send_cancelled(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf,
			       enum hydra_mbuf_status status);
struct hydra_mbuf *hydra_ptap_send_fragment_prepare(struct hydra_ptap *ptap);
void hydra_ptap_send_fragment_done(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf, size_t sent);
bool hydra_ptap_send_cancel(struct hydra_ptap *ptap, struct hydra_q *q,
			    struct hydra_mbuf *mbuf, enum hydra_mbuf_status status);
void hydra_isp_force_unregister_client_from_ptap(struct hydra_ptap *ptap);
void hydra_force_unregister_service_driver_from_ptap(struct hydra_ptap *ptap);

enum ptap_status_code hydra_ptap_data_down_or_up(struct hydra_ptap *ptap, uint16_t type,
						 uint16_t class, uint16_t sid, uint16_t conid,
						 struct hydra_mbuf *mbuf);

enum ptap_status_code hydra_ptap_queue_pair_attach(struct hydra_ptap *ptap,
						   uint16_t sid, uint16_t conid,
						   uint16_t to_host_count, size_t to_host_size);
enum ptap_status_code hydra_ptap_queue_pair_detach(struct hydra_ptap *ptap,
						   uint16_t sid, uint16_t conid);

enum ptap_status_code hydra_ptap_query_hifs(struct hydra_ptap *ptap, struct hydra_mbuf *rsp);
enum ptap_status_code hydra_ptap_query_services(struct hydra_ptap *ptap, struct hydra_mbuf *rsp);

enum ptap_status_code hydra_ptap_service_add(struct hydra_ptap *ptap, uint16_t curator_sid,
					     uint16_t class, uint8_t *ies, size_t ies_len,
					     uint16_t *sid);
enum ptap_status_code hydra_ptap_service_del(struct hydra_ptap *ptap, uint16_t sid);
enum ptap_status_code hydra_ptap_service_map(struct hydra_ptap *ptap, uint16_t sid);
enum ptap_status_code hydra_ptap_service_unmap(struct hydra_ptap *ptap, uint16_t sid);
enum ptap_status_code hydra_ptap_service_start(struct hydra_ptap *ptap, uint16_t sid, struct hydra_service_additional_info *hif_info);
enum ptap_status_code hydra_ptap_service_stop(struct hydra_ptap *ptap, uint16_t sid);
enum ptap_status_code hydra_ptap_service_available(struct hydra_ptap *ptap, uint16_t sid);
enum ptap_status_code hydra_ptap_service_unavailable(struct hydra_ptap *ptap, uint16_t sid);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_PTAP_H */
