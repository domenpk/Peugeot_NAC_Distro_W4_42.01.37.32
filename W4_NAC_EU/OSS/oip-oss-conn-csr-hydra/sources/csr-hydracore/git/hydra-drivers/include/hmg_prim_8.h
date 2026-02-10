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

#ifndef HMG_PRIM_H__
#define HMG_PRIM_H__

#include <csr_types.h>


#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************

  NAME
    Hmg_Frame_Type

  DESCRIPTION

 VALUES
    S     -
    Spare -
    UI    -
    I     -

*******************************************************************************/
typedef unsigned int CsrHmgFrameType;
#define CSR_HMG_FRAME_TYPE_S ((CsrHmgFrameType) 0)
#define CSR_HMG_FRAME_TYPE_SPARE ((CsrHmgFrameType) 1)
#define CSR_HMG_FRAME_TYPE_UI ((CsrHmgFrameType) 2)
#define CSR_HMG_FRAME_TYPE_I ((CsrHmgFrameType) 3)

/*******************************************************************************

  NAME
    hmg_command_enum

  DESCRIPTION

 VALUES
    SABM -
    UA   -
    DISC -
    DM   -
    RR   -
    RNR  -
    REJ  -

*******************************************************************************/
typedef unsigned int CsrHmgCommandEnum;
#define CSR_HMG_COMMAND_ENUM_SABM ((CsrHmgCommandEnum) 0)
#define CSR_HMG_COMMAND_ENUM_UA ((CsrHmgCommandEnum) 1)
#define CSR_HMG_COMMAND_ENUM_DISC ((CsrHmgCommandEnum) 2)
#define CSR_HMG_COMMAND_ENUM_DM ((CsrHmgCommandEnum) 3)
#define CSR_HMG_COMMAND_ENUM_RR ((CsrHmgCommandEnum) 4)
#define CSR_HMG_COMMAND_ENUM_RNR ((CsrHmgCommandEnum) 5)
#define CSR_HMG_COMMAND_ENUM_REJ ((CsrHmgCommandEnum) 6)


#define HMG_PRIM_8_ANY_SIZE 1

/*******************************************************************************

  NAME
    Hmg_Var_Len_Array_16

  DESCRIPTION

  MEMBERS
    Elements -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[HMG_PRIM_8_ANY_SIZE];
} CsrHmgVarLenArray_16;


/*******************************************************************************

  NAME
    hmg_i_frame_header

  DESCRIPTION

  MEMBERS
    frame_type -
    Ns         -
    Nr         -
    S          -
    M          -
    spare      -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrHmgIFrameHeader;

/* The following macros take HMG_I_FRAME_HEADER *hmg_i_frame_header_ptr */
#define HMG_I_FRAME_HEADER_FRAME_TYPE_BYTE_OFFSET (0)
#define HMG_I_FRAME_HEADER_FRAME_TYPE_GET(hmg_i_frame_header_ptr) ((CsrHmgFrameType)(((hmg_i_frame_header_ptr)->_data[0] & 0x3)))
#define HMG_I_FRAME_HEADER_FRAME_TYPE_SET(hmg_i_frame_header_ptr, frame_type) ((hmg_i_frame_header_ptr)->_data[0] =  \
                                                                                   (CsrUint8)(((hmg_i_frame_header_ptr)->_data[0] & ~0x3) | (((frame_type)) & 0x3)))
#define HMG_I_FRAME_HEADER_NS_GET(hmg_i_frame_header_ptr) ((((hmg_i_frame_header_ptr)->_data[0] & 0x1c) >> 2))
#define HMG_I_FRAME_HEADER_NS_SET(hmg_i_frame_header_ptr, ns) ((hmg_i_frame_header_ptr)->_data[0] =  \
                                                                   (CsrUint8)(((hmg_i_frame_header_ptr)->_data[0] & ~0x1c) | (((ns) << 2) & 0x1c)))
