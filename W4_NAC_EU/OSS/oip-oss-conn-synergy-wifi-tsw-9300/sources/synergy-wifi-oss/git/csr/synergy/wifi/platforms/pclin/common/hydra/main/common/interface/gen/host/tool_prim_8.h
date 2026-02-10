/*
 *
 * Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
 *
 
 * 
 *
 */
#ifndef TOOL_PRIM_H__
#define TOOL_PRIM_H__

#include <csr_types.h>


#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************

  NAME
    TOOL_RESULT

  DESCRIPTION

 VALUES
    CSR_TOOL_RESULT_SUCCESS          -
    CSR_TOOL_MEM_WRITE_FAILURE       -
    CSR_TOOL_MEM_READ_FAILURE        -
    CSR_TOOL_MEM_SUBSYS_POWERED_OFF  -
    CSR_TOOL_MEM_SUBSYS_NON_EXISTANT -
    CSR_TOOL_RESULT_FAILURE          -

*******************************************************************************/
typedef CsrUint8 CsrToolResult;
#define CSR_TOOL_RESULT_SUCCESS ((CsrToolResult) 0)
#define CSR_TOOL_MEM_WRITE_FAILURE ((CsrToolResult) 1)
#define CSR_TOOL_MEM_READ_FAILURE ((CsrToolResult) 2)
#define CSR_TOOL_MEM_SUBSYS_POWERED_OFF ((CsrToolResult) 3)
#define CSR_TOOL_MEM_SUBSYS_NON_EXISTANT ((CsrToolResult) 4)
#define CSR_TOOL_RESULT_FAILURE ((CsrToolResult) 5)

/*******************************************************************************

  NAME
    Tool_Signal_Id

  DESCRIPTION
    NOT YET SPECIFIED Reserved for CUR-2886 <value
    name="siflash_sector_crc_req"                     value="32"/> <value
    name="siflash_sector_crc_rsp"                     value="33"/> <value
    name="siflash_chip_crc_req"                       value="34"/> <value
    name="siflash_chip_crc_rsp"                       value="35"/> <value
    name="siflash_read_req"                           value="36"/> <value
    name="siflash_read_rsp"                           value="37"/>

 VALUES
    mem_write_win_req        -
    mem_write_win_cfm        -
    eeprom_init_req          -
    eeprom_init_rsp          -
    eeprom_get_size_req      -
    eeprom_get_size_rsp      -
    eeprom_read_req          -
    eeprom_read_rsp          -
    eeprom_write_req         -
    eeprom_write_rsp         -
    unsupported_command_rsp  -
    janitor_write_win_req    -
    mem_read_win_req         -
    janitor_write_win_cfm    -
    janitor_read_win_req     -
    janitor_read_win_rsp     -
    file_mount_req           -
    file_mount_rsp           -
    file_unmount_req         -
    file_check_mounted_req   -
    file_check_mounted_rsp   -
    mem_debug_read_reg_req   -
    mem_debug_read_reg_rsp   -
    mem_read_win_rsp         -
    siflash_identify_req     -
    siflash_identify_rsp     -
    siflash_write_req        -
    siflash_write_rsp        -
    mem_write_reg_req        -
    siflash_sector_erase_req -
    siflash_sector_erase_rsp -
    siflash_chip_erase_req   -
    siflash_chip_erase_rsp   -
    mem_write_reg_cfm        -
    mem_read_reg_req         -
    mem_read_reg_rsp         -
    halt_subsys_req          -
    halt_subsys_rsp          -

*******************************************************************************/
typedef CsrUint16 CsrToolSignalId;
#define CSR_TOOL_SIGNAL_ID_MEM_WRITE_WIN_REQ ((CsrToolSignalId) 0)
#define CSR_TOOL_SIGNAL_ID_MEM_WRITE_WIN_CFM ((CsrToolSignalId) 1)
#define CSR_TOOL_SIGNAL_ID_MEM_READ_WIN_REQ ((CsrToolSignalId) 2)
#define CSR_TOOL_SIGNAL_ID_MEM_READ_WIN_RSP ((CsrToolSignalId) 3)
#define CSR_TOOL_SIGNAL_ID_MEM_WRITE_REG_REQ ((CsrToolSignalId) 4)
#define CSR_TOOL_SIGNAL_ID_MEM_WRITE_REG_CFM ((CsrToolSignalId) 5)
#define CSR_TOOL_SIGNAL_ID_MEM_READ_REG_REQ ((CsrToolSignalId) 6)
#define CSR_TOOL_SIGNAL_ID_MEM_READ_REG_RSP ((CsrToolSignalId) 7)
#define CSR_TOOL_SIGNAL_ID_HALT_SUBSYS_REQ ((CsrToolSignalId) 8)
#define CSR_TOOL_SIGNAL_ID_HALT_SUBSYS_RSP ((CsrToolSignalId) 9)
#define CSR_TOOL_SIGNAL_ID_EEPROM_INIT_REQ ((CsrToolSignalId) 10)
#define CSR_TOOL_SIGNAL_ID_EEPROM_INIT_RSP ((CsrToolSignalId) 11)
#define CSR_TOOL_SIGNAL_ID_EEPROM_GET_SIZE_REQ ((CsrToolSignalId) 12)
#define CSR_TOOL_SIGNAL_ID_EEPROM_GET_SIZE_RSP ((CsrToolSignalId) 13)
#define CSR_TOOL_SIGNAL_ID_EEPROM_READ_REQ ((CsrToolSignalId) 14)
#define CSR_TOOL_SIGNAL_ID_EEPROM_READ_RSP ((CsrToolSignalId) 15)
#define CSR_TOOL_SIGNAL_ID_EEPROM_WRITE_REQ ((CsrToolSignalId) 16)
#define CSR_TOOL_SIGNAL_ID_EEPROM_WRITE_RSP ((CsrToolSignalId) 17)
#define CSR_TOOL_SIGNAL_ID_UNSUPPORTED_COMMAND_RSP ((CsrToolSignalId) 18)
#define CSR_TOOL_SIGNAL_ID_JANITOR_WRITE_WIN_REQ ((CsrToolSignalId) 19)
#define CSR_TOOL_SIGNAL_ID_JANITOR_WRITE_WIN_CFM ((CsrToolSignalId) 20)
#define CSR_TOOL_SIGNAL_ID_JANITOR_READ_WIN_REQ ((CsrToolSignalId) 21)
#define CSR_TOOL_SIGNAL_ID_JANITOR_READ_WIN_RSP ((CsrToolSignalId) 22)
#define CSR_TOOL_SIGNAL_ID_FILE_MOUNT_REQ ((CsrToolSignalId) 23)
#define CSR_TOOL_SIGNAL_ID_FILE_MOUNT_RSP ((CsrToolSignalId) 24)
#define CSR_TOOL_SIGNAL_ID_FILE_UNMOUNT_REQ ((CsrToolSignalId) 25)
#define CSR_TOOL_SIGNAL_ID_FILE_CHECK_MOUNTED_REQ ((CsrToolSignalId) 26)
#define CSR_TOOL_SIGNAL_ID_FILE_CHECK_MOUNTED_RSP ((CsrToolSignalId) 27)
#define CSR_TOOL_SIGNAL_ID_MEM_DEBUG_READ_REG_REQ ((CsrToolSignalId) 28)
#define CSR_TOOL_SIGNAL_ID_MEM_DEBUG_READ_REG_RSP ((CsrToolSignalId) 29)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_IDENTIFY_REQ ((CsrToolSignalId) 30)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_IDENTIFY_RSP ((CsrToolSignalId) 31)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_WRITE_REQ ((CsrToolSignalId) 38)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_WRITE_RSP ((CsrToolSignalId) 39)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_SECTOR_ERASE_REQ ((CsrToolSignalId) 40)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_SECTOR_ERASE_RSP ((CsrToolSignalId) 41)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_CHIP_ERASE_REQ ((CsrToolSignalId) 42)
#define CSR_TOOL_SIGNAL_ID_SIFLASH_CHIP_ERASE_RSP ((CsrToolSignalId) 43)


#define TOOL_PRIM_8_ANY_SIZE 1

/*******************************************************************************

  NAME
    Tool_Header

  DESCRIPTION

  MEMBERS
    Signal_Id -

*******************************************************************************/
typedef struct
{
    CsrToolSignalId Signal_Id;
} CsrToolHeader;

/* The following macros take TOOL_HEADER *tool_header_ptr or CsrUint8 *addr */
#define TOOL_HEADER_SIGNAL_ID_BYTE_OFFSET (0)
#define TOOL_HEADER_SIGNAL_ID_GET(addr)  \
    ((CsrToolSignalId)((CsrUint16)(*(((const CsrUint8 *)(addr)))) | \
                       ((CsrUint16)(*(((const CsrUint8 *)(addr)) + 1)) << 8)))
#define TOOL_HEADER_SIGNAL_ID_SET(addr, signal_id) do { \
        *(((CsrUint8 *)(addr))) = (CsrUint8)((signal_id) & 0xff); \
        *(((CsrUint8 *)(addr)) + 1) = (CsrUint8)((signal_id) >> 8); } while (0)
#define TOOL_HEADER_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define TOOL_HEADER_CREATE(Signal_Id) \
    (CsrUint8)((Signal_Id) & 0xff), \
    (CsrUint8)((Signal_Id) >> 8)
#define TOOL_HEADER_PACK(addr, Signal_Id) \
    do { \
        *(((CsrUint8 *)(addr))) = (CsrUint8)((CsrUint8)((Signal_Id) & 0xff)); \
        *(((CsrUint8 *)(addr)) + 1) = (CsrUint8)(((Signal_Id) >> 8)); \
    } while (0)

#define TOOL_HEADER_MARSHALL(addr, tool_header_ptr) \
    do { \
        *((addr)) = (CsrUint8)(((tool_header_ptr)->Signal_Id) & 0xff); \
        *((addr) + 1) = (CsrUint8)(((tool_header_ptr)->Signal_Id) >> 8); \
    } while (0)

