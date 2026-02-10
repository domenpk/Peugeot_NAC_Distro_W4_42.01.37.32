#ifndef CSR_LIB_H__
#define CSR_LIB_H__
/*****************************************************************************

            Copyright (c) 2015 The Linux Foundation.All rights reserved.


            Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

            NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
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
*****************************************************************************/

#include "csr_synergy.h"
#include "csr_types.h"
#include "csr_prim_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    CsrPrim type;
} CsrMessage;

/*----------------------------------------------------------------------------*
 *  CsrMessage_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessage
 *
 *----------------------------------------------------------------------------*/
CsrMessage *CsrMessage_struct(CsrUint16 primtype, CsrUint16 msgtype);

typedef struct
{
    CsrPrim  type;
    CsrUint8 value;
} CsrMessageCsrUint8;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint8_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint8
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint8 *CsrMessageCsrUint8_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint8 value);

typedef struct
{
    CsrPrim   type;
    CsrUint16 value;
} CsrMessageCsrUint16;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint16_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint16
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint16 *CsrMessageCsrUint16_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint16 value);

typedef struct
{
    CsrPrim   type;
    CsrUint16 value1;
    CsrUint8  value2;
} CsrMessageCsrUint16CsrUint8;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint16CsrUint8_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint16CsrUint8
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint16CsrUint8 *CsrMessageCsrUint16CsrUint8_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint16 value1, CsrUint8 value2);

typedef struct
{
    CsrPrim   type;
    CsrUint16 value1;
    CsrUint16 value2;
} CsrMessageCsrUint16CsrUint16;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint16CsrUint16_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint16CsrUint16
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint16CsrUint16 *CsrMessageCsrUint16CsrUint16_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint16 value1, CsrUint16 value2);

typedef struct
{
    CsrPrim   type;
    CsrUint16 value1;
    CsrUint32 value2;
} CsrMessageCsrUint16CsrUint32;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint16_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint16
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint16CsrUint32 *CsrMessageCsrUint16CsrUint32_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint16 value1, CsrUint32 value2);

typedef struct
{
    CsrPrim        type;
    CsrUint16      value1;
    CsrCharString *value2;
} CsrMessageCsrUint16CsrCharString;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint16CsrCharString_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint16CsrCharString
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint16CsrCharString *CsrMessageCsrUint16CsrCharString_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint16 value1, CsrCharString *value2);

typedef struct
{
    CsrPrim   type;
    CsrUint32 value;
} CsrMessageCsrUint32;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint32_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint32
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint32 *CsrMessageCsrUint32_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint32 value);

typedef struct
{
    CsrPrim   type;
    CsrUint32 value1;
    CsrUint16 value2;
} CsrMessageCsrUint32CsrUint16;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint32CsrUint16_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint32CsrUint16
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint32CsrUint16 *CsrMessageCsrUint32CsrUint16_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint32 value1, CsrUint32 value2);

typedef struct
{
    CsrPrim        type;
    CsrUint32      value1;
    CsrCharString *value2;
} CsrMessageCsrUint32CsrCharString;

/*----------------------------------------------------------------------------*
 *  CsrMessageCsrUint32CsrCharString_struct
 *
 *  DESCRIPTION
 *      Generic message creator.
 *      Allocates and fills in a message with the signature CsrMessageCsrUint32CsrCharString
 *
 *----------------------------------------------------------------------------*/
CsrMessageCsrUint32CsrCharString *CsrMessageCsrUint32CsrCharString_struct(CsrUint16 primtype, CsrUint16 msgtype, CsrUint32 value1, CsrCharString *value2);

#ifdef __cplusplus
}
#endif

#endif /* CSR_LIB_H__ */
