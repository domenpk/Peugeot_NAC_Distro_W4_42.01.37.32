/*
 *
 * Copyright (c) 2011 - 2015 The Linux Foundation. All rights reserved.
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

#ifndef FILENAME_PRIM_H__
#define FILENAME_PRIM_H__

#include <csr_types.h>


#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************

  NAME
    FILENAME_FORMAT

  DESCRIPTION
    Format Identifier

 VALUES
    PATCH  - Patches
    CONFIG - Configuration data

*******************************************************************************/
typedef CsrUint8 CsrFilenameFormat;
#define CSR_FILENAME_FORMAT_PATCH ((CsrFilenameFormat) 0x0000)
#define CSR_FILENAME_FORMAT_CONFIG ((CsrFilenameFormat) 0x0001)

/*******************************************************************************

  NAME
    FILENAME_SUBSYSTEM_ID

  DESCRIPTION
    Subsystem Identifier **** NOTE THIS IS DEPRECATED AND WILL BE REMOVED
    AFTER HYDRA ITERATION 14. use SYSTEM_SUBSYSTEM_TYPE INSTEAD ****

 VALUES
    CURATOR - Curator
    BT      - Bluetooth
    WLAN    - Wireless LAN
    AUDIO   - FM/Audio
    GNSS    - GNSS
    NFC     - NFC
    JANITOR - Janitor

*******************************************************************************/
typedef unsigned int CsrFilenameSubsystemId;
#define CSR_FILENAME_SUBSYSTEM_ID_CURATOR ((CsrFilenameSubsystemId) 0x0000)
#define CSR_FILENAME_SUBSYSTEM_ID_BT ((CsrFilenameSubsystemId) 0x0001)
#define CSR_FILENAME_SUBSYSTEM_ID_WLAN ((CsrFilenameSubsystemId) 0x0002)
#define CSR_FILENAME_SUBSYSTEM_ID_AUDIO ((CsrFilenameSubsystemId) 0x0003)
#define CSR_FILENAME_SUBSYSTEM_ID_GNSS ((CsrFilenameSubsystemId) 0x0004)
#define CSR_FILENAME_SUBSYSTEM_ID_NFC ((CsrFilenameSubsystemId) 0x0005)
#define CSR_FILENAME_SUBSYSTEM_ID_JANITOR ((CsrFilenameSubsystemId) 0x0006)


#define FILENAME_PRIM_8_ANY_SIZE 1

/*******************************************************************************

  NAME
    FILENAME_CONFIG

  DESCRIPTION
    Filename for config files. Format = "subsys%d_config%d.hcf"

  MEMBERS
    spare     - Spare
    spare     - Spare
    number    - File number - distinguishes multiple config files
    subsystem - The subsystem ID
    format    - The file format specifier

*******************************************************************************/
typedef struct
{
    CsrUint8               number; /* Only 4 bits used */
    CsrSystemSubsystemType subsystem;
    CsrFilenameFormat      format;
} CsrFilenameConfig;

/* The following macros take FILENAME_CONFIG *filename_config_ptr or CsrUint8 *addr */
#define FILENAME_CONFIG_NUMBER_BYTE_OFFSET (6)
#define FILENAME_CONFIG_NUMBER_GET(addr) (((*(((const CsrUint8 *)(addr)) + 6) & 0xf)))
#define FILENAME_CONFIG_NUMBER_SET(addr, number) (*(((CsrUint8 *)(addr)) + 6) =  \
                                                      (CsrUint8)((*(((CsrUint8 *)(addr)) + 6) & ~0xf) | (((number)) & 0xf)))
#define FILENAME_CONFIG_SUBSYSTEM_GET(addr) ((CsrSystemSubsystemType)((*(((const CsrUint8 *)(addr)) + 6) & 0xf0) >> 4))
#define FILENAME_CONFIG_SUBSYSTEM_SET(addr, subsystem) (*(((CsrUint8 *)(addr)) + 6) =  \
                                                            (CsrUint8)((*(((CsrUint8 *)(addr)) + 6) & ~0xf0) | (((subsystem) << 4) & 0xf0)))
#define FILENAME_CONFIG_FORMAT_BYTE_OFFSET (7)
#define FILENAME_CONFIG_FORMAT_GET(addr) ((CsrFilenameFormat) * (((const CsrUint8 *)(addr)) + 7))
#define FILENAME_CONFIG_FORMAT_SET(addr, format) (*(((CsrUint8 *)(addr)) + 7) = (CsrUint8)(format))
#define FILENAME_CONFIG_BYTE_SIZE (8)
/*lint -e(773) allow unparenthesized*/
#define FILENAME_CONFIG_CREATE(number, subsystem, format) \
    (CsrUint8)0, \
    (CsrUint8)0, \
    (CsrUint8)0, \
    (CsrUint8)0, \
    (CsrUint8)0, \
    (CsrUint8)0, \
    (CsrUint8)(((number)) & 0xf) | \
    (CsrUint8)(((subsystem) << 4) & 0xf0), \
    (CsrUint8)(format)
