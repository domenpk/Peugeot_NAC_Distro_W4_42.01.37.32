#ifndef CSR_ABCSP_CRC_H__
#define CSR_ABCSP_CRC_H__
/*****************************************************************************
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *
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
 *****************************************************************************/

#include "csr_types.h"
#include "csr_abcsp.h"

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
 * NAME
 *      CsrAbcspCrcInit  -  initialise the crc calculator
 *
 * FUNCTION
 *      Write an initial value (0xffff) into *crc.
 */

void CsrAbcspCrcInit(CsrUint16 *crc);


/****************************************************************************
 * NAME
 *      CsrAbcspCrcUpdate  -  update crc with next data byte
 *
 * FUNCTION
 *      Updates the cyclic redundancy check value held in *crc with the
 *      next "len" data byte in the current sequence pointed to by "block"
 */

void CsrAbcspCrcUpdate(CsrUint16 *crc, const CsrUint8 *block, CsrUint32 len);


/****************************************************************************
 * NAME
 *      CsrAbcspCrcReverse  -  translate crc into big-endian number
 *
 * RETURNS
 *      A bit reversed version of crc.
 */

CsrUint16 CsrAbcspCrcReverse(CsrUint16 crc);


/****************************************************************************
 * NAME
 *      CsrAbcspCrcBlock  -  calculate a CRC over a block of data
 *
 * RETURNS
 *  A crc the correct way round (no need to call CsrAbcspCrcReverse()).
 */

CsrUint16 CsrAbcspCrcBlock(const CsrUint8 *block, CsrUint32 len);

#ifdef __cplusplus
}
#endif

#endif
