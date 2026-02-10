#ifndef OIP_SSW_OS_SEM_CRASH_H
#define OIP_SSW_OS_SEM_CRASH_H

/** header
 * Copyright (c) Continental AG and subsidiaries 2017
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Date            Author              Version     Reason
 * 28.06.2017      Sorin Moldoveanu    1.0.0       Creation
 */
 
#include <linux/ioctl.h>

/*
 * SEM access path to device
 * The driver will create the file with a dedicated name. This
 * filename is equal to SPY_SHM_PATH + SPY_SHM_NAME
 */
#define SPY_SHM_PATH            "/proc/sem/"
#define SPY_SHM_NAME            "crash_dump"


/*
 * SEM Ioctl Magic
 * This Magic Number assures that Ioctls are unique.
 */
#define SPY_SHM_MAGIC        ('K' | 'D' | 'S')


/*
 * Ioctl to get the size necessary for mmap.
 * param[out] uint32_t* call returns the size in bytes that SEM must use for mmap
 * return 0 in all cases, because driver doesn't work without valid size
 *
 * example:
 * ioctl(fd, SPY_SHM_IOCTL_GET_SIZE, pSize);
 */
#define SPY_SHM_IOCTL_GET_SIZE  _IOR(SPY_SHM_MAGIC, 1, unsigned int)

/*
 * Ioctl to get the phys address necessary for mmap.
 * param[out] uint32_t* call returns the phys address that SEM must use for mmap
 * return 0 in all cases, because driver doesn't work without valid address
 *
 * example:
 * ioctl(fd, SPY_SHM_IOCTL_GET_ADDR, pAddr);
 */
#define SPY_SHM_IOCTL_GET_ADDR  _IOR(SPY_SHM_MAGIC, 2, unsigned long int)

/*
 * Ioctl to set the read flag to 0 - SEM must call this after it has copied the dump in SPY.
 * return 0 in all cases
 *
 * example:
 * ioctl(fd, SPY_SHM_IOCTL_READ_DONE);
 */
#define SPY_SHM_IOCTL_READ_DONE _IO(SPY_SHM_MAGIC, 3)

/*
 * Ioctl done for test purpose. Use this ioctl to make driver
 * print the content of struct spy_crash.
 * return 0 in all cases
 *
 * example:
 * ioctl(fd, SPY_SHM_IOCTL_PRINT_MEM);
 */
#define SPY_SHM_IOCTL_PRINT_MEM  _IO(SPY_SHM_MAGIC, 4)


/*
 * Crash dump maximum size
 */
#define CRASH_DUMP_REGION_SIZE      31 * 1024 * sizeof(unsigned char)
#define SINGLE_DUMP_MAX_SIZE        8 * 1024 * sizeof(unsigned char)


/*
 * SEM must check this tokens before doing operations on shared mem
 */
#define SPY_SHM_CRASH_START    ">>>>>start of kernel crash region<<<<<"
#define SPY_SHM_CRASH_END      ">>>>>end of kernel crash region<<<<<"
#define SPY_SHM_DUMP_SEPARATOR "\n---end of kmsg dump---\n"


/*
 * Structure represent data organization in mem.
 * SEM must use this structure to access data and check the end and start "magic" string
 * read_flag is set true by driver when new crash is available and must be
 * set false by SEM via ioctl after the crash dump has been copied in SPY
 * crash_dump contains the kmsg buffer containing the crashes separated by SPY_SHM_DUMP_SEPARATOR
 */
struct spy_crash {
    char start_magic[sizeof(SPY_SHM_CRASH_START)];
    unsigned char read_flag;
    unsigned char crash_dump[CRASH_DUMP_REGION_SIZE];
    char end_magic[sizeof(SPY_SHM_CRASH_END)];
};

#endif    /* OIP_SSW_OS_SEM_CRASH_H */