#define FILENAME_CONFIG_PACK(addr, number, subsystem, format) \
    do { \
        *(((CsrUint8 *)(addr))) = (CsrUint8)(0); \
        *(((CsrUint8 *)(addr)) + 1) = 0; \
        *(((CsrUint8 *)(addr)) + 2) = 0; \
        *(((CsrUint8 *)(addr)) + 3) = (0); \
        *(((CsrUint8 *)(addr)) + 4) = (CsrUint8)(0); \
        *(((CsrUint8 *)(addr)) + 5) = (0); \
        *(((CsrUint8 *)(addr)) + 6) = (CsrUint8)((CsrUint8)(((number)) & 0xf) | \
                                                 (CsrUint8)(((subsystem) << 4) & 0xf0)); \
        *(((CsrUint8 *)(addr)) + 7) = (CsrUint8)((CsrUint8)(format)); \
    } while (0)

#define FILENAME_CONFIG_MARSHALL(addr, filename_config_ptr) \
    do { \
        *((addr)) = 0; \
        *((addr) + 1) = 0; \
        *((addr) + 2) = 0; \
        *((addr) + 3) = 0; \
        *((addr) + 4) = 0; \
        *((addr) + 5) = 0; \
        *((addr) + 6) = (CsrUint8)((((filename_config_ptr)->number)) & 0xf) | \
                        (CsrUint8)((((filename_config_ptr)->subsystem) << 4) & 0xf0); \
        *((addr) + 7) = (CsrUint8)((filename_config_ptr)->format); \
    } while (0)

#define FILENAME_CONFIG_UNMARSHALL(addr, filename_config_ptr) \
    do { \
        (filename_config_ptr)->number = FILENAME_CONFIG_NUMBER_GET(addr); \
        (filename_config_ptr)->subsystem = FILENAME_CONFIG_SUBSYSTEM_GET(addr); \
        (filename_config_ptr)->format = FILENAME_CONFIG_FORMAT_GET(addr); \
    } while (0)

#define FILENAME_CONFIG_PRINT(buf, filename_config_ptr) \
    (void) sprintf(buf, "subsys%d_config%d.hcf", \
                   (filename_config_ptr)->subsystem, \
                   (filename_config_ptr)->number)


/*******************************************************************************

  NAME
    FILENAME_PATCH

  DESCRIPTION
    Filename for patch files. Format = "subsys%d_patch%d_fw%08X.hcf"

  MEMBERS
    fw_version - The firmware version the patch is intended to work with
    spare      - Spare
    number     - File number - distinguishes multiple patch files
    subsystem  - The subsystem ID
    format     - The file format specifier

*******************************************************************************/
typedef struct
{
    CsrUint32              fw_version;
    CsrUint8               number; /* Only 4 bits used */
    CsrSystemSubsystemType subsystem;
    CsrFilenameFormat      format;
} CsrFilenamePatch;

/* The following macros take FILENAME_PATCH *filename_patch_ptr or CsrUint8 *addr */
#define FILENAME_PATCH_FW_VERSION_BYTE_OFFSET (0)
#define FILENAME_PATCH_FW_VERSION_GET(addr)  \
    (((CsrUint32)(*(((const CsrUint8 *)(addr)))) | \
      ((CsrUint32)(*(((const CsrUint8 *)(addr)) + 1)) << 8) | \
      ((CsrUint32)(*(((const CsrUint8 *)(addr)) + 2)) << (2 * 8)) | \
      ((CsrUint32)(*(((const CsrUint8 *)(addr)) + 3)) << (3 * 8))))
#define FILENAME_PATCH_FW_VERSION_SET(addr, fw_version) do { \
        *(((CsrUint8 *)(addr))) = (CsrUint8)((fw_version) & 0xff); \
        *(((CsrUint8 *)(addr)) + 1) = (CsrUint8)(((fw_version) >> 8) & 0xff); \
        *(((CsrUint8 *)(addr)) + 2) = (CsrUint8)(((fw_version) >> (2 * 8)) & 0xff); \
        *(((CsrUint8 *)(addr)) + 3) = (CsrUint8)(((fw_version) >> (3 * 8)) & 0xff); } while (0)
#define FILENAME_PATCH_NUMBER_BYTE_OFFSET (6)
#define FILENAME_PATCH_NUMBER_GET(addr) (((*(((const CsrUint8 *)(addr)) + 6) & 0xf)))
#define FILENAME_PATCH_NUMBER_SET(addr, number) (*(((CsrUint8 *)(addr)) + 6) =  \
                                                     (CsrUint8)((*(((CsrUint8 *)(addr)) + 6) & ~0xf) | (((number)) & 0xf)))
