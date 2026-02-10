#ifndef CSR_ABCSP_CONFIG_TIMER_H__
#define CSR_ABCSP_CONFIG_TIMER_H__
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

/****************************************************************************
 * NAMES
 *      ABCSP_START_BCSP_TIMER  -  start the bcsp ack timeout timer
 *      ABCSP_START_TSHY_TIMER  -  start the bcsp-le tshy timer
 *      ABCSP_START_TCONF_TIMER  -  start the bcsp-le tconf timer
 *
 * SYNOPSES
 *      void ABCSP_START_BCSP_TIMER(void);
 *      void ABCSP_START_TSHY_TIMER(void);
 *      void ABCSP_START_TCONF_TIMER(void);
 *
 * FUNCTIONS
 *      These three functions each schedule a timed event.  Each
 *      event catcher is "void fn(void)".
 *
 *          The BCSP timer requires a call to CsrAbcspBcspTimedEvent();
 *
 *          The TSHY timer requires a call to CsrAbcspTshyTimedEvent();
 *
 *          The TCONF timer requires a call to CsrAbcspTconfTimedEvent();
 *
 *      The timers' periods are configurable items, and are set in the
 *      external environment:
 *
 *          The BCSP (Ttimeout) timer is normally set to 0.25s.
 *
 *          The BCSP Link Establishment Tshy timer is normally set to 0.25s.
 *
 *          The BCSP Link Establishment Tconf timer is normally set to 0.25s.
 *
 *      The ABCSP_CANCEL_*_TIMER() functions each cancel the corresponding
 *      timer.
 *
 *  The ABCSP_START_TSHY_TIMER() and ABCSP_START_TCONF_TIMER() timers are
 *  not used at the same time.
 */
void CsrAbcspStartBcspTimer(abcsp *_this);
void CsrAbcspStartTshyTimer(abcsp *_this);
void CsrAbcspStartTconfTimer(abcsp *_this);
#define ABCSP_START_BCSP_TIMER(n)    CsrAbcspStartBcspTimer(n)
#define ABCSP_START_TSHY_TIMER(n)    CsrAbcspStartTshyTimer(n)
#define ABCSP_START_TCONF_TIMER(n)    CsrAbcspStartTconfTimer(n)

/****************************************************************************
 * NAMES
 *      ABCSP_CANCEL_BCSP_TIMER  -  cancel the bcsp ack timeout timer
 *      ABCSP_CANCEL_TSHY_TIMER  -  cancel the bcsp-le tshy timer
 *      ABCSP_CANCEL_TCONF_TIMER  -  cancel the bcsp-le tconf timer
 *
 * SYNOPSES
 *      void ABCSP_CANCEL_BCSP_TIMER(void);
 *      void ABCSP_CANCEL_TSHY_TIMER(void);
 *      void ABCSP_CANCEL_TCONF_TIMER(void);
 *
 * FUNCTIONS
 *      Each function prevents its timed event from occurring, if possible.
 *
 *      It is acceptable to call one of these cancel functions if the
 *      corresponding timer isn't running.
 */
void CsrAbcspCancelBcspTimer(abcsp *_this);
void CsrAbcspCancelTshyTimer(abcsp *_this);
void CsrAbcspCancelTconfTimer(abcsp *_this);
#define ABCSP_CANCEL_BCSP_TIMER(n)    CsrAbcspCancelBcspTimer(n)
#define ABCSP_CANCEL_TSHY_TIMER(n)    CsrAbcspCancelTshyTimer(n)
#define ABCSP_CANCEL_TCONF_TIMER(n)    CsrAbcspCancelTconfTimer(n)

#ifdef __cplusplus
}
#endif

#endif
