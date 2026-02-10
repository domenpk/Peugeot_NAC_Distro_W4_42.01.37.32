/*
 * Hydra driver -- file layer.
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

#ifndef HYDRA_FILE_H
#define HYDRA_FILE_H

/**
 * @addtogroup service
 */
/*@{*/


#include <hydra/service.h>
#include <system_prim_8.h>
#include <ftp_prim_8.h>
#include <filename_prim_8.h>

#ifdef HYDRA_TRACE_FILE_SERVER
# define hydra_fs_trace  os_trace_info
#else
# define hydra_fs_trace(...)
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define HYDRA_FTP_MAX_FILENAME_LEN (255)

void *hydra_file_open(const struct hydra_service *curator, const void *name, size_t *size);
int16_t hydra_file_read(void *fh, uint16_t len, uint8_t *data);
void hydra_file_close(void *fh);
void *hydra_file_patch_open(const struct hydra_service *curator, CsrFilenamePatch filename_patch, size_t *size,struct hydra_session *ses);
void *hydra_file_config_open(const struct hydra_service *curator, CsrFilenameConfig filename_config, size_t *size,struct hydra_session *ses);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_FILE_H */