#define TOOL_HEADER_UNMARSHALL(addr, tool_header_ptr) \
    do { \
        (tool_header_ptr)->Signal_Id = TOOL_HEADER_SIGNAL_ID_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_WRITE_WIN_REQ

  DESCRIPTION
    A memory write operation to any subsystem can be requested by sending the
    TOOL_MEM_WRITE_WIN_REQ primitive to the ToolCmd port of the curator.  The
    curator will use a 16-bit generic window to access the remote subsystem,
    so this PDU should only be used for 16-bit accessible data (e.g. XAP).

  MEMBERS
    address    - The address is the physical address of the memory to be
                 written.
    subsys     - The subsys field specifies the subsystem ID.
    spare      - spare
    data_array - The data field is an array of 16-bit words to be written. The
                 length of the array can be determined from the length of the
                 PDU, which should not exceed 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint32     address;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint16     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolMemWriteWinReq;

/* The following macros take TOOL_MEM_WRITE_WIN_REQ *tool_mem_write_win_req_ptr or CsrUint8 *addr */
#define TOOL_MEM_WRITE_WIN_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_MEM_WRITE_WIN_REQ_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define TOOL_MEM_WRITE_WIN_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_MEM_WRITE_WIN_REQ_SUBSYS_BYTE_OFFSET (6)
#define TOOL_MEM_WRITE_WIN_REQ_SUBSYS_GET(addr) (((*((addr) + 6) & 0xf)))
#define TOOL_MEM_WRITE_WIN_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 6) =  \
                                                             (CsrUint8)((*((addr) + 6) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_MEM_WRITE_WIN_REQ_DATA_ARRAY_BYTE_OFFSET (8)
#define TOOL_MEM_WRITE_WIN_REQ_BYTE_SIZE (8)
#define TOOL_MEM_WRITE_WIN_REQ_PACK(addr, address, subsys) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf)); \
        *((addr) + 7) = (0); \
    } while (0)

#define TOOL_MEM_WRITE_WIN_REQ_MARSHALL(addr, tool_mem_write_win_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_write_win_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_mem_write_win_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((((tool_mem_write_win_req_ptr)->address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)((((tool_mem_write_win_req_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((tool_mem_write_win_req_ptr)->address) >> (3 * 8)) & 0xff); \
        *((addr) + 6) = (CsrUint8)((((tool_mem_write_win_req_ptr)->subsys)) & 0xf); \
        *((addr) + 7) = 0; \
    } while (0)

#define TOOL_MEM_WRITE_WIN_REQ_UNMARSHALL(addr, tool_mem_write_win_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_write_win_req_ptr)->header)); \
        (tool_mem_write_win_req_ptr)->address = TOOL_MEM_WRITE_WIN_REQ_ADDRESS_GET(addr); \
        (tool_mem_write_win_req_ptr)->subsys = TOOL_MEM_WRITE_WIN_REQ_SUBSYS_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_WRITE_WIN_CFM

  DESCRIPTION
    Confirmation of a memory write operation.

  MEMBERS
    result - The result parameter gives the outcome of the memory write
             operation
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolMemWriteWinCfm;

/* The following macros take TOOL_MEM_WRITE_WIN_CFM *tool_mem_write_win_cfm_ptr or CsrUint8 *addr */
#define TOOL_MEM_WRITE_WIN_CFM_RESULT_BYTE_OFFSET (2)
#define TOOL_MEM_WRITE_WIN_CFM_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_MEM_WRITE_WIN_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_MEM_WRITE_WIN_CFM_BYTE_SIZE (4)
#define TOOL_MEM_WRITE_WIN_CFM_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_MEM_WRITE_WIN_CFM_MARSHALL(addr, tool_mem_write_win_cfm_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_write_win_cfm_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_mem_write_win_cfm_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_MEM_WRITE_WIN_CFM_UNMARSHALL(addr, tool_mem_write_win_cfm_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_write_win_cfm_ptr)->header)); \
        (tool_mem_write_win_cfm_ptr)->result = TOOL_MEM_WRITE_WIN_CFM_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_READ_WIN_REQ

  DESCRIPTION
    A memory read operation from any subsystem can be requested by sending
    the TOOL_MEM_READ_WIN_REQ primitive to the ToolCmd port of the curator.
    The curator will use a 16-bit generic window to access the remote
    subsystem, so this PDU should only be used for 16-bit accessible data
    (e.g. XAP).

  MEMBERS
    address - The address is the physical address of the memory to be read.
    subsys  - The subsys field specifies the subsystem ID.
    length  - The length is the number of 16-bit words to be read. This should
              be less than or equal to 62 words to keep the PDU size down to 64
              words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint32     address;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint16     length; /* Only 12 bits used */
} CsrToolMemReadWinReq;

/* The following macros take TOOL_MEM_READ_WIN_REQ *tool_mem_read_win_req_ptr or CsrUint8 *addr */
#define TOOL_MEM_READ_WIN_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_MEM_READ_WIN_REQ_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define TOOL_MEM_READ_WIN_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_MEM_READ_WIN_REQ_SUBSYS_BYTE_OFFSET (6)
#define TOOL_MEM_READ_WIN_REQ_SUBSYS_GET(addr) (((*((addr) + 6) & 0xf)))
#define TOOL_MEM_READ_WIN_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 6) =  \
                                                            (CsrUint8)((*((addr) + 6) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_MEM_READ_WIN_REQ_LENGTH_GET(addr) ((((*((addr) + 6) & 0xf0) >> 4) |  \
                                                 ((*((addr) + 7) & 0xff) << (8 - 4))))
#define TOOL_MEM_READ_WIN_REQ_LENGTH_SET(addr, length) do { \
        *((addr) + 6) = (CsrUint8)((*((addr) + 6) & ~0xf0) | (((length) << 4) & 0xf0)); \
        *((addr) + 7) = (CsrUint8)((*((addr) + 7) & ~0xff) | (((length) >> (8 - 4)) & 0xff)); } while (0)
#define TOOL_MEM_READ_WIN_REQ_BYTE_SIZE (8)
#define TOOL_MEM_READ_WIN_REQ_PACK(addr, address, subsys, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((length) << 4) & 0xf0)); \
        *((addr) + 7) = (CsrUint8)((((length) >> (8 - 4)) & 0xff)); \
    } while (0)

#define TOOL_MEM_READ_WIN_REQ_MARSHALL(addr, tool_mem_read_win_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_read_win_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_mem_read_win_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((((tool_mem_read_win_req_ptr)->address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)((((tool_mem_read_win_req_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((tool_mem_read_win_req_ptr)->address) >> (3 * 8)) & 0xff); \
        *((addr) + 6) = (CsrUint8)((((tool_mem_read_win_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_mem_read_win_req_ptr)->length) << 4) & 0xf0); \
        *((addr) + 7) = (CsrUint8)((((tool_mem_read_win_req_ptr)->length) >> (8 - 4)) & 0xff); \
    } while (0)

#define TOOL_MEM_READ_WIN_REQ_UNMARSHALL(addr, tool_mem_read_win_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_read_win_req_ptr)->header)); \
        (tool_mem_read_win_req_ptr)->address = TOOL_MEM_READ_WIN_REQ_ADDRESS_GET(addr); \
        (tool_mem_read_win_req_ptr)->subsys = TOOL_MEM_READ_WIN_REQ_SUBSYS_GET(addr); \
        (tool_mem_read_win_req_ptr)->length = TOOL_MEM_READ_WIN_REQ_LENGTH_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_READ_WIN_RSP

  DESCRIPTION
    Conclusion of a memory read operation.

  MEMBERS
    result     - The result parameter gives the outcome of the memory read
                 operation
    spare      - spare
    data_array - The data field is an array of 16-bit words read from the
                 subsystem. The length of the array can be determined from the
                 length of the PDU, which should not exceed 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint16     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolMemReadWinRsp;

/* The following macros take TOOL_MEM_READ_WIN_RSP *tool_mem_read_win_rsp_ptr or CsrUint8 *addr */
#define TOOL_MEM_READ_WIN_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_MEM_READ_WIN_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_MEM_READ_WIN_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_MEM_READ_WIN_RSP_DATA_ARRAY_BYTE_OFFSET (4)
#define TOOL_MEM_READ_WIN_RSP_BYTE_SIZE (4)
#define TOOL_MEM_READ_WIN_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_MEM_READ_WIN_RSP_MARSHALL(addr, tool_mem_read_win_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_read_win_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_mem_read_win_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_MEM_READ_WIN_RSP_UNMARSHALL(addr, tool_mem_read_win_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_read_win_rsp_ptr)->header)); \
        (tool_mem_read_win_rsp_ptr)->result = TOOL_MEM_READ_WIN_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_WRITE_REG_REQ

  DESCRIPTION
    A memory write operation to any subsystem can be requested by sending the
    TOOL_MEM_WRITE_REG_REQ primitive to the ToolCmd port of the curator.  The
    curator will use the a register based mechanism in the MMU to access the
    remote subsystem, so this PDU can be used for any memory width, but is
    less efficient than the window based method. This method is particularly
    useful for accessing the Kalimba memory (region1 0x80000000 to
    0xffffffff).

  MEMBERS
    address    - The address is the physical address of the memory to be
                 written.
    subsys     - The subsys field specifies the subsystem ID.
    width      - The width field specifies the number of octets to be written in
                 each transaction (1-4 represented as 0-3).
    spare      - spare
    data_array - The data field is an array of 32-bit words to be written, where
                 the number of valid octets in each word is specified by the
                 width parameter.  The remaining octets in each word shall be
                 padded. The length of the array can be determined from the
                 length of the PDU, which should not exceed 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint32     address;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint8      width;  /* Only 2 bits used */
    CsrUint32     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolMemWriteRegReq;

/* The following macros take TOOL_MEM_WRITE_REG_REQ *tool_mem_write_reg_req_ptr or CsrUint8 *addr */
#define TOOL_MEM_WRITE_REG_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_MEM_WRITE_REG_REQ_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define TOOL_MEM_WRITE_REG_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_MEM_WRITE_REG_REQ_SUBSYS_BYTE_OFFSET (6)
#define TOOL_MEM_WRITE_REG_REQ_SUBSYS_GET(addr) (((*((addr) + 6) & 0xf)))
#define TOOL_MEM_WRITE_REG_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 6) =  \
                                                             (CsrUint8)((*((addr) + 6) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_MEM_WRITE_REG_REQ_WIDTH_GET(addr) (((*((addr) + 6) & 0x30) >> 4))
#define TOOL_MEM_WRITE_REG_REQ_WIDTH_SET(addr, width) (*((addr) + 6) =  \
                                                           (CsrUint8)((*((addr) + 6) & ~0x30) | (((width) << 4) & 0x30)))
#define TOOL_MEM_WRITE_REG_REQ_DATA_ARRAY_BYTE_OFFSET (8)
#define TOOL_MEM_WRITE_REG_REQ_BYTE_SIZE (8)
#define TOOL_MEM_WRITE_REG_REQ_PACK(addr, address, subsys, width) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((width) << 4) & 0x30)); \
        *((addr) + 7) = (0); \
    } while (0)

#define TOOL_MEM_WRITE_REG_REQ_MARSHALL(addr, tool_mem_write_reg_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_write_reg_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_mem_write_reg_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((((tool_mem_write_reg_req_ptr)->address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)((((tool_mem_write_reg_req_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((tool_mem_write_reg_req_ptr)->address) >> (3 * 8)) & 0xff); \
        *((addr) + 6) = (CsrUint8)((((tool_mem_write_reg_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_mem_write_reg_req_ptr)->width) << 4) & 0x30); \
        *((addr) + 7) = 0; \
    } while (0)

#define TOOL_MEM_WRITE_REG_REQ_UNMARSHALL(addr, tool_mem_write_reg_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_write_reg_req_ptr)->header)); \
        (tool_mem_write_reg_req_ptr)->address = TOOL_MEM_WRITE_REG_REQ_ADDRESS_GET(addr); \
        (tool_mem_write_reg_req_ptr)->subsys = TOOL_MEM_WRITE_REG_REQ_SUBSYS_GET(addr); \
        (tool_mem_write_reg_req_ptr)->width = TOOL_MEM_WRITE_REG_REQ_WIDTH_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_WRITE_REG_CFM

  DESCRIPTION
    Confirmation of a memory write operation.

  MEMBERS
    result - The result parameter gives the outcome of the memory write
             operation
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolMemWriteRegCfm;

