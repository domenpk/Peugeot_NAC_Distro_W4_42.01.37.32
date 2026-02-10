/*
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

#include <hydra/mbuf.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/ptap.h>
#include <hydra/libptap.h>

#include <oska/trace.h>

struct hydra_ptap_handle {
	int sock;
};

hydra_ptap_handle_t hydra_ptap_open(void)
{
	hydra_ptap_handle_t ptap_handle;
	struct hostent      *host;
	struct sockaddr_in  server_addr;

	ptap_handle = malloc(sizeof(*ptap_handle));
	if (ptap_handle == NULL)
		return NULL;

	host = gethostbyname("127.0.0.1");

	if ((ptap_handle->sock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		perror("Socket");
		free(ptap_handle);
		return NULL;
	}

	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(4000);
	server_addr.sin_addr = *((struct in_addr *)host->h_addr);
	bzero(&(server_addr.sin_zero), 8);

	if (connect(ptap_handle->sock, (struct sockaddr *)&server_addr,
		    sizeof(struct sockaddr)) == -1) {
		perror("Connect");
		free(ptap_handle);
		return NULL;
	}

	return ptap_handle;
}

void hydra_ptap_close(hydra_ptap_handle_t ptap_handle)
{
	close(ptap_handle->sock);
	free(ptap_handle);
}

int hydra_ptap_read(hydra_ptap_handle_t ptap_handle, uint8_t *buf, size_t *len)
{
	uint32_t data_len;
	uint8_t  rbuf[8];
	size_t   xferred;
	int      ret;

	xferred = 0;
	do {
		ret = recv(ptap_handle->sock, rbuf + xferred, 8 - xferred, 0);
		if (ret >= 0)
			xferred += ret;
	} while (xferred < 8);

	data_len = (rbuf[7] << 24) | (rbuf[6] << 16) | (rbuf[5] << 8) | rbuf[4];

	xferred = 0;
	do {
		ret = recv(ptap_handle->sock, buf + xferred, data_len - xferred, 0);
		if (ret >= 0)
			xferred += ret;
	} while (xferred < data_len);

	*len = data_len;

	return xferred;
}

int hydra_ptap_write(hydra_ptap_handle_t ptap_handle, const uint8_t *buf, size_t len)
{
	uint8_t  *wbuf;
	uint32_t magic = 0x13572468;
	uint32_t size = len + 8;
	size_t   xferred;
	int      ret;

	wbuf = alloca(size);

	wbuf[0] = (magic >> 0) & 0xff;
	wbuf[1] = (magic >> 8) & 0xff;
	wbuf[2] = (magic >> 16) & 0xff;
	wbuf[3] = (magic >> 24) & 0xff;

	wbuf[4] = (len >> 0) & 0xff;
	wbuf[5] = (len >> 8) & 0xff;
	wbuf[6] = (len >> 16) & 0xff;
	wbuf[7] = (len >> 24) & 0xff;

	memcpy(&wbuf[8], buf, len);

	xferred = 0;
	do {
		ret = send(ptap_handle->sock, wbuf + xferred, size - xferred, 0);
		if (ret >= 0)
			xferred += ret;
	} while (xferred < size);

	return xferred;
}
