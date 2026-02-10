/*
 * Hydra drivers -- Core library for POSIX platforms.
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef HYDRA_POSIX_CORE_H
#define HYDRA_POSIX_CORE_H

#include <hydra/chip_driver.h>

#ifdef __cplusplus
extern "C" {
#endif

int hydra_posix_core_setup(enum hydra_chip_driver_mode mode);
void hydra_posix_core_shutdown(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* #ifndef HYDRA_POSIX_CORE_H */