/* The following macros take TOOL_MEM_WRITE_REG_CFM *tool_mem_write_reg_cfm_ptr or CsrUint8 *addr */
#define TOOL_MEM_WRITE_REG_CFM_RESULT_BYTE_OFFSET (2)
#define TOOL_MEM_WRITE_REG_CFM_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_MEM_WRITE_REG_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_MEM_WRITE_REG_CFM_BYTE_SIZE (4)
#define TOOL_MEM_WRITE_REG_CFM_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_MEM_WRITE_REG_CFM_MARSHALL(addr, tool_mem_write_reg_cfm_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_write_reg_cfm_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_mem_write_reg_cfm_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_MEM_WRITE_REG_CFM_UNMARSHALL(addr, tool_mem_write_reg_cfm_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_write_reg_cfm_ptr)->header)); \
        (tool_mem_write_reg_cfm_ptr)->result = TOOL_MEM_WRITE_REG_CFM_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_READ_REG_REQ

  DESCRIPTION
    A memory read operation from any subsystem can be requested by sending
    the TOOL_MEM_READ_REG_REQ primitive to the ToolCmd port of the curator.
    The curator will use the a register based mechanism in the MMU to access
    the remote subsystem, so this PDU can be used for any memory width, but
    is less efficient than the window based method. This method is
    particularly useful for accessing the Kalimba memory (region1 0x80000000
    to 0xffffffff).

  MEMBERS
    address - The address is the physical address of the memory to be read.
    subsys  - The subsys field specifies the subsystem ID.
    width   - The width field specifies the number of octets to be read in each
              transaction (1-4 represented as 0-3).
    length  - The length is the number of read transactions to be performed.
              This should be less than or equal to 31 transactions to keep the
              PDU size down to 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint32     address;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint8      width;  /* Only 2 bits used */
    CsrUint16     length; /* Only 10 bits used */
} CsrToolMemReadRegReq;

/* The following macros take TOOL_MEM_READ_REG_REQ *tool_mem_read_reg_req_ptr or CsrUint8 *addr */
#define TOOL_MEM_READ_REG_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_MEM_READ_REG_REQ_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define TOOL_MEM_READ_REG_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_MEM_READ_REG_REQ_SUBSYS_BYTE_OFFSET (6)
#define TOOL_MEM_READ_REG_REQ_SUBSYS_GET(addr) (((*((addr) + 6) & 0xf)))
#define TOOL_MEM_READ_REG_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 6) =  \
                                                            (CsrUint8)((*((addr) + 6) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_MEM_READ_REG_REQ_WIDTH_GET(addr) (((*((addr) + 6) & 0x30) >> 4))
#define TOOL_MEM_READ_REG_REQ_WIDTH_SET(addr, width) (*((addr) + 6) =  \
                                                          (CsrUint8)((*((addr) + 6) & ~0x30) | (((width) << 4) & 0x30)))
#define TOOL_MEM_READ_REG_REQ_LENGTH_GET(addr) ((((*((addr) + 6) & 0xc0) >> 6) |  \
                                                 ((*((addr) + 7) & 0xff) << (8 - 6))))
#define TOOL_MEM_READ_REG_REQ_LENGTH_SET(addr, length) do { \
        *((addr) + 6) = (CsrUint8)((*((addr) + 6) & ~0xc0) | (((length) << 6) & 0xc0)); \
        *((addr) + 7) = (CsrUint8)((*((addr) + 7) & ~0xff) | (((length) >> (8 - 6)) & 0xff)); } while (0)
#define TOOL_MEM_READ_REG_REQ_BYTE_SIZE (8)
#define TOOL_MEM_READ_REG_REQ_PACK(addr, address, subsys, width, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((width) << 4) & 0x30) | \
                                   (CsrUint8)(((length) << 6) & 0xc0)); \
        *((addr) + 7) = (CsrUint8)((((length) >> (8 - 6)) & 0xff)); \
    } while (0)

#define TOOL_MEM_READ_REG_REQ_MARSHALL(addr, tool_mem_read_reg_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_read_reg_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_mem_read_reg_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((((tool_mem_read_reg_req_ptr)->address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)((((tool_mem_read_reg_req_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((tool_mem_read_reg_req_ptr)->address) >> (3 * 8)) & 0xff); \
        *((addr) + 6) = (CsrUint8)((((tool_mem_read_reg_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_mem_read_reg_req_ptr)->width) << 4) & 0x30) | \
                        (CsrUint8)((((tool_mem_read_reg_req_ptr)->length) << 6) & 0xc0); \
        *((addr) + 7) = (CsrUint8)((((tool_mem_read_reg_req_ptr)->length) >> (8 - 6)) & 0xff); \
    } while (0)

#define TOOL_MEM_READ_REG_REQ_UNMARSHALL(addr, tool_mem_read_reg_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_read_reg_req_ptr)->header)); \
        (tool_mem_read_reg_req_ptr)->address = TOOL_MEM_READ_REG_REQ_ADDRESS_GET(addr); \
        (tool_mem_read_reg_req_ptr)->subsys = TOOL_MEM_READ_REG_REQ_SUBSYS_GET(addr); \
        (tool_mem_read_reg_req_ptr)->width = TOOL_MEM_READ_REG_REQ_WIDTH_GET(addr); \
        (tool_mem_read_reg_req_ptr)->length = TOOL_MEM_READ_REG_REQ_LENGTH_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_READ_REG_RSP

  DESCRIPTION
    Conclusion of a memory read operation.

  MEMBERS
    result     - The result parameter gives the outcome of the memory read
                 operation
    spare      - spare
    data_array - The data field is an array of 32-bit words read from the
                 subsystem, where the number of valid octets in each word is
                 specified by the width parameter.  The remaining octets in each
                 word shall be padded. The length of the array can be determined
                 from the length of the PDU, which should not exceed 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint32     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolMemReadRegRsp;

/* The following macros take TOOL_MEM_READ_REG_RSP *tool_mem_read_reg_rsp_ptr or CsrUint8 *addr */
#define TOOL_MEM_READ_REG_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_MEM_READ_REG_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_MEM_READ_REG_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_MEM_READ_REG_RSP_DATA_ARRAY_BYTE_OFFSET (4)
#define TOOL_MEM_READ_REG_RSP_BYTE_SIZE (4)
#define TOOL_MEM_READ_REG_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_MEM_READ_REG_RSP_MARSHALL(addr, tool_mem_read_reg_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_read_reg_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_mem_read_reg_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_MEM_READ_REG_RSP_UNMARSHALL(addr, tool_mem_read_reg_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_read_reg_rsp_ptr)->header)); \
        (tool_mem_read_reg_rsp_ptr)->result = TOOL_MEM_READ_REG_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_HALT_SUBSYS_REQ

  DESCRIPTION
    Request from host to halt a subsystem so it can be core-dumped

  MEMBERS
    subsys - The subsys field specifies the subsystem ID.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     subsys;
} CsrToolHaltSubsysReq;

/* The following macros take TOOL_HALT_SUBSYS_REQ *tool_halt_subsys_req_ptr or CsrUint8 *addr */
#define TOOL_HALT_SUBSYS_REQ_SUBSYS_BYTE_OFFSET (2)
#define TOOL_HALT_SUBSYS_REQ_SUBSYS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_HALT_SUBSYS_REQ_SUBSYS_SET(addr, subsys) do { \
        *((addr) + 2) = (CsrUint8)((subsys) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsys) >> 8); } while (0)
#define TOOL_HALT_SUBSYS_REQ_BYTE_SIZE (4)
#define TOOL_HALT_SUBSYS_REQ_PACK(addr, subsys) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsys) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsys) >> 8)); \
    } while (0)

#define TOOL_HALT_SUBSYS_REQ_MARSHALL(addr, tool_halt_subsys_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_halt_subsys_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_halt_subsys_req_ptr)->subsys) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_halt_subsys_req_ptr)->subsys) >> 8); \
    } while (0)

#define TOOL_HALT_SUBSYS_REQ_UNMARSHALL(addr, tool_halt_subsys_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_halt_subsys_req_ptr)->header)); \
        (tool_halt_subsys_req_ptr)->subsys = TOOL_HALT_SUBSYS_REQ_SUBSYS_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_HALT_SUBSYS_RSP

  DESCRIPTION
    Response to indicate that subsystem has been halted

  MEMBERS
    result - The result parameter gives the outcome of the halt operation

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolHaltSubsysRsp;

/* The following macros take TOOL_HALT_SUBSYS_RSP *tool_halt_subsys_rsp_ptr or CsrUint8 *addr */
#define TOOL_HALT_SUBSYS_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_HALT_SUBSYS_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_HALT_SUBSYS_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_HALT_SUBSYS_RSP_BYTE_SIZE (3)
#define TOOL_HALT_SUBSYS_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
    } while (0)

#define TOOL_HALT_SUBSYS_RSP_MARSHALL(addr, tool_halt_subsys_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_halt_subsys_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_halt_subsys_rsp_ptr)->result); \
    } while (0)

#define TOOL_HALT_SUBSYS_RSP_UNMARSHALL(addr, tool_halt_subsys_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_halt_subsys_rsp_ptr)->header)); \
        (tool_halt_subsys_rsp_ptr)->result = TOOL_HALT_SUBSYS_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_EEPROM_INIT_REQ

  DESCRIPTION
    Request to initialise a new eeprom device Writes a header to the start of
    the EEPROM giving the size and addressing scheme of the device. The size
    in bytes is given by (2 ^ log2_bytes). Use of the least significant three
    bits of the slave address is indicated by the corresponding bit of
    "address_mask" being set. As an example, the Philips PCF8598C-2 is a
    1kbyte device that uses bits A1 and A0 of the slave address to extend the
    array address byte. This would be specified by "log2_bytes" = 10 and
    "address_mask" = 3.

  MEMBERS
    log2_bytes   -
    address_mask -

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     log2_bytes;
    CsrUint16     address_mask;
} CsrToolEepromInitReq;

