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

#ifndef SYSTEM_PRIM_H__
#define SYSTEM_PRIM_H__

#include <csr_types.h>


#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************

  NAME
    SYSTEM_SUBSYSTEM_TYPE

  DESCRIPTION
    Hardware independent subsystem type

 VALUES
    CURATOR - Curator
    BT      - Bluetooth
    WLAN    - Wireless LAN
    AUDIO   - FM/Audio
    GNSS    - GNSS
    NFC     - NFC
    JANITOR - Janitor
    APP     - Application

*******************************************************************************/
typedef unsigned int CsrSystemSubsystemType;
#define CSR_SYSTEM_SUBSYSTEM_TYPE_CURATOR ((CsrSystemSubsystemType) 0x0000)
#define CSR_SYSTEM_SUBSYSTEM_TYPE_BT ((CsrSystemSubsystemType) 0x0001)
#define CSR_SYSTEM_SUBSYSTEM_TYPE_WLAN ((CsrSystemSubsystemType) 0x0002)
#define CSR_SYSTEM_SUBSYSTEM_TYPE_AUDIO ((CsrSystemSubsystemType) 0x0003)
#define CSR_SYSTEM_SUBSYSTEM_TYPE_GNSS ((CsrSystemSubsystemType) 0x0004)
#define CSR_SYSTEM_SUBSYSTEM_TYPE_NFC ((CsrSystemSubsystemType) 0x0005)
#define CSR_SYSTEM_SUBSYSTEM_TYPE_JANITOR ((CsrSystemSubsystemType) 0x0006)
#define CSR_SYSTEM_SUBSYSTEM_TYPE_APP ((CsrSystemSubsystemType) 0x0007)


#define SYSTEM_PRIM_8_ANY_SIZE 1


#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_PRIM_H__ */
