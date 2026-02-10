/*
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include <hydra/mbuf.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/ptap.h>
#include <hydra/libptap.h>

#include <oska/trace.h>

struct hydra_ptap_handle {
	int fd;
};

hydra_ptap_handle_t hydra_ptap_open()
{
	hydra_ptap_handle_t ptap_handle;

	ptap_handle = malloc(sizeof(*ptap_handle));
	if (ptap_handle == NULL)
		return NULL;

	ptap_handle->fd = open("/dev/ptap", O_RDWR);
	if (ptap_handle->fd < 0) {
		free(ptap_handle);
		return NULL;
	}

	return ptap_handle;
}

void hydra_ptap_close(hydra_ptap_handle_t ptap_handle)
{
	close(ptap_handle->fd);
	free(ptap_handle);
}

int  hydra_ptap_read(hydra_ptap_handle_t ptap_handle, uint8_t *buf, size_t *len)
{
    int ret;
	if(ptap_handle->fd < 1)
		return -1;
    ret = read(ptap_handle->fd, buf, *len);
	if(ret < 0)
		*len = 0;
	else
		*len = ret;
	return ret;
}

int  hydra_ptap_write(hydra_ptap_handle_t ptap_handle, const uint8_t *buf, size_t len)
{
    int ret;
	if(ptap_handle->fd <1)
		return -1;
	ret = write(ptap_handle->fd, buf, len);
	if(ret < 0)
		len = 0;
	else
		len = ret;
    return ret;
}