/* The following macros take TOOL_EEPROM_INIT_REQ *tool_eeprom_init_req_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_INIT_REQ_LOG2_BYTES_BYTE_OFFSET (2)
#define TOOL_EEPROM_INIT_REQ_LOG2_BYTES_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_EEPROM_INIT_REQ_LOG2_BYTES_SET(addr, log2_bytes) do { \
        *((addr) + 2) = (CsrUint8)((log2_bytes) & 0xff); \
        *((addr) + 3) = (CsrUint8)((log2_bytes) >> 8); } while (0)
#define TOOL_EEPROM_INIT_REQ_ADDRESS_MASK_BYTE_OFFSET (4)
#define TOOL_EEPROM_INIT_REQ_ADDRESS_MASK_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define TOOL_EEPROM_INIT_REQ_ADDRESS_MASK_SET(addr, address_mask) do { \
        *((addr) + 4) = (CsrUint8)((address_mask) & 0xff); \
        *((addr) + 5) = (CsrUint8)((address_mask) >> 8); } while (0)
#define TOOL_EEPROM_INIT_REQ_BYTE_SIZE (6)
#define TOOL_EEPROM_INIT_REQ_PACK(addr, log2_bytes, address_mask) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((log2_bytes) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((log2_bytes) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((address_mask) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((address_mask) >> 8)); \
    } while (0)

#define TOOL_EEPROM_INIT_REQ_MARSHALL(addr, tool_eeprom_init_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_eeprom_init_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_eeprom_init_req_ptr)->log2_bytes) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_eeprom_init_req_ptr)->log2_bytes) >> 8); \
        *((addr) + 4) = (CsrUint8)(((tool_eeprom_init_req_ptr)->address_mask) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((tool_eeprom_init_req_ptr)->address_mask) >> 8); \
    } while (0)

#define TOOL_EEPROM_INIT_REQ_UNMARSHALL(addr, tool_eeprom_init_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_eeprom_init_req_ptr)->header)); \
        (tool_eeprom_init_req_ptr)->log2_bytes = TOOL_EEPROM_INIT_REQ_LOG2_BYTES_GET(addr); \
        (tool_eeprom_init_req_ptr)->address_mask = TOOL_EEPROM_INIT_REQ_ADDRESS_MASK_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_EEPROM_INIT_RSP

  DESCRIPTION
    Response to EEPROM init request

  MEMBERS
    result - The result parameter gives the outcome of the initialise operation
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolEepromInitRsp;

/* The following macros take TOOL_EEPROM_INIT_RSP *tool_eeprom_init_rsp_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_INIT_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_EEPROM_INIT_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_EEPROM_INIT_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_EEPROM_INIT_RSP_BYTE_SIZE (4)
#define TOOL_EEPROM_INIT_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_EEPROM_INIT_RSP_MARSHALL(addr, tool_eeprom_init_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_eeprom_init_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_eeprom_init_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_EEPROM_INIT_RSP_UNMARSHALL(addr, tool_eeprom_init_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_eeprom_init_rsp_ptr)->header)); \
        (tool_eeprom_init_rsp_ptr)->result = TOOL_EEPROM_INIT_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_EEPROM_GET_SIZE_REQ

  DESCRIPTION
    Request for the size of the attached eeprom device

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
} CsrToolEepromGetSizeReq;

/* The following macros take TOOL_EEPROM_GET_SIZE_REQ *tool_eeprom_get_size_req_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_GET_SIZE_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    TOOL_EEPROM_GET_SIZE_RSP

  DESCRIPTION
    Response to EEPROM size request

  MEMBERS
    result - The result parameter gives the outcome of the get size operation.
             If no device has been detected this will return
             CSR_TOOL_MEM_SUBSYS_NON_EXISTANT
    spare  - spare
    size   - The available storage capacity of the EEPROM in words. This will be
             smaller than the memory size of the device due to the space
             occupied by the header. If no EEPROM device characteristics are not
             known, then 0 will be returned.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint16     size;
} CsrToolEepromGetSizeRsp;

/* The following macros take TOOL_EEPROM_GET_SIZE_RSP *tool_eeprom_get_size_rsp_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_GET_SIZE_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_EEPROM_GET_SIZE_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_EEPROM_GET_SIZE_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_EEPROM_GET_SIZE_RSP_SIZE_BYTE_OFFSET (4)
#define TOOL_EEPROM_GET_SIZE_RSP_SIZE_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define TOOL_EEPROM_GET_SIZE_RSP_SIZE_SET(addr, size) do { \
        *((addr) + 4) = (CsrUint8)((size) & 0xff); \
        *((addr) + 5) = (CsrUint8)((size) >> 8); } while (0)
#define TOOL_EEPROM_GET_SIZE_RSP_BYTE_SIZE (6)
#define TOOL_EEPROM_GET_SIZE_RSP_PACK(addr, result, size) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((size) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((size) >> 8)); \
    } while (0)

#define TOOL_EEPROM_GET_SIZE_RSP_MARSHALL(addr, tool_eeprom_get_size_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_eeprom_get_size_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_eeprom_get_size_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
        *((addr) + 4) = (CsrUint8)(((tool_eeprom_get_size_rsp_ptr)->size) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((tool_eeprom_get_size_rsp_ptr)->size) >> 8); \
    } while (0)

#define TOOL_EEPROM_GET_SIZE_RSP_UNMARSHALL(addr, tool_eeprom_get_size_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_eeprom_get_size_rsp_ptr)->header)); \
        (tool_eeprom_get_size_rsp_ptr)->result = TOOL_EEPROM_GET_SIZE_RSP_RESULT_GET(addr); \
        (tool_eeprom_get_size_rsp_ptr)->size = TOOL_EEPROM_GET_SIZE_RSP_SIZE_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_EEPROM_READ_REQ

  DESCRIPTION
    Request to read data from EEPROM

  MEMBERS
    address - Eeprom address to read from
    length  - Number of words to read. This should be a maximum of 64 words (to
              avoid filling the curator event buffer). Requests larger than this
              will be rejected.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     address;
    CsrUint16     length;
} CsrToolEepromReadReq;

/* The following macros take TOOL_EEPROM_READ_REQ *tool_eeprom_read_req_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_READ_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_EEPROM_READ_REQ_ADDRESS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_EEPROM_READ_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((address) >> 8); } while (0)
#define TOOL_EEPROM_READ_REQ_LENGTH_BYTE_OFFSET (4)
#define TOOL_EEPROM_READ_REQ_LENGTH_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define TOOL_EEPROM_READ_REQ_LENGTH_SET(addr, length) do { \
        *((addr) + 4) = (CsrUint8)((length) & 0xff); \
        *((addr) + 5) = (CsrUint8)((length) >> 8); } while (0)
#define TOOL_EEPROM_READ_REQ_BYTE_SIZE (6)
#define TOOL_EEPROM_READ_REQ_PACK(addr, address, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((length) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((length) >> 8)); \
    } while (0)

#define TOOL_EEPROM_READ_REQ_MARSHALL(addr, tool_eeprom_read_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_eeprom_read_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_eeprom_read_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_eeprom_read_req_ptr)->address) >> 8); \
        *((addr) + 4) = (CsrUint8)(((tool_eeprom_read_req_ptr)->length) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((tool_eeprom_read_req_ptr)->length) >> 8); \
    } while (0)

#define TOOL_EEPROM_READ_REQ_UNMARSHALL(addr, tool_eeprom_read_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_eeprom_read_req_ptr)->header)); \
        (tool_eeprom_read_req_ptr)->address = TOOL_EEPROM_READ_REQ_ADDRESS_GET(addr); \
        (tool_eeprom_read_req_ptr)->length = TOOL_EEPROM_READ_REQ_LENGTH_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_EEPROM_READ_RSP

  DESCRIPTION
    Response to EEPROM read request

  MEMBERS
    result     - The result parameter gives the outcome of the read operation
    spare      - spare
    data_array - The data field is an array of words read from the eeprom. The
                 length of the array can be determined from the length of the
                 PDU.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint16     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolEepromReadRsp;

/* The following macros take TOOL_EEPROM_READ_RSP *tool_eeprom_read_rsp_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_READ_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_EEPROM_READ_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_EEPROM_READ_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_EEPROM_READ_RSP_DATA_ARRAY_BYTE_OFFSET (4)
#define TOOL_EEPROM_READ_RSP_BYTE_SIZE (4)
#define TOOL_EEPROM_READ_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_EEPROM_READ_RSP_MARSHALL(addr, tool_eeprom_read_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_eeprom_read_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_eeprom_read_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_EEPROM_READ_RSP_UNMARSHALL(addr, tool_eeprom_read_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_eeprom_read_rsp_ptr)->header)); \
        (tool_eeprom_read_rsp_ptr)->result = TOOL_EEPROM_READ_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_EEPROM_WRITE_REQ

  DESCRIPTION
    Request to write data from EEPROM

  MEMBERS
    address    -
    data_array - The data field is an array of words to write to the eeprom. The
                 length of the array can be determined from the length of the
                 PDU.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     address;
    CsrUint16     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolEepromWriteReq;

/* The following macros take TOOL_EEPROM_WRITE_REQ *tool_eeprom_write_req_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_WRITE_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_EEPROM_WRITE_REQ_ADDRESS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_EEPROM_WRITE_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((address) >> 8); } while (0)
#define TOOL_EEPROM_WRITE_REQ_DATA_ARRAY_BYTE_OFFSET (4)
#define TOOL_EEPROM_WRITE_REQ_BYTE_SIZE (4)
#define TOOL_EEPROM_WRITE_REQ_PACK(addr, address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8)); \
    } while (0)

#define TOOL_EEPROM_WRITE_REQ_MARSHALL(addr, tool_eeprom_write_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_eeprom_write_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_eeprom_write_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_eeprom_write_req_ptr)->address) >> 8); \
    } while (0)

#define TOOL_EEPROM_WRITE_REQ_UNMARSHALL(addr, tool_eeprom_write_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_eeprom_write_req_ptr)->header)); \
        (tool_eeprom_write_req_ptr)->address = TOOL_EEPROM_WRITE_REQ_ADDRESS_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_EEPROM_WRITE_RSP

  DESCRIPTION
    Response to indicate the outcome of the write operation

  MEMBERS
    result - The result parameter gives the outcome of the write operation
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolEepromWriteRsp;

/* The following macros take TOOL_EEPROM_WRITE_RSP *tool_eeprom_write_rsp_ptr or CsrUint8 *addr */
#define TOOL_EEPROM_WRITE_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_EEPROM_WRITE_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_EEPROM_WRITE_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_EEPROM_WRITE_RSP_BYTE_SIZE (4)
#define TOOL_EEPROM_WRITE_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_EEPROM_WRITE_RSP_MARSHALL(addr, tool_eeprom_write_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_eeprom_write_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_eeprom_write_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_EEPROM_WRITE_RSP_UNMARSHALL(addr, tool_eeprom_write_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_eeprom_write_rsp_ptr)->header)); \
        (tool_eeprom_write_rsp_ptr)->result = TOOL_EEPROM_WRITE_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_UNSUPPORTED_RSP

  DESCRIPTION
    Indicates the supplied tool command is not supported by this device

  MEMBERS
    command -

*******************************************************************************/
typedef struct
{
    CsrToolHeader   header;
    CsrToolSignalId command;
} CsrToolUnsupportedRsp;

/* The following macros take TOOL_UNSUPPORTED_RSP *tool_unsupported_rsp_ptr or CsrUint8 *addr */
#define TOOL_UNSUPPORTED_RSP_COMMAND_BYTE_OFFSET (2)
#define TOOL_UNSUPPORTED_RSP_COMMAND_GET(addr)  \
    ((CsrToolSignalId)((CsrUint16)(*((addr) + 2)) | \
                       ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_UNSUPPORTED_RSP_COMMAND_SET(addr, command) do { \
        *((addr) + 2) = (CsrUint8)((command) & 0xff); \
        *((addr) + 3) = (CsrUint8)((command) >> 8); } while (0)
#define TOOL_UNSUPPORTED_RSP_BYTE_SIZE (4)
#define TOOL_UNSUPPORTED_RSP_PACK(addr, command) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((command) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((command) >> 8)); \
    } while (0)

#define TOOL_UNSUPPORTED_RSP_MARSHALL(addr, tool_unsupported_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_unsupported_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_unsupported_rsp_ptr)->command) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_unsupported_rsp_ptr)->command) >> 8); \
    } while (0)

