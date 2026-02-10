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

#ifndef FTP_PRIM_H__
#define FTP_PRIM_H__

#include <csr_types.h>
#include "isp_prim_8.h"

#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************

  NAME
    FTP_CHIP_ID

  DESCRIPTION
    Chip ID as defined by Global chip version ID - see //wiki/ChipVersionIDs

 VALUES
    CSR_FTP_CHIP_ID_UNDEF - Undefined - to be filled in by Curator
    CSR_FTP_CHIP_ID_WALDO - Waldo = 0x43
    CSR_FTP_CHIP_ID_AMBER - Amber = 0x44

*******************************************************************************/
typedef CsrUint8 CsrFtpChipId;
#define CSR_FTP_CHIP_ID_UNDEF ((CsrFtpChipId) 0)
#define CSR_FTP_CHIP_ID_WALDO ((CsrFtpChipId) 67)
#define CSR_FTP_CHIP_ID_AMBER ((CsrFtpChipId) 68)

/*******************************************************************************

  NAME
    FTP_FILE_OPEN_MODES

  DESCRIPTION
    Flags used when opeing a file

 VALUES
    CSR_FTP_OPEN_MODE_CREATE_ALWAYS - Used to open a file for writing only. If
                                      the file does not exist, it will be
                                      created. If the file exists, it will be
                                      overwritten. The file pointer will be at
                                      the end of an empty file
    CSR_FTP_OPEN_MODE_APPEND_ALWAYS - Used to open a file for writing only. If
                                      the file does not exist, it will be
                                      created. If the file exists, it will be
                                      appended with the new data. The file
                                      pointer will be at the end of the file
    CSR_FTP_OPEN_MODE_OPEN_EXISTING - Used to open a file for reading only. If
                                      the file does not exist, an error will be
                                      returned. If the file exists, the file
                                      pointer will be at the beginning of the
                                      file

*******************************************************************************/
typedef CsrUint16 CsrFtpFileOpenModes;
#define CSR_FTP_OPEN_MODE_CREATE_ALWAYS ((CsrFtpFileOpenModes) 0x0001)
#define CSR_FTP_OPEN_MODE_APPEND_ALWAYS ((CsrFtpFileOpenModes) 0x0002)
#define CSR_FTP_OPEN_MODE_OPEN_EXISTING ((CsrFtpFileOpenModes) 0x0003)

/*******************************************************************************

  NAME
    FTP_FILE_SEEK_ORIGIN

  DESCRIPTION

 VALUES
    CSR_FTP_SEEK_SET - Beginning of file
    CSR_FTP_SEEK_CUR - Current position in the file
    CSR_FTP_SEEK_END - End of file

*******************************************************************************/
typedef CsrUint8 CsrFtpFileSeekOrigin;
#define CSR_FTP_SEEK_SET ((CsrFtpFileSeekOrigin) 0)
#define CSR_FTP_SEEK_CUR ((CsrFtpFileSeekOrigin) 1)
#define CSR_FTP_SEEK_END ((CsrFtpFileSeekOrigin) 2)

/*******************************************************************************

  NAME
    FTP_PROTOCOL_VERSION

  DESCRIPTION

 VALUES
    CSR_FTP_PROTOCOL_VERSION_0      - Initial version (CS-212333-SP Issue 2,
                                      Amber A01)
    CSR_FTP_PROTOCOL_VERSION_LATEST - Make sure this is updated to the latest
                                      version

*******************************************************************************/
typedef CsrUint16 CsrFtpProtocolVersion;
#define CSR_FTP_PROTOCOL_VERSION_0 ((CsrFtpProtocolVersion) 0)
#define CSR_FTP_PROTOCOL_VERSION_LATEST ((CsrFtpProtocolVersion) 0)

/*******************************************************************************

  NAME
    FTP_RESULT

  DESCRIPTION

 VALUES
    CSR_FTP_RESULT_SUCCESS         -
    CSR_FTP_FILE_OP_FAILURE        -
    CSR_FTP_DIR_OP_FAILURE         -
    CSR_FTP_DELETE_FAILURE         -
    CSR_FTP_FILE_OP_EOF            -
    CSR_FTP_DELETE_READ_ONLY       -
    CSR_FTP_DELETE_NOT_EXIST       -
    CSR_FTP_FILE_OP_READ_ONLY      -
    CSR_FTP_DELETE_NOT_EMPTY       -
    CSR_FTP_FILE_OP_NOT_EXIST      -
    CSR_FTP_FILE_OP_NOT_ALLOWED    -
    CSR_FTP_FILE_OP_ALREADY_EXISTS -
    CSR_FTP_FILE_OP_NO_SPACE       -

*******************************************************************************/
typedef CsrUint8 CsrFtpResult;
#define CSR_FTP_RESULT_SUCCESS ((CsrFtpResult) 0)
#define CSR_FTP_FILE_OP_FAILURE ((CsrFtpResult) 1)
#define CSR_FTP_DIR_OP_FAILURE ((CsrFtpResult) 1)
#define CSR_FTP_DELETE_FAILURE ((CsrFtpResult) 1)
#define CSR_FTP_FILE_OP_EOF ((CsrFtpResult) 2)
#define CSR_FTP_DELETE_READ_ONLY ((CsrFtpResult) 2)
#define CSR_FTP_DELETE_NOT_EXIST ((CsrFtpResult) 3)
#define CSR_FTP_FILE_OP_READ_ONLY ((CsrFtpResult) 3)
#define CSR_FTP_DELETE_NOT_EMPTY ((CsrFtpResult) 4)
#define CSR_FTP_FILE_OP_NOT_EXIST ((CsrFtpResult) 4)
#define CSR_FTP_FILE_OP_NOT_ALLOWED ((CsrFtpResult) 5)
#define CSR_FTP_FILE_OP_ALREADY_EXISTS ((CsrFtpResult) 6)
#define CSR_FTP_FILE_OP_NO_SPACE ((CsrFtpResult) 7)

/*******************************************************************************

  NAME
    FTP_SERVER_CLASS_FLAGS

  DESCRIPTION
    The Class flags are a bit map of flags indicating particular
    characteristics of the file server. At least one of each flag type shall
    be selected.

 VALUES
    CSR_FTP_SERVER_NON_VOLATILE - Non-volatile file system
    CSR_FTP_SERVER_VOLATILE     - Volatile (RAM based) file system
    CSR_FTP_SERVER_LOCAL        - Local file system managed by Curator
    CSR_FTP_SERVER_HOST         - Off-chip Host file system

*******************************************************************************/
typedef CsrUint16 CsrFtpServerClassFlags;
#define CSR_FTP_SERVER_NON_VOLATILE ((CsrFtpServerClassFlags) 0x0001)
#define CSR_FTP_SERVER_VOLATILE ((CsrFtpServerClassFlags) 0x0002)
#define CSR_FTP_SERVER_LOCAL ((CsrFtpServerClassFlags) 0x0004)
#define CSR_FTP_SERVER_HOST ((CsrFtpServerClassFlags) 0x0008)

