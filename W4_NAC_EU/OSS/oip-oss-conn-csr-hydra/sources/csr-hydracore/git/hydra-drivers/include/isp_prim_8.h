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

#ifndef ISP_PRIM_H__
#define ISP_PRIM_H__

#include <csr_types.h>


#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************

  NAME
    IspAddr

  DESCRIPTION

 VALUES
    curator  - Curator always at address 0
    host     - Host entities at address 16-30. Those from 16 to 23 route through
               the host transport. Addresses from 24 to 30 route through the
               TRBr Router.
    trb_host - Host entities at address 24-30 are routed through the TRBr

*******************************************************************************/
typedef unsigned int IspAddr;
#define ISP_ADDR_CURATOR ((IspAddr) 0)
#define ISP_ADDR_HOST ((IspAddr) 16)
#define ISP_ADDR_TRB_HOST ((IspAddr) 24)

/*******************************************************************************

  NAME
    IspPortMappingEnum

  DESCRIPTION
    Default mapping of protocols to ports - needed for Omnicli testing

 VALUES
    CCP         - Chip Control Protocol is always on port 0
    FTP         - File transfer protocol command port
    TestTunnel  - Port for Hydra TestTunnel as described in CS-308599-SP
    Max_Static  - The largest port value allocated by one of the entries above.
                  This is not a port type in its own right.  Any new port should
                  be added before this entry and the value of this entry
                  incremented.
    FTP_Data    - File transfer protocol data port
    AuxCmd      - Aux command channel
    any         - Port 31 is reserved as a wildcard and is used within the
                  firmware submsg API
    MibCmd      - Port to allow read/write of MIB
    DebugCmd    - Curator test port
    Hostio      - Port for internal chip (firmware) messages for hostio_sdio for
                  raising host interrupts
    Coexistence - Port for Coexistence Messaging
    ToolCmd     - Port for tools that request curator to perform memory
                  read/write
    Unitest     - Port for Hydra Unitest as described in CS-228957-SP

*******************************************************************************/
typedef unsigned int IspPortMappingEnum;
#define ISP_PORT_MAPPING_ENUM_CCP ((IspPortMappingEnum) 0)
#define ISP_PORT_MAPPING_ENUM_FTP ((IspPortMappingEnum) 1)
#define ISP_PORT_MAPPING_ENUM_FTP_DATA ((IspPortMappingEnum) 2)
#define ISP_PORT_MAPPING_ENUM_AUXCMD ((IspPortMappingEnum) 3)
#define ISP_PORT_MAPPING_ENUM_MIBCMD ((IspPortMappingEnum) 4)
#define ISP_PORT_MAPPING_ENUM_DEBUGCMD ((IspPortMappingEnum) 5)
#define ISP_PORT_MAPPING_ENUM_HOSTIO ((IspPortMappingEnum) 6)
#define ISP_PORT_MAPPING_ENUM_COEXISTENCE ((IspPortMappingEnum) 7)
#define ISP_PORT_MAPPING_ENUM_TOOLCMD ((IspPortMappingEnum) 8)
#define ISP_PORT_MAPPING_ENUM_UNITEST ((IspPortMappingEnum) 9)
#define ISP_PORT_MAPPING_ENUM_TESTTUNNEL ((IspPortMappingEnum) 10)
#define ISP_PORT_MAPPING_ENUM_MAX_STATIC ((IspPortMappingEnum) 10)
#define ISP_PORT_MAPPING_ENUM_ANY ((IspPortMappingEnum) 31)


#define ISP_PRIM_8_ANY_SIZE 1

/*******************************************************************************

  NAME
    isp_header

  DESCRIPTION
    ISP Header first word

  MEMBERS
    dest_address - destination address
    src_address  - source address
    dest_port    - destination port
    E            - Header extension bit. Extended when E=1

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrIspHeader;

/* The following macros take ISP_HEADER *isp_header_ptr */
#define ISP_HEADER_DEST_ADDRESS_BYTE_OFFSET (0)
#define ISP_HEADER_DEST_ADDRESS_GET(isp_header_ptr) ((IspAddr)(((isp_header_ptr)->_data[0] & 0x1f)))
#define ISP_HEADER_DEST_ADDRESS_SET(isp_header_ptr, dest_address) ((isp_header_ptr)->_data[0] =  \
                                                                       (CsrUint8)(((isp_header_ptr)->_data[0] & ~0x1f) | (((dest_address)) & 0x1f)))
#define ISP_HEADER_SRC_ADDRESS_GET(isp_header_ptr) ((IspAddr)((((isp_header_ptr)->_data[0] & 0xe0) >> 5) |  \
                                                              (((isp_header_ptr)->_data[1] & 0x3) << (8 - 5))))