#define TOOL_UNSUPPORTED_RSP_UNMARSHALL(addr, tool_unsupported_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_unsupported_rsp_ptr)->header)); \
        (tool_unsupported_rsp_ptr)->command = TOOL_UNSUPPORTED_RSP_COMMAND_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_JANITOR_WRITE_WIN_REQ

  DESCRIPTION
    A memory write operation to the Janitor can be requested by sending the
    TOOL_JANITOR_WRITE_WIN_REQ primitive to the ToolCmd port of the curator.
    The curator will use a 16-bit generic window to access the remote
    subsystem.

  MEMBERS
    address    - The address is the physical address of the memory to be
                 written.  It refers to the Curator's view of Janitor memory.
                 This is documented in CS-213450-SP.
    data_array - The data field is an array of 16-bit words to be written. The
                 length of the array can be determined from the length of the
                 PDU, which should not exceed 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     address;
    CsrUint16     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolJanitorWriteWinReq;

/* The following macros take TOOL_JANITOR_WRITE_WIN_REQ *tool_janitor_write_win_req_ptr or CsrUint8 *addr */
#define TOOL_JANITOR_WRITE_WIN_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_JANITOR_WRITE_WIN_REQ_ADDRESS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_JANITOR_WRITE_WIN_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((address) >> 8); } while (0)
#define TOOL_JANITOR_WRITE_WIN_REQ_DATA_ARRAY_BYTE_OFFSET (4)
#define TOOL_JANITOR_WRITE_WIN_REQ_BYTE_SIZE (4)
#define TOOL_JANITOR_WRITE_WIN_REQ_PACK(addr, address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8)); \
    } while (0)

#define TOOL_JANITOR_WRITE_WIN_REQ_MARSHALL(addr, tool_janitor_write_win_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_janitor_write_win_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_janitor_write_win_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_janitor_write_win_req_ptr)->address) >> 8); \
    } while (0)

#define TOOL_JANITOR_WRITE_WIN_REQ_UNMARSHALL(addr, tool_janitor_write_win_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_janitor_write_win_req_ptr)->header)); \
        (tool_janitor_write_win_req_ptr)->address = TOOL_JANITOR_WRITE_WIN_REQ_ADDRESS_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_JANITOR_WRITE_WIN_CFM

  DESCRIPTION
    Confirmation of a Janitor write operation.

  MEMBERS
    result - The result parameter gives the outcome of the memory write
             operation.
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolJanitorWriteWinCfm;

/* The following macros take TOOL_JANITOR_WRITE_WIN_CFM *tool_janitor_write_win_cfm_ptr or CsrUint8 *addr */
#define TOOL_JANITOR_WRITE_WIN_CFM_RESULT_BYTE_OFFSET (2)
#define TOOL_JANITOR_WRITE_WIN_CFM_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_JANITOR_WRITE_WIN_CFM_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_JANITOR_WRITE_WIN_CFM_BYTE_SIZE (4)
#define TOOL_JANITOR_WRITE_WIN_CFM_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_JANITOR_WRITE_WIN_CFM_MARSHALL(addr, tool_janitor_write_win_cfm_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_janitor_write_win_cfm_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_janitor_write_win_cfm_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_JANITOR_WRITE_WIN_CFM_UNMARSHALL(addr, tool_janitor_write_win_cfm_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_janitor_write_win_cfm_ptr)->header)); \
        (tool_janitor_write_win_cfm_ptr)->result = TOOL_JANITOR_WRITE_WIN_CFM_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_JANITOR_READ_WIN_REQ

  DESCRIPTION
    A memory read operation from the Janitor can be requested by sending the
    TOOL_JANITOR_READ_WIN_REQ primitive to the ToolCmd port of the curator.
    The curator will use a 16-bit generic window to access the memory.

  MEMBERS
    address - The address is the physical address of the memory to be written.
              It refers to the Curator's view of Janitor memory.  This is
              documented in CS-213450-SP.
    length  - The length is the number of 16-bit words to be read. This should
              be less than or equal to 62 words to keep the PDU size down to 64
              words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     address;
    CsrUint16     length;
} CsrToolJanitorReadWinReq;

/* The following macros take TOOL_JANITOR_READ_WIN_REQ *tool_janitor_read_win_req_ptr or CsrUint8 *addr */
#define TOOL_JANITOR_READ_WIN_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_JANITOR_READ_WIN_REQ_ADDRESS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_JANITOR_READ_WIN_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((address) >> 8); } while (0)
#define TOOL_JANITOR_READ_WIN_REQ_LENGTH_BYTE_OFFSET (4)
#define TOOL_JANITOR_READ_WIN_REQ_LENGTH_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define TOOL_JANITOR_READ_WIN_REQ_LENGTH_SET(addr, length) do { \
        *((addr) + 4) = (CsrUint8)((length) & 0xff); \
        *((addr) + 5) = (CsrUint8)((length) >> 8); } while (0)
#define TOOL_JANITOR_READ_WIN_REQ_BYTE_SIZE (6)
#define TOOL_JANITOR_READ_WIN_REQ_PACK(addr, address, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((length) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((length) >> 8)); \
    } while (0)

#define TOOL_JANITOR_READ_WIN_REQ_MARSHALL(addr, tool_janitor_read_win_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_janitor_read_win_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_janitor_read_win_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_janitor_read_win_req_ptr)->address) >> 8); \
        *((addr) + 4) = (CsrUint8)(((tool_janitor_read_win_req_ptr)->length) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((tool_janitor_read_win_req_ptr)->length) >> 8); \
    } while (0)

#define TOOL_JANITOR_READ_WIN_REQ_UNMARSHALL(addr, tool_janitor_read_win_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_janitor_read_win_req_ptr)->header)); \
        (tool_janitor_read_win_req_ptr)->address = TOOL_JANITOR_READ_WIN_REQ_ADDRESS_GET(addr); \
        (tool_janitor_read_win_req_ptr)->length = TOOL_JANITOR_READ_WIN_REQ_LENGTH_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_JANITOR_READ_WIN_RSP

  DESCRIPTION
    Conclusion of a Janitor read operation.

  MEMBERS
    result     - The result parameter gives the outcome of the memory read
                 operation
    spare      - spare
    data_array - The data field is an array of 16-bit words read from the
                 subsystem. The length of the array can be determined from the
                 length of the PDU, which should not exceed 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint16     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolJanitorReadWinRsp;

/* The following macros take TOOL_JANITOR_READ_WIN_RSP *tool_janitor_read_win_rsp_ptr or CsrUint8 *addr */
#define TOOL_JANITOR_READ_WIN_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_JANITOR_READ_WIN_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_JANITOR_READ_WIN_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_JANITOR_READ_WIN_RSP_DATA_ARRAY_BYTE_OFFSET (4)
#define TOOL_JANITOR_READ_WIN_RSP_BYTE_SIZE (4)
#define TOOL_JANITOR_READ_WIN_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_JANITOR_READ_WIN_RSP_MARSHALL(addr, tool_janitor_read_win_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_janitor_read_win_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_janitor_read_win_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_JANITOR_READ_WIN_RSP_UNMARSHALL(addr, tool_janitor_read_win_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_janitor_read_win_rsp_ptr)->header)); \
        (tool_janitor_read_win_rsp_ptr)->result = TOOL_JANITOR_READ_WIN_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_FILE_MOUNT_REQ

  DESCRIPTION
    Request to mount the internal filesystem.

  MEMBERS
    fsid   - Filesystem ID.  Currently unused

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     fsid;
} CsrToolFileMountReq;

/* The following macros take TOOL_FILE_MOUNT_REQ *tool_file_mount_req_ptr or CsrUint8 *addr */
#define TOOL_FILE_MOUNT_REQ_FSID_BYTE_OFFSET (2)
#define TOOL_FILE_MOUNT_REQ_FSID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_FILE_MOUNT_REQ_FSID_SET(addr, fsid) do { \
        *((addr) + 2) = (CsrUint8)((fsid) & 0xff); \
        *((addr) + 3) = (CsrUint8)((fsid) >> 8); } while (0)
#define TOOL_FILE_MOUNT_REQ_BYTE_SIZE (4)
#define TOOL_FILE_MOUNT_REQ_PACK(addr, fsid) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((fsid) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((fsid) >> 8)); \
    } while (0)

#define TOOL_FILE_MOUNT_REQ_MARSHALL(addr, tool_file_mount_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_file_mount_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_file_mount_req_ptr)->fsid) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_file_mount_req_ptr)->fsid) >> 8); \
    } while (0)

#define TOOL_FILE_MOUNT_REQ_UNMARSHALL(addr, tool_file_mount_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_file_mount_req_ptr)->header)); \
        (tool_file_mount_req_ptr)->fsid = TOOL_FILE_MOUNT_REQ_FSID_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_FILE_MOUNT_RSP

  DESCRIPTION
    Result of the mount request

  MEMBERS
    result -
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolFileMountRsp;

/* The following macros take TOOL_FILE_MOUNT_RSP *tool_file_mount_rsp_ptr or CsrUint8 *addr */
#define TOOL_FILE_MOUNT_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_FILE_MOUNT_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_FILE_MOUNT_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_FILE_MOUNT_RSP_BYTE_SIZE (4)
#define TOOL_FILE_MOUNT_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_FILE_MOUNT_RSP_MARSHALL(addr, tool_file_mount_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_file_mount_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_file_mount_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_FILE_MOUNT_RSP_UNMARSHALL(addr, tool_file_mount_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_file_mount_rsp_ptr)->header)); \
        (tool_file_mount_rsp_ptr)->result = TOOL_FILE_MOUNT_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_FILE_UNMOUNT_REQ

  DESCRIPTION
    Request to unmount the internal filesystem. Note: there is no unmount_cfm
    message because, at least as currently implemented, unmounting can't fail

  MEMBERS
    fsid   - Filesystem ID.  Currently unused

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     fsid;
} CsrToolFileUnmountReq;

/* The following macros take TOOL_FILE_UNMOUNT_REQ *tool_file_unmount_req_ptr or CsrUint8 *addr */
#define TOOL_FILE_UNMOUNT_REQ_FSID_BYTE_OFFSET (2)
#define TOOL_FILE_UNMOUNT_REQ_FSID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_FILE_UNMOUNT_REQ_FSID_SET(addr, fsid) do { \
        *((addr) + 2) = (CsrUint8)((fsid) & 0xff); \
        *((addr) + 3) = (CsrUint8)((fsid) >> 8); } while (0)
#define TOOL_FILE_UNMOUNT_REQ_BYTE_SIZE (4)
#define TOOL_FILE_UNMOUNT_REQ_PACK(addr, fsid) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((fsid) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((fsid) >> 8)); \
    } while (0)

#define TOOL_FILE_UNMOUNT_REQ_MARSHALL(addr, tool_file_unmount_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_file_unmount_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_file_unmount_req_ptr)->fsid) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_file_unmount_req_ptr)->fsid) >> 8); \
    } while (0)

#define TOOL_FILE_UNMOUNT_REQ_UNMARSHALL(addr, tool_file_unmount_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_file_unmount_req_ptr)->header)); \
        (tool_file_unmount_req_ptr)->fsid = TOOL_FILE_UNMOUNT_REQ_FSID_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_FILE_CHECK_MOUNTED_REQ

  DESCRIPTION
    Check that the internal filesystem is mounted

  MEMBERS
    fsid   - Filesystem ID.  Currently unused

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint16     fsid;
} CsrToolFileCheckMountedReq;

