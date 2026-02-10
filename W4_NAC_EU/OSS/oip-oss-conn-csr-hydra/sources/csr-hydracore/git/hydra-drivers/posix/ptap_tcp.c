/*
 * Hydra drivers -- packet taps (TCP socket interface).
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <poll.h>
#include <unistd.h>
#include <errno.h>

#include <hydra/ptap.h>
#include "core_internal.h"

/*
 * This packet tap interface is compatible with OmniCli's 'tcpclient'
 * SAP driver.
 *
 * Each packet tap accepts a connection from one client on a TCP port.
 * The packet tap messages are prefixed with an additional 8 byte
 * header (see struct omnicli_if_stream_header).
 */

/* Default port for the packet tap socket. */
#define DEFAULT_PORT 4000

struct omnicli_tcp_stream_header {
	uint32_t magic;
	uint32_t length;
};

#define MAGIC_SIGNAL_START 0x13572468

#define MAX_FDS 64

#define READ_FD 0
#define WRITE_FD 1

struct ptap_tcp_server {
	int            socket;
	int            pipe[2];
	os_thread_t    thread;
	struct os_list connections;
	struct pollfd  poll[MAX_FDS];
	int            nfds;
};

struct ptap_tcp_conn {
	struct hydra_ptap      ptap;
	int                    socket;
	int                    index;
	struct hydra_mbuf      *rx_mbuf;
	bool                   added_header;
	struct ptap_tcp_server *server;
	os_mutex_t             mutex;
	struct os_list         recv_q;
	os_event_t             recv_event;
	os_thread_t            recv_thread;
};

static void ptap_disconnected(struct ptap_tcp_server *server, struct ptap_tcp_conn *conn);

static void  sigpipe_handler(int sig, siginfo_t *siginfo, void *context)
{
}

static struct ptap_tcp_conn *ptap_conn_alloc(void)
{
	struct ptap_tcp_conn *conn;

	conn = (struct ptap_tcp_conn *)hydra_ptap_create(sizeof(*conn));
	if (conn == NULL)
		return NULL;

	os_mutex_init(&conn->mutex);
	os_list_init(&conn->recv_q);
	os_event_init(&conn->recv_event);

	return conn;
}

static void ptap_conn_free(struct ptap_tcp_conn *conn)
{
	if (conn) {
		hydra_mbuf_free(conn->rx_mbuf);
		os_event_destroy(&conn->recv_event);
		os_mutex_destroy(&conn->mutex);
		hydra_ptap_unref(&conn->ptap);
	}
}

static void ptap_recv_enqueue(struct ptap_tcp_conn *conn, struct hydra_mbuf *mbuf)
{
	os_mutex_lock(&conn->mutex);
	os_list_add_tail(&conn->recv_q, &mbuf->node);
	os_mutex_unlock(&conn->mutex);

	os_event_raise(&conn->recv_event, 1);
}

static struct hydra_mbuf *ptap_recv_dequeue(struct ptap_tcp_conn *conn)
{
	struct hydra_mbuf *mbuf;

	os_mutex_lock(&conn->mutex);

	if (os_list_empty(&conn->recv_q))
		mbuf = NULL;
	else {
		mbuf = (struct hydra_mbuf *)os_list_head(&conn->recv_q);
		os_list_del(&mbuf->node);
	}

	os_mutex_unlock(&conn->mutex);

	return mbuf;
}

static void ptap_recv_thread(void *arg)
{
	struct ptap_tcp_conn *conn = arg;
	struct hydra_mbuf    *mbuf;

	while (!os_thread_should_stop(&conn->recv_thread)) {
		os_event_wait(&conn->recv_event);
		for (;; ) {
			mbuf = ptap_recv_dequeue(conn);
			if (mbuf == NULL)
				break;
			hydra_ptap_received(&conn->ptap, mbuf);
		}
	}
}

static void ptap_prepare_poll(struct ptap_tcp_server *server)
{
	struct os_list_node *node;
	int                 i;

	server->poll[0].fd      = server->socket;
	server->poll[0].events  = POLLIN;
	server->poll[0].revents = 0;
	server->poll[1].fd      = server->pipe[READ_FD];
	server->poll[1].events  = POLLIN;
	server->poll[1].revents = 0;

	for (node = os_list_head(&server->connections), i = 2;
	     node != os_list_end(&server->connections);
	     node = node->next, i++) {
		struct ptap_tcp_conn *conn = (struct ptap_tcp_conn *)node;

		server->poll[i].fd      = conn->socket;
		server->poll[i].events  = POLLIN | POLLOUT;
		server->poll[i].revents = 0;

		conn->index = i;
	}

	server->nfds = i;
}

static struct hydra_mbuf *new_rx_mbuf(struct ptap_tcp_server *server, struct ptap_tcp_conn *conn)
{
	struct omnicli_tcp_stream_header header;
	struct hydra_mbuf                *mbuf = NULL;
	int                              ret;