#define HMG_I_FRAME_HEADER_NR_GET(hmg_i_frame_header_ptr) ((((hmg_i_frame_header_ptr)->_data[0] & 0xe0) >> 5))
#define HMG_I_FRAME_HEADER_NR_SET(hmg_i_frame_header_ptr, nr) ((hmg_i_frame_header_ptr)->_data[0] =  \
                                                                   (CsrUint8)(((hmg_i_frame_header_ptr)->_data[0] & ~0xe0) | (((nr) << 5) & 0xe0)))
#define HMG_I_FRAME_HEADER_S_BYTE_OFFSET (1)
#define HMG_I_FRAME_HEADER_S_GET(hmg_i_frame_header_ptr) ((((hmg_i_frame_header_ptr)->_data[1] & 0x1)))
#define HMG_I_FRAME_HEADER_S_SET(hmg_i_frame_header_ptr, s) ((hmg_i_frame_header_ptr)->_data[1] =  \
                                                                 (CsrUint8)(((hmg_i_frame_header_ptr)->_data[1] & ~0x1) | (((s)) & 0x1)))
#define HMG_I_FRAME_HEADER_M_GET(hmg_i_frame_header_ptr) ((((hmg_i_frame_header_ptr)->_data[1] & 0x2) >> 1))
#define HMG_I_FRAME_HEADER_M_SET(hmg_i_frame_header_ptr, m) ((hmg_i_frame_header_ptr)->_data[1] =  \
                                                                 (CsrUint8)(((hmg_i_frame_header_ptr)->_data[1] & ~0x2) | (((m) << 1) & 0x2)))
#define HMG_I_FRAME_HEADER_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define HMG_I_FRAME_HEADER_CREATE(frame_type, Ns, Nr, S, M) \
    (CsrUint8)(((frame_type)) & 0x3) | \
    (CsrUint8)(((Ns) << 2) & 0x1c) | \
    (CsrUint8)(((Nr) << 5) & 0xe0), \
    (CsrUint8)(((S)) & 0x1) | \
    (CsrUint8)(((M) << 1) & 0x2)
#define HMG_I_FRAME_HEADER_PACK(hmg_i_frame_header_ptr, frame_type, Ns, Nr, S, M) \
    do { \
        (hmg_i_frame_header_ptr)->_data[0] = (CsrUint8)((CsrUint8)(((frame_type)) & 0x3) | \
                                                        (CsrUint8)(((Ns) << 2) & 0x1c) | \
                                                        (CsrUint8)(((Nr) << 5) & 0xe0)); \
        (hmg_i_frame_header_ptr)->_data[1] = (CsrUint8)((CsrUint8)(((S)) & 0x1) | \
                                                        (CsrUint8)(((M) << 1) & 0x2)); \
    } while (0)


/*******************************************************************************

  NAME
    hmg_s_frame_header

  DESCRIPTION

  MEMBERS
    frame_type -
    Command    -
    Nr         -
    Param      -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrHmgSFrameHeader;

/* The following macros take HMG_S_FRAME_HEADER *hmg_s_frame_header_ptr */
#define HMG_S_FRAME_HEADER_FRAME_TYPE_BYTE_OFFSET (0)
#define HMG_S_FRAME_HEADER_FRAME_TYPE_GET(hmg_s_frame_header_ptr) ((CsrHmgFrameType)(((hmg_s_frame_header_ptr)->_data[0] & 0x3)))
#define HMG_S_FRAME_HEADER_FRAME_TYPE_SET(hmg_s_frame_header_ptr, frame_type) ((hmg_s_frame_header_ptr)->_data[0] =  \
                                                                                   (CsrUint8)(((hmg_s_frame_header_ptr)->_data[0] & ~0x3) | (((frame_type)) & 0x3)))
#define HMG_S_FRAME_HEADER_COMMAND_GET(hmg_s_frame_header_ptr) ((CsrHmgCommandEnum)(((hmg_s_frame_header_ptr)->_data[0] & 0x1c) >> 2))
#define HMG_S_FRAME_HEADER_COMMAND_SET(hmg_s_frame_header_ptr, command) ((hmg_s_frame_header_ptr)->_data[0] =  \
                                                                             (CsrUint8)(((hmg_s_frame_header_ptr)->_data[0] & ~0x1c) | (((command) << 2) & 0x1c)))