/* The following macros take TOOL_FILE_CHECK_MOUNTED_REQ *tool_file_check_mounted_req_ptr or CsrUint8 *addr */
#define TOOL_FILE_CHECK_MOUNTED_REQ_FSID_BYTE_OFFSET (2)
#define TOOL_FILE_CHECK_MOUNTED_REQ_FSID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define TOOL_FILE_CHECK_MOUNTED_REQ_FSID_SET(addr, fsid) do { \
        *((addr) + 2) = (CsrUint8)((fsid) & 0xff); \
        *((addr) + 3) = (CsrUint8)((fsid) >> 8); } while (0)
#define TOOL_FILE_CHECK_MOUNTED_REQ_BYTE_SIZE (4)
#define TOOL_FILE_CHECK_MOUNTED_REQ_PACK(addr, fsid) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((fsid) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((fsid) >> 8)); \
    } while (0)

#define TOOL_FILE_CHECK_MOUNTED_REQ_MARSHALL(addr, tool_file_check_mounted_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_file_check_mounted_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_file_check_mounted_req_ptr)->fsid) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((tool_file_check_mounted_req_ptr)->fsid) >> 8); \
    } while (0)

#define TOOL_FILE_CHECK_MOUNTED_REQ_UNMARSHALL(addr, tool_file_check_mounted_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_file_check_mounted_req_ptr)->header)); \
        (tool_file_check_mounted_req_ptr)->fsid = TOOL_FILE_CHECK_MOUNTED_REQ_FSID_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_FILE_CHECK_MOUNTED_RSP

  DESCRIPTION
    Response to TOOL_FILE_CHECK_MOUNTED_REQ

  MEMBERS
    result - Valid results are TOOL_RESULT_SUCCESS (it's mounted) or
             TOOL_RESULT_FAILURE (it's not)
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolFileCheckMountedRsp;

/* The following macros take TOOL_FILE_CHECK_MOUNTED_RSP *tool_file_check_mounted_rsp_ptr or CsrUint8 *addr */
#define TOOL_FILE_CHECK_MOUNTED_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_FILE_CHECK_MOUNTED_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_FILE_CHECK_MOUNTED_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_FILE_CHECK_MOUNTED_RSP_BYTE_SIZE (4)
#define TOOL_FILE_CHECK_MOUNTED_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_FILE_CHECK_MOUNTED_RSP_MARSHALL(addr, tool_file_check_mounted_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_file_check_mounted_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_file_check_mounted_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_FILE_CHECK_MOUNTED_RSP_UNMARSHALL(addr, tool_file_check_mounted_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_file_check_mounted_rsp_ptr)->header)); \
        (tool_file_check_mounted_rsp_ptr)->result = TOOL_FILE_CHECK_MOUNTED_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_DEBUG_READ_REG_REQ

  DESCRIPTION
    This command has the same syntax and effect as TOOL_MEM_READ_REG_REQ
    except that the internal memory read is issued in debug mode and the
    corresponding response is TOOL_MEM_DEBUG_READ_REG_RSP.  The result
    differs from the non-debug mode in a way that is only documented in
    detail digital specifications; it may also have limitations not
    applicable to the non-debug mode.  This command should therefore only be
    used after consultation with an expert in the chip's digital
    implementation; otherwise, assume the non-debug request is the correct
    one to use.

  MEMBERS
    address - The address is the physical address of the memory to be read.
    subsys  - The subsys field specifies the subsystem ID.
    width   - The width field specifies the number of octets to be read in each
              transaction (1-4 represented as 0-3).
    length  - The length is the number of read transactions to be performed.
              This should be less than or equal to 31 transactions to keep the
              PDU size down to 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint32     address;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint8      width;  /* Only 2 bits used */
    CsrUint16     length; /* Only 10 bits used */
} CsrToolMemDebugReadRegReq;

/* The following macros take TOOL_MEM_DEBUG_READ_REG_REQ *tool_mem_debug_read_reg_req_ptr or CsrUint8 *addr */
#define TOOL_MEM_DEBUG_READ_REG_REQ_ADDRESS_BYTE_OFFSET (2)
#define TOOL_MEM_DEBUG_READ_REG_REQ_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define TOOL_MEM_DEBUG_READ_REG_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 2) = (CsrUint8)((address) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_MEM_DEBUG_READ_REG_REQ_SUBSYS_BYTE_OFFSET (6)
#define TOOL_MEM_DEBUG_READ_REG_REQ_SUBSYS_GET(addr) (((*((addr) + 6) & 0xf)))
#define TOOL_MEM_DEBUG_READ_REG_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 6) =  \
                                                                  (CsrUint8)((*((addr) + 6) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_MEM_DEBUG_READ_REG_REQ_WIDTH_GET(addr) (((*((addr) + 6) & 0x30) >> 4))
#define TOOL_MEM_DEBUG_READ_REG_REQ_WIDTH_SET(addr, width) (*((addr) + 6) =  \
                                                                (CsrUint8)((*((addr) + 6) & ~0x30) | (((width) << 4) & 0x30)))
#define TOOL_MEM_DEBUG_READ_REG_REQ_LENGTH_GET(addr) ((((*((addr) + 6) & 0xc0) >> 6) |  \
                                                       ((*((addr) + 7) & 0xff) << (8 - 6))))
#define TOOL_MEM_DEBUG_READ_REG_REQ_LENGTH_SET(addr, length) do { \
        *((addr) + 6) = (CsrUint8)((*((addr) + 6) & ~0xc0) | (((length) << 6) & 0xc0)); \
        *((addr) + 7) = (CsrUint8)((*((addr) + 7) & ~0xff) | (((length) >> (8 - 6)) & 0xff)); } while (0)
#define TOOL_MEM_DEBUG_READ_REG_REQ_BYTE_SIZE (8)
#define TOOL_MEM_DEBUG_READ_REG_REQ_PACK(addr, address, subsys, width, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((width) << 4) & 0x30) | \
                                   (CsrUint8)(((length) << 6) & 0xc0)); \
        *((addr) + 7) = (CsrUint8)((((length) >> (8 - 6)) & 0xff)); \
    } while (0)