	ret = recv(conn->socket, &header, sizeof(header), MSG_DONTWAIT);
	if (ret == sizeof(header))
		mbuf = hydra_mbuf_alloc(header.length);
	else if (ret == 0)
		ptap_disconnected(server, conn);
	else if (ret < 0)
		if (errno != EAGAIN)
			ptap_disconnected(server, conn);
	return mbuf;
}

static void ptap_send(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf)
{
	struct ptap_tcp_conn *conn = (struct ptap_tcp_conn *)ptap;

	hydra_ptap_send_enqueue(ptap, mbuf);

	/* Wake the server thread by writing the address of the connection
	 * into the pipe. */
	write(conn->server->pipe[WRITE_FD], &conn, sizeof(conn));
}

static void ptap_try_recv(struct ptap_tcp_server *server, struct ptap_tcp_conn *conn)
{
	struct hydra_mbuf *mbuf;
	int               ret;

	do {
		if (conn->rx_mbuf == NULL) {
			mbuf = new_rx_mbuf(server, conn);
			if (mbuf == NULL)
				break;
			conn->rx_mbuf = mbuf;
		}

		ret = recv(conn->socket, conn->rx_mbuf->data + conn->rx_mbuf->transferred,
			   conn->rx_mbuf->length - conn->rx_mbuf->transferred, MSG_DONTWAIT);
		if (ret > 0) {
			conn->rx_mbuf->transferred += ret;
			if (conn->rx_mbuf->transferred == conn->rx_mbuf->length) {
				ptap_recv_enqueue(conn, conn->rx_mbuf);
				conn->rx_mbuf = NULL;
			}
		} else if (ret == 0)
			ptap_disconnected(server, conn);
		else if (ret < 0)
			if (errno != EAGAIN)
				ptap_disconnected(server, conn);
	} while (ret > 0);
}

static void ptap_add_header(struct hydra_mbuf *mbuf)
{
	size_t len = mbuf->length;

	hydra_mbuf_push(mbuf, sizeof(struct omnicli_tcp_stream_header));

	mbuf->data[0] = (MAGIC_SIGNAL_START >> 0) & 0xff;
	mbuf->data[1] = (MAGIC_SIGNAL_START >> 8) & 0xff;
	mbuf->data[2] = (MAGIC_SIGNAL_START >> 16) & 0xff;
	mbuf->data[3] = (MAGIC_SIGNAL_START >> 24) & 0xff;
	mbuf->data[4] = (len >> 0) & 0xff;
	mbuf->data[5] = (len >> 8) & 0xff;
	mbuf->data[6] = (len >> 16) & 0xff;
	mbuf->data[7] = (len >> 24) & 0xff;
}

static bool ptap_try_send(struct ptap_tcp_server *server, struct ptap_tcp_conn *conn)
{
	bool disconnected = false;
	int  ret;

	do {
		struct hydra_mbuf *mbuf;

		/*
		 * Prepare the mbuf to send, adding the OmniCli header if
		 * necessary.
		 */
		mbuf = hydra_ptap_send_fragment_prepare(&conn->ptap);
		if (mbuf == NULL) {
			server->poll[conn->index].events &= ~POLLOUT;
			break;
		}
		if (!conn->added_header) {
			ptap_add_header(mbuf);
			conn->added_header = true;
		}

		/*
		 * Send as much of this mbuf as possible.  If the mbuf is
		 * completely sent, the next mbuf will need the OmniCli
		 * header.
		 */
		ret = send(conn->socket, mbuf->data, mbuf->length, MSG_DONTWAIT);
		if (ret > 0) {
			if (ret == mbuf->length)
				conn->added_header = false;
		} else if (ret == 0)
			disconnected = true;
		else if (ret < 0) {
			if (errno != EAGAIN)
				disconnected = true;
			else
				server->poll[conn->index].events |= POLLOUT;
		}
		hydra_ptap_send_fragment_done(&conn->ptap, mbuf, ret > 0 ? ret : 0);
	} while (ret > 0);

	if (disconnected)
		ptap_disconnected(server, conn);
	return !disconnected;
}

static void ptap_connected(struct ptap_tcp_server *server)
{
	struct ptap_tcp_conn *conn = NULL;
	int                  socket = -1;
	int                  ret;

	ret = accept(server->socket, NULL, NULL);
	if (ret < 0)
		goto error;
	socket = ret;

	if (server->nfds >= MAX_FDS) {
		os_trace_err("ptap: maximum number of connections already open (%d open)", MAX_FDS - 2);
		goto error;
	}

	conn = ptap_conn_alloc();
	if (conn == NULL)
		goto error;

	conn->server = server;
	conn->socket = socket;

	conn->ptap.send   = ptap_send;
	conn->ptap.cancel = hydra_ptap_send_cancel;

	ret = os_thread_create(&conn->recv_thread, "ptap_rx", ptap_recv_thread, conn);
	if (ret < 0)
		goto error;

	os_list_add_tail(&server->connections, &conn->ptap.node);
	ptap_prepare_poll(server);
	return;

error:
	ptap_conn_free(conn);
	if (socket >= 0)
		close(socket);
}

