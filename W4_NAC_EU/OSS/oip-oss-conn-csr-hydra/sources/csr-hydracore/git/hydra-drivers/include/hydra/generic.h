/*
 * Hydra driver -- generic implementations of platform-specific sub-modules.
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
#ifndef HYDRA_GENERIC_H
#define HYDRA_GENERIC_H

#include <oska/types.h>
#include <oska/list.h>

/**
 * @defgroup generic Generic Platform
 *
 * The generic platform code provides implementations of various
 * sub-modules that may be used by other platforms that don't have any
 * platform-specific requirements.
 *
 * <h3>Service driver</h3>
 *
 * Generic implementations of hydra_service_driver_register(),
 * hydra_service_driver_unregister() and hydra_hif_create_child() and
 * hydra_hif_destroy_child() are provided for platforms that do not
 * need to manage a OS-specific device object.
 *
 * The implementation uses a simple list of registered drivers and
 * directly calls the driver's probe and remove callbacks.
 *
 * Initialize this sub-module with hydra_generic_driver_module_setup()
 * and clean-up with hydra_generic_driver_module_shutdown().
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_hif;
struct hydra_service;

int hydra_generic_driver_module_setup(void);
void hydra_generic_driver_module_shutdown(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_GENERIC_H */
