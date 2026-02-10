/*
 * Hydra drivers -- Chip driver libray for POSIX platforms (internal header).
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __HYDRA_CORE_INTERNAL_H
#define __HYDRA_CORE_INTERNAL_H

#ifdef __cplusplus
extern "C" {
#endif

int hydra_ptap_tcp_setup(void);
void hydra_ptap_tcp_shutdown(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* #ifndef __HYDRA_CORE_INTERNAL_H */
