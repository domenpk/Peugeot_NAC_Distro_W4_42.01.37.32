#ifndef CSR_ABCSP_CONFIG_LE_H__
#define CSR_ABCSP_CONFIG_LE_H__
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

#ifdef __cplusplus
extern "C" {
#endif

/* If this is #defined then the host uses the "passive-start" option.  This
 * is very unlikely to be of value.  There are systems where it makes sense to
 * use passive-start on the bc01 (e.g., the laptop which crashed if the bc01
 * sent any messages into its UART while Windows was booting), but the reverse
 * is unlikely.  A BCSP link must not use passive start on both sides of the
 * connection. */

/* #define      ABCSP_USE_BCSP_LE_PASSIVE_START */


/* If this is #defined then the host uses the old-style of BCSP Link
 * Establishment, described in CSR internal document bc01-s-010f.  Otherwise the
 * host uses the newer protocol, described in bc01-s-010g.  Further notes on the
 * two versions of the protocol are given in le.c.
 *
 * This should be left un#defined unless the CSR chip is using a very old build
 * (before beta-10.X - approx March 2001). */

/* #define      ABCSP_USE_OLD_BCSP_LE */


/* This #define is ignored unless ABCSP_USE_OLD_BCSP_LE is #defined.
 *
 * The maximum number of times the state machine will ask the peer if it
 * supports the ability to detect that the peer has restarted.  This can
 * normally be kept quite low - it only comes into play when the BCSP link is
 * established and flowing (choke has been removed).  The value is only more
 * than 1 to overcome the indeterminacy of using an unreliable BCSP channel.
 * Setting this to zero disables this feature - BCSP-LE never enters state
 * "garrulous." */

#define ABCSP_USE_BCSP_LE_CONF_CNT_LIMIT (4)

#ifdef __cplusplus
}
#endif

#endif