#define HMG_S_FRAME_HEADER_NR_GET(hmg_s_frame_header_ptr) ((((hmg_s_frame_header_ptr)->_data[0] & 0xe0) >> 5))
#define HMG_S_FRAME_HEADER_NR_SET(hmg_s_frame_header_ptr, nr) ((hmg_s_frame_header_ptr)->_data[0] =  \
                                                                   (CsrUint8)(((hmg_s_frame_header_ptr)->_data[0] & ~0xe0) | (((nr) << 5) & 0xe0)))
#define HMG_S_FRAME_HEADER_PARAM_BYTE_OFFSET (1)
#define HMG_S_FRAME_HEADER_PARAM_GET(hmg_s_frame_header_ptr) ((hmg_s_frame_header_ptr)->_data[1])
#define HMG_S_FRAME_HEADER_PARAM_SET(hmg_s_frame_header_ptr, param) ((hmg_s_frame_header_ptr)->_data[1] = (CsrUint8)(param))
#define HMG_S_FRAME_HEADER_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define HMG_S_FRAME_HEADER_CREATE(frame_type, Command, Nr, Param) \
    (CsrUint8)(((frame_type)) & 0x3) | \
    (CsrUint8)(((Command) << 2) & 0x1c) | \
    (CsrUint8)(((Nr) << 5) & 0xe0), \
    (CsrUint8)(Param)
#define HMG_S_FRAME_HEADER_PACK(hmg_s_frame_header_ptr, frame_type, Command, Nr, Param) \
    do { \
        (hmg_s_frame_header_ptr)->_data[0] = (CsrUint8)((CsrUint8)(((frame_type)) & 0x3) | \
                                                        (CsrUint8)(((Command) << 2) & 0x1c) | \
                                                        (CsrUint8)(((Nr) << 5) & 0xe0)); \
        (hmg_s_frame_header_ptr)->_data[1] = (CsrUint8)((CsrUint8)(Param)); \
    } while (0)


/*******************************************************************************

  NAME
    hmg_sabm_ua_params

  DESCRIPTION

  MEMBERS
    down_length -
    up_length   -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrHmgSabmUaParams;

/* The following macros take HMG_SABM_UA_PARAMS *hmg_sabm_ua_params_ptr */
#define HMG_SABM_UA_PARAMS_DOWN_LENGTH_BYTE_OFFSET (0)
#define HMG_SABM_UA_PARAMS_DOWN_LENGTH_GET(hmg_sabm_ua_params_ptr) ((hmg_sabm_ua_params_ptr)->_data[0])
#define HMG_SABM_UA_PARAMS_DOWN_LENGTH_SET(hmg_sabm_ua_params_ptr, down_length) ((hmg_sabm_ua_params_ptr)->_data[0] = (CsrUint8)(down_length))
#define HMG_SABM_UA_PARAMS_UP_LENGTH_BYTE_OFFSET (1)
#define HMG_SABM_UA_PARAMS_UP_LENGTH_GET(hmg_sabm_ua_params_ptr) ((hmg_sabm_ua_params_ptr)->_data[1])
#define HMG_SABM_UA_PARAMS_UP_LENGTH_SET(hmg_sabm_ua_params_ptr, up_length) ((hmg_sabm_ua_params_ptr)->_data[1] = (CsrUint8)(up_length))
#define HMG_SABM_UA_PARAMS_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define HMG_SABM_UA_PARAMS_CREATE(down_length, up_length) \
    (CsrUint8)(down_length), \
    (CsrUint8)(up_length)
#define HMG_SABM_UA_PARAMS_PACK(hmg_sabm_ua_params_ptr, down_length, up_length) \
    do { \
        (hmg_sabm_ua_params_ptr)->_data[0] = (CsrUint8)((CsrUint8)(down_length)); \
        (hmg_sabm_ua_params_ptr)->_data[1] = (CsrUint8)((CsrUint8)(up_length)); \
    } while (0)