#define TOOL_MEM_DEBUG_READ_REG_REQ_MARSHALL(addr, tool_mem_debug_read_reg_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_debug_read_reg_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)(((tool_mem_debug_read_reg_req_ptr)->address) & 0xff); \
        *((addr) + 3) = (CsrUint8)((((tool_mem_debug_read_reg_req_ptr)->address) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)((((tool_mem_debug_read_reg_req_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((tool_mem_debug_read_reg_req_ptr)->address) >> (3 * 8)) & 0xff); \
        *((addr) + 6) = (CsrUint8)((((tool_mem_debug_read_reg_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_mem_debug_read_reg_req_ptr)->width) << 4) & 0x30) | \
                        (CsrUint8)((((tool_mem_debug_read_reg_req_ptr)->length) << 6) & 0xc0); \
        *((addr) + 7) = (CsrUint8)((((tool_mem_debug_read_reg_req_ptr)->length) >> (8 - 6)) & 0xff); \
    } while (0)

#define TOOL_MEM_DEBUG_READ_REG_REQ_UNMARSHALL(addr, tool_mem_debug_read_reg_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_debug_read_reg_req_ptr)->header)); \
        (tool_mem_debug_read_reg_req_ptr)->address = TOOL_MEM_DEBUG_READ_REG_REQ_ADDRESS_GET(addr); \
        (tool_mem_debug_read_reg_req_ptr)->subsys = TOOL_MEM_DEBUG_READ_REG_REQ_SUBSYS_GET(addr); \
        (tool_mem_debug_read_reg_req_ptr)->width = TOOL_MEM_DEBUG_READ_REG_REQ_WIDTH_GET(addr); \
        (tool_mem_debug_read_reg_req_ptr)->length = TOOL_MEM_DEBUG_READ_REG_REQ_LENGTH_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_MEM_DEBUG_READ_REG_RSP

  DESCRIPTION
    Conclusion of a debug memory read operation. The format is identical to
    TOOL_MEM_READ_REG_RSP.

  MEMBERS
    result     - The result parameter gives the outcome of the memory read
                 operation
    spare      - spare
    data_array - The data field is an array of 32-bit words read from the
                 subsystem, where the number of valid octets in each word is
                 specified by the width parameter.  The remaining octets in each
                 word shall be padded. The length of the array can be determined
                 from the length of the PDU, which should not exceed 64 words.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint32     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolMemDebugReadRegRsp;

/* The following macros take TOOL_MEM_DEBUG_READ_REG_RSP *tool_mem_debug_read_reg_rsp_ptr or CsrUint8 *addr */
#define TOOL_MEM_DEBUG_READ_REG_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_MEM_DEBUG_READ_REG_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_MEM_DEBUG_READ_REG_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_MEM_DEBUG_READ_REG_RSP_DATA_ARRAY_BYTE_OFFSET (4)
#define TOOL_MEM_DEBUG_READ_REG_RSP_BYTE_SIZE (4)
#define TOOL_MEM_DEBUG_READ_REG_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_MEM_DEBUG_READ_REG_RSP_MARSHALL(addr, tool_mem_debug_read_reg_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_mem_debug_read_reg_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_mem_debug_read_reg_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_MEM_DEBUG_READ_REG_RSP_UNMARSHALL(addr, tool_mem_debug_read_reg_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_mem_debug_read_reg_rsp_ptr)->header)); \
        (tool_mem_debug_read_reg_rsp_ptr)->result = TOOL_MEM_DEBUG_READ_REG_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_IDENTIFY_REQ

  DESCRIPTION
    This command is used to identify the type and size of one of possibly
    several serial flash chips attached to a subsystem. The number and layout
    of serial flash chips will vary from chip to chip, and for different
    use-cases.

  MEMBERS
    subsys - The subsys field specifies the subsystem ID.
    bank   - The bank field specifies one of possibly several devices
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint8      bank;   /* Only 4 bits used */
} CsrToolSiflashIdentifyReq;

/* The following macros take TOOL_SIFLASH_IDENTIFY_REQ *tool_siflash_identify_req_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_IDENTIFY_REQ_SUBSYS_BYTE_OFFSET (2)
#define TOOL_SIFLASH_IDENTIFY_REQ_SUBSYS_GET(addr) (((*((addr) + 2) & 0xf)))
#define TOOL_SIFLASH_IDENTIFY_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 2) =  \
                                                                (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_SIFLASH_IDENTIFY_REQ_BANK_GET(addr) (((*((addr) + 2) & 0xf0) >> 4))
#define TOOL_SIFLASH_IDENTIFY_REQ_BANK_SET(addr, bank) (*((addr) + 2) =  \
                                                            (CsrUint8)((*((addr) + 2) & ~0xf0) | (((bank) << 4) & 0xf0)))
#define TOOL_SIFLASH_IDENTIFY_REQ_BYTE_SIZE (4)
#define TOOL_SIFLASH_IDENTIFY_REQ_PACK(addr, subsys, bank) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((bank) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_SIFLASH_IDENTIFY_REQ_MARSHALL(addr, tool_siflash_identify_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_identify_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((((tool_siflash_identify_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_siflash_identify_req_ptr)->bank) << 4) & 0xf0); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_SIFLASH_IDENTIFY_REQ_UNMARSHALL(addr, tool_siflash_identify_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_identify_req_ptr)->header)); \
        (tool_siflash_identify_req_ptr)->subsys = TOOL_SIFLASH_IDENTIFY_REQ_SUBSYS_GET(addr); \
        (tool_siflash_identify_req_ptr)->bank = TOOL_SIFLASH_IDENTIFY_REQ_BANK_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_IDENTIFY_RSP

  DESCRIPTION
    Conclusion of a serial flash identification.

  MEMBERS
    result     - The result parameter gives the outcome of the identify request.
                 If successful the status will be CSR_TOOL_RESULT_SUCCESS,
                 otherwise the following other values may be returned;
                 CSR_TOOL_MEM_SUBSYS_NON_EXISTANT if no matching serial flash is
                 known. CSR_TOOL_MEM_SUBSYS_POWERED_OFF if the subsystem is not
                 halted
    manufid    - The JEDEC defined Manufacturer Identification code. Either 0x00
                 or 0xFF in this field indicates an invalid device ID. In which
                 case all other fields are undefined.
    deviceid   - The JEDEC Device Identification code. This field identifies the
                 manufacturer's device family and (normally) the size of the
                 device within the family
    sectors    - The number of sectors within the device.
    sectorsize - The device's sector size in kilo Bytes. This is as the smallest
                 erasable sector size supported by the device. This size MUST be
                 uniform across the entire device!

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint8      manufid;
    CsrUint16     deviceid;
    CsrUint16     sectors;
    CsrUint16     sectorsize;
} CsrToolSiflashIdentifyRsp;

/* The following macros take TOOL_SIFLASH_IDENTIFY_RSP *tool_siflash_identify_rsp_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_IDENTIFY_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_SIFLASH_IDENTIFY_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_SIFLASH_IDENTIFY_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_SIFLASH_IDENTIFY_RSP_MANUFID_BYTE_OFFSET (3)
#define TOOL_SIFLASH_IDENTIFY_RSP_MANUFID_GET(addr) (*((addr) + 3))
#define TOOL_SIFLASH_IDENTIFY_RSP_MANUFID_SET(addr, manufid) (*((addr) + 3) = (CsrUint8)(manufid))
#define TOOL_SIFLASH_IDENTIFY_RSP_DEVICEID_BYTE_OFFSET (4)
#define TOOL_SIFLASH_IDENTIFY_RSP_DEVICEID_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define TOOL_SIFLASH_IDENTIFY_RSP_DEVICEID_SET(addr, deviceid) do { \
        *((addr) + 4) = (CsrUint8)((deviceid) & 0xff); \
        *((addr) + 5) = (CsrUint8)((deviceid) >> 8); } while (0)
#define TOOL_SIFLASH_IDENTIFY_RSP_SECTORS_BYTE_OFFSET (6)
#define TOOL_SIFLASH_IDENTIFY_RSP_SECTORS_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define TOOL_SIFLASH_IDENTIFY_RSP_SECTORS_SET(addr, sectors) do { \
        *((addr) + 6) = (CsrUint8)((sectors) & 0xff); \
        *((addr) + 7) = (CsrUint8)((sectors) >> 8); } while (0)
#define TOOL_SIFLASH_IDENTIFY_RSP_SECTORSIZE_BYTE_OFFSET (8)
#define TOOL_SIFLASH_IDENTIFY_RSP_SECTORSIZE_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define TOOL_SIFLASH_IDENTIFY_RSP_SECTORSIZE_SET(addr, sectorsize) do { \
        *((addr) + 8) = (CsrUint8)((sectorsize) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((sectorsize) >> 8); } while (0)
#define TOOL_SIFLASH_IDENTIFY_RSP_BYTE_SIZE (10)
#define TOOL_SIFLASH_IDENTIFY_RSP_PACK(addr, result, manufid, deviceid, sectors, sectorsize) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)((CsrUint8)(manufid)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((deviceid) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((deviceid) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((sectors) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((sectors) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((sectorsize) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((sectorsize) >> 8)); \
    } while (0)

#define TOOL_SIFLASH_IDENTIFY_RSP_MARSHALL(addr, tool_siflash_identify_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_identify_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_siflash_identify_rsp_ptr)->result); \
        *((addr) + 3) = (CsrUint8)((tool_siflash_identify_rsp_ptr)->manufid); \
        *((addr) + 4) = (CsrUint8)(((tool_siflash_identify_rsp_ptr)->deviceid) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((tool_siflash_identify_rsp_ptr)->deviceid) >> 8); \
        *((addr) + 6) = (CsrUint8)(((tool_siflash_identify_rsp_ptr)->sectors) & 0xff); \
        *((addr) + 7) = (CsrUint8)(((tool_siflash_identify_rsp_ptr)->sectors) >> 8); \
        *((addr) + 8) = (CsrUint8)(((tool_siflash_identify_rsp_ptr)->sectorsize) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)(((tool_siflash_identify_rsp_ptr)->sectorsize) >> 8); \
    } while (0)

#define TOOL_SIFLASH_IDENTIFY_RSP_UNMARSHALL(addr, tool_siflash_identify_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_identify_rsp_ptr)->header)); \
        (tool_siflash_identify_rsp_ptr)->result = TOOL_SIFLASH_IDENTIFY_RSP_RESULT_GET(addr); \
        (tool_siflash_identify_rsp_ptr)->manufid = TOOL_SIFLASH_IDENTIFY_RSP_MANUFID_GET(addr); \
        (tool_siflash_identify_rsp_ptr)->deviceid = TOOL_SIFLASH_IDENTIFY_RSP_DEVICEID_GET(addr); \
        (tool_siflash_identify_rsp_ptr)->sectors = TOOL_SIFLASH_IDENTIFY_RSP_SECTORS_GET(addr); \
        (tool_siflash_identify_rsp_ptr)->sectorsize = TOOL_SIFLASH_IDENTIFY_RSP_SECTORSIZE_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_WRITE_REQ

  DESCRIPTION
    This command requests programming of a chunk of data to a serial flash
    device.

  MEMBERS
    subsys     - The subsys field specifies the subsystem ID.
    bank       - The bank field specifies one of possibly several devices
    len        - The number of Bytes contained the data_array field for writing
    address    - The first byte address relative to the start of the physical
                 device to be written.
    data_array - The data field is an array of bytes to be written packed in
                 16bit words. Bytes are packed in little endian format. The
                 length of the array can be determined from the length of the
                 PDU. This may cross a page/sector boundary in the serial flash
                 device, but doing so may be slower.

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint8      bank;   /* Only 4 bits used */
    CsrUint8      len;
    CsrUint32     address;
    CsrUint16     data_array[TOOL_PRIM_8_ANY_SIZE];
} CsrToolSiflashWriteReq;

/* The following macros take TOOL_SIFLASH_WRITE_REQ *tool_siflash_write_req_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_WRITE_REQ_SUBSYS_BYTE_OFFSET (2)
#define TOOL_SIFLASH_WRITE_REQ_SUBSYS_GET(addr) (((*((addr) + 2) & 0xf)))
#define TOOL_SIFLASH_WRITE_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 2) =  \
                                                             (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_SIFLASH_WRITE_REQ_BANK_GET(addr) (((*((addr) + 2) & 0xf0) >> 4))
#define TOOL_SIFLASH_WRITE_REQ_BANK_SET(addr, bank) (*((addr) + 2) =  \
                                                         (CsrUint8)((*((addr) + 2) & ~0xf0) | (((bank) << 4) & 0xf0)))
#define TOOL_SIFLASH_WRITE_REQ_LEN_BYTE_OFFSET (3)
#define TOOL_SIFLASH_WRITE_REQ_LEN_GET(addr) (*((addr) + 3))
#define TOOL_SIFLASH_WRITE_REQ_LEN_SET(addr, len) (*((addr) + 3) = (CsrUint8)(len))
#define TOOL_SIFLASH_WRITE_REQ_ADDRESS_BYTE_OFFSET (4)
#define TOOL_SIFLASH_WRITE_REQ_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define TOOL_SIFLASH_WRITE_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 4) = (CsrUint8)((address) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_SIFLASH_WRITE_REQ_DATA_ARRAY_BYTE_OFFSET (8)
#define TOOL_SIFLASH_WRITE_REQ_BYTE_SIZE (8)
#define TOOL_SIFLASH_WRITE_REQ_PACK(addr, subsys, bank, len, address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((bank) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)((CsrUint8)(len)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
    } while (0)

#define TOOL_SIFLASH_WRITE_REQ_MARSHALL(addr, tool_siflash_write_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_write_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((((tool_siflash_write_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_siflash_write_req_ptr)->bank) << 4) & 0xf0); \
        *((addr) + 3) = (CsrUint8)((tool_siflash_write_req_ptr)->len); \
        *((addr) + 4) = (CsrUint8)(((tool_siflash_write_req_ptr)->address) & 0xff); \
        *((addr) + 5) = (CsrUint8)((((tool_siflash_write_req_ptr)->address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)((((tool_siflash_write_req_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((tool_siflash_write_req_ptr)->address) >> (3 * 8)) & 0xff); \
    } while (0)

#define TOOL_SIFLASH_WRITE_REQ_UNMARSHALL(addr, tool_siflash_write_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_write_req_ptr)->header)); \
        (tool_siflash_write_req_ptr)->subsys = TOOL_SIFLASH_WRITE_REQ_SUBSYS_GET(addr); \
        (tool_siflash_write_req_ptr)->bank = TOOL_SIFLASH_WRITE_REQ_BANK_GET(addr); \
        (tool_siflash_write_req_ptr)->len = TOOL_SIFLASH_WRITE_REQ_LEN_GET(addr); \
        (tool_siflash_write_req_ptr)->address = TOOL_SIFLASH_WRITE_REQ_ADDRESS_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_WRITE_RSP

  DESCRIPTION
    Conclusion of a serial flash write.

  MEMBERS
    result - The result parameter gives the outcome of the write operation If
             successful the status will be CSR_TOOL_RESULT_SUCCESS, otherwise
             the following other values may be returned;
             CSR_TOOL_MEM_SUBSYS_NON_EXISTANT if no matching serial flash is
             known. CSR_TOOL_MEM_WRITE_FAILURE if the write operation failed.
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
} CsrToolSiflashWriteRsp;

/* The following macros take TOOL_SIFLASH_WRITE_RSP *tool_siflash_write_rsp_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_WRITE_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_SIFLASH_WRITE_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_SIFLASH_WRITE_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_SIFLASH_WRITE_RSP_BYTE_SIZE (4)
#define TOOL_SIFLASH_WRITE_RSP_PACK(addr, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_SIFLASH_WRITE_RSP_MARSHALL(addr, tool_siflash_write_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_write_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_siflash_write_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_SIFLASH_WRITE_RSP_UNMARSHALL(addr, tool_siflash_write_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_write_rsp_ptr)->header)); \
        (tool_siflash_write_rsp_ptr)->result = TOOL_SIFLASH_WRITE_RSP_RESULT_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_SECTOR_ERASE_REQ

  DESCRIPTION
    This command requests an erase of a sector with the chip

  MEMBERS
    subsys  - The subsys field specifies the subsystem ID.
    bank    - The bank field specifies one of possibly several devices
    spare   - spare
    address - An address relative to the start of the physical device within the
              sector to be erased. Does not need to be aligned to a sector
              boundary

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint8      bank;   /* Only 4 bits used */
    CsrUint32     address;
} CsrToolSiflashSectorEraseReq;

