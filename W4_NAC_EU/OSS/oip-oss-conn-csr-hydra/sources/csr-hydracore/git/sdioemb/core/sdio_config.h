/*
 * Compile time configuration defaults.
 *
 * Copyright (c) 2007-2015 The Linux Foundation. All rights reserved.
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
#ifndef _SDIOEMB_CONFIG_H
#define _SDIOEMB_CONFIG_H

/**
 * @defgroup config Compile-time configuration
 *
 * Various compile time options are set with \#define's.  These may be
 * overridden by providing appropriate compiler options (e.g., with
 * gcc's -D option).
 *
 * Defaults are provided in sdio_config.h.
 *
 *@{
 */

/**
 * @def SDIOEMB_SLOTS_MAX
 *
 * Maximum number of SDIO slots that may be registered with the core.
 */
#ifndef SDIOEMB_SLOTS_MAX
#  define SDIOEMB_SLOTS_MAX 8
#endif

/**
 * @def SDIOEMB_FDRIVERS_MAX
 *
 * Maxium number of function drivers that may be registered with the
 * core.
 */
#ifndef SDIOEMB_FDRIVERS_MAX
#  define SDIOEMB_FDRIVERS_MAX 4
#endif

/**
 * @def SDIOEMB_FDEVS_MAX
 *
 * Maximum number of functions supported by the core.
 */
#ifndef SDIOEMB_FDEVS_MAX
#  define SDIOEMB_FDEVS_MAX 16
#endif

/**
 * @def SDIOEMB_CARD_INIT_RETRY_MAX
 *
 * Maximum number of times to try to initialize a card.
 */
#ifndef SDIOEMB_CARD_INIT_RETRY_MAX
#  define SDIOEMB_CARD_INIT_RETRY_MAX 3
#endif

/**
 * @def SDIOEMB_CARD_READY_TIMEOUT_MS
 *
 * Time (in ms) to wait for the card to become ready during the
 * initialization sequence.
 */
#ifndef SDIOEMB_CARD_READY_TIMEOUT_MS
#  define SDIOEMB_CARD_READY_TIMEOUT_MS 100
#endif

/**
 * @def SDIOEMB_CARD_IS_REMOVABLE
 *
 * Non-zero if the card is removable, zero if the card is always
 * inserted (e.g., it's wired directly to the SD host controller).
 *
 * A thread is used when detecting removable cards.
 */
#ifndef SDIOEMB_CARD_IS_REMOVABLE
#  define SDIOEMB_CARD_IS_REMOVABLE 1
#endif

/**
 * @def SDIOEMB_CSPI_REG_PADDING
 *
 * Amount of CSPI register padding in octets. The default of 0 should
 * be fine for all chips and bus speeds less than 25 MHz.
 */
#ifndef SDIOEMB_CSPI_REG_PADDING
#  define SDIOEMB_CSPI_REG_PADDING 1
#endif

/**
 * @def SDIOEMB_CSPI_BURST_PADDING
 *
 * Amount of CSPI burst padding in octets. The default of 2 should be
 * fine for all chips and bus speeds less than 25 MHz.
 */
#ifndef SDIOEMB_CSPI_BURST_PADDING
#  define SDIOEMB_CSPI_BURST_PADDING 2
#endif

/*@}*/

#endif /* _SDIOEMB_CONFIG_H */