#define FILENAME_PATCH_SUBSYSTEM_GET(addr) ((CsrSystemSubsystemType)((*(((const CsrUint8 *)(addr)) + 6) & 0xf0) >> 4))
#define FILENAME_PATCH_SUBSYSTEM_SET(addr, subsystem) (*(((CsrUint8 *)(addr)) + 6) =  \
                                                           (CsrUint8)((*(((CsrUint8 *)(addr)) + 6) & ~0xf0) | (((subsystem) << 4) & 0xf0)))
#define FILENAME_PATCH_FORMAT_BYTE_OFFSET (7)
#define FILENAME_PATCH_FORMAT_GET(addr) ((CsrFilenameFormat) * (((const CsrUint8 *)(addr)) + 7))
#define FILENAME_PATCH_FORMAT_SET(addr, format) (*(((CsrUint8 *)(addr)) + 7) = (CsrUint8)(format))
#define FILENAME_PATCH_BYTE_SIZE (8)
/*lint -e(773) allow unparenthesized*/
#define FILENAME_PATCH_CREATE(fw_version, number, subsystem, format) \
    (CsrUint8)((fw_version) & 0xff), \
    (CsrUint8)(((fw_version) >> 8) & 0xff), \
    (CsrUint8)(((fw_version) >> 2 * 8) & 0xff), \
    (CsrUint8)(((fw_version) >> 3 * 8) & 0xff), \
    (CsrUint8)0, \
    (CsrUint8)0, \
    (CsrUint8)(((number)) & 0xf) | \
    (CsrUint8)(((subsystem) << 4) & 0xf0), \
    (CsrUint8)(format)
#define FILENAME_PATCH_PACK(addr, fw_version, number, subsystem, format) \
    do { \
        *(((CsrUint8 *)(addr))) = (CsrUint8)((CsrUint8)((fw_version) & 0xff)); \
        *(((CsrUint8 *)(addr)) + 1) = (CsrUint8)(((fw_version) >> 8) & 0xff); \
        *(((CsrUint8 *)(addr)) + 2) = (CsrUint8)(((fw_version) >> (2 * 8)) & 0xff); \
        *(((CsrUint8 *)(addr)) + 3) = (CsrUint8)((((fw_version) >> (3 * 8)) & 0xff)); \
        *(((CsrUint8 *)(addr)) + 4) = (CsrUint8)(0); \
        *(((CsrUint8 *)(addr)) + 5) = (0); \
        *(((CsrUint8 *)(addr)) + 6) = (CsrUint8)((CsrUint8)(((number)) & 0xf) | \
                                                 (CsrUint8)(((subsystem) << 4) & 0xf0)); \
        *(((CsrUint8 *)(addr)) + 7) = (CsrUint8)((CsrUint8)(format)); \
    } while (0)

#define FILENAME_PATCH_MARSHALL(addr, filename_patch_ptr) \
    do { \
        *((addr)) = (CsrUint8)(((filename_patch_ptr)->fw_version) & 0xff); \
        *((addr) + 1) = (CsrUint8)((((filename_patch_ptr)->fw_version) >> 8) & 0xff); \
        *((addr) + 2) = (CsrUint8)((((filename_patch_ptr)->fw_version) >> (2 * 8)) & 0xff); \
        *((addr) + 3) = (CsrUint8)((((filename_patch_ptr)->fw_version) >> (3 * 8)) & 0xff); \
        *((addr) + 4) = 0; \
        *((addr) + 5) = 0; \
        *((addr) + 6) = (CsrUint8)((((filename_patch_ptr)->number)) & 0xf) | \
                        (CsrUint8)((((filename_patch_ptr)->subsystem) << 4) & 0xf0); \
        *((addr) + 7) = (CsrUint8)((filename_patch_ptr)->format); \
    } while (0)

#define FILENAME_PATCH_UNMARSHALL(addr, filename_patch_ptr) \
    do { \
        (filename_patch_ptr)->fw_version = FILENAME_PATCH_FW_VERSION_GET(addr); \
        (filename_patch_ptr)->number = FILENAME_PATCH_NUMBER_GET(addr); \
        (filename_patch_ptr)->subsystem = FILENAME_PATCH_SUBSYSTEM_GET(addr); \
        (filename_patch_ptr)->format = FILENAME_PATCH_FORMAT_GET(addr); \
    } while (0)

#define FILENAME_PATCH_PRINT(buf, filename_patch_ptr) \
    (void) sprintf(buf, "subsys%d_patch%d_fw%08X.hcf", \
                   (filename_patch_ptr)->subsystem, \
                   (filename_patch_ptr)->number, \
                   (filename_patch_ptr)->fw_version)


#ifdef __cplusplus
}
#endif

#endif /* FILENAME_PRIM_H__ */
