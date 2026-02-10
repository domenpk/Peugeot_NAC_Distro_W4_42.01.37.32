/*
 * Utility to read/write SDIO fifos/buffers with CMD53s.
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <stdio.h>
#include <stdlib.h>

#ifndef _WIN32
#include <stdint.h>
#else
#include <libsdio_internal.h>
#endif

#include <sdioemb/libsdio.h>
#include <sdioemb/sdio.h>

static uint16_t get_block_size(sdio_uif_t sdev, int func)
{
	uint8_t l, h;
	int     ret;

	ret = sdio_read8(sdev, 0, SDIO_FBR_BLK_SIZE(func), &l);
	if (ret < 0)
		return 0;
	ret = sdio_read8(sdev, 0, SDIO_FBR_BLK_SIZE(func) + 1, &h);
	if (ret < 0)
		return 0;
	return (h << 8) | l;
}

int main(int argc, char *argv[])
{
	sdio_uif_t sdev;
	int        func;
	uint32_t   addr;
	size_t     len;
	uint16_t   block_size;
	unsigned   i;
	uint8_t    *data;

	if (argc < 5) {
		fprintf(stderr, "Usage: %s <sdio device> <func> <addr> r|w [<length> | <value>...]\n",
			argv[0]);
		exit(1);
	}

	sdev = sdio_open(argv[1], NULL, NULL);
	if (!sdev) {
		perror("sdio_open");
		exit(1);
	}

	func = strtoul(argv[2], NULL, 0);
	addr = strtoul(argv[3], NULL, 0);

	if (func > sdio_num_functions(sdev)) {
		fprintf(stderr, "%s: function %d isn't present\n", argv[0], func);
		exit(1);
	}

	block_size = get_block_size(sdev, func);
	if (block_size == 0) {
		fprintf(stderr, "%s: block size for F%d is zero\n", argv[0], func);
		exit(1);
	}

	if (argv[4][0] == 'r') {
		len = strtoul(argv[5], NULL, 0);
		if (len <= 0) {
			fprintf(stderr, "%s: length '%s' is invalid\n", argv[0], argv[5]);
			exit(1);
		}
		data = malloc(len);
		if (data == NULL) {
			perror("malloc");
			exit(1);
		}
		if (sdio_read(sdev, func, addr, data, len, block_size) < 0) {
			perror("sdio_read");
			exit(1);
		}
		for (i = 0; i < len; i++)
			fprintf(stderr, "0x%02x ", data[i]);
	} else if (argv[4][0] == 'w') {
		len = argc - 5;
		data = malloc(len);
		if (data == NULL) {
			perror("malloc");
			exit(1);
		}
		for (i = 0; i < len; i++)
			data[i] = (uint8_t)strtoul(argv[5 + i], NULL, 0);
		if (sdio_write(sdev, func, addr, data, len, block_size) < 0) {
			perror("sdio_write");
			exit(1);
		}
	} else {
		fprintf(stderr, "%s: 'read' or 'write' must be specified\n", argv[0]);
		exit(1);
	}

	return 0;
}
