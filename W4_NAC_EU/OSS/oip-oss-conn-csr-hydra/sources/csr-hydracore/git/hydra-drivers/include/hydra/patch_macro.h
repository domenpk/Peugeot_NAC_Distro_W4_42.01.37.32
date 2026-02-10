/*
 * Hydra driver -- file layer.
 *
 * Copyright (c) 2015 The Linux Foundation. All rights reserved.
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

#ifndef HYDRA_PATCH_MACROS_H
#define HYDRA_PATCH_MACROS_H

/**
 * @addtogroup service
 */
/*@{*/


#include <hydra/service.h>
#include <system_prim_8.h>
#include <ftp_prim_8.h>
#include <filename_prim_8.h>
#include <hydra/file.h>
#ifdef HYDRA_TRACE_FILE_SERVER
# define hydra_fs_trace  os_trace_info
#else
# define hydra_fs_trace(...)
#endif

#ifdef __cplusplus
extern "C" {
#endif


#define FILENAME_PATCH_PRINT_COMPLETE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01X%01X%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01X%01XXXXX_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_REV(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01XX%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01XXXXXX_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XX%01X%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XX%01XXXXX_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XXX%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XXXXXXX_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_ver, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

/**********/
#define FILENAME_PATCH_PRINT_NO_CHIP_VER(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01X%01X%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_var, \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01X%01XXXXX_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_var, \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01XX%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_var, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01XXXXXX_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_var, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXX%01X%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXX%01XXXXX_subsys%d_patch%d_fw%08X.hcf", \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXXX%04X_subsys%d_patch%d_fw%08X.hcf", \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXXXXXXX_subsys%d_patch%d_fw%08X.hcf", \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)

/*firmware version as wildcard*/

#define FILENAME_PATCH_PRINT_COMPLETE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01X%01X%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01X%01XXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_REV_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01XX%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02X%01XXXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
					ses->chip_var, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XX%01X%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XX%01XXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XXX%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_%02XXXXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_ver, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

/**********/
#define FILENAME_PATCH_PRINT_NO_CHIP_VER_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01X%01X%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_var, \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01X%01XXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_var, \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01XX%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_var, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XX%01XXXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_var, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXX%01X%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_rev, \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXX%01XXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->chip_rev, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXXX%04X_subsys%d_patch%d_fwXXXXXXXX.hcf", \
					ses->efuse_hash, \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)

#define FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses) \
    (void) snprintf(buf, HYDRA_FTP_MAX_FILENAME_LEN, "CSR_XXXXXXXX_subsys%d_patch%d_fwXXXXXXXX.hcf", \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number)
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_PATCH_MACROS_H */
