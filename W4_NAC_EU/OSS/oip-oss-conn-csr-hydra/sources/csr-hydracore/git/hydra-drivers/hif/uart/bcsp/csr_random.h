#ifndef CSR_RANDOM_H__
#define CSR_RANDOM_H__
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

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 *
 *  NAME
 *      CsrRandomSeed
 *
 *  DESCRIPTION
 *      Return a seeded state for use as argument to CsrRandom. The seed may be
 *      based on the current time, so care must be taken to place this call at a
 *      strategic location that is likely to be triggered at a semi-random time.
 *
 *  RETURNS
 *      A seeded state for use as argument to CsrRandom. May be NULL depending
 *      on the implementation. Must be freed by CsrPmemFree after use.
 *
 *******************************************************************************/
void *CsrRandomSeed(void);

/*******************************************************************************
 *
 *  NAME
 *      CsrRandom
 *
 *  DESCRIPTION
 *      Return a random number (uniform distribution). Before calling this
 *      function a seeded state must be obtained by calling CsrRandomSeed. The
 *      return value from CsrRandomSeed is passed as argument to CsrRandom any
 *      number of times to receive a sequence of random numbers. When no more
 *      random numbers are needed, the state is freed by a call to CsrPmemFree.
 *
 *  PARAMETERS
 *      randomState - The seeded state returned by CsrRandomSeed.
 *
 *  RETURNS
 *      A random number (uniform distribution)
 *
 *******************************************************************************/
CsrUint32 CsrRandom(void *randomState);

#ifdef __cplusplus
}
#endif

#endif