/* The following macros take TOOL_SIFLASH_SECTOR_ERASE_REQ *tool_siflash_sector_erase_req_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_SUBSYS_BYTE_OFFSET (2)
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_SUBSYS_GET(addr) (((*((addr) + 2) & 0xf)))
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 2) =  \
                                                                    (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_BANK_GET(addr) (((*((addr) + 2) & 0xf0) >> 4))
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_BANK_SET(addr, bank) (*((addr) + 2) =  \
                                                                (CsrUint8)((*((addr) + 2) & ~0xf0) | (((bank) << 4) & 0xf0)))
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_ADDRESS_BYTE_OFFSET (4)
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_ADDRESS_SET(addr, address) do { \
        *((addr) + 4) = (CsrUint8)((address) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_BYTE_SIZE (8)
#define TOOL_SIFLASH_SECTOR_ERASE_REQ_PACK(addr, subsys, bank, address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((bank) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
    } while (0)

#define TOOL_SIFLASH_SECTOR_ERASE_REQ_MARSHALL(addr, tool_siflash_sector_erase_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_sector_erase_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((((tool_siflash_sector_erase_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_siflash_sector_erase_req_ptr)->bank) << 4) & 0xf0); \
        *((addr) + 3) = 0; \
        *((addr) + 4) = (CsrUint8)(((tool_siflash_sector_erase_req_ptr)->address) & 0xff); \
        *((addr) + 5) = (CsrUint8)((((tool_siflash_sector_erase_req_ptr)->address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)((((tool_siflash_sector_erase_req_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((tool_siflash_sector_erase_req_ptr)->address) >> (3 * 8)) & 0xff); \
    } while (0)

#define TOOL_SIFLASH_SECTOR_ERASE_REQ_UNMARSHALL(addr, tool_siflash_sector_erase_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_sector_erase_req_ptr)->header)); \
        (tool_siflash_sector_erase_req_ptr)->subsys = TOOL_SIFLASH_SECTOR_ERASE_REQ_SUBSYS_GET(addr); \
        (tool_siflash_sector_erase_req_ptr)->bank = TOOL_SIFLASH_SECTOR_ERASE_REQ_BANK_GET(addr); \
        (tool_siflash_sector_erase_req_ptr)->address = TOOL_SIFLASH_SECTOR_ERASE_REQ_ADDRESS_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_SECTOR_ERASE_RSP

  DESCRIPTION
    Conclusion of a serial flash erase.

  MEMBERS
    result  - The result parameter gives the outcome of the erase operation If
              successful the status will be CSR_TOOL_RESULT_SUCCESS, otherwise
              the following other values may be returned;
              CSR_TOOL_MEM_SUBSYS_NON_EXISTANT if no matching serial flash is
              known. CSR_TOOL_MEM_WRITE_FAILURE if the erase operation failed.
    spare   - spare
    address - The first address relative to the start of the physical device
              which failed to erase. This field should be ignored if the result
              field is returned as CSR_TOOL_RESULT_SUCCESS

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint32     address;
} CsrToolSiflashSectorEraseRsp;

/* The following macros take TOOL_SIFLASH_SECTOR_ERASE_RSP *tool_siflash_sector_erase_rsp_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_ADDRESS_BYTE_OFFSET (4)
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_ADDRESS_SET(addr, address) do { \
        *((addr) + 4) = (CsrUint8)((address) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_BYTE_SIZE (8)
#define TOOL_SIFLASH_SECTOR_ERASE_RSP_PACK(addr, result, address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
    } while (0)

#define TOOL_SIFLASH_SECTOR_ERASE_RSP_MARSHALL(addr, tool_siflash_sector_erase_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_sector_erase_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_siflash_sector_erase_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
        *((addr) + 4) = (CsrUint8)(((tool_siflash_sector_erase_rsp_ptr)->address) & 0xff); \
        *((addr) + 5) = (CsrUint8)((((tool_siflash_sector_erase_rsp_ptr)->address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)((((tool_siflash_sector_erase_rsp_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((tool_siflash_sector_erase_rsp_ptr)->address) >> (3 * 8)) & 0xff); \
    } while (0)

#define TOOL_SIFLASH_SECTOR_ERASE_RSP_UNMARSHALL(addr, tool_siflash_sector_erase_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_sector_erase_rsp_ptr)->header)); \
        (tool_siflash_sector_erase_rsp_ptr)->result = TOOL_SIFLASH_SECTOR_ERASE_RSP_RESULT_GET(addr); \
        (tool_siflash_sector_erase_rsp_ptr)->address = TOOL_SIFLASH_SECTOR_ERASE_RSP_ADDRESS_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_CHIP_ERASE_REQ

  DESCRIPTION
    This command requests an erase of the entire chip Note depending on the
    device this could take several minutes

  MEMBERS
    subsys - The subsys field specifies the subsystem ID.
    bank   - The bank field specifies one of possibly several devices
    spare  - spare

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrUint8      subsys; /* Only 4 bits used */
    CsrUint8      bank;   /* Only 4 bits used */
} CsrToolSiflashChipEraseReq;

/* The following macros take TOOL_SIFLASH_CHIP_ERASE_REQ *tool_siflash_chip_erase_req_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_CHIP_ERASE_REQ_SUBSYS_BYTE_OFFSET (2)
#define TOOL_SIFLASH_CHIP_ERASE_REQ_SUBSYS_GET(addr) (((*((addr) + 2) & 0xf)))
#define TOOL_SIFLASH_CHIP_ERASE_REQ_SUBSYS_SET(addr, subsys) (*((addr) + 2) =  \
                                                                  (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsys)) & 0xf)))
#define TOOL_SIFLASH_CHIP_ERASE_REQ_BANK_GET(addr) (((*((addr) + 2) & 0xf0) >> 4))
#define TOOL_SIFLASH_CHIP_ERASE_REQ_BANK_SET(addr, bank) (*((addr) + 2) =  \
                                                              (CsrUint8)((*((addr) + 2) & ~0xf0) | (((bank) << 4) & 0xf0)))
#define TOOL_SIFLASH_CHIP_ERASE_REQ_BYTE_SIZE (4)
#define TOOL_SIFLASH_CHIP_ERASE_REQ_PACK(addr, subsys, bank) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsys)) & 0xf) | \
                                   (CsrUint8)(((bank) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)(0); \
    } while (0)

#define TOOL_SIFLASH_CHIP_ERASE_REQ_MARSHALL(addr, tool_siflash_chip_erase_req_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_chip_erase_req_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((((tool_siflash_chip_erase_req_ptr)->subsys)) & 0xf) | \
                        (CsrUint8)((((tool_siflash_chip_erase_req_ptr)->bank) << 4) & 0xf0); \
        *((addr) + 3) = 0; \
    } while (0)

#define TOOL_SIFLASH_CHIP_ERASE_REQ_UNMARSHALL(addr, tool_siflash_chip_erase_req_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_chip_erase_req_ptr)->header)); \
        (tool_siflash_chip_erase_req_ptr)->subsys = TOOL_SIFLASH_CHIP_ERASE_REQ_SUBSYS_GET(addr); \
        (tool_siflash_chip_erase_req_ptr)->bank = TOOL_SIFLASH_CHIP_ERASE_REQ_BANK_GET(addr); \
    } while (0)


/*******************************************************************************

  NAME
    TOOL_SIFLASH_CHIP_ERASE_RSP

  DESCRIPTION
    Conclusion of a serial flash erase.

  MEMBERS
    result  - The result parameter gives the outcome of the erase operation If
              successful the status will be CSR_TOOL_RESULT_SUCCESS, otherwise
              the following other values may be returned;
              CSR_TOOL_MEM_SUBSYS_NON_EXISTANT if no matching serial flash is
              known. CSR_TOOL_MEM_WRITE_FAILURE if the erase operation failed.
    spare   - spare
    address - The first address relative to the start of the physical device
              which failed to erase. This field should be ignored if the result
              field is returned as CSR_TOOL_RESULT_SUCCESS

*******************************************************************************/
typedef struct
{
    CsrToolHeader header;
    CsrToolResult result;
    CsrUint32     address;
} CsrToolSiflashChipEraseRsp;

/* The following macros take TOOL_SIFLASH_CHIP_ERASE_RSP *tool_siflash_chip_erase_rsp_ptr or CsrUint8 *addr */
#define TOOL_SIFLASH_CHIP_ERASE_RSP_RESULT_BYTE_OFFSET (2)
#define TOOL_SIFLASH_CHIP_ERASE_RSP_RESULT_GET(addr) ((CsrToolResult) * ((addr) + 2))
#define TOOL_SIFLASH_CHIP_ERASE_RSP_RESULT_SET(addr, result) (*((addr) + 2) = (CsrUint8)(result))
#define TOOL_SIFLASH_CHIP_ERASE_RSP_ADDRESS_BYTE_OFFSET (4)
#define TOOL_SIFLASH_CHIP_ERASE_RSP_ADDRESS_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define TOOL_SIFLASH_CHIP_ERASE_RSP_ADDRESS_SET(addr, address) do { \
        *((addr) + 4) = (CsrUint8)((address) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((address) >> (3 * 8)) & 0xff); } while (0)
#define TOOL_SIFLASH_CHIP_ERASE_RSP_BYTE_SIZE (8)
#define TOOL_SIFLASH_CHIP_ERASE_RSP_PACK(addr, result, address) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(result)); \
        *((addr) + 3) = (CsrUint8)(0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((address) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((address) >> (3 * 8)) & 0xff)); \
    } while (0)

#define TOOL_SIFLASH_CHIP_ERASE_RSP_MARSHALL(addr, tool_siflash_chip_erase_rsp_ptr) \
    do { \
        TOOL_HEADER_MARSHALL((addr), &((tool_siflash_chip_erase_rsp_ptr)->header)); \
        *((addr) + 2) = (CsrUint8)((tool_siflash_chip_erase_rsp_ptr)->result); \
        *((addr) + 3) = 0; \
        *((addr) + 4) = (CsrUint8)(((tool_siflash_chip_erase_rsp_ptr)->address) & 0xff); \
        *((addr) + 5) = (CsrUint8)((((tool_siflash_chip_erase_rsp_ptr)->address) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)((((tool_siflash_chip_erase_rsp_ptr)->address) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((tool_siflash_chip_erase_rsp_ptr)->address) >> (3 * 8)) & 0xff); \
    } while (0)

#define TOOL_SIFLASH_CHIP_ERASE_RSP_UNMARSHALL(addr, tool_siflash_chip_erase_rsp_ptr) \
    do { \
        TOOL_HEADER_UNMARSHALL((addr), &((tool_siflash_chip_erase_rsp_ptr)->header)); \
        (tool_siflash_chip_erase_rsp_ptr)->result = TOOL_SIFLASH_CHIP_ERASE_RSP_RESULT_GET(addr); \
        (tool_siflash_chip_erase_rsp_ptr)->address = TOOL_SIFLASH_CHIP_ERASE_RSP_ADDRESS_GET(addr); \
    } while (0)


#ifdef __cplusplus
}
#endif

#endif /* TOOL_PRIM_H__ */