#define ISP_HEADER_SRC_ADDRESS_SET(isp_header_ptr, src_address) do { \
        (isp_header_ptr)->_data[0] = (CsrUint8)(((isp_header_ptr)->_data[0] & ~0xe0) | (((src_address) << 5) & 0xe0)); \
        (isp_header_ptr)->_data[1] = (CsrUint8)(((isp_header_ptr)->_data[1] & ~0x3) | (((src_address) >> (8 - 5)) & 0x3)); } while (0)
#define ISP_HEADER_DEST_PORT_GET(isp_header_ptr) ((IspPortMappingEnum)(((isp_header_ptr)->_data[1] & 0x7c) >> 2))
#define ISP_HEADER_DEST_PORT_SET(isp_header_ptr, dest_port) ((isp_header_ptr)->_data[1] =  \
                                                                 (CsrUint8)(((isp_header_ptr)->_data[1] & ~0x7c) | (((dest_port) << 2) & 0x7c)))
#define ISP_HEADER_E_GET(isp_header_ptr) ((((isp_header_ptr)->_data[1] & 0x80) >> 7))
#define ISP_HEADER_E_SET(isp_header_ptr, e) ((isp_header_ptr)->_data[1] =  \
                                                 (CsrUint8)(((isp_header_ptr)->_data[1] & ~0x80) | (((e) << 7) & 0x80)))
#define ISP_HEADER_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define ISP_HEADER_CREATE(dest_address, src_address, dest_port, E) \
    (CsrUint8)(((dest_address)) & 0x1f) | \
    (CsrUint8)(((src_address) << 5) & 0xe0), \
    (CsrUint8)(((src_address) >> (8 - 5)) & 0x3) | \
    (CsrUint8)(((dest_port) << 2) & 0x7c) | \
    (CsrUint8)(((E) << 7) & 0x80)
#define ISP_HEADER_PACK(isp_header_ptr, dest_address, src_address, dest_port, E) \
    do { \
        (isp_header_ptr)->_data[0] = (CsrUint8)((CsrUint8)(((dest_address)) & 0x1f) | \
                                                (CsrUint8)(((src_address) << 5) & 0xe0)); \
        (isp_header_ptr)->_data[1] = (CsrUint8)((((src_address) >> (8 - 5)) & 0x3) | \
                                                (CsrUint8)(((dest_port) << 2) & 0x7c) | \
                                                (CsrUint8)(((E) << 7) & 0x80)); \
    } while (0)


/*******************************************************************************

  NAME
    isp_extended_header

  DESCRIPTION
    ISP Header optional second word

  MEMBERS
    normal_header - First header word
    src_port      - source port
    Spare         -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrIspExtendedHeader;

/* The following macros take ISP_EXTENDED_HEADER *isp_extended_header_ptr */
#define ISP_EXTENDED_HEADER_NORMAL_HEADER_BYTE_OFFSET (0)
#define ISP_EXTENDED_HEADER_NORMAL_HEADER_GET(isp_extended_header_ptr, normal_header_ptr) do {  \
        (normal_header_ptr)->_data[0] = (isp_extended_header_ptr)->_data[0]; \
        (normal_header_ptr)->_data[1] = (isp_extended_header_ptr)->_data[1]; } while (0)
#define ISP_EXTENDED_HEADER_NORMAL_HEADER_SET(isp_extended_header_ptr, normal_header_ptr) do {  \
        (isp_extended_header_ptr)->_data[0] = (normal_header_ptr)->_data[0]; \
        (isp_extended_header_ptr)->_data[1] = (normal_header_ptr)->_data[1]; } while (0)
#define ISP_EXTENDED_HEADER_SRC_PORT_BYTE_OFFSET (2)
#define ISP_EXTENDED_HEADER_SRC_PORT_GET(isp_extended_header_ptr) ((((isp_extended_header_ptr)->_data[2] & 0x1f)))
#define ISP_EXTENDED_HEADER_SRC_PORT_SET(isp_extended_header_ptr, src_port) ((isp_extended_header_ptr)->_data[2] =  \
                                                                                 (CsrUint8)(((isp_extended_header_ptr)->_data[2] & ~0x1f) | (((src_port)) & 0x1f)))
#define ISP_EXTENDED_HEADER_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define ISP_EXTENDED_HEADER_CREATE(normal_header, src_port) \
    (CsrUint8), \
    (CsrUint8)(((src_port)) & 0x1f), \
    (CsrUint8)0
#define ISP_EXTENDED_HEADER_PACK(isp_extended_header_ptr, normal_header_ptr, src_port) \
    do { \
        (isp_extended_header_ptr)->_data[0] = (CsrUint8)((normal_header_ptr)->_data[0]); \
        (isp_extended_header_ptr)->_data[1] = (CsrUint8)((normal_header_ptr)->_data[1]); \
        (isp_extended_header_ptr)->_data[2] = (CsrUint8)((CsrUint8)(((src_port)) & 0x1f)); \
        (isp_extended_header_ptr)->_data[3] = (0); \
    } while (0)


#ifdef __cplusplus
}
#endif

#endif /* ISP_PRIM_H__ */