/*******************************************************************************

  NAME
    hmg_i_frame

  DESCRIPTION

  MEMBERS
    header  -
    payload -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrHmgIFrame;

/* The following macros take HMG_I_FRAME *hmg_i_frame_ptr */
#define HMG_I_FRAME_HEADER_BYTE_OFFSET (0)
#define HMG_I_FRAME_HEADER_GET(hmg_i_frame_ptr, header_ptr) do {  \
        (header_ptr)->_data[0] = (hmg_i_frame_ptr)->_data[0]; \
        (header_ptr)->_data[1] = (hmg_i_frame_ptr)->_data[1]; } while (0)
#define HMG_I_FRAME_HEADER_SET(hmg_i_frame_ptr, header_ptr) do {  \
        (hmg_i_frame_ptr)->_data[0] = (header_ptr)->_data[0]; \
        (hmg_i_frame_ptr)->_data[1] = (header_ptr)->_data[1]; } while (0)
#define HMG_I_FRAME_PAYLOAD_BYTE_OFFSET (2)
#define HMG_I_FRAME_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define HMG_I_FRAME_CREATE(header) \
    (CsrUint8)
#define HMG_I_FRAME_PACK(hmg_i_frame_ptr, header_ptr) \
    do { \
        (hmg_i_frame_ptr)->_data[0] = (CsrUint8)((header_ptr)->_data[0]); \
        (hmg_i_frame_ptr)->_data[1] = (CsrUint8)((header_ptr)->_data[1]); \
    } while (0)


/*******************************************************************************

  NAME
    hmg_s_frame

  DESCRIPTION

  MEMBERS
    header       -
    payload      -
    payloadrnr   -
    payloadsabm  -
    payloadrr    -
    payloaddm    -
    payloadua    -
    payloaddisc  -
    payloadrej   -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrHmgSFrame;

/* The following macros take HMG_S_FRAME *hmg_s_frame_ptr */
#define HMG_S_FRAME_HEADER_BYTE_OFFSET (0)
#define HMG_S_FRAME_HEADER_GET(hmg_s_frame_ptr, header_ptr) do {  \
        (header_ptr)->_data[0] = (hmg_s_frame_ptr)->_data[0]; \
        (header_ptr)->_data[1] = (hmg_s_frame_ptr)->_data[1]; } while (0)
#define HMG_S_FRAME_HEADER_SET(hmg_s_frame_ptr, header_ptr) do {  \
        (hmg_s_frame_ptr)->_data[0] = (header_ptr)->_data[0]; \
        (hmg_s_frame_ptr)->_data[1] = (header_ptr)->_data[1]; } while (0)
#define HMG_S_FRAME_PAYLOAD_BYTE_OFFSET (2)
#define HMG_S_FRAME_PAYLOAD_GET(hmg_s_frame_ptr, payload_ptr) do {  \
        (payload_ptr)->_data[0] = (hmg_s_frame_ptr)->_data[2]; \
        (payload_ptr)->_data[1] = (hmg_s_frame_ptr)->_data[3]; } while (0)
#define HMG_S_FRAME_PAYLOAD_SET(hmg_s_frame_ptr, payload_ptr) do {  \
        (hmg_s_frame_ptr)->_data[2] = (payload_ptr)->_data[0]; \
        (hmg_s_frame_ptr)->_data[3] = (payload_ptr)->_data[1]; } while (0)
#define HMG_S_FRAME_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define HMG_S_FRAME_CREATE(header, payload) \
    (CsrUint8), \
    (CsrUint8)
#define HMG_S_FRAME_PACK(hmg_s_frame_ptr, header_ptr, payload_ptr) \
    do { \
        (hmg_s_frame_ptr)->_data[0] = (CsrUint8)((header_ptr)->_data[0]); \
        (hmg_s_frame_ptr)->_data[1] = (CsrUint8)((header_ptr)->_data[1]); \
        (hmg_s_frame_ptr)->_data[2] = (CsrUint8)((payload_ptr)->_data[0]); \
        (hmg_s_frame_ptr)->_data[3] = (CsrUint8)((payload_ptr)->_data[1]); \
    } while (0)


#ifdef __cplusplus
}
#endif

#endif /* HMG_PRIM_H__ */