/*******************************************************************************

  NAME
    Ftp_Signal_Id

  DESCRIPTION

 VALUES
    session_create_req  -
    session_create_cfm  -
    file_seek_req       -
    file_seek_cfm       -
    file_close_req      -
    file_close_cfm      -
    file_delete_req     -
    file_delete_cfm     -
    dir_list_req        -
    dir_list_cfm        -
    session_destroy_req -
    session_destroy_cfm -
    file_open_req       -
    file_open_cfm       -
    file_read_req       -
    file_read_cfm       -
    file_write_req      -
    file_write_cfm      -

*******************************************************************************/
typedef CsrUint16 CsrFtpSignalId;
#define CSR_FTP_SIGNAL_ID_SESSION_CREATE_REQ ((CsrFtpSignalId) 0)
#define CSR_FTP_SIGNAL_ID_SESSION_CREATE_CFM ((CsrFtpSignalId) 1)
#define CSR_FTP_SIGNAL_ID_SESSION_DESTROY_REQ ((CsrFtpSignalId) 2)
#define CSR_FTP_SIGNAL_ID_SESSION_DESTROY_CFM ((CsrFtpSignalId) 3)
#define CSR_FTP_SIGNAL_ID_FILE_OPEN_REQ ((CsrFtpSignalId) 4)
#define CSR_FTP_SIGNAL_ID_FILE_OPEN_CFM ((CsrFtpSignalId) 5)
#define CSR_FTP_SIGNAL_ID_FILE_READ_REQ ((CsrFtpSignalId) 6)
#define CSR_FTP_SIGNAL_ID_FILE_READ_CFM ((CsrFtpSignalId) 7)
#define CSR_FTP_SIGNAL_ID_FILE_WRITE_REQ ((CsrFtpSignalId) 8)
#define CSR_FTP_SIGNAL_ID_FILE_WRITE_CFM ((CsrFtpSignalId) 9)
#define CSR_FTP_SIGNAL_ID_FILE_SEEK_REQ ((CsrFtpSignalId) 10)
#define CSR_FTP_SIGNAL_ID_FILE_SEEK_CFM ((CsrFtpSignalId) 11)
#define CSR_FTP_SIGNAL_ID_FILE_CLOSE_REQ ((CsrFtpSignalId) 12)
#define CSR_FTP_SIGNAL_ID_FILE_CLOSE_CFM ((CsrFtpSignalId) 13)
#define CSR_FTP_SIGNAL_ID_FILE_DELETE_REQ ((CsrFtpSignalId) 14)
#define CSR_FTP_SIGNAL_ID_FILE_DELETE_CFM ((CsrFtpSignalId) 15)
#define CSR_FTP_SIGNAL_ID_DIR_LIST_REQ ((CsrFtpSignalId) 16)
#define CSR_FTP_SIGNAL_ID_DIR_LIST_CFM ((CsrFtpSignalId) 17)


#define FTP_PRIM_8_ANY_SIZE 1

/*******************************************************************************

  NAME
    FTP_Data_Message

  DESCRIPTION

  MEMBERS
    payload_array -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[FTP_PRIM_8_ANY_SIZE];
} CsrFtpDataMessage;

/* The following macros take FTP_DATA_MESSAGE *ftp_data_message_ptr */
#define FTP_DATA_MESSAGE_PAYLOAD_ARRAY_BYTE_OFFSET (0)
#define FTP_DATA_MESSAGE_BYTE_SIZE (0)


/*******************************************************************************

  NAME
    FTP_FILESPEC

  DESCRIPTION
    Generic filename structure for FTP protocol. Specific filename structures
    defined in filename.xml.

  MEMBERS
    Word0  - First word of filespec. Details depend on filename format as
             defined in filename.xml.
    Word1  - Second word of filespec. Details depend on filename format as
             defined in filename.xml.
    Word2  - Third word of filespec. Details depend on filename format as
             defined in filename.xml.
    Word3  - Fourth word of filespec. Details depend on filename format as
             defined in filename.xml.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpFilespec;

/* The following macros take FTP_FILESPEC *ftp_filespec_ptr */
#define FTP_FILESPEC_WORD0_BYTE_OFFSET (0)
#define FTP_FILESPEC_WORD0_GET(ftp_filespec_ptr)  \
    (((CsrUint16)((ftp_filespec_ptr)->_data[0]) | \
      ((CsrUint16)((ftp_filespec_ptr)->_data[1]) << 8)))
#define FTP_FILESPEC_WORD0_SET(ftp_filespec_ptr, word0) do { \
        (ftp_filespec_ptr)->_data[0] = (CsrUint8)((word0) & 0xff); \
        (ftp_filespec_ptr)->_data[1] = (CsrUint8)((word0) >> 8); } while (0)
#define FTP_FILESPEC_WORD1_BYTE_OFFSET (2)
#define FTP_FILESPEC_WORD1_GET(ftp_filespec_ptr)  \
    (((CsrUint16)((ftp_filespec_ptr)->_data[2]) | \
      ((CsrUint16)((ftp_filespec_ptr)->_data[3]) << 8)))
#define FTP_FILESPEC_WORD1_SET(ftp_filespec_ptr, word1) do { \
        (ftp_filespec_ptr)->_data[2] = (CsrUint8)((word1) & 0xff); \
        (ftp_filespec_ptr)->_data[3] = (CsrUint8)((word1) >> 8); } while (0)
#define FTP_FILESPEC_WORD2_BYTE_OFFSET (4)
#define FTP_FILESPEC_WORD2_GET(ftp_filespec_ptr)  \
    (((CsrUint16)((ftp_filespec_ptr)->_data[4]) | \
      ((CsrUint16)((ftp_filespec_ptr)->_data[5]) << 8)))
#define FTP_FILESPEC_WORD2_SET(ftp_filespec_ptr, word2) do { \
        (ftp_filespec_ptr)->_data[4] = (CsrUint8)((word2) & 0xff); \
        (ftp_filespec_ptr)->_data[5] = (CsrUint8)((word2) >> 8); } while (0)
#define FTP_FILESPEC_WORD3_BYTE_OFFSET (6)
#define FTP_FILESPEC_WORD3_GET(ftp_filespec_ptr)  \
    (((CsrUint16)((ftp_filespec_ptr)->_data[6]) | \
      ((CsrUint16)((ftp_filespec_ptr)->_data[7]) << 8)))
#define FTP_FILESPEC_WORD3_SET(ftp_filespec_ptr, word3) do { \
        (ftp_filespec_ptr)->_data[6] = (CsrUint8)((word3) & 0xff); \
        (ftp_filespec_ptr)->_data[7] = (CsrUint8)((word3) >> 8); } while (0)
#define FTP_FILESPEC_BYTE_SIZE (8)
/*lint -e(773) allow unparenthesized*/
#define FTP_FILESPEC_CREATE(Word0, Word1, Word2, Word3) \
    (CsrUint8)((Word0) & 0xff), \
    (CsrUint8)((Word0) >> 8), \
    (CsrUint8)((Word1) & 0xff), \
    (CsrUint8)((Word1) >> 8), \
    (CsrUint8)((Word2) & 0xff), \
    (CsrUint8)((Word2) >> 8), \
    (CsrUint8)((Word3) & 0xff), \
    (CsrUint8)((Word3) >> 8)
