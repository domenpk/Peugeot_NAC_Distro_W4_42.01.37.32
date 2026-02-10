/*
 * Hydra drivers -- packet tap interface access library.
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
#ifndef HYDRA_LIBPTAP_H
#define HYDRA_LIBPTAP_H

#ifdef __cplusplus
extern "C" {
#endif

#define HYDRA_LIBPTAP_TYPEDEF typedef

struct hydra_ptap_handle;

HYDRA_LIBPTAP_TYPEDEF struct hydra_ptap_handle *hydra_ptap_handle_t;

hydra_ptap_handle_t  hydra_ptap_open(void);
void  hydra_ptap_close(hydra_ptap_handle_t ptap_handle);
int hydra_ptap_read(hydra_ptap_handle_t ptap_handle, uint8_t *buf, size_t *len);
int hydra_ptap_write(hydra_ptap_handle_t ptap_handle, const uint8_t *buf, size_t len);

#undef HYDRA_LIBPTAP_TYPEDEF

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* #ifndef HYDRA_LIBPTAP_H */