static void ptap_disconnected(struct ptap_tcp_server *server, struct ptap_tcp_conn *conn)
{
	os_thread_stop(&conn->recv_thread, &conn->recv_event);

	hydra_ptap_destroy(&conn->ptap);

	os_list_del(&conn->ptap.node);
	ptap_prepare_poll(server);
	close(conn->socket);

	ptap_conn_free(conn);
}

static void ptap_disconnect_one(struct os_list_node *node, void *arg)
{
	struct ptap_tcp_server *server = arg;
	struct ptap_tcp_conn   *conn = (struct ptap_tcp_conn *)node;

	ptap_disconnected(server, conn);
}

static void ptap_disconnect_all(struct ptap_tcp_server *server)
{
	os_list_for_each(&server->connections, ptap_disconnect_one, server);
}

static void ptap_server_thread(void *arg)
{
	struct ptap_tcp_server *server = arg;
	struct sigaction       sa;
	int                    ret;

	memset(&sa, '\0', sizeof(sa));
	sa.sa_sigaction = &sigpipe_handler;
	sa.sa_flags = SA_SIGINFO;
	ret = sigaction(SIGPIPE, &sa, NULL);
	if( ret < 0 ) {
		os_trace_err("ptap: sigaction returned %x",ret);
		return;
	}

	ptap_prepare_poll(server);

	for (;; ) {
		struct ptap_tcp_conn *conn, *send_ready = NULL;
		struct os_list_node  *node;
		int                  i;
		int                  ret;

		ret = poll(server->poll, server->nfds, -1);
		if (ret < 0)
			continue;

		if (server->poll[0].revents)
			ptap_connected(server);
		if (server->poll[1].revents) {
			ret = read(server->pipe[READ_FD], &send_ready, sizeof(send_ready));
			if (ret < 0)
				break;
		}

		node = os_list_head(&server->connections);

		for (i = 2; i < server->nfds; i++) {
			conn = (struct ptap_tcp_conn *)node;
			node = node->next;

			if ((server->poll[i].revents & POLLOUT) || conn == send_ready)
				if (!ptap_try_send(server, conn))
					continue;
			if (server->poll[i].revents & POLLIN)
				ptap_try_recv(server, conn);
		}
	}

	ptap_disconnect_all(server);
}

static int ptap_server_start(struct ptap_tcp_server *server)
{
	int ret;

	ret = pipe(server->pipe);
	if (ret < 0)
		return ret;

	ret = os_thread_create(&server->thread, "server", ptap_server_thread, server);
	if (ret < 0)
		goto error;
	return 0;

error:
	close(server->pipe[WRITE_FD]);
	close(server->pipe[READ_FD]);
	return ret;
}

static void ptap_server_stop(struct ptap_tcp_server *server)
{
	close(server->pipe[WRITE_FD]);
	close(server->pipe[READ_FD]);

	os_thread_stop(&server->thread, NULL);
}

static int ptap_server_setup(struct ptap_tcp_server *server, unsigned short port)
{
	struct sockaddr_in addr;
	int                on = 1;
	int                ret;

	os_list_init(&server->connections);

	server->socket = -1;

	ret = socket(PF_INET, SOCK_STREAM, 0);
	if (ret < 0)
		goto error;
	server->socket = ret;
	setsockopt(server->socket, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = INADDR_ANY;
	ret = bind(server->socket, (struct sockaddr *)&addr, sizeof(addr));
	if (ret < 0)
		goto error;

	ret = listen(server->socket, 8);
	if (ret < 0)
		goto error;

	os_trace_info("Listing for OmniCli 'tcpclient' connection on port %d", port);

	return 0;

error:
	if (server->socket >= 0)
		close(server->socket);
	return -errno;
}

static void ptap_server_shutdown(struct ptap_tcp_server *server)
{
	close(server->socket);
}

static struct ptap_tcp_server server;

int hydra_ptap_tcp_setup(void)
{
	struct sigaction sa;
	int              ret;

	memset(&sa, '\0', sizeof(sa));
	sa.sa_sigaction = &sigpipe_handler;
	sa.sa_flags = SA_SIGINFO;
	ret = sigaction(SIGPIPE, &sa, NULL);

	ret = ptap_server_setup(&server, DEFAULT_PORT);
	if (ret < 0) {
		os_trace_err("ptap: TCP server setup failed");
		goto error;
	}
	ret = ptap_server_start(&server);
	if (ret < 0) {
		os_trace_err("ptap: TCP server start failed");
		goto error;
	}
	return 0;

error:
	return ret;
}

void hydra_ptap_tcp_shutdown(void)
{
	ptap_server_stop(&server);
	ptap_server_shutdown(&server);
}
