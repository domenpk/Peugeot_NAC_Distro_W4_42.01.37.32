/*
 * Utility to control the SD bus clock frequency.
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
#include <sdioemb/libsdio.h>

int main(int argc, char *argv[])
{
	sdio_uif_t sdev;
	int        freq;

	if (argc < 3) {
		fprintf(stderr, "Usage: %s <sdio device> <clock freq>\n", argv[0]);
		exit(1);
	}

	sdev = sdio_open(argv[1], NULL, NULL);
	if (!sdev) {
		perror("sdio_open");
		exit(1);
	}
	freq = atoi(argv[2]);
	sdio_set_max_bus_freq(sdev, freq);

	return 0;
}