#define FTP_FILESPEC_PACK(ftp_filespec_ptr, Word0, Word1, Word2, Word3) \
    do { \
        (ftp_filespec_ptr)->_data[0] = (CsrUint8)((CsrUint8)((Word0) & 0xff)); \
        (ftp_filespec_ptr)->_data[1] = (CsrUint8)(((Word0) >> 8)); \
        (ftp_filespec_ptr)->_data[2] = (CsrUint8)((CsrUint8)((Word1) & 0xff)); \
        (ftp_filespec_ptr)->_data[3] = (CsrUint8)(((Word1) >> 8)); \
        (ftp_filespec_ptr)->_data[4] = (CsrUint8)((CsrUint8)((Word2) & 0xff)); \
        (ftp_filespec_ptr)->_data[5] = (CsrUint8)(((Word2) >> 8)); \
        (ftp_filespec_ptr)->_data[6] = (CsrUint8)((CsrUint8)((Word3) & 0xff)); \
        (ftp_filespec_ptr)->_data[7] = (CsrUint8)(((Word3) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    Ftp_Header

  DESCRIPTION

  MEMBERS
    Signal_Id -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrFtpHeader;

/* The following macros take FTP_HEADER *ftp_header_ptr */
#define FTP_HEADER_SIGNAL_ID_BYTE_OFFSET (0)
#define FTP_HEADER_SIGNAL_ID_GET(ftp_header_ptr)  \
    ((CsrFtpSignalId)((CsrUint16)((ftp_header_ptr)->_data[0]) | \
                      ((CsrUint16)((ftp_header_ptr)->_data[1]) << 8)))
#define FTP_HEADER_SIGNAL_ID_SET(ftp_header_ptr, signal_id) do { \
        (ftp_header_ptr)->_data[0] = (CsrUint8)((signal_id) & 0xff); \
        (ftp_header_ptr)->_data[1] = (CsrUint8)((signal_id) >> 8); } while (0)
#define FTP_HEADER_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define FTP_HEADER_CREATE(Signal_Id) \
    (CsrUint8)((Signal_Id) & 0xff), \
    (CsrUint8)((Signal_Id) >> 8)
#define FTP_HEADER_PACK(ftp_header_ptr, Signal_Id) \
    do { \
        (ftp_header_ptr)->_data[0] = (CsrUint8)((CsrUint8)((Signal_Id) & 0xff)); \
        (ftp_header_ptr)->_data[1] = (CsrUint8)(((Signal_Id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    Ftp_Var_Len_Array_16

  DESCRIPTION

  MEMBERS
    Elements -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[FTP_PRIM_8_ANY_SIZE];
} CsrFtpVarLenArray_16;


/*******************************************************************************

  NAME
    FTP_CTRL_SESSION_CREATE_REQ

  DESCRIPTION
    A file session is needed to perform any file operations. A subsystem may
    have more than one session if this helps to segregate file operations for
    different applications (e.g. using a different client port), but this is
    not mandatory. The session creation is requested by sending the
    FTP_CTRL_SESSION_CREATE_REQ primitive to the Curator file server (FTP
    port). If the Curator does not have an EEPROM or SPI flash file system it
    will forward the same primitive to the host file server (or test PC if
    present).

  MEMBERS
    ftp_protocol_version - The FTP Protocol Version is the version of the
                           protocol specified in CS-212333-SP
    class_flags          - The Class flags are a bit map of flags indicating
                           particular characteristics of the file server that
                           are required. The Curator will use these to select a
                           suitable file server for the session. At least one of
                           each flag type shall be selected, or both if either
                           option is acceptable. Where multiple servers are
                           available, it will use the following rules to select
                           the server. Highest priority = Curator RAM (if
                           volatile class set); Next priority = Test PC (if
                           present) Next priority = EEPROM / SPI Flash (if
                           fitted) Lowest priority = Host (if present)
    client_port          - The client address and port are the ISP address:port
                           to be used for the controlling the FTP transfer
    spare1               - Spare.
    client_address       - The client address and port are the ISP address:port
                           to be used for the controlling the FTP transfer
    spare2               - Spare.
    efuse_hash           - The eFuse Hash parameter is used to pass a hash value
                           of those eFuse bits that relate to features and
                           package variants to the host file server. It should
                           be set to zero by subsystems, and will be filled in
                           by the curator when forwarding/sending this PDU to
                           the host (if supported)
    chip_revision        - The chip revision (R00, R01 etc.) The Chip Version,
                           Chip Variant and Chip Revision fields are used to
                           pass the version information from the global chip
                           version HW register to the host file server. This
                           version data along with the eFuse Hash can be used by
                           the file server to select appropriate files for this
                           chip type. These fields should be set to zero by
                           subsystems and will be filled in by the curator when
                           forwarding/sending this PDU to the host
    chip_variant         - The chip variant (normally 0)
    chip_version         - The chip version (normally 0)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[12];
} CsrFtpCtrlSessionCreateReq;

/* The following macros take FTP_CTRL_SESSION_CREATE_REQ *ftp_ctrl_session_create_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_SESSION_CREATE_REQ_FTP_PROTOCOL_VERSION_BYTE_OFFSET (2)
#define FTP_CTRL_SESSION_CREATE_REQ_FTP_PROTOCOL_VERSION_GET(addr)  \
    ((CsrFtpProtocolVersion)((CsrUint16)(*((addr) + 2)) | \
                             ((CsrUint16)(*((addr) + 3)) << 8)))
#define FTP_CTRL_SESSION_CREATE_REQ_FTP_PROTOCOL_VERSION_SET(addr, ftp_protocol_version) do { \
        *((addr) + 2) = (CsrUint8)((ftp_protocol_version) & 0xff); \
        *((addr) + 3) = (CsrUint8)((ftp_protocol_version) >> 8); } while (0)
#define FTP_CTRL_SESSION_CREATE_REQ_CLASS_FLAGS_BYTE_OFFSET (4)
#define FTP_CTRL_SESSION_CREATE_REQ_CLASS_FLAGS_GET(addr)  \
    ((CsrFtpServerClassFlags)((CsrUint16)(*((addr) + 4)) | \
                              ((CsrUint16)(*((addr) + 5)) << 8)))
#define FTP_CTRL_SESSION_CREATE_REQ_CLASS_FLAGS_SET(addr, class_flags) do { \
        *((addr) + 4) = (CsrUint8)((class_flags) & 0xff); \
        *((addr) + 5) = (CsrUint8)((class_flags) >> 8); } while (0)
#define FTP_CTRL_SESSION_CREATE_REQ_CLIENT_PORT_BYTE_OFFSET (6)
#define FTP_CTRL_SESSION_CREATE_REQ_CLIENT_PORT_GET(addr) ((IspPortMappingEnum)((*((addr) + 6) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_REQ_CLIENT_PORT_SET(addr, client_port) (*((addr) + 6) =  \
                                                                            (CsrUint8)((*((addr) + 6) & ~0x1f) | (((client_port)) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_REQ_CLIENT_ADDRESS_BYTE_OFFSET (7)
#define FTP_CTRL_SESSION_CREATE_REQ_CLIENT_ADDRESS_GET(addr) ((IspAddr)((*((addr) + 7) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_REQ_CLIENT_ADDRESS_SET(addr, client_address) (*((addr) + 7) =  \
                                                                                  (CsrUint8)((*((addr) + 7) & ~0x1f) | (((client_address)) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_REQ_EFUSE_HASH_BYTE_OFFSET (8)
#define FTP_CTRL_SESSION_CREATE_REQ_EFUSE_HASH_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define FTP_CTRL_SESSION_CREATE_REQ_EFUSE_HASH_SET(addr, efuse_hash) do { \
        *((addr) + 8) = (CsrUint8)((efuse_hash) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((efuse_hash) >> 8); } while (0)
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_REVISION_BYTE_OFFSET (10)
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_REVISION_GET(addr) (((*((addr) + 10) & 0xf)))
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_REVISION_SET(addr, chip_revision) (*((addr) + 10) =  \
                                                                                (CsrUint8)((*((addr) + 10) & ~0xf) | (((chip_revision)) & 0xf)))
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_VARIANT_GET(addr) (((*((addr) + 10) & 0xf0) >> 4))
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_VARIANT_SET(addr, chip_variant) (*((addr) + 10) =  \
                                                                              (CsrUint8)((*((addr) + 10) & ~0xf0) | (((chip_variant) << 4) & 0xf0)))
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_VERSION_BYTE_OFFSET (11)
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_VERSION_GET(addr) ((CsrFtpChipId) * ((addr) + 11))
#define FTP_CTRL_SESSION_CREATE_REQ_CHIP_VERSION_SET(addr, chip_version) (*((addr) + 11) = (CsrUint8)(chip_version))
#define FTP_CTRL_SESSION_CREATE_REQ_BYTE_SIZE (12)
#define FTP_CTRL_SESSION_CREATE_REQ_PACK(addr, ftp_protocol_version, class_flags, client_port, client_address, efuse_hash, chip_revision, chip_variant, chip_version) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((ftp_protocol_version) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((ftp_protocol_version) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((class_flags) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((class_flags) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(((client_port)) & 0x1f)); \
        *((addr) + 7) = (CsrUint8)((CsrUint8)(((client_address)) & 0x1f)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((efuse_hash) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((efuse_hash) >> 8)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)(((chip_revision)) & 0xf) | \
                                    (CsrUint8)(((chip_variant) << 4) & 0xf0)); \
        *((addr) + 11) = (CsrUint8)((CsrUint8)(chip_version)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_SESSION_CREATE_CFM

  DESCRIPTION
    The session creation is confirmed from the fileserver to the client using
    the FTP_CTRL_SESSION_CREATE_CFM primitive

  MEMBERS
    session_id     - A 32-bit reference used to identify further file operations
                     (as returned by the CSR_FSAL_SESSION_ CREATE_CFM primitive
                     described in CS-212607-SP).
    class_flags    - The Class flags are a bit map of flags indicating
                     characteristics of the file server that has been selected
                     (see request)
    server_port    - The server address and port are the ISP address:port to be
                     used to control the FTP transfer. The server address:port
                     and client address:port shall be used for all following FTP
                     operations.
    spare1         - Spare.
    server_address - The server address and port are the ISP address:port to be
                     used to control the FTP transfer. The server address:port
                     and client address:port shall be used for all following FTP
                     operations.
    spare2         - Spare.
    result         - The outcome of the operation. If successful this will be
                     set to CSR_FTP_RESULT_SUCCESS. All other values indicate
                     errors (but are currently not used).
    spare3         - Spare.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[12];
} CsrFtpCtrlSessionCreateCfm;

/* The following macros take FTP_CTRL_SESSION_CREATE_CFM *ftp_ctrl_session_create_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_SESSION_CREATE_CFM_SESSION_ID_BYTE_OFFSET (2)
#define FTP_CTRL_SESSION_CREATE_CFM_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_SESSION_CREATE_CFM_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 2) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_SESSION_CREATE_CFM_CLASS_FLAGS_BYTE_OFFSET (6)
#define FTP_CTRL_SESSION_CREATE_CFM_CLASS_FLAGS_GET(addr)  \
    ((CsrFtpServerClassFlags)((CsrUint16)(*((addr) + 6)) | \
                              ((CsrUint16)(*((addr) + 7)) << 8)))
#define FTP_CTRL_SESSION_CREATE_CFM_CLASS_FLAGS_SET(addr, class_flags) do { \
        *((addr) + 6) = (CsrUint8)((class_flags) & 0xff); \
        *((addr) + 7) = (CsrUint8)((class_flags) >> 8); } while (0)
#define FTP_CTRL_SESSION_CREATE_CFM_SERVER_PORT_BYTE_OFFSET (8)
#define FTP_CTRL_SESSION_CREATE_CFM_SERVER_PORT_GET(addr) ((IspPortMappingEnum)((*((addr) + 8) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_CFM_SERVER_PORT_SET(addr, server_port) (*((addr) + 8) =  \
                                                                            (CsrUint8)((*((addr) + 8) & ~0x1f) | (((server_port)) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_CFM_SERVER_ADDRESS_BYTE_OFFSET (9)
#define FTP_CTRL_SESSION_CREATE_CFM_SERVER_ADDRESS_GET(addr) ((IspAddr)((*((addr) + 9) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_CFM_SERVER_ADDRESS_SET(addr, server_address) (*((addr) + 9) =  \
                                                                                  (CsrUint8)((*((addr) + 9) & ~0x1f) | (((server_address)) & 0x1f)))
#define FTP_CTRL_SESSION_CREATE_CFM_RESULT_BYTE_OFFSET (10)
#define FTP_CTRL_SESSION_CREATE_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 10))
#define FTP_CTRL_SESSION_CREATE_CFM_RESULT_SET(addr, result) (*((addr) + 10) = (CsrUint8)(result))
#define FTP_CTRL_SESSION_CREATE_CFM_BYTE_SIZE (12)
#define FTP_CTRL_SESSION_CREATE_CFM_PACK(addr, session_id, class_flags, server_port, server_address, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((class_flags) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((class_flags) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)(((server_port)) & 0x1f)); \
        *((addr) + 9) = (CsrUint8)((CsrUint8)(((server_address)) & 0x1f)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 11) = (CsrUint8)(0); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_SESSION_DESTROY_REQ

  DESCRIPTION
    The session termination is requested by sending the FTP_CTRL_SESSION_
    DESTROY_REQ primitive to the fileserver. This should be sent to the
    server address:port returned in the FTP_CTRL_SESSION_CREATE_CFM primitive
    in session creation.

  MEMBERS
    session_id - The value returned by the session create operation.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrFtpCtrlSessionDestroyReq;

/* The following macros take FTP_CTRL_SESSION_DESTROY_REQ *ftp_ctrl_session_destroy_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_SESSION_DESTROY_REQ_SESSION_ID_BYTE_OFFSET (2)
#define FTP_CTRL_SESSION_DESTROY_REQ_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_SESSION_DESTROY_REQ_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 2) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_SESSION_DESTROY_REQ_BYTE_SIZE (6)
#define FTP_CTRL_SESSION_DESTROY_REQ_PACK(addr, session_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_SESSION_DESTROY_CFM

  DESCRIPTION
    The session termination is confirmed from the fileserver to the client
    using the FTP_CTRL_SESSION_DESTROY_CFM primitive, sent to the client
    address:port from the FTP_CTRL_SESSION_CREATE_REQ primitive.

  MEMBERS
    session_id - The same as passed in the FTP_CTRL_SESSION_DESTROY_REQ
                 primitive
    result     - The outcome of the operation. If successful this will be set to
                 CSR_FTP_RESULT_SUCCESS. All other values indicate errors (but
                 are currently not used).
    spare      - Spare.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpCtrlSessionDestroyCfm;

/* The following macros take FTP_CTRL_SESSION_DESTROY_CFM *ftp_ctrl_session_destroy_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_SESSION_DESTROY_CFM_SESSION_ID_BYTE_OFFSET (2)
#define FTP_CTRL_SESSION_DESTROY_CFM_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_SESSION_DESTROY_CFM_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 2) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_SESSION_DESTROY_CFM_RESULT_BYTE_OFFSET (6)
#define FTP_CTRL_SESSION_DESTROY_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 6))
#define FTP_CTRL_SESSION_DESTROY_CFM_RESULT_SET(addr, result) (*((addr) + 6) = (CsrUint8)(result))
#define FTP_CTRL_SESSION_DESTROY_CFM_BYTE_SIZE (8)
#define FTP_CTRL_SESSION_DESTROY_CFM_PACK(addr, session_id, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 7) = (CsrUint8)(0); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_OPEN_REQ

  DESCRIPTION
    Prior to opening a file for reading or writing, a session must have been
    created. This will generate a session ID which can be used in the file
    open procedure. An exception to this is for the RAM file system in the
    curator, which can be selected by specifying a session ID of 0. The file
    open is requested using the FTP_CTRL_FILE_OPEN_REQ primitive

  MEMBERS
    session_id     - The value returned by the session create operation.
    mode           - An enum that specifies the type of operations allowed on
                     the file.
    filespec       - The filespec of the file to open.
    client_port    - The client address and port are the ISP address:port to be
                     used for the data transfer.
    spare1         - Spare.
    client_address - The client address and port are the ISP address:port to be
                     used for the data transfer.
    spare2         - Spare.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[18];
} CsrFtpCtrlFileOpenReq;

/* The following macros take FTP_CTRL_FILE_OPEN_REQ *ftp_ctrl_file_open_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_OPEN_REQ_SESSION_ID_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_OPEN_REQ_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_OPEN_REQ_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 2) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_OPEN_REQ_MODE_BYTE_OFFSET (6)
#define FTP_CTRL_FILE_OPEN_REQ_MODE_GET(addr)  \
    ((CsrFtpFileOpenModes)((CsrUint16)(*((addr) + 6)) | \
                           ((CsrUint16)(*((addr) + 7)) << 8)))
#define FTP_CTRL_FILE_OPEN_REQ_MODE_SET(addr, mode) do { \
        *((addr) + 6) = (CsrUint8)((mode) & 0xff); \
        *((addr) + 7) = (CsrUint8)((mode) >> 8); } while (0)
#define FTP_CTRL_FILE_OPEN_REQ_FILESPEC_BYTE_OFFSET (8)
#define FTP_CTRL_FILE_OPEN_REQ_CLIENT_PORT_BYTE_OFFSET (16)
#define FTP_CTRL_FILE_OPEN_REQ_CLIENT_PORT_GET(addr) ((IspPortMappingEnum)((*((addr) + 16) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_REQ_CLIENT_PORT_SET(addr, client_port) (*((addr) + 16) =  \
                                                                       (CsrUint8)((*((addr) + 16) & ~0x1f) | (((client_port)) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_REQ_CLIENT_ADDRESS_BYTE_OFFSET (17)
#define FTP_CTRL_FILE_OPEN_REQ_CLIENT_ADDRESS_GET(addr) ((IspAddr)((*((addr) + 17) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_REQ_CLIENT_ADDRESS_SET(addr, client_address) (*((addr) + 17) =  \
                                                                             (CsrUint8)((*((addr) + 17) & ~0x1f) | (((client_address)) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_REQ_BYTE_SIZE (18)
#define FTP_CTRL_FILE_OPEN_REQ_PACK(addr, session_id, mode, client_port, client_address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((mode) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((mode) >> 8)); \
        *((addr) + 16) = (CsrUint8)((CsrUint8)(((client_port)) & 0x1f)); \
        *((addr) + 17) = (CsrUint8)((CsrUint8)(((client_address)) & 0x1f)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_OPEN_CFM

  DESCRIPTION
    The file open is confirmed using the FTP_CTRL_FILE_OPEN_CFM primitive

  MEMBERS
    result         - The outcome of the operation. This can be
                     CSR_FTP_RESULT_SUCCESS or CSR_FTP_FILE_OP_*
    spare          - Spare.
    handle         - A 32-bit handle that is used in subsequent read, write and
                     close operations.
    size           - The size of the file opened.
    mtu            - The Maximum Transmission Unit i.e. the maximum number of
                     octets that can be sent in one FTP_DATA ISP datagram. This
                     is used by the fileserver to specify to the client the
                     amount of data it can send in one datagram to cater for
                     buffer limitations in the hostmsg layer and/or fileserver.
                     The client should not request more than the MTU number of
                     octets in each read or write request.
    server_port    - The server address and port are the ISP address:port to be
                     used for the data transfer.
    spare1         - Spare.
    server_address - The server address and port are the ISP address:port to be
                     used for the data transfer.
    spare2         - Spare.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[16];
} CsrFtpCtrlFileOpenCfm;

/* The following macros take FTP_CTRL_FILE_OPEN_CFM *ftp_ctrl_file_open_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_OPEN_CFM_RESULT_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_OPEN_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 2))
#define FTP_CTRL_FILE_OPEN_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define FTP_CTRL_FILE_OPEN_CFM_HANDLE_BYTE_OFFSET (4)
#define FTP_CTRL_FILE_OPEN_CFM_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_OPEN_CFM_HANDLE_SET(addr, handle) do { \
        *((addr) + 4) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_OPEN_CFM_SIZE_BYTE_OFFSET (8)
#define FTP_CTRL_FILE_OPEN_CFM_SIZE_GET(addr)  \
    (((CsrUint32)(*((addr) + 8)) | \
      ((CsrUint32)(*((addr) + 8 + 1)) << 8) | \
      ((CsrUint32)(*((addr) + 8 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 8 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_OPEN_CFM_SIZE_SET(addr, size) do { \
        *((addr) + 8) = (CsrUint8)((size) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)(((size) >> 8) & 0xff); \
        *((addr) + 8 + 2) = (CsrUint8)(((size) >> (2 * 8)) & 0xff); \
        *((addr) + 8 + 3) = (CsrUint8)(((size) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_OPEN_CFM_MTU_BYTE_OFFSET (12)
#define FTP_CTRL_FILE_OPEN_CFM_MTU_GET(addr)  \
    (((CsrUint16)(*((addr) + 12)) | \
      ((CsrUint16)(*((addr) + 13)) << 8)))
#define FTP_CTRL_FILE_OPEN_CFM_MTU_SET(addr, mtu) do { \
        *((addr) + 12) = (CsrUint8)((mtu) & 0xff); \
        *((addr) + 13) = (CsrUint8)((mtu) >> 8); } while (0)
#define FTP_CTRL_FILE_OPEN_CFM_SERVER_PORT_BYTE_OFFSET (14)
#define FTP_CTRL_FILE_OPEN_CFM_SERVER_PORT_GET(addr) ((IspPortMappingEnum)((*((addr) + 14) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_CFM_SERVER_PORT_SET(addr, server_port) (*((addr) + 14) =  \
                                                                       (CsrUint8)((*((addr) + 14) & ~0x1f) | (((server_port)) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_CFM_SERVER_ADDRESS_BYTE_OFFSET (15)
#define FTP_CTRL_FILE_OPEN_CFM_SERVER_ADDRESS_GET(addr) ((IspAddr)((*((addr) + 15) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_CFM_SERVER_ADDRESS_SET(addr, server_address) (*((addr) + 15) =  \
                                                                             (CsrUint8)((*((addr) + 15) & ~0x1f) | (((server_address)) & 0x1f)))
#define FTP_CTRL_FILE_OPEN_CFM_BYTE_SIZE (16)
#define FTP_CTRL_FILE_OPEN_CFM_PACK(addr, result, handle, size, mtu, server_port, server_address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((size) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((size) >> 8) & 0xff); \
        *((addr) + 8 + 2) = (CsrUint8)(((size) >> (2 * 8)) & 0xff); \
        *((addr) + 8 + 3) = (CsrUint8)((((size) >> (3 * 8)) & 0xff)); \
        *((addr) + 12) = (CsrUint8)((CsrUint8)((mtu) & 0xff)); \
        *((addr) + 13) = (CsrUint8)(((mtu) >> 8)); \
        *((addr) + 14) = (CsrUint8)((CsrUint8)(((server_port)) & 0x1f)); \
        *((addr) + 15) = (CsrUint8)((CsrUint8)(((server_address)) & 0x1f)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_READ_REQ

  DESCRIPTION
    Prior to reading a file, a file must have been opened for reading. This
    will generate a file handle which can be used in the file read procedure.
    The file read is requested using the FTP_CTRL_FILE_READ_REQ primitive

  MEMBERS
    handle        - The file handle to perform the operation on (as returned by
                    the file open operation).
    bytes_to_read - The number of bytes to read out of file. Note that
                    bytes_to_read shall not exceed the MTU returned from the
                    file open operation.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpCtrlFileReadReq;

/* The following macros take FTP_CTRL_FILE_READ_REQ *ftp_ctrl_file_read_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_READ_REQ_HANDLE_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_READ_REQ_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_READ_REQ_HANDLE_SET(addr, handle) do { \
        *((addr) + 2) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_READ_REQ_BYTES_TO_READ_BYTE_OFFSET (6)
#define FTP_CTRL_FILE_READ_REQ_BYTES_TO_READ_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define FTP_CTRL_FILE_READ_REQ_BYTES_TO_READ_SET(addr, bytes_to_read) do { \
        *((addr) + 6) = (CsrUint8)((bytes_to_read) & 0xff); \
        *((addr) + 7) = (CsrUint8)((bytes_to_read) >> 8); } while (0)
#define FTP_CTRL_FILE_READ_REQ_BYTE_SIZE (8)
#define FTP_CTRL_FILE_READ_REQ_PACK(addr, handle, bytes_to_read) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((bytes_to_read) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((bytes_to_read) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_READ_CFM

  DESCRIPTION
    The fileserver will send the file data in an FTP_DATA message. The data
    will get written directly into the buffer associated with the submsg link
    to the subsystem. The server will then send an FTP_CTRL_FILE_READ_CFM
    primitive. The client may repeat FILE_READ_REQ/CFM if necessary to read
    the required number of octets.

  MEMBERS
    result   - The outcome of the read operation. This can be
               CSR_FTP_RESULT_SUCCESS or CSR_FTP_FILE_OP_*
    spare    - Spare.
    handle   - The handle is the same as passed in the FTP_CTRL_FILE_READ_REQ
               primitive.
    data_len - The number of octets read from the file.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrFtpCtrlFileReadCfm;

/* The following macros take FTP_CTRL_FILE_READ_CFM *ftp_ctrl_file_read_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_READ_CFM_RESULT_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_READ_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 2))
#define FTP_CTRL_FILE_READ_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define FTP_CTRL_FILE_READ_CFM_HANDLE_BYTE_OFFSET (4)
#define FTP_CTRL_FILE_READ_CFM_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_READ_CFM_HANDLE_SET(addr, handle) do { \
        *((addr) + 4) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_READ_CFM_DATA_LEN_BYTE_OFFSET (8)
#define FTP_CTRL_FILE_READ_CFM_DATA_LEN_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define FTP_CTRL_FILE_READ_CFM_DATA_LEN_SET(addr, data_len) do { \
        *((addr) + 8) = (CsrUint8)((data_len) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((data_len) >> 8); } while (0)
#define FTP_CTRL_FILE_READ_CFM_BYTE_SIZE (10)
#define FTP_CTRL_FILE_READ_CFM_PACK(addr, result, handle, data_len) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((data_len) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((data_len) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_WRITE_REQ

  DESCRIPTION
    Prior to writing a file, a file must have been opened for writing. This
    will generate a file handle which can be used in the file write
    procedure. The file write is requested using the FTP_CTRL_FILE_WRITE_REQ
    primitive

  MEMBERS
    handle   - The file handle to perform the operation on (as returned by the
               file open operation).
    data_len - The number of bytes to write to the file. Note that dataLen shall
               not exceed the MTU returned from the file open operation.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpCtrlFileWriteReq;

/* The following macros take FTP_CTRL_FILE_WRITE_REQ *ftp_ctrl_file_write_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_WRITE_REQ_HANDLE_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_WRITE_REQ_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_WRITE_REQ_HANDLE_SET(addr, handle) do { \
        *((addr) + 2) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_WRITE_REQ_DATA_LEN_BYTE_OFFSET (6)
#define FTP_CTRL_FILE_WRITE_REQ_DATA_LEN_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define FTP_CTRL_FILE_WRITE_REQ_DATA_LEN_SET(addr, data_len) do { \
        *((addr) + 6) = (CsrUint8)((data_len) & 0xff); \
        *((addr) + 7) = (CsrUint8)((data_len) >> 8); } while (0)
#define FTP_CTRL_FILE_WRITE_REQ_BYTE_SIZE (8)
#define FTP_CTRL_FILE_WRITE_REQ_PACK(addr, handle, data_len) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((data_len) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((data_len) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_WRITE_CFM

  DESCRIPTION
    The client will send dataLen octets of the file data in an FTP_DATA
    message. The data will get read directly from the buffer associated with
    the submsg link from the subsystem. The source ISP address:port in the
    FTP_DATA shall be the same as in the FTP_CTRL_FILE_OPEN_REQ, allowing the
    server to handle interleaved writes from different clients.
    Alternatively, the server could allocate different destination ports for
    concurrent writes to segregate them. After the data has been transferred,
    the server will send an FTP_CTRL_FILE_WRITE_CFM primitive. The client may
    repeat FILE_WRITE_REQ/CFM if necessary to write the required number of
    octets.

  MEMBERS
    result        - The outcome of the write operation. This can be
                    CSR_FTP_RESULT_SUCCESS or CSR_FTP_FILE_OP_*
    spare         - Spare.
    handle        - The handle is the same as passed in the
                    FTP_CTRL_FILE_WRITE_REQ primitive.
    bytes_written - The number of octets written to the file.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrFtpCtrlFileWriteCfm;

/* The following macros take FTP_CTRL_FILE_WRITE_CFM *ftp_ctrl_file_write_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_WRITE_CFM_RESULT_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_WRITE_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 2))
#define FTP_CTRL_FILE_WRITE_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define FTP_CTRL_FILE_WRITE_CFM_HANDLE_BYTE_OFFSET (4)
#define FTP_CTRL_FILE_WRITE_CFM_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_WRITE_CFM_HANDLE_SET(addr, handle) do { \
        *((addr) + 4) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_WRITE_CFM_BYTES_WRITTEN_BYTE_OFFSET (8)
#define FTP_CTRL_FILE_WRITE_CFM_BYTES_WRITTEN_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define FTP_CTRL_FILE_WRITE_CFM_BYTES_WRITTEN_SET(addr, bytes_written) do { \
        *((addr) + 8) = (CsrUint8)((bytes_written) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((bytes_written) >> 8); } while (0)
#define FTP_CTRL_FILE_WRITE_CFM_BYTE_SIZE (10)
#define FTP_CTRL_FILE_WRITE_CFM_PACK(addr, result, handle, bytes_written) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((bytes_written) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((bytes_written) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_SEEK_REQ

  DESCRIPTION
    Prior to performing a seek operation on a file the file must have been
    opened. This will generate a file handle which can be used in the file
    seek procedure. The file seek is requested using the
    FTP_CTRL_FILE_SEEK_REQ primitive

  MEMBERS
    handle - The file handle to perform the operation on (as returned by the
             file open operation).
    origin - The origin from where the seek operation should be performed.
    spare  - Spare.
    offset - The offset relative to the origin in octets.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrFtpCtrlFileSeekReq;

/* The following macros take FTP_CTRL_FILE_SEEK_REQ *ftp_ctrl_file_seek_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_SEEK_REQ_HANDLE_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_SEEK_REQ_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_SEEK_REQ_HANDLE_SET(addr, handle) do { \
        *((addr) + 2) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_SEEK_REQ_ORIGIN_BYTE_OFFSET (6)
#define FTP_CTRL_FILE_SEEK_REQ_ORIGIN_GET(addr) ((CsrFtpFileSeekOrigin) * ((addr) + 6))
#define FTP_CTRL_FILE_SEEK_REQ_ORIGIN_SET(addr, origin) (*((addr) + 6) = (CsrUint8)(origin))
#define FTP_CTRL_FILE_SEEK_REQ_OFFSET_BYTE_OFFSET (8)
#define FTP_CTRL_FILE_SEEK_REQ_OFFSET_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define FTP_CTRL_FILE_SEEK_REQ_OFFSET_SET(addr, offset) do { \
        *((addr) + 8) = (CsrUint8)((offset) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((offset) >> 8); } while (0)
#define FTP_CTRL_FILE_SEEK_REQ_BYTE_SIZE (10)
#define FTP_CTRL_FILE_SEEK_REQ_PACK(addr, handle, origin, offset) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(origin)); \
        *((addr) + 7) = (CsrUint8)(0); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((offset) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((offset) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_SEEK_CFM

  DESCRIPTION
    The server will confirm a seek opertation with an FTP_CTRL_FILE_SEEK_CFM
    primitive.

  MEMBERS
    result - The outcome of the seek operation. This can be
             CSR_FTP_RESULT_SUCCESS or CSR_FTP_FILE_OP_*
    spare  - Spare.
    handle - The handle is the same as passed in the FTP_CTRL_FILE_SEEK_REQ
             primitive.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpCtrlFileSeekCfm;

/* The following macros take FTP_CTRL_FILE_SEEK_CFM *ftp_ctrl_file_seek_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_SEEK_CFM_RESULT_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_SEEK_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 2))
#define FTP_CTRL_FILE_SEEK_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define FTP_CTRL_FILE_SEEK_CFM_HANDLE_BYTE_OFFSET (4)
#define FTP_CTRL_FILE_SEEK_CFM_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_SEEK_CFM_HANDLE_SET(addr, handle) do { \
        *((addr) + 4) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_SEEK_CFM_BYTE_SIZE (8)
#define FTP_CTRL_FILE_SEEK_CFM_PACK(addr, result, handle) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_CLOSE_REQ

  DESCRIPTION
    A file should be closed when all read/write operations have been
    completed. The file handle from the file open is required to close the
    file. The file close is requested using the FTP_CTRL_FILE_CLOSE_REQ
    primitive

  MEMBERS
    handle - The file handle to perform the operation on (as returned by the
             file open operation).

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrFtpCtrlFileCloseReq;

/* The following macros take FTP_CTRL_FILE_CLOSE_REQ *ftp_ctrl_file_close_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_CLOSE_REQ_HANDLE_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_CLOSE_REQ_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_CLOSE_REQ_HANDLE_SET(addr, handle) do { \
        *((addr) + 2) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_CLOSE_REQ_BYTE_SIZE (6)
#define FTP_CTRL_FILE_CLOSE_REQ_PACK(addr, handle) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_CLOSE_CFM

  DESCRIPTION
    The file close is acknowledged with the FTP_CTRL_FILE_CLOSE_CFM
    primitive.

  MEMBERS
    result - The outcome of the close operation. If successful this will be set
             to CSR_FTP_RESULT_SUCCESS. All other values indicate errors (but
             are currently not used).
    spare  - Spare.
    handle - The handle is the same as passed in the FTP_CTRL_FILE_CLOSE_REQ
             primitive.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpCtrlFileCloseCfm;

/* The following macros take FTP_CTRL_FILE_CLOSE_CFM *ftp_ctrl_file_close_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_CLOSE_CFM_RESULT_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_CLOSE_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 2))
#define FTP_CTRL_FILE_CLOSE_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define FTP_CTRL_FILE_CLOSE_CFM_HANDLE_BYTE_OFFSET (4)
#define FTP_CTRL_FILE_CLOSE_CFM_HANDLE_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_CLOSE_CFM_HANDLE_SET(addr, handle) do { \
        *((addr) + 4) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((handle) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_CLOSE_CFM_BYTE_SIZE (8)
#define FTP_CTRL_FILE_CLOSE_CFM_PACK(addr, result, handle) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((handle) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((handle) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((handle) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_DELETE_REQ

  DESCRIPTION
    Prior to deleting a file, a session must have been created. This will
    generate a session ID which can be used in the file delete procedure. An
    exception to this is for the RAM file system in the curator, which can be
    selected by specifying a session ID of 0. The file delete is requested
    using the FTP_CTRL_FILE_DELETE_REQ primitive

  MEMBERS
    session_id - The value returned by the session create operation.
    filespec   - The filespec of the file to delete.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrFtpCtrlFileDeleteReq;

/* The following macros take FTP_CTRL_FILE_DELETE_REQ *ftp_ctrl_file_delete_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_DELETE_REQ_SESSION_ID_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_DELETE_REQ_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_DELETE_REQ_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 2) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_DELETE_REQ_FILESPEC_BYTE_OFFSET (6)
#define FTP_CTRL_FILE_DELETE_REQ_BYTE_SIZE (14)
#define FTP_CTRL_FILE_DELETE_REQ_PACK(addr, session_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_FILE_DELETE_CFM

  DESCRIPTION
    The file delete is confirmed using the FTP_CTRL_FILE_DELETE_CFM primitive

  MEMBERS
    result     - The outcome of the operation. This can be
                 CSR_FTP_RESULT_SUCCESS or CSR_FTP_DELETE_*
    spare      - Spare.
    session_id - The same as passed in the FTP_CTRL_FILE_DELETE_REQ primitive

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpCtrlFileDeleteCfm;

/* The following macros take FTP_CTRL_FILE_DELETE_CFM *ftp_ctrl_file_delete_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_FILE_DELETE_CFM_RESULT_BYTE_OFFSET (2)
#define FTP_CTRL_FILE_DELETE_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 2))
#define FTP_CTRL_FILE_DELETE_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define FTP_CTRL_FILE_DELETE_CFM_SESSION_ID_BYTE_OFFSET (4)
#define FTP_CTRL_FILE_DELETE_CFM_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define FTP_CTRL_FILE_DELETE_CFM_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 4) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_FILE_DELETE_CFM_BYTE_SIZE (8)
#define FTP_CTRL_FILE_DELETE_CFM_PACK(addr, result, session_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_DIR_LIST_REQ

  DESCRIPTION
    Prior to listing a directory, a session must have been created. This will
    generate a session ID which can be used in the list directory procedure.
    An exception to this is for the RAM file system in the curator, which can
    be selected by specifying a session ID of 0. The list directory is
    requested using the FTP_CTRL_DIR_LIST_REQ primitive

  MEMBERS
    session_id     - The value returned by the session create operation.
    wildcard_param - The wildcardParam parameter is used in conjunction with the
                     filespec parameter to define a search pattern for the
                     directory list operation as follows: ((nth bit of
                     wildcardParam) == 1) => nth parameter of filespec is
                     wildcard.
    next           - Used to request the next FTP_CTRL_DIR_LIST_CFM primitive.
                     This should be set to 0 for the first request and 1 for
                     subsequent requests.
    filespec       - The filespec of the files to list (in conjunction with the
                     wildcard_param bitmap).

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[16];
} CsrFtpCtrlDirListReq;

/* The following macros take FTP_CTRL_DIR_LIST_REQ *ftp_ctrl_dir_list_req_ptr or CsrUint8 *addr */
#define FTP_CTRL_DIR_LIST_REQ_SESSION_ID_BYTE_OFFSET (2)
#define FTP_CTRL_DIR_LIST_REQ_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_DIR_LIST_REQ_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 2) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_DIR_LIST_REQ_WILDCARD_PARAM_BYTE_OFFSET (6)
#define FTP_CTRL_DIR_LIST_REQ_WILDCARD_PARAM_GET(addr) (*((addr) + 6))
#define FTP_CTRL_DIR_LIST_REQ_WILDCARD_PARAM_SET(addr, wildcard_param) (*((addr) + 6) = (CsrUint8)(wildcard_param))
#define FTP_CTRL_DIR_LIST_REQ_NEXT_BYTE_OFFSET (7)
#define FTP_CTRL_DIR_LIST_REQ_NEXT_GET(addr) (*((addr) + 7))
#define FTP_CTRL_DIR_LIST_REQ_NEXT_SET(addr, next) (*((addr) + 7) = (CsrUint8)(next))
#define FTP_CTRL_DIR_LIST_REQ_FILESPEC_BYTE_OFFSET (8)
#define FTP_CTRL_DIR_LIST_REQ_BYTE_SIZE (16)
#define FTP_CTRL_DIR_LIST_REQ_PACK(addr, session_id, wildcard_param, next) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(wildcard_param)); \
        *((addr) + 7) = (CsrUint8)((CsrUint8)(next)); \
    } while (0)


/*******************************************************************************

  NAME
    FTP_CTRL_DIR_LIST_CFM

  DESCRIPTION
    The results of the list directory are returned using the
    FTP_CTRL_DIR_LIST_CFM primitive

  MEMBERS
    session_id - The same as passed in the FTP_CTRL_DIR_LIST_REQ primitive.
    result     - The outcome of the operation. This can be
                 CSR_FTP_RESULT_SUCCESS or CSR_FTP_DIR_OP_FAILURE.
    num_files  - The number of files meeting the filespec. The bottom 7 bits
                 give the number of file parameters in this primitive (limited
                 to a maximum PDU size of 64 words), and bit 7 is set if there
                 are more files matching, which can be fetched by sending
                 another FTP_CTRL_ DIR_LIST_REQ with next set to 1.
    params     - params[] is an array of the wildcard parameter part of each
                 filename meeting the filespec. If there are multiple wildcard
                 parameters these are concatenated into a single value. The
                 elements of the params array are sized to be sufficiently large
                 to hold the number of wildcard bits, but are always multiples
                 of 8 bits. The definition here is an array of uint16, but
                 should be interpreted as an array of uint8, uint16, uint24 etc.
                 based on the number of wildcard bits.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrFtpCtrlDirListCfm;

/* The following macros take FTP_CTRL_DIR_LIST_CFM *ftp_ctrl_dir_list_cfm_ptr or CsrUint8 *addr */
#define FTP_CTRL_DIR_LIST_CFM_SESSION_ID_BYTE_OFFSET (2)
#define FTP_CTRL_DIR_LIST_CFM_SESSION_ID_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define FTP_CTRL_DIR_LIST_CFM_SESSION_ID_SET(addr, session_id) do { \
        *((addr) + 2) = (CsrUint8)((session_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((session_id) >> (3 * 8)) & 0xff); } while (0)
#define FTP_CTRL_DIR_LIST_CFM_RESULT_BYTE_OFFSET (6)
#define FTP_CTRL_DIR_LIST_CFM_RESULT_GET(addr) ((CsrFtpResult) * ((addr) + 6))
#define FTP_CTRL_DIR_LIST_CFM_RESULT_SET(addr, result) (*((addr) + 6) = (CsrUint8)(result))
#define FTP_CTRL_DIR_LIST_CFM_NUM_FILES_BYTE_OFFSET (7)
#define FTP_CTRL_DIR_LIST_CFM_NUM_FILES_GET(addr) (*((addr) + 7))
#define FTP_CTRL_DIR_LIST_CFM_NUM_FILES_SET(addr, num_files) (*((addr) + 7) = (CsrUint8)(num_files))
#define FTP_CTRL_DIR_LIST_CFM_PARAMS_BYTE_OFFSET (8)
#define FTP_CTRL_DIR_LIST_CFM_BYTE_SIZE (8)
#define FTP_CTRL_DIR_LIST_CFM_PACK(addr, session_id, result, num_files) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((session_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((session_id) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((session_id) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((session_id) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 7) = (CsrUint8)((CsrUint8)(num_files)); \
    } while (0)


#ifdef __cplusplus
}
#endif

#endif /* FTP_PRIM_H__ */
