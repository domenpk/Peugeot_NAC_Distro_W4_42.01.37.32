/*
 * Utility to force a hard reset of an SDIO card.
 *
 * Copyright (c) 2007-2015 Qualcomm Technologies International, Ltd.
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

#include <string.h>
#include <errno.h>

#include <sdioemb/libsdio.h>

int main(int argc, char *argv[])
{
	sdio_uif_t sdev;
	int        ret;

	if (argc < 2) {
		fprintf(stderr, "Usage: %s <sdio device>\n", argv[0]);
		exit(1);
	}

	sdev = sdio_open(argv[1], NULL, NULL);
	if (!sdev) {
		perror("sdio_open");
		exit(1);
	}

	ret = sdio_hard_reset(sdev);
	if (ret < 0) {
		fprintf(stderr, "%s: hard reset: %s\n", argv[1], strerror(errno));
		return 1;
	}

	return 0;
}
