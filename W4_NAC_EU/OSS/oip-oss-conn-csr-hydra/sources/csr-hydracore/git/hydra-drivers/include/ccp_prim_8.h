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

#ifndef CCP_PRIM_H__
#define CCP_PRIM_H__

#include <csr_types.h>


#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************

  NAME
    CCP_BIT_CONFIG

  DESCRIPTION
    Bit configuration definitions for reading data from chip hardware.  The
    POS values give the bit position; in general these are virtual bit
    positions to be interpreted by the Curator.  Values 0 to 255 inclusive
    are based on the bit information recorded in eFuse for the Amber chip,
    however the intention is that any changes to this information or use of
    an alternative to eFuse will be reflected by changes to code on the
    Curator and addition of new bit offsets, so that the current information
    will not change.  Hence the definitions here do not track changes to the
    digital database.  For more information see the documentation for the
    Curator module glob_bit_config. The LEN values give the number of bits
    for each configuration feature.

 VALUES
    CCP_BIT_CONFIG_POS_PMU_TRIM_DATA
                   - Trim value for PMU, needed by hardware
    CCP_BIT_CONFIG_LEN_REPORTED_VENDOR
                   -
    CCP_BIT_CONFIG_LEN_HSIC
                   -
    CCP_BIT_CONFIG_LEN_WLAN_HQREF_TRIM_VALID
                   -
    CCP_BIT_CONFIG_LEN_UART
                   -
    CCP_BIT_CONFIG_LEN_EEPROM_SUPPRESS_CLOCK
                   -
    CCP_BIT_CONFIG_LEN_DISABLE_BT_AND_AUDIO
                   -
    CCP_BIT_CONFIG_LEN_EEPROM_PMU_STARTUP_FORCE
                   -
    CCP_BIT_CONFIG_LEN_XTAL_DA_TRIM_VALID
                   -
    CCP_BIT_CONFIG_LEN_SDIO
                   -
    CCP_BIT_CONFIG_LEN_WAPI
                   -
    CCP_BIT_CONFIG_LEN_WIFI_5GHZ
                   -
    CCP_BIT_CONFIG_LEN_PMU_TRIM_VALID
                   -
    CCP_BIT_CONFIG_LEN_LPC_VALID
                   -
    CCP_BIT_CONFIG_LEN_EEPROM_SUPPRESS_LOAD
                   -
    CCP_BIT_CONFIG_POS_PACKAGE_VARIANT_MINOR
                   - Minor part of package variant. See document CS-213286-SP1
                     for details, and also the types starting
                     CCP_BIT_CONFIG_PACKAGE_MINOR_*
    CCP_BIT_CONFIG_POS_REPORTED_VENDOR
                   - The vendor of the chip to be reported by various
                     interfaces. If 0, the reported vendor is Samsung. If 1, the
                     reported vendor is CSR.
    CCP_BIT_CONFIG_POS_DISABLE_BT_AND_AUDIO
                   - Disable BT and Audio subsystems. 0 => they are enabled 1 =>
                     they are disabled (configures the chip as a WLAN-only part)
    CCP_BIT_CONFIG_POS_WLAN_HQREF_TRIM_VALID
                   - Flag that LDO_HQ_REF_DATA is valid. Note that this bit is
                     defined as 13 in some versions of the hardware interfaces.
                     It has been changed to match actual hardware usage.
    CCP_BIT_CONFIG_POS_LOT_CHAR_0
                   - Wafer lot character 0
    CCP_BIT_CONFIG_POS_PMU_TRIM_VALID
                   - Flag that PMU_TRIM_DATA and KA_TRIM_DATA are valid. Note
                     that this bit is defined as 12 in early versions of the
                     hardware interfaces and of this file.  It has been changed
                     to match actual hardware usage.
    CCP_BIT_CONFIG_POS_LOT_CHAR_1
                   - Wafer lot character 1
    CCP_BIT_CONFIG_POS_XTAL_DA_TRIM_VALID
                   - Flag that the XTAL_DA trim is valid.
    CCP_BIT_CONFIG_POS_LOT_CHAR_2
                   - Wafer lot character 2
    CCP_BIT_CONFIG_POS_LOT_CHAR_3
                   - Wafer lot character 3
    CCP_BIT_CONFIG_POS_LDO_HQ_REF_TRIM_DATA
                   - Maps to WLAN AD interface ana_sh_ctrl[4:1]
    CCP_BIT_CONFIG_POS_LOT_CHAR_4
                   - Wafer lot character 4
    CCP_BIT_CONFIG_POS_LOT_CHAR_5
                   - Wafer lot character 5
    CCP_BIT_CONFIG_POS_X_VAL
                   - X coordinate of die on wafer (CSP only)
    CCP_BIT_CONFIG_POS_Y_VAL
                   - Y coordinate of die on wafer (CSP only)
    CCP_BIT_CONFIG_POS_WAPI
                   - WiFi support for WAPI available
    CCP_BIT_CONFIG_POS_WIFI_5GHZ
                   - WiFi support for 5GHz mode available
    CCP_BIT_CONFIG_LEN_LPC_CONFIGURATION
                   -
    CCP_BIT_CONFIG_POS_XTAL_DA_CTRL_DATA
                   - Maps to xtal_aux XTAL_DA_CTRL[41:38]
    CCP_BIT_CONFIG_POS_BT_HQREF_TRIM_DATA
                   -
    CCP_BIT_CONFIG_POS_UART
                   - UART interface available
    CCP_BIT_CONFIG_POS_SDIO
                   - SDIO interface available
    CCP_BIT_CONFIG_POS_HSIC
                   - HSIC interface available
    CCP_BIT_CONFIG_LEN_PACKAGE_VARIANT_MAJOR
                   -
    CCP_BIT_CONFIG_LEN_LDO_HQ_REF_TRIM_DATA
                   -
    CCP_BIT_CONFIG_LEN_PACKAGE_VARIANT_MINOR
                   -
    CCP_BIT_CONFIG_LEN_KA_TRIM_DATA
                   -
    CCP_BIT_CONFIG_LEN_XTAL_DA_CTRL_DATA
                   -
    CCP_BIT_CONFIG_POS_LPC_CONFIGURATION
                   - Define type of LPC configuration to be used
    CCP_BIT_CONFIG_POS_LPC_VALID
                   - Indicate LPC configuration is valid
    CCP_BIT_CONFIG_POS_EEPROM_SUPPRESS_LOAD
                   - Suppresses Janitor code load from EEPROM.
    CCP_BIT_CONFIG_POS_EEPROM_SUPPRESS_CLOCK
                   - Suppresses debug clock during EEPROM load.
    CCP_BIT_CONFIG_POS_EEPROM_PMU_STARTUP_FORCE
                   - Force the PMU startup to run. If this bit is not set then
                     the use of PIO1 will control whether it is run. PIO1 = 0 =
                     run startup, PIO1 = 1 = skip startup.
    CCP_BIT_CONFIG_LEN_LOT_CHAR_0
                   -
    CCP_BIT_CONFIG_LEN_X_VAL
                   -
    CCP_BIT_CONFIG_LEN_PMU_TRIM_DATA
                   -
    CCP_BIT_CONFIG_LEN_LOT_CHAR_3
                   -
    CCP_BIT_CONFIG_LEN_BT_HQREF_TRIM_DATA
                   -
    CCP_BIT_CONFIG_LEN_LOT_CHAR_1
                   -
    CCP_BIT_CONFIG_LEN_LOT_CHAR_5
                   -
    CCP_BIT_CONFIG_LEN_Y_VAL
                   -
    CCP_BIT_CONFIG_LEN_LOT_CHAR_2
                   -
    CCP_BIT_CONFIG_POS_KA_TRIM_DATA
                   - Trim value for KA_TRIM register, needed by hardware
    CCP_BIT_CONFIG_LEN_LOT_CHAR_4
                   -
    CCP_BIT_CONFIG_LEN_WLAN_VCO_MIN_FREQ
                   -
    CCP_BIT_CONFIG_POS_WLAN_VCO_MIN_FREQ
                   - The minimum measured frequency of the WLAN VCO in 2MHz
                     multiples above 2750MHz. A value of 0 indicates not valid.
    CCP_BIT_CONFIG_POS_PACKAGE_VARIANT_MAJOR
                   - Major part of package variant. See document CS-213286-SP1
                     for details, and also the type
                     CCP_BIT_CONFIG_PACKAGE_MAJOR.

*******************************************************************************/
typedef CsrUint16 CsrCcpBitConfig;
#define CCP_BIT_CONFIG_POS_PMU_TRIM_DATA ((CsrCcpBitConfig) 0)
#define CCP_BIT_CONFIG_LEN_REPORTED_VENDOR ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_HSIC ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_WLAN_HQREF_TRIM_VALID ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_UART ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_EEPROM_SUPPRESS_CLOCK ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_DISABLE_BT_AND_AUDIO ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_EEPROM_PMU_STARTUP_FORCE ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_XTAL_DA_TRIM_VALID ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_SDIO ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_WAPI ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_WIFI_5GHZ ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_PMU_TRIM_VALID ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_LPC_VALID ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_EEPROM_SUPPRESS_LOAD ((CsrCcpBitConfig) 1)
#define CCP_BIT_CONFIG_LEN_LPC_CONFIGURATION ((CsrCcpBitConfig) 2)
#define CCP_BIT_CONFIG_LEN_PACKAGE_VARIANT_MAJOR ((CsrCcpBitConfig) 4)
#define CCP_BIT_CONFIG_LEN_LDO_HQ_REF_TRIM_DATA ((CsrCcpBitConfig) 4)
#define CCP_BIT_CONFIG_LEN_PACKAGE_VARIANT_MINOR ((CsrCcpBitConfig) 4)
#define CCP_BIT_CONFIG_LEN_KA_TRIM_DATA ((CsrCcpBitConfig) 4)
#define CCP_BIT_CONFIG_LEN_XTAL_DA_CTRL_DATA ((CsrCcpBitConfig) 4)
#define CCP_BIT_CONFIG_LEN_LOT_CHAR_0 ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_X_VAL ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_PMU_TRIM_DATA ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_LOT_CHAR_3 ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_BT_HQREF_TRIM_DATA ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_LOT_CHAR_1 ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_LOT_CHAR_5 ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_Y_VAL ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_LOT_CHAR_2 ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_POS_KA_TRIM_DATA ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_LOT_CHAR_4 ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_LEN_WLAN_VCO_MIN_FREQ ((CsrCcpBitConfig) 8)
#define CCP_BIT_CONFIG_POS_WLAN_HQREF_TRIM_VALID ((CsrCcpBitConfig) 12)
#define CCP_BIT_CONFIG_POS_PMU_TRIM_VALID ((CsrCcpBitConfig) 13)
#define CCP_BIT_CONFIG_POS_XTAL_DA_TRIM_VALID ((CsrCcpBitConfig) 14)
#define CCP_BIT_CONFIG_POS_LDO_HQ_REF_TRIM_DATA ((CsrCcpBitConfig) 16)
#define CCP_BIT_CONFIG_POS_XTAL_DA_CTRL_DATA ((CsrCcpBitConfig) 20)
#define CCP_BIT_CONFIG_POS_BT_HQREF_TRIM_DATA ((CsrCcpBitConfig) 24)
#define CCP_BIT_CONFIG_POS_LPC_CONFIGURATION ((CsrCcpBitConfig) 48)
#define CCP_BIT_CONFIG_POS_LPC_VALID ((CsrCcpBitConfig) 50)
#define CCP_BIT_CONFIG_POS_EEPROM_SUPPRESS_LOAD ((CsrCcpBitConfig) 64)
#define CCP_BIT_CONFIG_POS_EEPROM_SUPPRESS_CLOCK ((CsrCcpBitConfig) 65)
#define CCP_BIT_CONFIG_POS_EEPROM_PMU_STARTUP_FORCE ((CsrCcpBitConfig) 66)
#define CCP_BIT_CONFIG_POS_WLAN_VCO_MIN_FREQ ((CsrCcpBitConfig) 80)
#define CCP_BIT_CONFIG_POS_PACKAGE_VARIANT_MAJOR ((CsrCcpBitConfig) 96)
#define CCP_BIT_CONFIG_POS_PACKAGE_VARIANT_MINOR ((CsrCcpBitConfig) 100)
#define CCP_BIT_CONFIG_POS_REPORTED_VENDOR ((CsrCcpBitConfig) 108)
#define CCP_BIT_CONFIG_POS_DISABLE_BT_AND_AUDIO ((CsrCcpBitConfig) 112)
#define CCP_BIT_CONFIG_POS_LOT_CHAR_0 ((CsrCcpBitConfig) 128)
#define CCP_BIT_CONFIG_POS_LOT_CHAR_1 ((CsrCcpBitConfig) 136)
#define CCP_BIT_CONFIG_POS_LOT_CHAR_2 ((CsrCcpBitConfig) 144)
#define CCP_BIT_CONFIG_POS_LOT_CHAR_3 ((CsrCcpBitConfig) 152)
#define CCP_BIT_CONFIG_POS_LOT_CHAR_4 ((CsrCcpBitConfig) 160)
#define CCP_BIT_CONFIG_POS_LOT_CHAR_5 ((CsrCcpBitConfig) 168)
#define CCP_BIT_CONFIG_POS_X_VAL ((CsrCcpBitConfig) 176)
#define CCP_BIT_CONFIG_POS_Y_VAL ((CsrCcpBitConfig) 184)
#define CCP_BIT_CONFIG_POS_WAPI ((CsrCcpBitConfig) 192)
#define CCP_BIT_CONFIG_POS_WIFI_5GHZ ((CsrCcpBitConfig) 193)
#define CCP_BIT_CONFIG_POS_UART ((CsrCcpBitConfig) 240)
#define CCP_BIT_CONFIG_POS_SDIO ((CsrCcpBitConfig) 241)
#define CCP_BIT_CONFIG_POS_HSIC ((CsrCcpBitConfig) 242)

/*******************************************************************************

  NAME
    CCP_BIT_CONFIG_PACKAGE_MAJOR

  DESCRIPTION
    The value of the PACKAGE_VARIANT_MAJOR field of CCP_BIT_CONFIG.

 VALUES
    CCP_BIT_CONFIG_PACKAGE_MAJOR_WLCSP
                   - Chip package is (fixed-pitch) WLCSP
    CCP_BIT_CONFIG_PACKAGE_MAJOR_WLCSP_MIXED_PITCH
                   - Chip package is mixed-pitch WLCSP
    CCP_BIT_CONFIG_PACKAGE_MAJOR_QFN
                   - Chip package is QFN
    CCP_BIT_CONFIG_PACKAGE_MAJOR_BGA
                   - Chip package is BGA

*******************************************************************************/
typedef unsigned int CsrCcpBitConfigPackageMajor;
#define CCP_BIT_CONFIG_PACKAGE_MAJOR_WLCSP ((CsrCcpBitConfigPackageMajor) 0)
#define CCP_BIT_CONFIG_PACKAGE_MAJOR_WLCSP_MIXED_PITCH ((CsrCcpBitConfigPackageMajor) 1)
#define CCP_BIT_CONFIG_PACKAGE_MAJOR_QFN ((CsrCcpBitConfigPackageMajor) 2)
#define CCP_BIT_CONFIG_PACKAGE_MAJOR_BGA ((CsrCcpBitConfigPackageMajor) 3)

/*******************************************************************************

  NAME
    CCP_BIT_CONFIG_PACKAGE_MINOR_WLCSP

  DESCRIPTION
    The value of the PACKAGE_VARIANT_MINOR field of CCP_BIT_CONFIG when
    PACKAGE_VARIANT_MAJOR is (fixed-pitch) WLCSP.

 VALUES
    CCP_BIT_CONFIG_PACKAGE_MINOR_WLCSP_SDIO
                   - WLCSP package with SDIO host transport
    CCP_BIT_CONFIG_PACKAGE_MINOR_WLCSP_HSIC
                   - WLCSP package with HSIC host transport

*******************************************************************************/
typedef unsigned int CsrCcpBitConfigPackageMinorWlcsp;
#define CCP_BIT_CONFIG_PACKAGE_MINOR_WLCSP_SDIO ((CsrCcpBitConfigPackageMinorWlcsp) 0)
#define CCP_BIT_CONFIG_PACKAGE_MINOR_WLCSP_HSIC ((CsrCcpBitConfigPackageMinorWlcsp) 1)

/*******************************************************************************

  NAME
    CCP_BIT_CONFIG_STATUS

  DESCRIPTION
    The return status of a request for a CCP_BIT_CONFIG value.

 VALUES
    CCP_BIT_CONFIG_STATUS_SUCCESS
                   - Value successfully returned
    CCP_BIT_CONFIG_STATUS_OUT_OF_RANGE
                   - The start or end of the bit range requested is not in the
                     range of bits known
    CCP_BIT_CONFIG_STATUS_TOO_LARGE
                   - The number of bits requested was too large to return
    CCP_BIT_CONFIG_STATUS_HARDWARE_ERROR
                   - Attempts to read the value from the hardware failed
    CCP_BIT_CONFIG_STATUS_BAD_PDU_FORMAT
                   - A BIT_CONFIG_REQ PDU was identified but was badly formatted

*******************************************************************************/
typedef CsrUint16 CsrCcpBitConfigStatus;
#define CCP_BIT_CONFIG_STATUS_SUCCESS ((CsrCcpBitConfigStatus) 0)
#define CCP_BIT_CONFIG_STATUS_OUT_OF_RANGE ((CsrCcpBitConfigStatus) 1)
#define CCP_BIT_CONFIG_STATUS_TOO_LARGE ((CsrCcpBitConfigStatus) 2)
#define CCP_BIT_CONFIG_STATUS_HARDWARE_ERROR ((CsrCcpBitConfigStatus) 3)
#define CCP_BIT_CONFIG_STATUS_BAD_PDU_FORMAT ((CsrCcpBitConfigStatus) 4)

/*******************************************************************************

  NAME
    CCP_BT_INFORMATION_TYPE

  DESCRIPTION

 VALUES
    bt_address -

*******************************************************************************/
typedef CsrUint16 CsrCcpBtInformationType;
#define CSR_CCP_BT_INFORMATION_TYPE_BT_ADDRESS ((CsrCcpBtInformationType) 1)

/*******************************************************************************

  NAME
    CCP_CLOCK_INFO_KEY

  DESCRIPTION
    keep this up to date if the set of value is extended

 VALUES
    CCP_CLOCK_INFO_REF_CLOCK_FREQ_KHZ -
    CCP_CLOCK_INFO_MAX                -

*******************************************************************************/
typedef CsrUint16 CsrCcpClockInfoKey;
#define CCP_CLOCK_INFO_REF_CLOCK_FREQ_KHZ ((CsrCcpClockInfoKey) 0)
#define CCP_CLOCK_INFO_MAX ((CsrCcpClockInfoKey) 0)

/*******************************************************************************

  NAME
    CCP_CLOCK_INFO_KEY_SIZE

  DESCRIPTION

 VALUES
    CCP_CLOCK_INFO_REF_CLOCK_FREQ_KHZ_SIZE
                   -

*******************************************************************************/
typedef CsrUint16 CsrCcpClockInfoKeySize;
#define CCP_CLOCK_INFO_REF_CLOCK_FREQ_KHZ_SIZE ((CsrCcpClockInfoKeySize) 2)

/*******************************************************************************

  NAME
    CCP_COMMAND_FAILURE_REASON

  DESCRIPTION

 VALUES
    CHIP_UNINITIALISED -

*******************************************************************************/
typedef CsrUint16 CsrCcpCommandFailureReason;
#define CSR_CCP_COMMAND_FAILURE_REASON_CHIP_UNINITIALISED ((CsrCcpCommandFailureReason) 1)

/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_READY_FLAGS

  DESCRIPTION
    Bit flags that may be used in the deep_sleep_ready_flags argument of
    CCP_DEEP_SLEEP_READY_ANY.

 VALUES
    CCP_DEEP_SLEEP_READY_FLAGS_20PPM_CLOCK
                   - If this flag is set then, until the subsystem is next
                     woken, deep sleep is required to maintain 20 parts per
                     million clock accuracy.  This is done by keeping the
                     crystal or TCXO active during deep sleep and using it
                     suitably divided as the sleep clock; other aspects of deep
                     sleep are not changed. If neither of these flags is set,
                     then an inaccurate clock may be used
    CCP_DEEP_SLEEP_READY_FLAGS_250PPM_CLOCK
                   - If this flag is set then, until the subsystem is next
                     woken, deep sleep is required to maintain 250 parts per
                     million clock accuracy.  This is done by keeping the
                     crystal or TCXO active during deep sleep and using it
                     suitably divided as the sleep clock; other aspects of deep
                     sleep are not changed.

*******************************************************************************/
typedef CsrUint16 CsrCcpDeepSleepReadyFlags;
#define CCP_DEEP_SLEEP_READY_FLAGS_20PPM_CLOCK ((CsrCcpDeepSleepReadyFlags) 0x0001)
#define CCP_DEEP_SLEEP_READY_FLAGS_250PPM_CLOCK ((CsrCcpDeepSleepReadyFlags) 0x0002)

/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_WAKE_EXTRA_POSN

  DESCRIPTION
    Extra bit positions in the wake field passed in the
    CCP_DEEP_SLEEP_WAKE_MASK, CCP_DEEP_SLEEP_WAKE_REQ and
    CCP_DEEP_SLEEP_WAKE_PIO_REQ signals to signal information about wake from
    deep sleep carried in software.

 VALUES
    CCP_DEEP_SLEEP_WAKE_EXTRA_POSN_UART_CTS
                   - The chip was woken by the UART CTS line. The same comments
                     as for UART DATA are applicable.
    CCP_DEEP_SLEEP_WAKE_EXTRA_POSN_UART_DATA
                   - The chip was woken by the UART data line. This is a virtual
                     wake source that actually corresponds to a PIO wake.  On
                     chips that do not resolve which PIO caused the chip to
                     wake, it is possible that the wake source was actually a
                     different PIO.

*******************************************************************************/
typedef CsrUint16 CsrCcpDeepSleepWakeExtraPosn;
#define CCP_DEEP_SLEEP_WAKE_EXTRA_POSN_UART_CTS ((CsrCcpDeepSleepWakeExtraPosn) 30)
#define CCP_DEEP_SLEEP_WAKE_EXTRA_POSN_UART_DATA ((CsrCcpDeepSleepWakeExtraPosn) 31)

/*******************************************************************************

  NAME
    CCP_EVENT_LEVEL

  DESCRIPTION
    Other levels can be named as occasion demands

 VALUES
    CCP_EVENT_LEVEL_PANIC            - The subsystem referred to in the event
                                       has panicked. This condition is fatal for
                                       the subsystem in question.
    CCP_EVENT_LEVEL_DEBUG            - The subsystem referred to in the event is
                                       reporting debugging information.  This is
                                       not to be treated as an error. This event
                                       level should not be seen in production
                                       firmware.
    CCP_EVENT_LEVEL_FAULT            - The subsystem referred to in the event
                                       has reported a fault. This condition is
                                       not fatal for the subsystem in question;
                                       the subsystem will continue operating,
                                       but some aspects of operation may be
                                       substandard.
    CCP_EVENT_LEVEL_SS_WATCHDOG      - The subsystem referred to in the event
                                       has been marked as failed by the
                                       subsystem watchdog. This condition is
                                       fatal for the subsystem in question.
    CCP_EVENT_LEVEL_SYMPATHETIC_HALT - The subsystem referred to in the event
                                       has been halted because one of the other
                                       subsystems has failed and the
                                       HaltAllSubsystemsOnPanic MIB is set. This
                                       condition is fatal for the subsystem in
                                       question.
    CCP_EVENT_LEVEL_L4               -
    CCP_EVENT_LEVEL_L5               -
    CCP_EVENT_LEVEL_L6               -
    CCP_EVENT_LEVEL_L7               -

*******************************************************************************/
typedef CsrUint16 CsrCcpEventLevel;
#define CCP_EVENT_LEVEL_PANIC ((CsrCcpEventLevel) 0)
#define CCP_EVENT_LEVEL_DEBUG ((CsrCcpEventLevel) 0x7FFF)
#define CCP_EVENT_LEVEL_FAULT ((CsrCcpEventLevel) 1)
#define CCP_EVENT_LEVEL_SS_WATCHDOG ((CsrCcpEventLevel) 2)
#define CCP_EVENT_LEVEL_SYMPATHETIC_HALT ((CsrCcpEventLevel) 3)
#define CCP_EVENT_LEVEL_L4 ((CsrCcpEventLevel) 4)
#define CCP_EVENT_LEVEL_L5 ((CsrCcpEventLevel) 5)
#define CCP_EVENT_LEVEL_L6 ((CsrCcpEventLevel) 6)
#define CCP_EVENT_LEVEL_L7 ((CsrCcpEventLevel) 7)

/*******************************************************************************

  NAME
    CCP_IE_ID

  DESCRIPTION

 VALUES
    mmu_parameter                 -
    message_channel_parameter     -
    interface_protocol_version    -
    host_transport_option         -
    kick_params                   -
    peer_info                     -
    hci_connection_handle         -
    sco_to_air_buffer_handles     -
    sco_from_air_buffer_handles   -
    sco_wallclock_buffer_location -
    sco_fixed_parameters          -
    to_air_shunt_params           -
    to_air_shunt_buffer_handles   -
    from_air_shunt_params         -
    from_air_shunt_buffer_handles -
    bt_information_parameter      -
    bt_information_rsp            -
    auto_start                    -
    auxiliary_command_channel     -
    auto_start_triggered          -
    have_dependency               -

*******************************************************************************/
typedef CsrUint8 CsrCcpIeId;
#define CSR_CCP_IE_ID_MMU_PARAMETER ((CsrCcpIeId) 0)
#define CSR_CCP_IE_ID_MESSAGE_CHANNEL_PARAMETER ((CsrCcpIeId) 1)
#define CSR_CCP_IE_ID_AUTO_START ((CsrCcpIeId) 64)
#define CSR_CCP_IE_ID_AUXILIARY_COMMAND_CHANNEL ((CsrCcpIeId) 65)
#define CSR_CCP_IE_ID_AUTO_START_TRIGGERED ((CsrCcpIeId) 66)
#define CSR_CCP_IE_ID_HAVE_DEPENDENCY ((CsrCcpIeId) 67)
#define CSR_CCP_IE_ID_INTERFACE_PROTOCOL_VERSION ((CsrCcpIeId) 128)
#define CSR_CCP_IE_ID_HOST_TRANSPORT_OPTION ((CsrCcpIeId) 129)
#define CSR_CCP_IE_ID_KICK_PARAMS ((CsrCcpIeId) 130)
#define CSR_CCP_IE_ID_PEER_INFO ((CsrCcpIeId) 131)
#define CSR_CCP_IE_ID_HCI_CONNECTION_HANDLE ((CsrCcpIeId) 192)
#define CSR_CCP_IE_ID_SCO_TO_AIR_BUFFER_HANDLES ((CsrCcpIeId) 193)
#define CSR_CCP_IE_ID_SCO_FROM_AIR_BUFFER_HANDLES ((CsrCcpIeId) 194)
#define CSR_CCP_IE_ID_SCO_WALLCLOCK_BUFFER_LOCATION ((CsrCcpIeId) 195)
#define CSR_CCP_IE_ID_SCO_FIXED_PARAMETERS ((CsrCcpIeId) 196)
#define CSR_CCP_IE_ID_TO_AIR_SHUNT_PARAMS ((CsrCcpIeId) 197)
#define CSR_CCP_IE_ID_TO_AIR_SHUNT_BUFFER_HANDLES ((CsrCcpIeId) 198)
#define CSR_CCP_IE_ID_FROM_AIR_SHUNT_PARAMS ((CsrCcpIeId) 199)
#define CSR_CCP_IE_ID_FROM_AIR_SHUNT_BUFFER_HANDLES ((CsrCcpIeId) 200)
#define CSR_CCP_IE_ID_BT_INFORMATION_PARAMETER ((CsrCcpIeId) 201)
#define CSR_CCP_IE_ID_BT_INFORMATION_RSP ((CsrCcpIeId) 202)

/*******************************************************************************

  NAME
    CCP_ISP_LINK_TYPE

  DESCRIPTION

 VALUES
    in_band     -
    in_out_band -
    out_band    -

*******************************************************************************/
typedef CsrUint16 CsrCcpIspLinkType;
#define CSR_CCP_ISP_LINK_TYPE_IN_BAND ((CsrCcpIspLinkType) 0)
#define CSR_CCP_ISP_LINK_TYPE_IN_OUT_BAND ((CsrCcpIspLinkType) 1)
#define CSR_CCP_ISP_LINK_TYPE_OUT_BAND ((CsrCcpIspLinkType) 2)

/*******************************************************************************

  NAME
    CCP_MEASURABLE_QUANTITY

  DESCRIPTION
    List of quantities that can be the subject of measurement requests or
    indications.  The measurement framework was developed with temperature in
    mind, but in principle any quantity can be polled or pushed by this
    mechanism

 VALUES
    CCP_MEASURABLE_QUANTITY_TEMPERATURE
                   -

*******************************************************************************/
typedef CsrUint16 CsrCcpMeasurableQuantity;
#define CCP_MEASURABLE_QUANTITY_TEMPERATURE ((CsrCcpMeasurableQuantity) 0)

/*******************************************************************************

  NAME
    CCP_META_SYMBOL_ID

  DESCRIPTION
    Values found in symbol lookup tables in subsystems that are known to the
    Curator and may be requested by a common ID.

 VALUES
    CCP_META_SYMBOL_ID_NONE
                   - Not a valid symbol
    CCP_META_SYMBOL_ID_FW_VERSION_INTEGER
                   - Firmware ROM version number.  A 32-bit unsigned integer.
    CCP_META_SYMBOL_ID_FW_VERSION_STRING_PACKED
                   - Firmware ROM version string.  A UTF-8 string packed into
                     16-bit words with the earlier character in the lower octet.
    CCP_META_SYMBOL_ID_SUB_SYS_CHIP_VERSION
                   - The hardware version number of the subsystem.  A 16-bit
                     unsigned integer.
    CCP_META_SYMBOL_ID_SERVICE_RECORDS
                   - Service records for services provided by the subsystem. The
                     format consists of as many repetitions as necesary of a
                     service record header (type CCP_SERVICE_RECORD_HEADER), the
                     total number of 16-bit information element data to follow
                     (may be zero), then the information element data, if any.

*******************************************************************************/
typedef CsrUint16 CsrCcpMetaSymbolId;
#define CCP_META_SYMBOL_ID_NONE ((CsrCcpMetaSymbolId) 0)
#define CCP_META_SYMBOL_ID_FW_VERSION_INTEGER ((CsrCcpMetaSymbolId) 1)
#define CCP_META_SYMBOL_ID_FW_VERSION_STRING_PACKED ((CsrCcpMetaSymbolId) 2)
#define CCP_META_SYMBOL_ID_SUB_SYS_CHIP_VERSION ((CsrCcpMetaSymbolId) 3)
#define CCP_META_SYMBOL_ID_SERVICE_RECORDS ((CsrCcpMetaSymbolId) 4)

/*******************************************************************************

  NAME
    CCP_PMU_CONFIG_REQ_FLAGS

  DESCRIPTION
    Bit flags that may be used in the pmu_config_req_flags argument of
    CCP_PMU_CONFIG_REQ.

 VALUES
    CCP_PMU_CONFIG_REQ_FLAGS_SEND_RESPONSE
                   - If set, a CCP_PMU_CONFIG_RSP will be sent in response,
                     containing information about the PMU configuration.
    CCP_PMU_CONFIG_REQ_FLAGS_MONITOR_VOLTAGE
                   - If set, voltage monitoring will be performed when
                     available. A CCP_SUPPLY_VOLTAGE_IND will be sent
                     immediately and subsequently any time a new lower threshold
                     for the supply voltage is detected.

*******************************************************************************/
typedef CsrUint16 CsrCcpPmuConfigReqFlags;
#define CCP_PMU_CONFIG_REQ_FLAGS_SEND_RESPONSE ((CsrCcpPmuConfigReqFlags) 0x0001)
#define CCP_PMU_CONFIG_REQ_FLAGS_MONITOR_VOLTAGE ((CsrCcpPmuConfigReqFlags) 0x0002)

/*******************************************************************************

  NAME
    CCP_PMU_CONFIG_RSP_FLAGS

  DESCRIPTION
    Bit flags that may be used in the pmu_config_rsp_flags argument of
    CCP_PMU_CONFIG_RSP.

 VALUES
    CCP_PMU_CONFIG_RSP_FLAGS_CORE_SMPS
                   - If this flag is set, the chip's core SMPS is supplying the
                     chip's main digital blocks, but not necessarily other
                     features (c.f. CCP_PMU_CONFIG_FLAGS_CORE_SMPS_SUBS).
    CCP_PMU_CONFIG_RSP_FLAGS_PA_SMPS
                   - If this flag is set, the SMPS for the WLAN power amplifier
                     is available.
    CCP_PMU_CONFIG_RSP_FLAGS_CORE_SMPS_SUBS
                   - If this flag is set, the SMPS is supplying power to
                     subsystem features such as radios and baseband regulators.
                     On Amber the corresponding inputs are referred to in the
                     PMU documentation as VINBT and VINWLAN.  When this flag is
                     set the core SMPS outputs a nominal 1.6 V or 1.8 V.
    CCP_PMU_CONFIG_RSP_FLAGS_VINLIN_SUPPLY
                   - If this flag is set, the chip's VINLIN power supply that
                     powers always-on features is connected to the supply
                     voltage, else it is connected to an external regulator.
    CCP_PMU_CONFIG_RSP_FLAGS_CORE_1V8_NOT_1V6
                   - This flag is only useful if the flag
                     CCP_PMU_CONFIG_RSP_FLAGS_CORE_SMPS_SUBS is set, i.e. the
                     core SMPS supply is in use.  If it is, the flag is 0 if the
                     core SMPS is supplying 1.6 V and 1 if the core SMPS is
                     supplying 1.8 V.

*******************************************************************************/
typedef CsrUint16 CsrCcpPmuConfigRspFlags;
#define CCP_PMU_CONFIG_RSP_FLAGS_CORE_SMPS ((CsrCcpPmuConfigRspFlags) 0x0001)
#define CCP_PMU_CONFIG_RSP_FLAGS_PA_SMPS ((CsrCcpPmuConfigRspFlags) 0x0002)
#define CCP_PMU_CONFIG_RSP_FLAGS_CORE_SMPS_SUBS ((CsrCcpPmuConfigRspFlags) 0x0004)
#define CCP_PMU_CONFIG_RSP_FLAGS_VINLIN_SUPPLY ((CsrCcpPmuConfigRspFlags) 0x0008)
#define CCP_PMU_CONFIG_RSP_FLAGS_CORE_1V8_NOT_1V6 ((CsrCcpPmuConfigRspFlags) 0x0010)

/*******************************************************************************

  NAME
    CCP_PROTOCOL_VERSION

  DESCRIPTION
    Current protocol version, to be updated as needed.

 VALUES
    CCP_PROTOCOL_VERSION_0       -
    CCP_PROTOCOL_VERSION_CURRENT -

*******************************************************************************/
typedef CsrUint16 CsrCcpProtocolVersion;
#define CCP_PROTOCOL_VERSION_0 ((CsrCcpProtocolVersion) 0)
#define CCP_PROTOCOL_VERSION_CURRENT ((CsrCcpProtocolVersion) 0)

/*******************************************************************************

  NAME
    CCP_RESOURCE_FLAGS

  DESCRIPTION
    Bit flags that may be used in the flags argument of RESOURCE_DATA_REQ

 VALUES
    CCP_RESOURCE_FLAGS_NO_REVOKE - Do not revoke this resource once acquired.
                                   This is used with resource types that have
                                   the REVOKE flag. This provides a simple sort
                                   of priority; one owner indicates that it is
                                   the master of the resource.
    CCP_RESOURCE_FLAGS_NO_QUEUE  - Do not queue the request with this flag set.
                                   If the resource is not immediately available,
                                   send an immediate RESOURCE_UNVAIL_RSP
                                   message.
    CCP_RESOURCE_FLAGS_UPDATE    - Treat the request in which this flag appears
                                   as an update to an existing request for the
                                   same resource from the same subsystem.  If
                                   the resource is already owned by the
                                   subsystem, the NO_REVOKE flag is updated to
                                   the value given. If a request from the
                                   subsystem is queued, the NO_REVOKE and
                                   NO_QUEUE flags in the first queued request
                                   from the subsystem are updated.  It is
                                   possible to update data for a queued request
                                   by supplying non-empty data in the update,
                                   but note this is race prone as the data is
                                   not used if the resource has meanwhile been
                                   acquired, so this is not recommended.
    CCP_RESOURCE_FLAGS_RELEASED  - This flag is used in a response from globres.
                                    It indicates that the resource has been
                                   immediately released as it is of the
                                   "one-shot" type.  Such resources are
                                   typically used to provide data e.g. random
                                   numbers or sensor output without the need for
                                   a long-term grant of the resource.

*******************************************************************************/
typedef CsrUint16 CsrCcpResourceFlags;
#define CCP_RESOURCE_FLAGS_NO_REVOKE ((CsrCcpResourceFlags) 0x0001)
#define CCP_RESOURCE_FLAGS_NO_QUEUE ((CsrCcpResourceFlags) 0x0002)
#define CCP_RESOURCE_FLAGS_UPDATE ((CsrCcpResourceFlags) 0x0004)
#define CCP_RESOURCE_FLAGS_RELEASED ((CsrCcpResourceFlags) 0x0008)

/*******************************************************************************

  NAME
    CCP_RESOURCE_ID

  DESCRIPTION
    Global resource identifiers. These resources are permanently assigned,
    however there is no guarantee that a resource is present on a specific
    chip. A request to the Curator to access a resource that is not present
    on the chip will return a message indicating an invalid identifier as the
    Curator does not distinguish between undefined identifiers and those not
    present on the chip. The values 0 to 63 are reserved for testing.
    Identifiers corresponding to real hardware start at 64.  ***NB*** the
    autogeneration tool concatenates all comments and dumps them here, so
    following comment text in C headers is disconnected from what it refers
    to ****** Resources used in unit testing of resource software. They
    deliberately have arcane relationships, and the range is deliberately not
    compact. They are not available for use in real hardware. End of test
    resources.  Do not add identifiers for genuine hardware resources above
    this point.  Instead, add them at the end. Gap in identifiers left to
    allow extensions Gap in identifiers left to allow extensions Block of 50
    from 515 to 564 inclusive reserved for voltage levels.  We declare only
    those so far in use.  They are arranged so that the value is 515 plus the
    minimum voltage require from the PMU in decivolts.  4.9 V is an entirely
    arbitrary maximum. Values up to 564 inclusive reserved for min voltage
    levels Values 565 to 596 inclusive reserved for min voltage levels when
    the chip is asleep, not currently needed. 598 is a placeholder for
    smps_8mhz_clock_charge_pump_on_in_sleep, not currently needed 600 is
    reserved for smps_8mz_clock_core_on_in_sleep, not currently used. 602 is
    reserved for smps_8mz_clock_pa_on_in_sleep, not currently used. 604 is a
    placeholder for pio_charge_pump_on_in_sleep, not currently needed 608 is
    reserved for pio27_24_charge_pump_on_in_sleep, not currently needed. 610
    is reserved for pio32_28_charge_pump_on_in_sleep, not currently needed.
    612 left in case the previous resource needs a variant that is to be
    active in sleep, but this is not likely 614 left in case the previous
    resource needs a variant that is to be active in sleep, but this is not
    likely 619 left in case the previous resource needs a variant that is to
    be active in sleep, but this is not likely Add new resources here

 VALUES
    invalid                     - Convenient constant for an invalid type. We
                                  avoid problems with the fact that enums behave
                                  like 16-bit signed integers on the XAP by not
                                  setting the top bit.
    unit_test_dedr2             -
    unit_test_dedr1             -
    pio0                        - PIO* resources correspond to system PIOs. The
                                  numbers are contiguous; subsystems may look up
                                  the resource ID for a PIO by adding the
                                  appropriate PIO number to the resource ID for
                                  PIO0.
    pio1                        -
    unit_test_dedh2             -
    pio2                        -
    pio3                        -
    pio4                        -
    pio5                        -
    pio6                        -
    pio7                        -
    pio8                        -
    pio9                        -
    pio10                       -
    pio11                       -
    unit_test_dedh1             -
    pio12                       -
    pio13                       -
    pio14                       -
    pio15                       -
    pio16                       -
    pio17                       -
    pio18                       -
    pio19                       -
    pio20                       -
    pio21                       -
    unit_test_dedd2             -
    pio22                       -
    pio23                       -
    pio24                       -
    pio25                       -
    pio26                       -
    pio27                       -
    pio28                       -
    pio29                       -
    pio30                       -
    pio31                       -
    unit_test_deddi             -
    pio32                       -
    pio33                       -
    pio34                       -
    pio35                       -
    unit_test_dedd1             -
    unit_test_extbit2           -
    unit_test_extbit1           -
    unit_test_bitio             -
    pio92                       -
    pio93                       -
    pio94                       -
    pio95                       -
    unit_test_bitdep            -
    unit_test_adder             -
    unit_test_rng               -
    unit_test_not_the_rng       -
    unit_test_readme            -
    unit_test_sensor2q          -
    unit_test_sensor2           -
    unit_test_sensor1           -
    unit_test_random2           -
    unit_test_random1           -
    unit_test_ss_audio          -
    unit_test_ss_nfc            -
    unit_test_ss_gnss           -
    unit_test_ss_bluecore       -
    unit_test_unused1           -
    unit_test_hw3               -
    unit_test_hw2               -
    unit_test_hw1               -
    unit_test_clock3            -
    unit_test_clock2            -
    unit_test_clock1            -
    rng                         - The RNG resource is for subsystems to request
                                  random numbers from the Curator, which
                                  sequences those requests to the chip-wide
                                  source of random bits.
    wlan_bt_fec                 - The WLAN_BT_FEC is a virtual resource
                                  corresponding to control of the front end
                                  module.  The resource may depend on other
                                  resources, typically PIOs, that need to be
                                  acquired for its use.
    bt_ref_clock                - Reference clock for the BT macro
    pmu_min_voltage_1v1         - The PMU must provide at least 1.1V
    pmu_min_voltage_1v2         - The PMU must provide at least 1.2V
    pmu_min_voltage_1v4         - The PMU must provide at least 1.4V
    unit_test_mutex             -
    pmu_min_voltage_1v6         - The PMU must provide at least 1.6V
    pmu_min_voltage_1v8         - The PMU must provide at least 1.8V
    unit_test_pio0              -
    unit_test_pio1              -
    unit_test_pio2              -
    unit_test_pio3              -
    smps_8mhz_clock_charge_pump - The 8 MHz clock used by the switched mode
                                  power supply and by the charge pump on Amber
                                  and chips with a similar design. This resource
                                  is for the use by the charge pump only, but
                                  note that the same clock is shared by other
                                  uses. resource is usually acquired as a
                                  dependency of the hardware that requires it
                                  rather than by explicit user request. The
                                  resource is configurable, by the Curator MIB
                                  attribute Smps8MHzClockConfig for the default
                                  and also at run time by the CCP signal
                                  SMPS_8MHZ_CLOCK_CONFIG. The resource will be
                                  turned off when the chip is asleep.
    smps_8mhz_clock_core        - The 8 MHz clock used by the switched mode
                                  power supply and by the charge pump on Amber
                                  and chips with a similar design. This resource
                                  is for the use by the core SMPS only, but note
                                  that the same clock is shared by other uses.
                                  The resource is usually acquired as a
                                  dependency of the hardware that requires it
                                  rather than by explicit user request. The
                                  resource is configurable, by the Curator MIB
                                  attribute Smps8MHzClockConfig for the default
                                  and also at run time by the CCP signal
                                  SMPS_8MHZ_CLOCK_CONFIG. The resource will be
                                  turned off when the chip is asleep.
    smps_8mhz_clock_pa          - The 8 MHz clock used by the switched mode
                                  power supply and by the charge pump on Amber
                                  and chips with a similar design. This resource
                                  is for the use by the PA SMPS only, but note
                                  that the same clock is shared by other uses.
                                  The resource is usually acquired as a
                                  dependency of the hardware that requires it
                                  rather than by explicit user request. The
                                  resource is configurable, by the Curator MIB
                                  attribute Smps8MHzClockConfig for the default
                                  and also at run time by the CCP signal
                                  SMPS_8MHZ_CLOCK_CONFIG. The resource will be
                                  turned off when the chip is asleep.
    pio_charge_pump             - The charge pump for increasing the PIO
                                  voltage.  This resource is usually acquired as
                                  a dependency of the hardware that requires it
                                  rather than by explicit user request. The
                                  resource will be turned off when the chip is
                                  asleep.
    pio27_24_vdd_pads           - The bank of PIOs 24 to 27 inclusive are to be
                                  connected to the VDD_PADS supply on chips with
                                  the Amber R00 PIO layout.  This is
                                  incompatible with the resource
                                  pio27_24_charge_pump. Note that on the
                                  production version of Amber this resource only
                                  refers to PIOS 25 to 27.  The more appropriate
                                  name pio27_25_vdd_pads may be used instead.
    pio27_25_vdd_pads           - The bank of PIOs 25 to 27 inclusive are to be
                                  connected to the VDD_PADS supply on chips with
                                  the Amber PIO layout from version R01 of the
                                  chip.  This is incompatible with the resource
                                  pio27_25_charge_pump.
    pio31_28_vdd_pads           - The bank of PIOs 28 to 31 inclusive are to be
                                  connected to the VDD_PADS supply on chips with
                                  the Amber R00 PIO layout.  This is
                                  incompatible with the resource
                                  pio31_28_charge_pump. Note that on the
                                  production version of Amber this resource
                                  refers to PIO 24 in addition to 28 to 31.  The
                                  more appropriate name pio31_28_24_vdd_pads may
                                  be used instead.
    pio31_28_24_vdd_pads        - The bank of PIOs 28 to 31 inclusive plus PIO
                                  24 are to be connected to the VDD_PADS supply
                                  on chips with the Amber PIO layout from
                                  version R01 of the chip.  This is incompatible
                                  with the resource pio31_28_24_charge_pump.
    pio27_24_charge_pump        - The bank of PIOs 24 to 27 inclusive are to be
                                  connected to the charge_pump on chips with the
                                  Amber R00 PIO layout.  This is incompatible
                                  with the resource pio27_24_vdd_pads. Note that
                                  on the production version of Amber this
                                  resource only refers to PIOS 25 to 27.  The
                                  more appropriate name pio27_25_charge_pump may
                                  be used instead. The resource will be turned
                                  off when the chip is asleep.
    pio27_25_charge_pump        - The bank of PIOs 25 to 27 inclusive are to be
                                  connected to the charge_pump on chips with the
                                  Amber PIO layout from the R01 version of the
                                  chip.  This is incompatible with the resource
                                  pio27_25_vdd_pads. The resource will be turned
                                  off when the chip is asleep.
    pio31_28_charge_pump        - The bank of PIOs 28 to 31 inclusive are to be
                                  connected to the charge_pump on chips with the
                                  Amber R00 PIO layout.  This is incompatible
                                  with the resource pio31_28_vdd_pads. Note that
                                  on the production version of Amber this
                                  resource refers to PIO 24 in addition to 28 to
                                  31.  The more appropriate name
                                  pio31_28_24_charge_pump may be used instead.
                                  The resource will be turned off when the chip
                                  is asleep.
    pio31_28_24_charge_pump     - The bank of PIOs 28 to 31 inclusive plus PIO
                                  24 are to be connected to the charge_pump on
                                  chips with the Amber PIO layout from the R01
                                  version of the chip.  This is incompatible
                                  with the resource pio31_28_24_vdd_pads. The
                                  resource will be turned off when the chip is
                                  asleep.
    pmu_smps_core_pwm_mode      - The power management unit on Amber and chips
                                  with a similar design has a switched mode
                                  power supply.  This resource puts the core
                                  supply (separate from the power amplifier
                                  supply) into PWM mode, which is needed for
                                  radio use. The resource will be turned off
                                  when the chip is asleep.
    pmu_smps_wlan_pa            - The power management unit on Amber and chips
                                  with a similar design has separate switched
                                  mode power supply for the WLAN power
                                  amplifier. This resource represents ownership
                                  of this feature.  Typically, it is expected to
                                  be acquired as a dependency by the WLAN
                                  subsystem, which will perform detailed control
                                  by direct access to the hardware.
    aux_240mhz_clock_main       - The chip has a "240 MHz" clock source which
                                  may in fact be at a lower frequency.  The
                                  clock source is always present, This resource
                                  controls whether the clock is provided at 240
                                  MHz by the AUX PLL. Note that if this clock is
                                  altered at run time rather than at boot it
                                  will cause a glitch in the SMPS 8 MHz clock as
                                  that needs to be reconfigured to adapt to the
                                  new clock.  This has implications for the core
                                  and PA SMPS supplies if in PWM mode, and for
                                  any PIOs powered by the charge pump. The 240
                                  MHz clock is not provided in deep sleep.
    aux_240mhz_clock_hsic       - The 240 MHz clock required by the HSIC host
                                  interface. This resource depends on
                                  aux_240mhz_clock_main.
    aux_240mhz_clock_wlan       - The 240 MHz clock required by the WLAN
                                  hardware. This resource depends on
                                  aux_240mhz_clock_main.
    pmu_smps_core_hp            - The core SMPS is in a high power state. This
                                  resource is acquired to ensure the PMU is
                                  configured to provide as much of the chip's
                                  supplies as needed when the chip is not in
                                  deep sleep.  It is managed internally and will
                                  usually not need to be referred to by external
                                  entities.
    xtal_clkgen_buf_en          - Enable clock buffering from the XTAL macro to
                                  the AUX and BT macros.  This resource should
                                  not be needed by application code.
    xtal_wifi_buf_en            - Enable clock buffering from the XTAL macro to
                                  the WLAN macro.  This resource should not be
                                  needed by application code.
    pcm_pios                    - Associate the default set of PIOs with the PCM
                                  hardware. On Amber, this is PIOs 20 to 23.
    system_clock_min_nco_32k    - The system clock is required to have the
                                  accuracy and stability of at least the NCO
                                  with a 32 kHz clock input, although it may be
                                  more accurate. The resources to specify the
                                  system clock are, in increasing order of
                                  priority,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_32K,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_FAST,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_AUX_PLL
    system_clock_min_nco_fast   - The system clock is required to have the
                                  accuracy and stability of at least the NCO
                                  with a fast input, i.e. TCXO or crystal. The
                                  resources to specify the system clock are, in
                                  increasing order of priority,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_32K,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_FAST,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_AUX_PLL
    system_clock_min_aux_pll    - The system clock is required to have the
                                  accuracy and stability of the AUX PLL with a
                                  TCXO or crystal input. The resources to
                                  specify the system clock are, in increasing
                                  order of priority,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_32K,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_FAST,
                                  CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_AUX_PLL
    chip                        - This resource represents the chip as a whole
                                  and is acquired immediately after chip
                                  configuration information is available.  It is
                                  intended to depend on the system clock
                                  resource needed for chip operation.
    clock_request               - When acquired, the clock request and external
                                  clock request PIO lines will be configured.
                                  These are determined by Curator MIB attributes
                                  ClockRequestEnable and
                                  ClockRequestEnableExternal; note that in the
                                  default configuration no PIOs are configured,
                                  so acquiring this resource has no external
                                  effect.
    aux_pll_wifi_buf_en         - Clock buffering betwen the AUX PLL and the
                                  WLAN macro.
    aux_pll_bt_buf_en           - Clock buffering betwen the AUX PLL and the
                                  Bluetooth macro.
    aux_160mhz_clock            - 160 MHz digital clock supplied by the AUX PLL
    aux_480mhz_clock            - 480 MHz digital clock supplied by the AUX PLL
    aux_120mhz_clock            - 120 MHz clock supplied by the AUX PLL
    aux_80mhz_ana_clock         - 80 MHz analogue clock supplied by the AUX PLL.
                                  Note this is different from the 80 MHz digital
                                  clock distributed system wide on some chips;
                                  the suffix "_ana" has been added to indicate
                                  this.
    curator_usb_hub             - Curator USB hub. This resource can be acquired
                                  by any subsystem that wants to start USB
                                  device operation and attach to one of the
                                  ports of virtual Curator USB hub.
    ulpi_pios                   - ULPI pios. Associate the default set of PIOs
                                  with ULPI hardware
    apps_usb_host               - USB host in Application subsystem. Claim the
                                  USB host related PIOs, do necessary muxing and
                                  hardware registers configuration.
    apps_sd_host_slot0          - SD host in Application subsystem. Claim the SD
                                  host related PIOs for slot 0, do necessary
                                  muxing and hardware registers configuration.
    apps_sd_host_slot1          - SD host in Application subsystem. Claim the SD
                                  host related PIOs for slot 1, do necessary
                                  muxing and hardware registers configuration.
    pll_mclk                    - A frequency configurable clock initially
                                  needed by audio but for which others will
                                  doubtless find a use. There's only one
                                  resource for this, so no priority,
                                  CCP_RESOURCE_ID_PLL_MCLK
    subsystem0                  - SUBSYSTEM* resources correspond to the
                                  hardware for each of the 16 Hydra subsystems.
                                  They are present to allow the use of
                                  subsystems to depend on other hardware
                                  resources. Whenever a subsystem is to be
                                  booted, the SUBSYSTEM* resource is acquired by
                                  the Curator together with any dependencies.
                                  The number in the name is the bus identifier.
                                  The Curator looks up the resource identifier
                                  by adding the bus identifier to the resource
                                  for SUBSYSTEM0 (the Curator itself).
    subsystem1                  -
    subsystem2                  -
    subsystem3                  -
    subsystem4                  -
    subsystem5                  -
    subsystem6                  -
    subsystem7                  -
    subsystem8                  -
    subsystem9                  -
    subsystem10                 -
    subsystem11                 -
    subsystem12                 -
    subsystem13                 -
    subsystem14                 -
    subsystem15                 -
    unit_test_clr2              -
    unit_test_clr1              -

*******************************************************************************/
typedef CsrUint16 CsrCcpResourceId;
#define CSR_CCP_RESOURCE_ID_INVALID ((CsrCcpResourceId) 0x7FFF)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_CLR2 ((CsrCcpResourceId) 8)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_CLR1 ((CsrCcpResourceId) 9)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_DEDR2 ((CsrCcpResourceId) 11)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_DEDR1 ((CsrCcpResourceId) 12)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_DEDH2 ((CsrCcpResourceId) 13)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_DEDH1 ((CsrCcpResourceId) 14)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_DEDD2 ((CsrCcpResourceId) 15)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_DEDDI ((CsrCcpResourceId) 16)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_DEDD1 ((CsrCcpResourceId) 17)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_EXTBIT2 ((CsrCcpResourceId) 19)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_EXTBIT1 ((CsrCcpResourceId) 20)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_BITIO ((CsrCcpResourceId) 22)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_BITDEP ((CsrCcpResourceId) 23)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_ADDER ((CsrCcpResourceId) 25)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_RNG ((CsrCcpResourceId) 27)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_NOT_THE_RNG ((CsrCcpResourceId) 28)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_README ((CsrCcpResourceId) 29)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_SENSOR2Q ((CsrCcpResourceId) 31)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_SENSOR2 ((CsrCcpResourceId) 32)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_SENSOR1 ((CsrCcpResourceId) 33)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_RANDOM2 ((CsrCcpResourceId) 35)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_RANDOM1 ((CsrCcpResourceId) 36)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_SS_AUDIO ((CsrCcpResourceId) 38)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_SS_NFC ((CsrCcpResourceId) 39)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_SS_GNSS ((CsrCcpResourceId) 40)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_SS_BLUECORE ((CsrCcpResourceId) 41)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_UNUSED1 ((CsrCcpResourceId) 43)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_HW3 ((CsrCcpResourceId) 45)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_HW2 ((CsrCcpResourceId) 46)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_HW1 ((CsrCcpResourceId) 47)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_CLOCK3 ((CsrCcpResourceId) 49)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_CLOCK2 ((CsrCcpResourceId) 50)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_CLOCK1 ((CsrCcpResourceId) 51)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_MUTEX ((CsrCcpResourceId) 53)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_PIO0 ((CsrCcpResourceId) 54)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_PIO1 ((CsrCcpResourceId) 55)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_PIO2 ((CsrCcpResourceId) 56)
#define CSR_CCP_RESOURCE_ID_UNIT_TEST_PIO3 ((CsrCcpResourceId) 57)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM0 ((CsrCcpResourceId) 64)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM1 ((CsrCcpResourceId) 65)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM2 ((CsrCcpResourceId) 66)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM3 ((CsrCcpResourceId) 67)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM4 ((CsrCcpResourceId) 68)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM5 ((CsrCcpResourceId) 69)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM6 ((CsrCcpResourceId) 70)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM7 ((CsrCcpResourceId) 71)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM8 ((CsrCcpResourceId) 72)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM9 ((CsrCcpResourceId) 73)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM10 ((CsrCcpResourceId) 74)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM11 ((CsrCcpResourceId) 75)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM12 ((CsrCcpResourceId) 76)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM13 ((CsrCcpResourceId) 77)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM14 ((CsrCcpResourceId) 78)
#define CSR_CCP_RESOURCE_ID_SUBSYSTEM15 ((CsrCcpResourceId) 79)
#define CSR_CCP_RESOURCE_ID_PIO0 ((CsrCcpResourceId) 128)
#define CSR_CCP_RESOURCE_ID_PIO1 ((CsrCcpResourceId) 129)
#define CSR_CCP_RESOURCE_ID_PIO2 ((CsrCcpResourceId) 130)
#define CSR_CCP_RESOURCE_ID_PIO3 ((CsrCcpResourceId) 131)
#define CSR_CCP_RESOURCE_ID_PIO4 ((CsrCcpResourceId) 132)
#define CSR_CCP_RESOURCE_ID_PIO5 ((CsrCcpResourceId) 133)
#define CSR_CCP_RESOURCE_ID_PIO6 ((CsrCcpResourceId) 134)
#define CSR_CCP_RESOURCE_ID_PIO7 ((CsrCcpResourceId) 135)
#define CSR_CCP_RESOURCE_ID_PIO8 ((CsrCcpResourceId) 136)
#define CSR_CCP_RESOURCE_ID_PIO9 ((CsrCcpResourceId) 137)
#define CSR_CCP_RESOURCE_ID_PIO10 ((CsrCcpResourceId) 138)
#define CSR_CCP_RESOURCE_ID_PIO11 ((CsrCcpResourceId) 139)
#define CSR_CCP_RESOURCE_ID_PIO12 ((CsrCcpResourceId) 140)
#define CSR_CCP_RESOURCE_ID_PIO13 ((CsrCcpResourceId) 141)
#define CSR_CCP_RESOURCE_ID_PIO14 ((CsrCcpResourceId) 142)
#define CSR_CCP_RESOURCE_ID_PIO15 ((CsrCcpResourceId) 143)
#define CSR_CCP_RESOURCE_ID_PIO16 ((CsrCcpResourceId) 144)
#define CSR_CCP_RESOURCE_ID_PIO17 ((CsrCcpResourceId) 145)
#define CSR_CCP_RESOURCE_ID_PIO18 ((CsrCcpResourceId) 146)
#define CSR_CCP_RESOURCE_ID_PIO19 ((CsrCcpResourceId) 147)
#define CSR_CCP_RESOURCE_ID_PIO20 ((CsrCcpResourceId) 148)
#define CSR_CCP_RESOURCE_ID_PIO21 ((CsrCcpResourceId) 149)
#define CSR_CCP_RESOURCE_ID_PIO22 ((CsrCcpResourceId) 150)
#define CSR_CCP_RESOURCE_ID_PIO23 ((CsrCcpResourceId) 151)
#define CSR_CCP_RESOURCE_ID_PIO24 ((CsrCcpResourceId) 152)
#define CSR_CCP_RESOURCE_ID_PIO25 ((CsrCcpResourceId) 153)
#define CSR_CCP_RESOURCE_ID_PIO26 ((CsrCcpResourceId) 154)
#define CSR_CCP_RESOURCE_ID_PIO27 ((CsrCcpResourceId) 155)
#define CSR_CCP_RESOURCE_ID_PIO28 ((CsrCcpResourceId) 156)
#define CSR_CCP_RESOURCE_ID_PIO29 ((CsrCcpResourceId) 157)
#define CSR_CCP_RESOURCE_ID_PIO30 ((CsrCcpResourceId) 158)
#define CSR_CCP_RESOURCE_ID_PIO31 ((CsrCcpResourceId) 159)
#define CSR_CCP_RESOURCE_ID_PIO32 ((CsrCcpResourceId) 160)
#define CSR_CCP_RESOURCE_ID_PIO33 ((CsrCcpResourceId) 161)
#define CSR_CCP_RESOURCE_ID_PIO34 ((CsrCcpResourceId) 162)
#define CSR_CCP_RESOURCE_ID_PIO35 ((CsrCcpResourceId) 163)
#define CSR_CCP_RESOURCE_ID_PIO92 ((CsrCcpResourceId) 220)
#define CSR_CCP_RESOURCE_ID_PIO93 ((CsrCcpResourceId) 221)
#define CSR_CCP_RESOURCE_ID_PIO94 ((CsrCcpResourceId) 222)
#define CSR_CCP_RESOURCE_ID_PIO95 ((CsrCcpResourceId) 223)
#define CSR_CCP_RESOURCE_ID_RNG ((CsrCcpResourceId) 512)
#define CSR_CCP_RESOURCE_ID_WLAN_BT_FEC ((CsrCcpResourceId) 513)
#define CSR_CCP_RESOURCE_ID_BT_REF_CLOCK ((CsrCcpResourceId) 514)
#define CSR_CCP_RESOURCE_ID_PMU_MIN_VOLTAGE_1V1 ((CsrCcpResourceId) 526)
#define CSR_CCP_RESOURCE_ID_PMU_MIN_VOLTAGE_1V2 ((CsrCcpResourceId) 527)
#define CSR_CCP_RESOURCE_ID_PMU_MIN_VOLTAGE_1V4 ((CsrCcpResourceId) 529)
#define CSR_CCP_RESOURCE_ID_PMU_MIN_VOLTAGE_1V6 ((CsrCcpResourceId) 531)
#define CSR_CCP_RESOURCE_ID_PMU_MIN_VOLTAGE_1V8 ((CsrCcpResourceId) 533)
#define CSR_CCP_RESOURCE_ID_SMPS_8MHZ_CLOCK_CHARGE_PUMP ((CsrCcpResourceId) 597)
#define CSR_CCP_RESOURCE_ID_SMPS_8MHZ_CLOCK_CORE ((CsrCcpResourceId) 599)
#define CSR_CCP_RESOURCE_ID_SMPS_8MHZ_CLOCK_PA ((CsrCcpResourceId) 601)
#define CSR_CCP_RESOURCE_ID_PIO_CHARGE_PUMP ((CsrCcpResourceId) 603)
#define CSR_CCP_RESOURCE_ID_PIO27_24_VDD_PADS ((CsrCcpResourceId) 605)
#define CSR_CCP_RESOURCE_ID_PIO27_25_VDD_PADS ((CsrCcpResourceId) 605)
#define CSR_CCP_RESOURCE_ID_PIO31_28_VDD_PADS ((CsrCcpResourceId) 606)
#define CSR_CCP_RESOURCE_ID_PIO31_28_24_VDD_PADS ((CsrCcpResourceId) 606)
#define CSR_CCP_RESOURCE_ID_PIO27_24_CHARGE_PUMP ((CsrCcpResourceId) 607)
#define CSR_CCP_RESOURCE_ID_PIO27_25_CHARGE_PUMP ((CsrCcpResourceId) 607)
#define CSR_CCP_RESOURCE_ID_PIO31_28_CHARGE_PUMP ((CsrCcpResourceId) 609)
#define CSR_CCP_RESOURCE_ID_PIO31_28_24_CHARGE_PUMP ((CsrCcpResourceId) 609)
#define CSR_CCP_RESOURCE_ID_PMU_SMPS_CORE_PWM_MODE ((CsrCcpResourceId) 611)
#define CSR_CCP_RESOURCE_ID_PMU_SMPS_WLAN_PA ((CsrCcpResourceId) 613)
#define CSR_CCP_RESOURCE_ID_AUX_240MHZ_CLOCK_MAIN ((CsrCcpResourceId) 615)
#define CSR_CCP_RESOURCE_ID_AUX_240MHZ_CLOCK_HSIC ((CsrCcpResourceId) 616)
#define CSR_CCP_RESOURCE_ID_AUX_240MHZ_CLOCK_WLAN ((CsrCcpResourceId) 617)
#define CSR_CCP_RESOURCE_ID_PMU_SMPS_CORE_HP ((CsrCcpResourceId) 618)
#define CSR_CCP_RESOURCE_ID_XTAL_CLKGEN_BUF_EN ((CsrCcpResourceId) 620)
#define CSR_CCP_RESOURCE_ID_XTAL_WIFI_BUF_EN ((CsrCcpResourceId) 621)
#define CSR_CCP_RESOURCE_ID_PCM_PIOS ((CsrCcpResourceId) 622)
#define CSR_CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_32K ((CsrCcpResourceId) 623)
#define CSR_CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_NCO_FAST ((CsrCcpResourceId) 624)
#define CSR_CCP_RESOURCE_ID_SYSTEM_CLOCK_MIN_AUX_PLL ((CsrCcpResourceId) 625)
#define CSR_CCP_RESOURCE_ID_CHIP ((CsrCcpResourceId) 626)
#define CSR_CCP_RESOURCE_ID_CLOCK_REQUEST ((CsrCcpResourceId) 627)
#define CSR_CCP_RESOURCE_ID_AUX_PLL_WIFI_BUF_EN ((CsrCcpResourceId) 628)
#define CSR_CCP_RESOURCE_ID_AUX_PLL_BT_BUF_EN ((CsrCcpResourceId) 629)
#define CSR_CCP_RESOURCE_ID_AUX_160MHZ_CLOCK ((CsrCcpResourceId) 630)
#define CSR_CCP_RESOURCE_ID_AUX_480MHZ_CLOCK ((CsrCcpResourceId) 631)
#define CSR_CCP_RESOURCE_ID_AUX_120MHZ_CLOCK ((CsrCcpResourceId) 632)
#define CSR_CCP_RESOURCE_ID_AUX_80MHZ_ANA_CLOCK ((CsrCcpResourceId) 633)
#define CSR_CCP_RESOURCE_ID_CURATOR_USB_HUB ((CsrCcpResourceId) 634)
#define CSR_CCP_RESOURCE_ID_ULPI_PIOS ((CsrCcpResourceId) 635)
#define CSR_CCP_RESOURCE_ID_APPS_USB_HOST ((CsrCcpResourceId) 636)
#define CSR_CCP_RESOURCE_ID_APPS_SD_HOST_SLOT0 ((CsrCcpResourceId) 637)
#define CSR_CCP_RESOURCE_ID_APPS_SD_HOST_SLOT1 ((CsrCcpResourceId) 638)
#define CSR_CCP_RESOURCE_ID_PLL_MCLK ((CsrCcpResourceId) 639)

/*******************************************************************************

  NAME
    CCP_RESOURCE_PARAMS

  DESCRIPTION
    Parameters associated with resources in some way, as documented

 VALUES
    CCP_RESOURCE_PARAMS_MAX_RNG_WORDS - The maximum number of 16-bit words that
                                        can be requested from
                                        CCP_RESOURCE_ID_RNG in one request.
                                        This should not be changed without
                                        checking against the implementation on
                                        the Curator.  Values 8 and 16 should be
                                        unproblematic.

*******************************************************************************/
typedef CsrUint16 CsrCcpResourceParams;
#define CCP_RESOURCE_PARAMS_MAX_RNG_WORDS ((CsrCcpResourceParams) 8)

/*******************************************************************************

  NAME
    CCP_RESOURCE_RESULT

  DESCRIPTION
    Resource results are codes indicating the result of a CCP request New
    result codes should be added here and the COUNT value incremented
    appropriately.

 VALUES
    CCP_RESOURCE_RESULT_SUCCESS
                   - SUCCESS indicates a successful operation
    CCP_RESOURCE_RESULT_CANCELLED
                   - CANCELLED indicates a resource request was cancelled before
                     the request was honoured.
    CCP_RESOURCE_RESULT_NO_DATA
                   - NO_DATA indicates that a resource request was made that
                     included data, but the resource does not handle data.
    CCP_RESOURCE_RESULT_NEED_DATA
                   - NEED_DATA indicates that a resource request was made with
                     no data to a resource that requres data supplied on
                     acquisition.
    CCP_RESOURCE_RESULT_BAD_DATA
                   - BAD_DATA indicates that data was passed to the resource,
                     but the resource found the data unacceptable.  This
                     typically means the format of data is not valid for the
                     specific resource. The resource's own documenation should
                     be consulted. The resource has therefore been released.
    CCP_RESOURCE_RESULT_PENDING
                   - PENDING is not an error; it indicates that a request or
                     release is pending.  This may appear in queries, but is not
                     seen in response to the original request as by that time
                     the condition that cause the resource acquisition or
                     release to be pending will have been resolved.
    CCP_RESOURCE_RESULT_ALLOC_FAILURE
                   - The Curator failed to allocate memory for handling this
                     request.  This is a temporary condition; the requester may
                     try again later.
    CCP_RESOURCE_RESULT_BAD_FLAG
                   - An invalid flag was passed with a RESOURCE_DATA_REQ.
    CCP_RESOURCE_RESULT_COUNT
                   - COUNT is not a valid result code; it indicates the number
                     of valid result codes.
    CCP_RESOURCE_RESULT_REVOKED
                   - REVOKED indicates a resource request was revoked before the
                     request was fully processed.  This is an infrequent
                     response indicating a crossover in messages.
    CCP_RESOURCE_RESULT_DEFERRED
                   - DEFERRED indicates a resource request was deferred because
                     the resource was temporarily unavailable, but may be be
                     available again in the future.  The requester should make
                     another request later.
    CCP_RESOURCE_RESULT_IN_USE
                   - IN_USE indicates a resource request was rejected because
                     the resource is already in use.
    CCP_RESOURCE_RESULT_UNAVAILABLE
                   - UNAVAILABLE indicates a resource request was rejected
                     because the resource is marked as permanently unavailable;
                     for example, it has been turned off by user request or some
                     required hardware is not available.  This does not
                     necessarily mean the resource will never be available,
                     merely that the Curator has no reason to believe it ever
                     will.
    CCP_RESOURCE_RESULT_ALREADY_ACQUIRED
                   - ALREADY_ACQUIRED indicates a resource request was rejected
                     because the requesting subsystem already owns the resource.
                     This indicates a sequencing problem within the subsystem's
                     own resource arbitration. Note that even multiply
                     acquirable (reference counted) resources may only be
                     acquired once by each subsystem; this is to avoid the
                     necessity of per-subsystem reference counts.
    CCP_RESOURCE_RESULT_NEVER_ACQUIRED
                   - NEVER_ACQUIRED indicates a release request was rejected
                     because the requesting subsystem had not previously
                     acquired the resource.  This suggests there is a sequencing
                     problem within the subsystem's own resource arbitration.
                     Note that dependent resources should not be released
                     directly, only by releasing the originally requested
                     resource.
    CCP_RESOURCE_RESULT_REVOKE_XOVER
                   - REVOKE_XOVER indicates that a release request was rejected
                     because the Curator has already asked the subsystem to
                     revoke its use of the resource.  The resource has therefore
                     not yet been released.  The subsystem should reply to the
                     revoke request; at that point the resource is considered
                     released.
    CCP_RESOURCE_RESULT_ID_UNKNOWN
                   - ID_UNKNOWN indicates the resource request referred to a
                     resource identifier not compiled into the Curator database,
                     and hence that the hardware referred to is not present on
                     the system.  The identifier may still be valid.

*******************************************************************************/
typedef CsrUint16 CsrCcpResourceResult;
#define CCP_RESOURCE_RESULT_SUCCESS ((CsrCcpResourceResult) 0)
#define CCP_RESOURCE_RESULT_CANCELLED ((CsrCcpResourceResult) 1)
#define CCP_RESOURCE_RESULT_REVOKED ((CsrCcpResourceResult) 2)
#define CCP_RESOURCE_RESULT_DEFERRED ((CsrCcpResourceResult) 3)
#define CCP_RESOURCE_RESULT_IN_USE ((CsrCcpResourceResult) 4)
#define CCP_RESOURCE_RESULT_UNAVAILABLE ((CsrCcpResourceResult) 5)
#define CCP_RESOURCE_RESULT_ALREADY_ACQUIRED ((CsrCcpResourceResult) 6)
#define CCP_RESOURCE_RESULT_NEVER_ACQUIRED ((CsrCcpResourceResult) 7)
#define CCP_RESOURCE_RESULT_REVOKE_XOVER ((CsrCcpResourceResult) 8)
#define CCP_RESOURCE_RESULT_ID_UNKNOWN ((CsrCcpResourceResult) 9)
#define CCP_RESOURCE_RESULT_NO_DATA ((CsrCcpResourceResult) 10)
#define CCP_RESOURCE_RESULT_NEED_DATA ((CsrCcpResourceResult) 11)
#define CCP_RESOURCE_RESULT_BAD_DATA ((CsrCcpResourceResult) 12)
#define CCP_RESOURCE_RESULT_PENDING ((CsrCcpResourceResult) 13)
#define CCP_RESOURCE_RESULT_ALLOC_FAILURE ((CsrCcpResourceResult) 14)
#define CCP_RESOURCE_RESULT_BAD_FLAG ((CsrCcpResourceResult) 15)
#define CCP_RESOURCE_RESULT_COUNT ((CsrCcpResourceResult) 16)

/*******************************************************************************

  NAME
    CCP_RESOURCE_STATUS

  DESCRIPTION
    Resource statuses apply to resources themselves New status codes should
    be added here and the COUNT value incremented as appropriate.

 VALUES
    CCP_RESOURCE_ST_INVALID
                   - INVALID is not a valid status; it indicates the status for
                     the resource has not been initialised, or in messages that
                     the resource to which it refers is not present on the
                     current system.
    CCP_RESOURCE_ST_AVAILABLE
                   - AVAILABLE indicates the resource is not in use and may be
                     requested.
    CCP_RESOURCE_ST_RELINQUISHING
                   - RELINQUISHING indicates the resource is being relinquished
                     by its handler and will be marked as AVAILABLE when that is
                     done.  Most resources can be relinquished synchronously and
                     this state is not seen.
    CCP_RESOURCE_ST_RELINQUISH_DONE
                   - RELINQUISH_DONE indicate a resource has successfully been
                     relinquished by its handler but the Curator has not yet
                     updated its records to indicate this.  This is a
                     transitional state.
    CCP_RESOURCE_ST_REVOKE_RELEASE_PENDING
                   - REVOKE_RELEASE_PENDING indicates a revocation response for
                     a resource has been received and a release request will be
                     generated internally.  Once the release request is
                     generated the status goes to ACQUIRED until the release is
                     processed.
    CCP_RESOURCE_ST_ACQUIRE_PENDING_DATA_OUTPUT
                   - ACQUIRE_PENDING_DATA_OUTPUT indicates the resource was
                     successfully acquired, but we are awaiting allocation of
                     memory for passing data back to the requester.
    CCP_RESOURCE_ST_COUNT
                   - COUNT is not a valid status; it indicates the number of
                     valid status codes.
    CCP_RESOURCE_ST_UNAVAILABLE
                   - UNAVAILABLE indicates the resource is not in use and is
                     unvailable because the resource's handler has announced
                     this is the case.  See notes on
                     CCP_RESOURCE_RESULT_UNAVAILABLE.
    CCP_RESOURCE_ST_DEFERRED
                   - DEFERRED indicates the resource is not currently available
                     but is likely to become so.  This is used for resources
                     that take some time betwen uses; for example, a random
                     number generator needs to be replenished.  However, this
                     status is not seen in response to a request for a queued
                     resource as the request remains queued until the condition
                     is resolved.
    CCP_RESOURCE_ST_ACQUIRING
                   - ACQUIRING indicates the handler of a resource is processing
                     the request and will report when the resource is fully
                     acquired. Many resources can be acquired syncrhonously, in
                     which case this state is not seen.
    CCP_RESOURCE_ST_ACQUIRE_DONE
                   - ACQUIRE_DONE indicates the resource has been acquired by
                     its handler but the Curator has not yet updated its records
                     to indicate the new owner.  This is a transitional state.
    CCP_RESOURCE_ST_ACQUIRED
                   - ACQUIRED indicates the resource has succesfully been
                     acquired and is in use by whoever requested it.  The
                     expectation is that most resources present on the system
                     will be in one of the states AVAILABLE or ACQUIRED (or one
                     of the two variants of ACQUIRED listed below) the vast
                     majority of the time.
    CCP_RESOURCE_ST_ACQUIRED_QUEUE
                   - ACQUIRED_QUEUE indicates the resource is acquired and in
                     use, and at least one further request for the resource is
                     queued within the Curator.  This state is only used for
                     resources where queueing of requests is permitted, else
                     requests for an acquired resource are rejected immediately.
    CCP_RESOURCE_ST_ACQUIRED_REVOCABLE
                   - ACQUIRED_REVOCABLE is similar to ACQUIRED_QUEUE, but as the
                     resource is revocable the resource handler has been
                     informed there is a further request for the resource. The
                     handler may (at its option) issue a revoke request, but has
                     not done so yet.
    CCP_RESOURCE_ST_REVOKING
                   - REVOKING indicates the Curator is waiting for a response to
                     a request to revoke the resource, at which point it will
                     transfer ownership to a new owner.  This state only applies
                     for singly acquirable resources with both the REVOKE and
                     QUEUE bit flags that have been acquired by a direct request
                     to the Curator (i.e. not as a dependency; revocation
                     implies all dependencies must also be revoked)

*******************************************************************************/
typedef CsrUint16 CsrCcpResourceStatus;
#define CCP_RESOURCE_ST_INVALID ((CsrCcpResourceStatus) 0)
#define CCP_RESOURCE_ST_AVAILABLE ((CsrCcpResourceStatus) 1)
#define CCP_RESOURCE_ST_UNAVAILABLE ((CsrCcpResourceStatus) 2)
#define CCP_RESOURCE_ST_DEFERRED ((CsrCcpResourceStatus) 3)
#define CCP_RESOURCE_ST_ACQUIRING ((CsrCcpResourceStatus) 4)
#define CCP_RESOURCE_ST_ACQUIRE_DONE ((CsrCcpResourceStatus) 5)
#define CCP_RESOURCE_ST_ACQUIRED ((CsrCcpResourceStatus) 6)
#define CCP_RESOURCE_ST_ACQUIRED_QUEUE ((CsrCcpResourceStatus) 7)
#define CCP_RESOURCE_ST_ACQUIRED_REVOCABLE ((CsrCcpResourceStatus) 8)
#define CCP_RESOURCE_ST_REVOKING ((CsrCcpResourceStatus) 9)
#define CCP_RESOURCE_ST_RELINQUISHING ((CsrCcpResourceStatus) 10)
#define CCP_RESOURCE_ST_RELINQUISH_DONE ((CsrCcpResourceStatus) 11)
#define CCP_RESOURCE_ST_REVOKE_RELEASE_PENDING ((CsrCcpResourceStatus) 12)
#define CCP_RESOURCE_ST_ACQUIRE_PENDING_DATA_OUTPUT ((CsrCcpResourceStatus) 13)
#define CCP_RESOURCE_ST_COUNT ((CsrCcpResourceStatus) 14)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS

  DESCRIPTION

 VALUES
    CCP_SERVICE_CLASS_MISC      -
    CCP_SERVICE_CLASS_BLUETOOTH -
    CCP_SERVICE_CLASS_WLAN      -
    CCP_SERVICE_CLASS_GNSS      -
    CCP_SERVICE_CLASS_ANY       -
    CCP_SERVICE_CLASS_NFC       -
    CCP_SERVICE_CLASS_AUDIO     -
    CCP_SERVICE_CLASS_KALIMBA   -
    CCP_SERVICE_CLASS_ARM       -
    CCP_SERVICE_CLASS_APPS      -

*******************************************************************************/
typedef unsigned int CsrCcpServiceClass;
#define CCP_SERVICE_CLASS_MISC ((CsrCcpServiceClass) 0)
#define CCP_SERVICE_CLASS_BLUETOOTH ((CsrCcpServiceClass) 1)
#define CCP_SERVICE_CLASS_WLAN ((CsrCcpServiceClass) 2)
#define CCP_SERVICE_CLASS_GNSS ((CsrCcpServiceClass) 3)
#define CCP_SERVICE_CLASS_NFC ((CsrCcpServiceClass) 4)
#define CCP_SERVICE_CLASS_AUDIO ((CsrCcpServiceClass) 5)
#define CCP_SERVICE_CLASS_KALIMBA ((CsrCcpServiceClass) 6)
#define CCP_SERVICE_CLASS_ARM ((CsrCcpServiceClass) 7)
#define CCP_SERVICE_CLASS_APPS ((CsrCcpServiceClass) 8)
#define CCP_SERVICE_CLASS_ANY ((CsrCcpServiceClass) 31)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_ANY_INDEX

  DESCRIPTION
    Service indexes appying to any service class. For this reason the name of
    the class does not appear in the individual definitions. Indexes need to
    be combined with service classes to form the full ID. If adding
    definitions here, please update hydra_service.h in the firmware which
    generates the full ID by combining the values.

 VALUES
    CCP_SERVICE_INDEX_ANY - The wildcard, used for requesting all matching
                            services or indicating that no service has yet been
                            selected.

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassAnyIndex;
#define CCP_SERVICE_INDEX_ANY ((CsrCcpServiceClassAnyIndex) 31)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_APPS_INDEX

  DESCRIPTION
    Service indexes for CCP_SERVICE_CLASS_APPS. Indexes need to be combined
    with service classes to form the full ID. If adding definitions here,
    please update hydra_service.h in the firmware which generates the full ID
    by combining the values.

 VALUES
    CCP_SERVICE_CLASS_APPS_INDEX_APPS_STANDBY
                   - Apps service standby. This causes the apps processing
                     system to start and wait for any further commands, but
                     causes no specific apps processing. Note this is distinct
                     from the subsystem standby (CCP_SERVICE_ID_STANDBY) as it
                     is directly wired to apps processing and can be used with a
                     wildcard provider address.

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassAppsIndex;
#define CCP_SERVICE_CLASS_APPS_INDEX_APPS_STANDBY ((CsrCcpServiceClassAppsIndex) 0)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_AUDIO_INDEX

  DESCRIPTION
    Service indexes for CCP_SERVICE_CLASS_AUDIO. Indexes need to be combined
    with service classes to form the full ID. If adding definitions here,
    please update hydra_service.h in the firmware which generates the full ID
    by combining the values.

 VALUES
    CCP_SERVICE_CLASS_AUDIO_INDEX_AUDIO_ACCMD_OVER_ISP
                   - Audio ACCMD Service. This service establishes a channel to
                     communicate ACCMD commands over ISP.
    CCP_SERVICE_CLASS_AUDIO_INDEX_AUDIO_STANDBY
                   - Audio service standby. This causes the audio processing
                     system to start and wait for any further commands, but
                     causes no specific audio processing. Note this is distinct
                     from the subsystem standby (CCP_SERVICE_ID_STANDBY) as it
                     is directly wired to audio processing and can be used with
                     a wildcard provider address.
    CCP_SERVICE_CLASS_AUDIO_INDEX_AUDIO_SCO_PROCESSING
                   - Audio SCO Processing service. This service provides the
                     mechanism for transferring SCO from-air and to-air data to
                     and from the Audio subsystem for processing and/or routing
                     to an audio interface hosted by the Audio subsystem (e.g.
                     PCM).

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassAudioIndex;
#define CCP_SERVICE_CLASS_AUDIO_INDEX_AUDIO_ACCMD_OVER_ISP ((CsrCcpServiceClassAudioIndex) 0)
#define CCP_SERVICE_CLASS_AUDIO_INDEX_AUDIO_STANDBY ((CsrCcpServiceClassAudioIndex) 1)
#define CCP_SERVICE_CLASS_AUDIO_INDEX_AUDIO_SCO_PROCESSING ((CsrCcpServiceClassAudioIndex) 2)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX

  DESCRIPTION
    Service indexes for CCP_SERVICE_CLASS_BLUETOOTH. Indexes need to be
    combined with service classes to form the full ID. If adding definitions
    here, please update hydra_service.h in the firmware which generates the
    full ID by combining the values.

 VALUES
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_HCI
                   - Bluetooth HCI service
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_COEXISTENCE
                   - Bluetooth coexistence service. This will be started when
                     Bluetooth is running and some other radio service,
                     typically wireless LAN, also is.
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_TEST
                   - Bluetooth test service. This is run without a standard host
                     connection; any communication is probably via CUCMD on the
                     Curator side, BCCMD on the Bluetooth side, although it may
                     use transaction bridge.
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_TO_AIR_SHUNT
                   - Bluetooth to-air shunt service This service provides a
                     to-air shunt facility for A2DP
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_FROM_AIR_SHUNT
                   - Bluetooth from-air shunt service This service provides a
                     from-air shunt facility for A2DP
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_INFORMATION
                   - Bluetooth information service This service provides
                     "information", canonically the BDADDR for the use of AptX
                     licensing, but may be extended at need
    CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_FULL_STACK
                   - Bluetooth full stack service (may depend on BLUETOOTH_HCI
                     if this is provided by a different subsystem)

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassBluetoothIndex;
#define CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_HCI ((CsrCcpServiceClassBluetoothIndex) 0)
#define CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_COEXISTENCE ((CsrCcpServiceClassBluetoothIndex) 1)
#define CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_TEST ((CsrCcpServiceClassBluetoothIndex) 2)
#define CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_TO_AIR_SHUNT ((CsrCcpServiceClassBluetoothIndex) 3)
#define CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_FROM_AIR_SHUNT ((CsrCcpServiceClassBluetoothIndex) 4)
#define CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_INFORMATION ((CsrCcpServiceClassBluetoothIndex) 5)
#define CCP_SERVICE_CLASS_BLUETOOTH_INDEX_BLUETOOTH_FULL_STACK ((CsrCcpServiceClassBluetoothIndex) 6)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_GNSS_INDEX

  DESCRIPTION
    Service indexes for CCP_SERVICE_CLASS_GNSS. Indexes need to be combined
    with service classes to form the full ID. If adding definitions here,
    please update hydra_service.h in the firmware which generates the full ID
    by combining the values.

 VALUES
    CCP_SERVICE_CLASS_GNSS_INDEX_GNSS_MEIF
                   - GNSS with MEIF interface.

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassGnssIndex;
#define CCP_SERVICE_CLASS_GNSS_INDEX_GNSS_MEIF ((CsrCcpServiceClassGnssIndex) 0)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_MISC_INDEX

  DESCRIPTION
    Service indexes for CCP_SERVICE_CLASS_MISC. Indexes need to be combined
    with service classes to form the full ID. If adding definitions here,
    please update hydra_service.h in the firmware which generates the full ID
    by combining the values.

 VALUES
    CCP_SERVICE_CLASS_MISC_INDEX_STANDBY
                   - Standby service, keeps subsystem on but has no other effect
    CCP_SERVICE_CLASS_MISC_INDEX_SERVICE_TEST
                   - Reserved for testing of the service management framework
                     itself.  This will never be presented as a real service in
                     production.  (It is not a service for testing the chip.)

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassMiscIndex;
#define CCP_SERVICE_CLASS_MISC_INDEX_STANDBY ((CsrCcpServiceClassMiscIndex) 0)
#define CCP_SERVICE_CLASS_MISC_INDEX_SERVICE_TEST ((CsrCcpServiceClassMiscIndex) 30)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_NFC_INDEX

  DESCRIPTION
    Service indexes for CCP_SERVICE_CLASS_NFC. Indexes need to be combined
    with service classes to form the full ID. If adding definitions here,
    please update hydra_service.h in the firmware which generates the full ID
    by combining the values.

 VALUES
    CCP_SERVICE_CLASS_NFC_INDEX_NFC_NCI
                   - NFC with standard host interface.

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassNfcIndex;
#define CCP_SERVICE_CLASS_NFC_INDEX_NFC_NCI ((CsrCcpServiceClassNfcIndex) 0)

/*******************************************************************************

  NAME
    CCP_SERVICE_CLASS_WLAN_INDEX

  DESCRIPTION
    Service indexes for CCP_SERVICE_CLASS_WLAN. Indexes need to be combined
    with service classes to form the full ID. If adding definitions here,
    please update hydra_service.h in the firmware which generates the full ID
    by combining the values.

 VALUES
    CCP_SERVICE_CLASS_WLAN_INDEX_WLAN_HIP
                   - Wireless LAN with UniFi HIP interface to host.
    CCP_SERVICE_CLASS_WLAN_INDEX_WLAN_TEST
                   - Wireless LAN test service. This is done by downloading a
                     special patch file. The file to download is given in an
                     option IE.
    CCP_SERVICE_CLASS_WLAN_INDEX_WLAN_COEXISTENCE
                   - Wireless LAN coexistence service. This will be started when
                     wireless LAN is running and some other radio service,
                     typically Bluetooth, also is.

*******************************************************************************/
typedef unsigned int CsrCcpServiceClassWlanIndex;
#define CCP_SERVICE_CLASS_WLAN_INDEX_WLAN_HIP ((CsrCcpServiceClassWlanIndex) 0)
#define CCP_SERVICE_CLASS_WLAN_INDEX_WLAN_TEST ((CsrCcpServiceClassWlanIndex) 1)
#define CCP_SERVICE_CLASS_WLAN_INDEX_WLAN_COEXISTENCE ((CsrCcpServiceClassWlanIndex) 2)

/*******************************************************************************

  NAME
    CCP_SERVICE_MULTIPLICITY

  DESCRIPTION

 VALUES
    CCP_SERVICE_MULT_SINGLE   -
    CCP_SERVICE_MULT_MULTIPLE -
    CCP_SERVICE_MULT_COUNT    -
    CCP_SERVICE_MULT_AUTO     -

*******************************************************************************/
typedef unsigned int CsrCcpServiceMultiplicity;
#define CCP_SERVICE_MULT_SINGLE ((CsrCcpServiceMultiplicity) 0)
#define CCP_SERVICE_MULT_MULTIPLE ((CsrCcpServiceMultiplicity) 1)
#define CCP_SERVICE_MULT_COUNT ((CsrCcpServiceMultiplicity) 2)
#define CCP_SERVICE_MULT_AUTO ((CsrCcpServiceMultiplicity) 3)

/*******************************************************************************

  NAME
    CCP_SERVICE_PROVIDER

  DESCRIPTION

 VALUES
    CCP_SERVICE_PROVIDER_1    -
    CCP_SERVICE_PROVIDER_HOST -
    CCP_SERVICE_PROVIDER_2    -
    CCP_SERVICE_PROVIDER_3    -
    CCP_SERVICE_PROVIDER_ANY  -
    CCP_SERVICE_PROVIDER_4    -
    CCP_SERVICE_PROVIDER_5    -
    CCP_SERVICE_PROVIDER_6    -
    CCP_SERVICE_PROVIDER_7    -

*******************************************************************************/
typedef unsigned int CsrCcpServiceProvider;
#define CCP_SERVICE_PROVIDER_1 ((CsrCcpServiceProvider) 1)
#define CCP_SERVICE_PROVIDER_2 ((CsrCcpServiceProvider) 2)
#define CCP_SERVICE_PROVIDER_3 ((CsrCcpServiceProvider) 3)
#define CCP_SERVICE_PROVIDER_4 ((CsrCcpServiceProvider) 4)
#define CCP_SERVICE_PROVIDER_5 ((CsrCcpServiceProvider) 5)
#define CCP_SERVICE_PROVIDER_6 ((CsrCcpServiceProvider) 6)
#define CCP_SERVICE_PROVIDER_7 ((CsrCcpServiceProvider) 7)
#define CCP_SERVICE_PROVIDER_HOST ((CsrCcpServiceProvider) 16)
#define CCP_SERVICE_PROVIDER_ANY ((CsrCcpServiceProvider) 31)

/*******************************************************************************

  NAME
    CCP_SERVICE_REASON

  DESCRIPTION

 VALUES
    success                            -
    no_longer_triggered                -
    operation_in_progress              -
    dependency_failed                  -
    missing_advertised_parameter       -
    missing_consumer_parameter         -
    missing_provider_parameter         -
    invalid_advertised_parameter       -
    invalid_consumer_parameter         -
    invalid_provider_parameter         -
    unacceptable_consumer_parameter    -
    unacceptable_provider_parameter    -
    invalid_option                     -
    unacceptable_option                -
    unvailable_option                  -
    consumer_crashed                   -
    provider_crashed                   -
    powering_off                       -
    truncated                          -
    bad_pdu_format                     -
    invalid_advertised_ie              -
    invalid_consumer_ie                -
    invalid_provider_ie                -
    invalid_service                    -
    bad_advertised_record_length       -
    bad_consumer_record_length         -
    bad_provider_record_length         -
    missing_record                     -
    no_match                           -
    not_advertised                     -
    invalid_provider                   -
    invalid_stag                       -
    not_participant                    -
    invalid_provider_state             -
    invalid_consumer_state             -
    invalid_provider_pdu               -
    invalid_consumer_pdu               -
    no_channel                         -
    insufficient_curator_resources     -
    insufficient_participant_resources -
    incompatible_version               -
    in_use                             -

*******************************************************************************/
typedef CsrUint16 CsrCcpServiceReason;
#define CSR_CCP_SERVICE_REASON_SUCCESS ((CsrCcpServiceReason) 0)
#define CSR_CCP_SERVICE_REASON_NO_LONGER_TRIGGERED ((CsrCcpServiceReason) 1)
#define CSR_CCP_SERVICE_REASON_POWERING_OFF ((CsrCcpServiceReason) 2)
#define CSR_CCP_SERVICE_REASON_TRUNCATED ((CsrCcpServiceReason) 3)
#define CSR_CCP_SERVICE_REASON_BAD_PDU_FORMAT ((CsrCcpServiceReason) 32)
#define CSR_CCP_SERVICE_REASON_INVALID_ADVERTISED_IE ((CsrCcpServiceReason) 33)
#define CSR_CCP_SERVICE_REASON_INVALID_CONSUMER_IE ((CsrCcpServiceReason) 34)
#define CSR_CCP_SERVICE_REASON_INVALID_PROVIDER_IE ((CsrCcpServiceReason) 35)
#define CSR_CCP_SERVICE_REASON_INVALID_SERVICE ((CsrCcpServiceReason) 36)
#define CSR_CCP_SERVICE_REASON_BAD_ADVERTISED_RECORD_LENGTH ((CsrCcpServiceReason) 37)
#define CSR_CCP_SERVICE_REASON_BAD_CONSUMER_RECORD_LENGTH ((CsrCcpServiceReason) 38)
#define CSR_CCP_SERVICE_REASON_BAD_PROVIDER_RECORD_LENGTH ((CsrCcpServiceReason) 39)
#define CSR_CCP_SERVICE_REASON_MISSING_RECORD ((CsrCcpServiceReason) 40)
#define CSR_CCP_SERVICE_REASON_NO_MATCH ((CsrCcpServiceReason) 41)
#define CSR_CCP_SERVICE_REASON_NOT_ADVERTISED ((CsrCcpServiceReason) 64)
#define CSR_CCP_SERVICE_REASON_INVALID_PROVIDER ((CsrCcpServiceReason) 65)
#define CSR_CCP_SERVICE_REASON_INVALID_STAG ((CsrCcpServiceReason) 66)
#define CSR_CCP_SERVICE_REASON_NOT_PARTICIPANT ((CsrCcpServiceReason) 67)
#define CSR_CCP_SERVICE_REASON_INVALID_PROVIDER_STATE ((CsrCcpServiceReason) 68)
#define CSR_CCP_SERVICE_REASON_INVALID_CONSUMER_STATE ((CsrCcpServiceReason) 69)
#define CSR_CCP_SERVICE_REASON_INVALID_PROVIDER_PDU ((CsrCcpServiceReason) 70)
#define CSR_CCP_SERVICE_REASON_INVALID_CONSUMER_PDU ((CsrCcpServiceReason) 71)
#define CSR_CCP_SERVICE_REASON_NO_CHANNEL ((CsrCcpServiceReason) 72)
#define CSR_CCP_SERVICE_REASON_INSUFFICIENT_CURATOR_RESOURCES ((CsrCcpServiceReason) 96)
#define CSR_CCP_SERVICE_REASON_INSUFFICIENT_PARTICIPANT_RESOURCES ((CsrCcpServiceReason) 97)
#define CSR_CCP_SERVICE_REASON_INCOMPATIBLE_VERSION ((CsrCcpServiceReason) 98)
#define CSR_CCP_SERVICE_REASON_IN_USE ((CsrCcpServiceReason) 99)
#define CSR_CCP_SERVICE_REASON_OPERATION_IN_PROGRESS ((CsrCcpServiceReason) 100)
#define CSR_CCP_SERVICE_REASON_DEPENDENCY_FAILED ((CsrCcpServiceReason) 101)
#define CSR_CCP_SERVICE_REASON_MISSING_ADVERTISED_PARAMETER ((CsrCcpServiceReason) 128)
#define CSR_CCP_SERVICE_REASON_MISSING_CONSUMER_PARAMETER ((CsrCcpServiceReason) 129)
#define CSR_CCP_SERVICE_REASON_MISSING_PROVIDER_PARAMETER ((CsrCcpServiceReason) 130)
#define CSR_CCP_SERVICE_REASON_INVALID_ADVERTISED_PARAMETER ((CsrCcpServiceReason) 131)
#define CSR_CCP_SERVICE_REASON_INVALID_CONSUMER_PARAMETER ((CsrCcpServiceReason) 132)
#define CSR_CCP_SERVICE_REASON_INVALID_PROVIDER_PARAMETER ((CsrCcpServiceReason) 133)
#define CSR_CCP_SERVICE_REASON_UNACCEPTABLE_CONSUMER_PARAMETER ((CsrCcpServiceReason) 134)
#define CSR_CCP_SERVICE_REASON_UNACCEPTABLE_PROVIDER_PARAMETER ((CsrCcpServiceReason) 135)
#define CSR_CCP_SERVICE_REASON_INVALID_OPTION ((CsrCcpServiceReason) 160)
#define CSR_CCP_SERVICE_REASON_UNACCEPTABLE_OPTION ((CsrCcpServiceReason) 161)
#define CSR_CCP_SERVICE_REASON_UNVAILABLE_OPTION ((CsrCcpServiceReason) 162)
#define CSR_CCP_SERVICE_REASON_CONSUMER_CRASHED ((CsrCcpServiceReason) 192)
#define CSR_CCP_SERVICE_REASON_PROVIDER_CRASHED ((CsrCcpServiceReason) 193)

/*******************************************************************************

  NAME
    CCP_SIGNAL_ID

  DESCRIPTION
    The following hostio pdus are for on-chip only messaging and have been
    given a range outside the other pdus to help optimise routing code.
    Messages between host and chip should use the normal range - add new ones
    before this comment.

 VALUES
    alive
                   -
    resource_query_req
                   -
    host_wake_sleep_req
                   -
    host_wake_sleep_ack_rsp
                   -
    host_wake_sleep_nak_rsp
                   -
    hostio_sdio_enable_fn_ind
                   -
    hostio_sdio_disable_fn_ind
                   -
    hostio_sdio_fn_ready_ind
                   -
    hostio_sdio_fn_running_ind
                   -
    hostio_sdio_fifo_error_ind
                   -
    hostio_sdio_fifo_error_rsp
                   -
    host_wake_wake_req
                   -
    nbcsp_channel_alloc_req
                   -
    nbcsp_channel_alloc_rsp
                   -
    nbcsp_channel_refine_rsp
                   -
    nbcsp_channel_dealloc_req
                   -
    hostio_usb_attach_req
                   -
    hostio_usb_attach_rsp
                   -
    hostio_usb_detach_ind
                   -
    hostio_usb_endpoint_req
                   -
    hostio_usb_endpoint_rsp
                   -
    hostio_usb_reset_ind
                   -
    host_wake_awake_ind
                   -
    hostio_usb_suspend_ind
                   -
    hostio_usb_resume_ind
                   -
    hostio_usb_resume_req
                   -
    deep_sleep_ready_no_deadline
                   -
    deep_sleep_ready_any
                   -
    aux_temperature_req
                   -
    aux_temperature_rsp
                   -
    service_dependency_start_req
                   -
    resource_query_rsp
                   -
    service_dependency_start_cfm
                   -
    service_dependency_start_failure_cfm
                   -
    resource_revoke_req
                   -
    resource_revoked_rsp
                   -
    deep_sleep_wake_mask
                   -
    deep_sleep_ready
                   -
    deep_sleep_ready_sloppy
                   -
    deep_sleep_wake_req
                   -
    deep_sleep_wake_rsp
                   -
    service_advertisement_add_req
                   -
    resource_req
                   -
    service_advertisement_add_rsp
                   -
    service_advertisement_remove_req
                   -
    service_advertisement_remove_rsp
                   -
    service_advertisement_query_req
                   -
    service_advertisement_query_rsp
                   -
    service_start_req
                   -
    service_start_pending_rsp
                   -
    service_advice
                   -
    service_starting_req
                   -
    service_starting_rsp
                   -
    resource_data_req
                   -
    service_starting_activation_req
                   -
    service_initiating_consumer_req
                   -
    service_initiating_consumer_rsp
                   -
    service_activation_req
                   -
    service_activation_rsp
                   -
    service_start_cfm
                   -
    service_start_failure_cfm
                   -
    service_starting_failure_inf
                   -
    service_starting_failure_rsp
                   -
    service_aux_cmd_consumer_req
                   -
    resource_assigned_rsp
                   -
    service_aux_cmd_provider_inf
                   -
    service_stop_req
                   -
    service_deactivation_req
                   -
    service_deactivation_rsp
                   -
    service_stopping_req
                   -
    service_stopping_rsp
                   -
    service_stop_cfm
                   -
    service_stop_failure_cfm
                   -
    service_stopping_failure_inf
                   -
    service_aux_cmd_consumer_failure_rsp
                   -
    resource_data_rsp
                   -
    service_stopping_failure_rsp
                   -
    service_initiating_provider_req
                   -
    service_initiating_provider_rsp
                   -
    service_terminated_req
                   -
    service_terminated_rsp
                   -
    service_aux_cmd_provider_req
                   -
    service_aux_cmd_consumer_inf
                   -
    service_aux_cmd_provider_failure_rsp
                   -
    subsystem_panic
                   -
    resource_unavail_rsp
                   -
    subsystem_fault
                   -
    subsystem_event_report
                   -
    host_event_report
                   -
    chip_init_req
                   -
    chip_init_rsp
                   -
    warm_restart_req
                   -
    self_restart_ind
                   -
    operational_ind
                   -
    tunnel_debug_cmd
                   -
    create_host_isp_link_req
                   -
    resource_release_req
                   -
    create_host_isp_link_rsp
                   -
    watchdog_chip_ping_req
                   -
    watchdog_chip_ping_rsp
                   -
    watchdog_subsystem_ping_req
                   -
    watchdog_subsystem_ping_rsp
                   -
    subsystem_crashed_ind
                   -
    subsystem_recovered_ind
                   -
    subsystem_version_req
                   -
    subsystem_version_rsp
                   -
    resource_revoked_cnf
                   -
    resource_released_rsp
                   -
    command_failure_ind
                   -
    symbol_lookup_req
                   -
    symbol_lookup_rsp
                   -
    meta_symbol_lookup_req
                   -
    meta_symbol_lookup_rsp
                   -
    subsystem_crashed_waiting_ind
                   -
    subsystem_crash_clear_req
                   -
    bit_config_req
                   -
    bit_config_rsp
                   -
    smps_8mhz_clock_config
                   -
    resource_not_released_rsp
                   -
    deep_sleep_wake_pio_req
                   -
    measurement_req
                   -
    measurement_rsp
                   -
    measurement_ind
                   -
    clock_info_req
                   -
    clock_info_rsp
                   -
    pmu_config_req
                   -
    pmu_config_rsp
                   -
    pmu_supply_voltage_ind
                   -
    subsystem_version_ind
                   -

*******************************************************************************/
typedef CsrUint16 CsrCcpSignalId;
#define CSR_CCP_SIGNAL_ID_ALIVE ((CsrCcpSignalId) 1)
#define CSR_CCP_SIGNAL_ID_RESOURCE_REQ ((CsrCcpSignalId) 2)
#define CSR_CCP_SIGNAL_ID_RESOURCE_DATA_REQ ((CsrCcpSignalId) 3)
#define CSR_CCP_SIGNAL_ID_RESOURCE_ASSIGNED_RSP ((CsrCcpSignalId) 4)
#define CSR_CCP_SIGNAL_ID_RESOURCE_DATA_RSP ((CsrCcpSignalId) 5)
#define CSR_CCP_SIGNAL_ID_RESOURCE_UNAVAIL_RSP ((CsrCcpSignalId) 6)
#define CSR_CCP_SIGNAL_ID_RESOURCE_RELEASE_REQ ((CsrCcpSignalId) 7)
#define CSR_CCP_SIGNAL_ID_RESOURCE_RELEASED_RSP ((CsrCcpSignalId) 8)
#define CSR_CCP_SIGNAL_ID_RESOURCE_NOT_RELEASED_RSP ((CsrCcpSignalId) 9)
#define CSR_CCP_SIGNAL_ID_RESOURCE_QUERY_REQ ((CsrCcpSignalId) 10)
#define CSR_CCP_SIGNAL_ID_RESOURCE_QUERY_RSP ((CsrCcpSignalId) 11)
#define CSR_CCP_SIGNAL_ID_RESOURCE_REVOKE_REQ ((CsrCcpSignalId) 12)
#define CSR_CCP_SIGNAL_ID_RESOURCE_REVOKED_RSP ((CsrCcpSignalId) 13)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_WAKE_MASK ((CsrCcpSignalId) 14)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_READY ((CsrCcpSignalId) 15)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_READY_SLOPPY ((CsrCcpSignalId) 16)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_WAKE_REQ ((CsrCcpSignalId) 17)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_WAKE_RSP ((CsrCcpSignalId) 18)
#define CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_ADD_REQ ((CsrCcpSignalId) 19)
#define CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_ADD_RSP ((CsrCcpSignalId) 20)
#define CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_REMOVE_REQ ((CsrCcpSignalId) 21)
#define CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_REMOVE_RSP ((CsrCcpSignalId) 22)
#define CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_QUERY_REQ ((CsrCcpSignalId) 23)
#define CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_QUERY_RSP ((CsrCcpSignalId) 24)
#define CSR_CCP_SIGNAL_ID_SERVICE_START_REQ ((CsrCcpSignalId) 25)
#define CSR_CCP_SIGNAL_ID_SERVICE_START_PENDING_RSP ((CsrCcpSignalId) 26)
#define CSR_CCP_SIGNAL_ID_SERVICE_ADVICE ((CsrCcpSignalId) 27)
#define CSR_CCP_SIGNAL_ID_SERVICE_STARTING_REQ ((CsrCcpSignalId) 28)
#define CSR_CCP_SIGNAL_ID_SERVICE_STARTING_RSP ((CsrCcpSignalId) 29)
#define CSR_CCP_SIGNAL_ID_SERVICE_STARTING_ACTIVATION_REQ ((CsrCcpSignalId) 30)
#define CSR_CCP_SIGNAL_ID_SERVICE_INITIATING_CONSUMER_REQ ((CsrCcpSignalId) 31)
#define CSR_CCP_SIGNAL_ID_SERVICE_INITIATING_CONSUMER_RSP ((CsrCcpSignalId) 32)
#define CSR_CCP_SIGNAL_ID_SERVICE_ACTIVATION_REQ ((CsrCcpSignalId) 33)
#define CSR_CCP_SIGNAL_ID_SERVICE_ACTIVATION_RSP ((CsrCcpSignalId) 34)
#define CSR_CCP_SIGNAL_ID_SERVICE_START_CFM ((CsrCcpSignalId) 35)
#define CSR_CCP_SIGNAL_ID_SERVICE_START_FAILURE_CFM ((CsrCcpSignalId) 36)
#define CSR_CCP_SIGNAL_ID_SERVICE_STARTING_FAILURE_INF ((CsrCcpSignalId) 37)
#define CSR_CCP_SIGNAL_ID_SERVICE_STARTING_FAILURE_RSP ((CsrCcpSignalId) 38)
#define CSR_CCP_SIGNAL_ID_SERVICE_AUX_CMD_CONSUMER_REQ ((CsrCcpSignalId) 39)
#define CSR_CCP_SIGNAL_ID_SERVICE_AUX_CMD_PROVIDER_INF ((CsrCcpSignalId) 40)
#define CSR_CCP_SIGNAL_ID_SERVICE_STOP_REQ ((CsrCcpSignalId) 41)
#define CSR_CCP_SIGNAL_ID_SERVICE_DEACTIVATION_REQ ((CsrCcpSignalId) 42)
#define CSR_CCP_SIGNAL_ID_SERVICE_DEACTIVATION_RSP ((CsrCcpSignalId) 43)
#define CSR_CCP_SIGNAL_ID_SERVICE_STOPPING_REQ ((CsrCcpSignalId) 44)
#define CSR_CCP_SIGNAL_ID_SERVICE_STOPPING_RSP ((CsrCcpSignalId) 45)
#define CSR_CCP_SIGNAL_ID_SERVICE_STOP_CFM ((CsrCcpSignalId) 46)
#define CSR_CCP_SIGNAL_ID_SERVICE_STOP_FAILURE_CFM ((CsrCcpSignalId) 47)
#define CSR_CCP_SIGNAL_ID_SERVICE_STOPPING_FAILURE_INF ((CsrCcpSignalId) 48)
#define CSR_CCP_SIGNAL_ID_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP ((CsrCcpSignalId) 49)
#define CSR_CCP_SIGNAL_ID_SERVICE_STOPPING_FAILURE_RSP ((CsrCcpSignalId) 50)
#define CSR_CCP_SIGNAL_ID_SERVICE_INITIATING_PROVIDER_REQ ((CsrCcpSignalId) 51)
#define CSR_CCP_SIGNAL_ID_SERVICE_INITIATING_PROVIDER_RSP ((CsrCcpSignalId) 52)
#define CSR_CCP_SIGNAL_ID_SERVICE_TERMINATED_REQ ((CsrCcpSignalId) 53)
#define CSR_CCP_SIGNAL_ID_SERVICE_TERMINATED_RSP ((CsrCcpSignalId) 54)
#define CSR_CCP_SIGNAL_ID_SERVICE_AUX_CMD_PROVIDER_REQ ((CsrCcpSignalId) 55)
#define CSR_CCP_SIGNAL_ID_SERVICE_AUX_CMD_CONSUMER_INF ((CsrCcpSignalId) 56)
#define CSR_CCP_SIGNAL_ID_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP ((CsrCcpSignalId) 57)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_PANIC ((CsrCcpSignalId) 59)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_FAULT ((CsrCcpSignalId) 60)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_EVENT_REPORT ((CsrCcpSignalId) 61)
#define CSR_CCP_SIGNAL_ID_HOST_EVENT_REPORT ((CsrCcpSignalId) 62)
#define CSR_CCP_SIGNAL_ID_CHIP_INIT_REQ ((CsrCcpSignalId) 63)
#define CSR_CCP_SIGNAL_ID_CHIP_INIT_RSP ((CsrCcpSignalId) 64)
#define CSR_CCP_SIGNAL_ID_WARM_RESTART_REQ ((CsrCcpSignalId) 65)
#define CSR_CCP_SIGNAL_ID_SELF_RESTART_IND ((CsrCcpSignalId) 66)
#define CSR_CCP_SIGNAL_ID_OPERATIONAL_IND ((CsrCcpSignalId) 67)
#define CSR_CCP_SIGNAL_ID_TUNNEL_DEBUG_CMD ((CsrCcpSignalId) 68)
#define CSR_CCP_SIGNAL_ID_CREATE_HOST_ISP_LINK_REQ ((CsrCcpSignalId) 69)
#define CSR_CCP_SIGNAL_ID_CREATE_HOST_ISP_LINK_RSP ((CsrCcpSignalId) 70)
#define CSR_CCP_SIGNAL_ID_WATCHDOG_CHIP_PING_REQ ((CsrCcpSignalId) 71)
#define CSR_CCP_SIGNAL_ID_WATCHDOG_CHIP_PING_RSP ((CsrCcpSignalId) 72)
#define CSR_CCP_SIGNAL_ID_WATCHDOG_SUBSYSTEM_PING_REQ ((CsrCcpSignalId) 73)
#define CSR_CCP_SIGNAL_ID_WATCHDOG_SUBSYSTEM_PING_RSP ((CsrCcpSignalId) 74)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_CRASHED_IND ((CsrCcpSignalId) 75)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_RECOVERED_IND ((CsrCcpSignalId) 76)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_REQ ((CsrCcpSignalId) 77)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_RSP ((CsrCcpSignalId) 78)
#define CSR_CCP_SIGNAL_ID_RESOURCE_REVOKED_CNF ((CsrCcpSignalId) 79)
#define CSR_CCP_SIGNAL_ID_COMMAND_FAILURE_IND ((CsrCcpSignalId) 80)
#define CSR_CCP_SIGNAL_ID_SYMBOL_LOOKUP_REQ ((CsrCcpSignalId) 81)
#define CSR_CCP_SIGNAL_ID_SYMBOL_LOOKUP_RSP ((CsrCcpSignalId) 82)
#define CSR_CCP_SIGNAL_ID_META_SYMBOL_LOOKUP_REQ ((CsrCcpSignalId) 83)
#define CSR_CCP_SIGNAL_ID_META_SYMBOL_LOOKUP_RSP ((CsrCcpSignalId) 84)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_CRASHED_WAITING_IND ((CsrCcpSignalId) 85)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_CRASH_CLEAR_REQ ((CsrCcpSignalId) 86)
#define CSR_CCP_SIGNAL_ID_BIT_CONFIG_REQ ((CsrCcpSignalId) 87)
#define CSR_CCP_SIGNAL_ID_BIT_CONFIG_RSP ((CsrCcpSignalId) 88)
#define CSR_CCP_SIGNAL_ID_SMPS_8MHZ_CLOCK_CONFIG ((CsrCcpSignalId) 89)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_WAKE_PIO_REQ ((CsrCcpSignalId) 90)
#define CSR_CCP_SIGNAL_ID_MEASUREMENT_REQ ((CsrCcpSignalId) 91)
#define CSR_CCP_SIGNAL_ID_MEASUREMENT_RSP ((CsrCcpSignalId) 92)
#define CSR_CCP_SIGNAL_ID_MEASUREMENT_IND ((CsrCcpSignalId) 93)
#define CSR_CCP_SIGNAL_ID_CLOCK_INFO_REQ ((CsrCcpSignalId) 94)
#define CSR_CCP_SIGNAL_ID_CLOCK_INFO_RSP ((CsrCcpSignalId) 95)
#define CSR_CCP_SIGNAL_ID_PMU_CONFIG_REQ ((CsrCcpSignalId) 96)
#define CSR_CCP_SIGNAL_ID_PMU_CONFIG_RSP ((CsrCcpSignalId) 97)
#define CSR_CCP_SIGNAL_ID_PMU_SUPPLY_VOLTAGE_IND ((CsrCcpSignalId) 98)
#define CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_IND ((CsrCcpSignalId) 99)
#define CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_REQ ((CsrCcpSignalId) 100)
#define CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_ACK_RSP ((CsrCcpSignalId) 101)
#define CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_NAK_RSP ((CsrCcpSignalId) 102)
#define CSR_CCP_SIGNAL_ID_HOST_WAKE_WAKE_REQ ((CsrCcpSignalId) 103)
#define CSR_CCP_SIGNAL_ID_HOST_WAKE_AWAKE_IND ((CsrCcpSignalId) 104)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_READY_NO_DEADLINE ((CsrCcpSignalId) 105)
#define CSR_CCP_SIGNAL_ID_DEEP_SLEEP_READY_ANY ((CsrCcpSignalId) 106)
#define CSR_CCP_SIGNAL_ID_AUX_TEMPERATURE_REQ ((CsrCcpSignalId) 107)
#define CSR_CCP_SIGNAL_ID_AUX_TEMPERATURE_RSP ((CsrCcpSignalId) 108)
#define CSR_CCP_SIGNAL_ID_SERVICE_DEPENDENCY_START_REQ ((CsrCcpSignalId) 109)
#define CSR_CCP_SIGNAL_ID_SERVICE_DEPENDENCY_START_CFM ((CsrCcpSignalId) 110)
#define CSR_CCP_SIGNAL_ID_SERVICE_DEPENDENCY_START_FAILURE_CFM ((CsrCcpSignalId) 111)
#define CSR_CCP_SIGNAL_ID_HOSTIO_SDIO_ENABLE_FN_IND ((CsrCcpSignalId) 1024)
#define CSR_CCP_SIGNAL_ID_HOSTIO_SDIO_DISABLE_FN_IND ((CsrCcpSignalId) 1025)
#define CSR_CCP_SIGNAL_ID_HOSTIO_SDIO_FN_READY_IND ((CsrCcpSignalId) 1026)
#define CSR_CCP_SIGNAL_ID_HOSTIO_SDIO_FN_RUNNING_IND ((CsrCcpSignalId) 1027)
#define CSR_CCP_SIGNAL_ID_HOSTIO_SDIO_FIFO_ERROR_IND ((CsrCcpSignalId) 1028)
#define CSR_CCP_SIGNAL_ID_HOSTIO_SDIO_FIFO_ERROR_RSP ((CsrCcpSignalId) 1029)
#define CSR_CCP_SIGNAL_ID_NBCSP_CHANNEL_ALLOC_REQ ((CsrCcpSignalId) 1030)
#define CSR_CCP_SIGNAL_ID_NBCSP_CHANNEL_ALLOC_RSP ((CsrCcpSignalId) 1031)
#define CSR_CCP_SIGNAL_ID_NBCSP_CHANNEL_REFINE_RSP ((CsrCcpSignalId) 1032)
#define CSR_CCP_SIGNAL_ID_NBCSP_CHANNEL_DEALLOC_REQ ((CsrCcpSignalId) 1033)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_ATTACH_REQ ((CsrCcpSignalId) 1034)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_ATTACH_RSP ((CsrCcpSignalId) 1035)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_DETACH_IND ((CsrCcpSignalId) 1036)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_ENDPOINT_REQ ((CsrCcpSignalId) 1037)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_ENDPOINT_RSP ((CsrCcpSignalId) 1038)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_RESET_IND ((CsrCcpSignalId) 1039)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_SUSPEND_IND ((CsrCcpSignalId) 1040)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_RESUME_IND ((CsrCcpSignalId) 1041)
#define CSR_CCP_SIGNAL_ID_HOSTIO_USB_RESUME_REQ ((CsrCcpSignalId) 1042)

/*******************************************************************************

  NAME
    CCP_SYMBOL_LOOKUP_ACCESS_MODE

  DESCRIPTION

 VALUES
    CCP_SYMBOL_LOOKUP_ACCESS_DIRECT
                   - The value returned is the value directly in the symbol
                     lookup table.  In some subsystem firmware this is not usual
                     as the symbol lookup table only contains pointers to data.
    CCP_SYMBOL_LOOKUP_ACCESS_POINTER
                   - The value in the symbol lookup table is a pointer to the
                     real data.  The data is found by dereferencing the pointer.
                     The data resides in the same region of memory as the symbol
                     lookup table itself
    CCP_SYMBOL_LOOKUP_ACCESS_POINTER_NULL
                   - The value in the symbol lookup table is a pointer to a
                     NULL-terminated array.  The data is found by dereferencing
                     the pointer and scanning the data until a zero 16-bit word
                     is found; apart from the zero termination the data is
                     arbitrary. The data resides in the same region of memory as
                     the symbol lookup table itself.  The zero word is not
                     returned as the length is found from the length of the CCP
                     PDU instead.
    CCP_SYMBOL_LOOKUP_ACCESS_DATA_POINTER
                   - The value in the symbol lookup table is a pointer to data;
                     however, the data resides in the subsystem's data
                     structures rather than the firmware constants.  This is
                     used to look up values found in hardware registers.

*******************************************************************************/
typedef CsrUint16 CsrCcpSymbolLookupAccessMode;
#define CCP_SYMBOL_LOOKUP_ACCESS_DIRECT ((CsrCcpSymbolLookupAccessMode) 0)
#define CCP_SYMBOL_LOOKUP_ACCESS_POINTER ((CsrCcpSymbolLookupAccessMode) 1)
#define CCP_SYMBOL_LOOKUP_ACCESS_POINTER_NULL ((CsrCcpSymbolLookupAccessMode) 2)
#define CCP_SYMBOL_LOOKUP_ACCESS_DATA_POINTER ((CsrCcpSymbolLookupAccessMode) 3)

/*******************************************************************************

  NAME
    CCP_SYMBOL_LOOKUP_STATUS

  DESCRIPTION

 VALUES
    CCP_SYMBOL_LOOKUP_STATUS_SUCCESS
                   - The symbol lookup succeeded and the value is returned.
    CCP_SYMBOL_LOOKUP_STATUS_NOT_FOUND
                   - The symbol lookup failed; the symbol was not found in the
                     table
    CCP_SYMBOL_LOOKUP_STATUS_ALLOC_FAILURE
                   - The symbol was found, but not enough memory could be
                     allocated to return a value.

*******************************************************************************/
typedef CsrUint16 CsrCcpSymbolLookupStatus;
#define CCP_SYMBOL_LOOKUP_STATUS_SUCCESS ((CsrCcpSymbolLookupStatus) 0)
#define CCP_SYMBOL_LOOKUP_STATUS_NOT_FOUND ((CsrCcpSymbolLookupStatus) 1)
#define CCP_SYMBOL_LOOKUP_STATUS_ALLOC_FAILURE ((CsrCcpSymbolLookupStatus) 2)

/*******************************************************************************

  NAME
    CCP_UART_PROTOCOL

  DESCRIPTION

 VALUES
    raw   -
    h4    -
    h4ds  -
    h5    -
    bcsp  -
    nbcsp -

*******************************************************************************/
typedef CsrUint8 CsrCcpUartProtocol;
#define CSR_CCP_UART_PROTOCOL_RAW ((CsrCcpUartProtocol) 0)
#define CSR_CCP_UART_PROTOCOL_H4 ((CsrCcpUartProtocol) 1)
#define CSR_CCP_UART_PROTOCOL_H4DS ((CsrCcpUartProtocol) 2)
#define CSR_CCP_UART_PROTOCOL_H5 ((CsrCcpUartProtocol) 3)
#define CSR_CCP_UART_PROTOCOL_BCSP ((CsrCcpUartProtocol) 4)
#define CSR_CCP_UART_PROTOCOL_NBCSP ((CsrCcpUartProtocol) 5)

/*******************************************************************************

  NAME
    Ccp_Host_Transport_Option_Ie_Type

  DESCRIPTION

 VALUES
    sdio               -
    wlan_tbus_consumer -
    uart               -
    usb                -
    i2c                -
    pcie               -
    hsic               -
    bt_tbus_provider   -
    bt_tbus_consumer   -
    wlan_tbus_provider -

*******************************************************************************/
typedef CsrUint16 CsrCcpHostTransportOptionIeType;
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_SDIO ((CsrCcpHostTransportOptionIeType) 1)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_UART ((CsrCcpHostTransportOptionIeType) 2)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_USB ((CsrCcpHostTransportOptionIeType) 3)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_I2C ((CsrCcpHostTransportOptionIeType) 4)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_PCIE ((CsrCcpHostTransportOptionIeType) 5)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_HSIC ((CsrCcpHostTransportOptionIeType) 6)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_BT_TBUS_PROVIDER ((CsrCcpHostTransportOptionIeType) 7)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_BT_TBUS_CONSUMER ((CsrCcpHostTransportOptionIeType) 8)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_WLAN_TBUS_PROVIDER ((CsrCcpHostTransportOptionIeType) 9)
#define CSR_CCP_HOST_TRANSPORT_OPTION_IE_TYPE_WLAN_TBUS_CONSUMER ((CsrCcpHostTransportOptionIeType) 10)


#define CCP_PRIM_8_ANY_SIZE 1

/*******************************************************************************

  NAME
    Ccp_Header

  DESCRIPTION

  MEMBERS
    Signal_Id -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHeader;

/* The following macros take CCP_HEADER *ccp_header_ptr */
#define CCP_HEADER_SIGNAL_ID_BYTE_OFFSET (0)
#define CCP_HEADER_SIGNAL_ID_GET(ccp_header_ptr)  \
    ((CsrCcpSignalId)((CsrUint16)((ccp_header_ptr)->_data[0]) | \
                      ((CsrUint16)((ccp_header_ptr)->_data[1]) << 8)))
#define CCP_HEADER_SIGNAL_ID_SET(ccp_header_ptr, signal_id) do { \
        (ccp_header_ptr)->_data[0] = (CsrUint8)((signal_id) & 0xff); \
        (ccp_header_ptr)->_data[1] = (CsrUint8)((signal_id) >> 8); } while (0)
#define CCP_HEADER_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_HEADER_CREATE(Signal_Id) \
    (CsrUint8)((Signal_Id) & 0xff), \
    (CsrUint8)((Signal_Id) >> 8)
#define CCP_HEADER_PACK(ccp_header_ptr, Signal_Id) \
    do { \
        (ccp_header_ptr)->_data[0] = (CsrUint8)((CsrUint8)((Signal_Id) & 0xff)); \
        (ccp_header_ptr)->_data[1] = (CsrUint8)(((Signal_Id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_BLUETOOTH_INFORMATION_PARAMS

  DESCRIPTION

  MEMBERS
    parameter -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpBluetoothInformationParams;

/* The following macros take CCP_BLUETOOTH_INFORMATION_PARAMS *ccp_bluetooth_information_params_ptr */
#define CCP_BLUETOOTH_INFORMATION_PARAMS_PARAMETER_BYTE_OFFSET (0)
#define CCP_BLUETOOTH_INFORMATION_PARAMS_PARAMETER_GET(ccp_bluetooth_information_params_ptr)  \
    ((CsrCcpBtInformationType)((CsrUint16)((ccp_bluetooth_information_params_ptr)->_data[0]) | \
                               ((CsrUint16)((ccp_bluetooth_information_params_ptr)->_data[1]) << 8)))
#define CCP_BLUETOOTH_INFORMATION_PARAMS_PARAMETER_SET(ccp_bluetooth_information_params_ptr, parameter) do { \
        (ccp_bluetooth_information_params_ptr)->_data[0] = (CsrUint8)((parameter) & 0xff); \
        (ccp_bluetooth_information_params_ptr)->_data[1] = (CsrUint8)((parameter) >> 8); } while (0)
#define CCP_BLUETOOTH_INFORMATION_PARAMS_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_BLUETOOTH_INFORMATION_PARAMS_CREATE(parameter) \
    (CsrUint8)((parameter) & 0xff), \
    (CsrUint8)((parameter) >> 8)
#define CCP_BLUETOOTH_INFORMATION_PARAMS_PACK(ccp_bluetooth_information_params_ptr, parameter) \
    do { \
        (ccp_bluetooth_information_params_ptr)->_data[0] = (CsrUint8)((CsrUint8)((parameter) & 0xff)); \
        (ccp_bluetooth_information_params_ptr)->_data[1] = (CsrUint8)(((parameter) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_BT_ADDRESS

  DESCRIPTION

  MEMBERS
    bt_address -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpBtAddress;

/* The following macros take CCP_BT_ADDRESS *ccp_bt_address_ptr */
#define CCP_BT_ADDRESS_BT_ADDRESS_BYTE_OFFSET (0)
#define CCP_BT_ADDRESS_BYTE_SIZE (6)


/*******************************************************************************

  NAME
    CCP_FROM_AIR_SHUNT_BUFFER_HANDLES

  DESCRIPTION

  MEMBERS
    write_handle -
    read_handle  -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpFromAirShuntBufferHandles;

/* The following macros take CCP_FROM_AIR_SHUNT_BUFFER_HANDLES *ccp_from_air_shunt_buffer_handles_ptr */
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_WRITE_HANDLE_BYTE_OFFSET (0)
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_WRITE_HANDLE_GET(ccp_from_air_shunt_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_from_air_shunt_buffer_handles_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_from_air_shunt_buffer_handles_ptr)->_data[1]) << 8)))
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_WRITE_HANDLE_SET(ccp_from_air_shunt_buffer_handles_ptr, write_handle) do { \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[0] = (CsrUint8)((write_handle) & 0xff); \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[1] = (CsrUint8)((write_handle) >> 8); } while (0)
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_READ_HANDLE_BYTE_OFFSET (2)
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_READ_HANDLE_GET(ccp_from_air_shunt_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_from_air_shunt_buffer_handles_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_from_air_shunt_buffer_handles_ptr)->_data[3]) << 8)))
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_READ_HANDLE_SET(ccp_from_air_shunt_buffer_handles_ptr, read_handle) do { \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[2] = (CsrUint8)((read_handle) & 0xff); \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[3] = (CsrUint8)((read_handle) >> 8); } while (0)
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_CREATE(write_handle, read_handle) \
    (CsrUint8)((write_handle) & 0xff), \
    (CsrUint8)((write_handle) >> 8), \
    (CsrUint8)((read_handle) & 0xff), \
    (CsrUint8)((read_handle) >> 8)
#define CCP_FROM_AIR_SHUNT_BUFFER_HANDLES_PACK(ccp_from_air_shunt_buffer_handles_ptr, write_handle, read_handle) \
    do { \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[0] = (CsrUint8)((CsrUint8)((write_handle) & 0xff)); \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[1] = (CsrUint8)(((write_handle) >> 8)); \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[2] = (CsrUint8)((CsrUint8)((read_handle) & 0xff)); \
        (ccp_from_air_shunt_buffer_handles_ptr)->_data[3] = (CsrUint8)(((read_handle) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_FROM_AIR_SHUNT_PARAMS

  DESCRIPTION

  MEMBERS
    acl_handle    -
    l2cap_channel -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpFromAirShuntParams;

/* The following macros take CCP_FROM_AIR_SHUNT_PARAMS *ccp_from_air_shunt_params_ptr */
#define CCP_FROM_AIR_SHUNT_PARAMS_ACL_HANDLE_BYTE_OFFSET (0)
#define CCP_FROM_AIR_SHUNT_PARAMS_ACL_HANDLE_GET(ccp_from_air_shunt_params_ptr)  \
    (((CsrUint16)((ccp_from_air_shunt_params_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_from_air_shunt_params_ptr)->_data[1]) << 8)))
#define CCP_FROM_AIR_SHUNT_PARAMS_ACL_HANDLE_SET(ccp_from_air_shunt_params_ptr, acl_handle) do { \
        (ccp_from_air_shunt_params_ptr)->_data[0] = (CsrUint8)((acl_handle) & 0xff); \
        (ccp_from_air_shunt_params_ptr)->_data[1] = (CsrUint8)((acl_handle) >> 8); } while (0)
#define CCP_FROM_AIR_SHUNT_PARAMS_L2CAP_CHANNEL_BYTE_OFFSET (2)
#define CCP_FROM_AIR_SHUNT_PARAMS_L2CAP_CHANNEL_GET(ccp_from_air_shunt_params_ptr)  \
    (((CsrUint16)((ccp_from_air_shunt_params_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_from_air_shunt_params_ptr)->_data[3]) << 8)))
#define CCP_FROM_AIR_SHUNT_PARAMS_L2CAP_CHANNEL_SET(ccp_from_air_shunt_params_ptr, l2cap_channel) do { \
        (ccp_from_air_shunt_params_ptr)->_data[2] = (CsrUint8)((l2cap_channel) & 0xff); \
        (ccp_from_air_shunt_params_ptr)->_data[3] = (CsrUint8)((l2cap_channel) >> 8); } while (0)
#define CCP_FROM_AIR_SHUNT_PARAMS_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_FROM_AIR_SHUNT_PARAMS_CREATE(acl_handle, l2cap_channel) \
    (CsrUint8)((acl_handle) & 0xff), \
    (CsrUint8)((acl_handle) >> 8), \
    (CsrUint8)((l2cap_channel) & 0xff), \
    (CsrUint8)((l2cap_channel) >> 8)
#define CCP_FROM_AIR_SHUNT_PARAMS_PACK(ccp_from_air_shunt_params_ptr, acl_handle, l2cap_channel) \
    do { \
        (ccp_from_air_shunt_params_ptr)->_data[0] = (CsrUint8)((CsrUint8)((acl_handle) & 0xff)); \
        (ccp_from_air_shunt_params_ptr)->_data[1] = (CsrUint8)(((acl_handle) >> 8)); \
        (ccp_from_air_shunt_params_ptr)->_data[2] = (CsrUint8)((CsrUint8)((l2cap_channel) & 0xff)); \
        (ccp_from_air_shunt_params_ptr)->_data[3] = (CsrUint8)(((l2cap_channel) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HCI_CONNECTION_HANDLE

  DESCRIPTION
    This is a SCO Processing Service specific option IE

  MEMBERS
    handle -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHciConnectionHandle;

/* The following macros take CCP_HCI_CONNECTION_HANDLE *ccp_hci_connection_handle_ptr */
#define CCP_HCI_CONNECTION_HANDLE_HANDLE_BYTE_OFFSET (0)
#define CCP_HCI_CONNECTION_HANDLE_HANDLE_GET(ccp_hci_connection_handle_ptr)  \
    (((CsrUint16)((ccp_hci_connection_handle_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_hci_connection_handle_ptr)->_data[1]) << 8)))
#define CCP_HCI_CONNECTION_HANDLE_HANDLE_SET(ccp_hci_connection_handle_ptr, handle) do { \
        (ccp_hci_connection_handle_ptr)->_data[0] = (CsrUint8)((handle) & 0xff); \
        (ccp_hci_connection_handle_ptr)->_data[1] = (CsrUint8)((handle) >> 8); } while (0)
#define CCP_HCI_CONNECTION_HANDLE_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_HCI_CONNECTION_HANDLE_CREATE(handle) \
    (CsrUint8)((handle) & 0xff), \
    (CsrUint8)((handle) >> 8)
#define CCP_HCI_CONNECTION_HANDLE_PACK(ccp_hci_connection_handle_ptr, handle) \
    do { \
        (ccp_hci_connection_handle_ptr)->_data[0] = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        (ccp_hci_connection_handle_ptr)->_data[1] = (CsrUint8)(((handle) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS

  DESCRIPTION

  MEMBERS
    surrogate_ctrl_buf -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostTransportIeBtTbusCParameters;

/* The following macros take CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS *ccp_host_transport_ie_bt_tbus_c_parameters_ptr */
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS_SURROGATE_CTRL_BUF_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS_SURROGATE_CTRL_BUF_GET(ccp_host_transport_ie_bt_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_c_parameters_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_c_parameters_ptr)->_data[1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS_SURROGATE_CTRL_BUF_SET(ccp_host_transport_ie_bt_tbus_c_parameters_ptr, surrogate_ctrl_buf) do { \
        (ccp_host_transport_ie_bt_tbus_c_parameters_ptr)->_data[0] = (CsrUint8)((surrogate_ctrl_buf) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_c_parameters_ptr)->_data[1] = (CsrUint8)((surrogate_ctrl_buf) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS_CREATE(surrogate_ctrl_buf) \
    (CsrUint8)((surrogate_ctrl_buf) & 0xff), \
    (CsrUint8)((surrogate_ctrl_buf) >> 8)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_C_PARAMETERS_PACK(ccp_host_transport_ie_bt_tbus_c_parameters_ptr, surrogate_ctrl_buf) \
    do { \
        (ccp_host_transport_ie_bt_tbus_c_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((surrogate_ctrl_buf) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_c_parameters_ptr)->_data[1] = (CsrUint8)(((surrogate_ctrl_buf) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS

  DESCRIPTION

  MEMBERS
    transport_control_buf   -
    transport_status_buf    -
    hci_cmd_buf             -
    acl_buf_handle_offset   -
    acl_buf_bcast_active    -
    acl_buf_bcast_all       -
    acl_buf_bcast_rsvd      -
    fixed_buf_handle_offset -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[16];
} CsrCcpHostTransportIeBtTbusPParameters;

/* The following macros take CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS *ccp_host_transport_ie_bt_tbus_p_parameters_ptr */
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_TRANSPORT_CONTROL_BUF_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_TRANSPORT_CONTROL_BUF_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_TRANSPORT_CONTROL_BUF_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, transport_control_buf) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[0] = (CsrUint8)((transport_control_buf) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[1] = (CsrUint8)((transport_control_buf) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_TRANSPORT_STATUS_BUF_BYTE_OFFSET (2)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_TRANSPORT_STATUS_BUF_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[3]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_TRANSPORT_STATUS_BUF_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, transport_status_buf) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[2] = (CsrUint8)((transport_status_buf) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[3] = (CsrUint8)((transport_status_buf) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_HCI_CMD_BUF_BYTE_OFFSET (4)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_HCI_CMD_BUF_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[5]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_HCI_CMD_BUF_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, hci_cmd_buf) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[4] = (CsrUint8)((hci_cmd_buf) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[5] = (CsrUint8)((hci_cmd_buf) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_HANDLE_OFFSET_BYTE_OFFSET (6)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_HANDLE_OFFSET_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[6]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[7]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_HANDLE_OFFSET_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, acl_buf_handle_offset) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[6] = (CsrUint8)((acl_buf_handle_offset) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[7] = (CsrUint8)((acl_buf_handle_offset) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_ACTIVE_BYTE_OFFSET (8)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_ACTIVE_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[8]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[8 + 1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_ACTIVE_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, acl_buf_bcast_active) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[8] = (CsrUint8)((acl_buf_bcast_active) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[8 + 1] = (CsrUint8)((acl_buf_bcast_active) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_ALL_BYTE_OFFSET (10)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_ALL_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[10]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[11]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_ALL_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, acl_buf_bcast_all) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[10] = (CsrUint8)((acl_buf_bcast_all) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[11] = (CsrUint8)((acl_buf_bcast_all) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_RSVD_BYTE_OFFSET (12)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_RSVD_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[12]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[13]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_ACL_BUF_BCAST_RSVD_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, acl_buf_bcast_rsvd) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[12] = (CsrUint8)((acl_buf_bcast_rsvd) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[13] = (CsrUint8)((acl_buf_bcast_rsvd) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_FIXED_BUF_HANDLE_OFFSET_BYTE_OFFSET (14)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_FIXED_BUF_HANDLE_OFFSET_GET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[14]) | \
      ((CsrUint16)((ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[15]) << 8)))
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_FIXED_BUF_HANDLE_OFFSET_SET(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, fixed_buf_handle_offset) do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[14] = (CsrUint8)((fixed_buf_handle_offset) & 0xff); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[15] = (CsrUint8)((fixed_buf_handle_offset) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_BYTE_SIZE (16)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_CREATE(transport_control_buf, transport_status_buf, hci_cmd_buf, acl_buf_handle_offset, acl_buf_bcast_active, acl_buf_bcast_all, acl_buf_bcast_rsvd, fixed_buf_handle_offset) \
    (CsrUint8)((transport_control_buf) & 0xff), \
    (CsrUint8)((transport_control_buf) >> 8), \
    (CsrUint8)((transport_status_buf) & 0xff), \
    (CsrUint8)((transport_status_buf) >> 8), \
    (CsrUint8)((hci_cmd_buf) & 0xff), \
    (CsrUint8)((hci_cmd_buf) >> 8), \
    (CsrUint8)((acl_buf_handle_offset) & 0xff), \
    (CsrUint8)((acl_buf_handle_offset) >> 8), \
    (CsrUint8)((acl_buf_bcast_active) & 0xff), \
    (CsrUint8)((acl_buf_bcast_active) >> 8), \
    (CsrUint8)((acl_buf_bcast_all) & 0xff), \
    (CsrUint8)((acl_buf_bcast_all) >> 8), \
    (CsrUint8)((acl_buf_bcast_rsvd) & 0xff), \
    (CsrUint8)((acl_buf_bcast_rsvd) >> 8), \
    (CsrUint8)((fixed_buf_handle_offset) & 0xff), \
    (CsrUint8)((fixed_buf_handle_offset) >> 8)
#define CCP_HOST_TRANSPORT_IE_BT_TBUS_P_PARAMETERS_PACK(ccp_host_transport_ie_bt_tbus_p_parameters_ptr, transport_control_buf, transport_status_buf, hci_cmd_buf, acl_buf_handle_offset, acl_buf_bcast_active, acl_buf_bcast_all, acl_buf_bcast_rsvd, fixed_buf_handle_offset) \
    do { \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((transport_control_buf) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[1] = (CsrUint8)(((transport_control_buf) >> 8)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[2] = (CsrUint8)((CsrUint8)((transport_status_buf) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[3] = (CsrUint8)(((transport_status_buf) >> 8)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[4] = (CsrUint8)((CsrUint8)((hci_cmd_buf) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[5] = (CsrUint8)(((hci_cmd_buf) >> 8)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[6] = (CsrUint8)((CsrUint8)((acl_buf_handle_offset) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[7] = (CsrUint8)(((acl_buf_handle_offset) >> 8)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[8] = (CsrUint8)((CsrUint8)((acl_buf_bcast_active) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[8 + 1] = (CsrUint8)(((acl_buf_bcast_active) >> 8)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[10] = (CsrUint8)((CsrUint8)((acl_buf_bcast_all) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[11] = (CsrUint8)(((acl_buf_bcast_all) >> 8)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[12] = (CsrUint8)((CsrUint8)((acl_buf_bcast_rsvd) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[13] = (CsrUint8)(((acl_buf_bcast_rsvd) >> 8)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[14] = (CsrUint8)((CsrUint8)((fixed_buf_handle_offset) & 0xff)); \
        (ccp_host_transport_ie_bt_tbus_p_parameters_ptr)->_data[15] = (CsrUint8)(((fixed_buf_handle_offset) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS

  DESCRIPTION

  MEMBERS
    sdio_function -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostTransportIeSdioParameters;

/* The following macros take CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS *ccp_host_transport_ie_sdio_parameters_ptr */
#define CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS_SDIO_FUNCTION_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS_SDIO_FUNCTION_GET(ccp_host_transport_ie_sdio_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_sdio_parameters_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_host_transport_ie_sdio_parameters_ptr)->_data[1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS_SDIO_FUNCTION_SET(ccp_host_transport_ie_sdio_parameters_ptr, sdio_function) do { \
        (ccp_host_transport_ie_sdio_parameters_ptr)->_data[0] = (CsrUint8)((sdio_function) & 0xff); \
        (ccp_host_transport_ie_sdio_parameters_ptr)->_data[1] = (CsrUint8)((sdio_function) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS_CREATE(sdio_function) \
    (CsrUint8)((sdio_function) & 0xff), \
    (CsrUint8)((sdio_function) >> 8)
#define CCP_HOST_TRANSPORT_IE_SDIO_PARAMETERS_PACK(ccp_host_transport_ie_sdio_parameters_ptr, sdio_function) \
    do { \
        (ccp_host_transport_ie_sdio_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((sdio_function) & 0xff)); \
        (ccp_host_transport_ie_sdio_parameters_ptr)->_data[1] = (CsrUint8)(((sdio_function) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_IE_USB_PARAMETERS

  DESCRIPTION
    We might need more than this

  MEMBERS
    device_address -
    vid            -
    pid            -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpHostTransportIeUsbParameters;

/* The following macros take CCP_HOST_TRANSPORT_IE_USB_PARAMETERS *ccp_host_transport_ie_usb_parameters_ptr */
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_DEVICE_ADDRESS_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_DEVICE_ADDRESS_GET(ccp_host_transport_ie_usb_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_usb_parameters_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_host_transport_ie_usb_parameters_ptr)->_data[1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_DEVICE_ADDRESS_SET(ccp_host_transport_ie_usb_parameters_ptr, device_address) do { \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[0] = (CsrUint8)((device_address) & 0xff); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[1] = (CsrUint8)((device_address) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_VID_BYTE_OFFSET (2)
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_VID_GET(ccp_host_transport_ie_usb_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_usb_parameters_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_host_transport_ie_usb_parameters_ptr)->_data[3]) << 8)))
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_VID_SET(ccp_host_transport_ie_usb_parameters_ptr, vid) do { \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[2] = (CsrUint8)((vid) & 0xff); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[3] = (CsrUint8)((vid) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_PID_BYTE_OFFSET (4)
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_PID_GET(ccp_host_transport_ie_usb_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_usb_parameters_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_host_transport_ie_usb_parameters_ptr)->_data[5]) << 8)))
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_PID_SET(ccp_host_transport_ie_usb_parameters_ptr, pid) do { \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[4] = (CsrUint8)((pid) & 0xff); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[5] = (CsrUint8)((pid) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_BYTE_SIZE (6)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_CREATE(device_address, vid, pid) \
    (CsrUint8)((device_address) & 0xff), \
    (CsrUint8)((device_address) >> 8), \
    (CsrUint8)((vid) & 0xff), \
    (CsrUint8)((vid) >> 8), \
    (CsrUint8)((pid) & 0xff), \
    (CsrUint8)((pid) >> 8)
#define CCP_HOST_TRANSPORT_IE_USB_PARAMETERS_PACK(ccp_host_transport_ie_usb_parameters_ptr, device_address, vid, pid) \
    do { \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((device_address) & 0xff)); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[1] = (CsrUint8)(((device_address) >> 8)); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[2] = (CsrUint8)((CsrUint8)((vid) & 0xff)); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[3] = (CsrUint8)(((vid) >> 8)); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[4] = (CsrUint8)((CsrUint8)((pid) & 0xff)); \
        (ccp_host_transport_ie_usb_parameters_ptr)->_data[5] = (CsrUint8)(((pid) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS

  DESCRIPTION

  MEMBERS
    to_host_bulk_slots              -
    from_host_bulk_slots            -
    to_host_signal_queue_size       -
    from_host_signal_queue_size     -
    from_host_pipe_size             -
    min_from_host_pipe_space        -
    surrogate_to_host_signal_handle -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrCcpHostTransportIeWlanTbusCParameters;

/* The following macros take CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS *ccp_host_transport_ie_wlan_tbus_c_parameters_ptr */
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_TO_HOST_BULK_SLOTS_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_TO_HOST_BULK_SLOTS_GET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_TO_HOST_BULK_SLOTS_SET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, to_host_bulk_slots) do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[0] = (CsrUint8)((to_host_bulk_slots) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[1] = (CsrUint8)((to_host_bulk_slots) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_BULK_SLOTS_BYTE_OFFSET (2)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_BULK_SLOTS_GET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[3]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_BULK_SLOTS_SET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, from_host_bulk_slots) do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[2] = (CsrUint8)((from_host_bulk_slots) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[3] = (CsrUint8)((from_host_bulk_slots) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_TO_HOST_SIGNAL_QUEUE_SIZE_BYTE_OFFSET (4)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_TO_HOST_SIGNAL_QUEUE_SIZE_GET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[5]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_TO_HOST_SIGNAL_QUEUE_SIZE_SET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, to_host_signal_queue_size) do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[4] = (CsrUint8)((to_host_signal_queue_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[5] = (CsrUint8)((to_host_signal_queue_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_SIZE_BYTE_OFFSET (6)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_SIZE_GET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[6]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[7]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_SIZE_SET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, from_host_signal_queue_size) do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[6] = (CsrUint8)((from_host_signal_queue_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[7] = (CsrUint8)((from_host_signal_queue_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_PIPE_SIZE_BYTE_OFFSET (8)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_PIPE_SIZE_GET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[8]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[8 + 1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_FROM_HOST_PIPE_SIZE_SET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, from_host_pipe_size) do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[8] = (CsrUint8)((from_host_pipe_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[8 + 1] = (CsrUint8)((from_host_pipe_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_MIN_FROM_HOST_PIPE_SPACE_BYTE_OFFSET (10)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_MIN_FROM_HOST_PIPE_SPACE_GET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[10]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[11]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_MIN_FROM_HOST_PIPE_SPACE_SET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, min_from_host_pipe_space) do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[10] = (CsrUint8)((min_from_host_pipe_space) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[11] = (CsrUint8)((min_from_host_pipe_space) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_SURROGATE_TO_HOST_SIGNAL_HANDLE_BYTE_OFFSET (12)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_SURROGATE_TO_HOST_SIGNAL_HANDLE_GET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[12]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[13]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_SURROGATE_TO_HOST_SIGNAL_HANDLE_SET(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, surrogate_to_host_signal_handle) do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[12] = (CsrUint8)((surrogate_to_host_signal_handle) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[13] = (CsrUint8)((surrogate_to_host_signal_handle) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_BYTE_SIZE (14)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_CREATE(to_host_bulk_slots, from_host_bulk_slots, to_host_signal_queue_size, from_host_signal_queue_size, from_host_pipe_size, min_from_host_pipe_space, surrogate_to_host_signal_handle) \
    (CsrUint8)((to_host_bulk_slots) & 0xff), \
    (CsrUint8)((to_host_bulk_slots) >> 8), \
    (CsrUint8)((from_host_bulk_slots) & 0xff), \
    (CsrUint8)((from_host_bulk_slots) >> 8), \
    (CsrUint8)((to_host_signal_queue_size) & 0xff), \
    (CsrUint8)((to_host_signal_queue_size) >> 8), \
    (CsrUint8)((from_host_signal_queue_size) & 0xff), \
    (CsrUint8)((from_host_signal_queue_size) >> 8), \
    (CsrUint8)((from_host_pipe_size) & 0xff), \
    (CsrUint8)((from_host_pipe_size) >> 8), \
    (CsrUint8)((min_from_host_pipe_space) & 0xff), \
    (CsrUint8)((min_from_host_pipe_space) >> 8), \
    (CsrUint8)((surrogate_to_host_signal_handle) & 0xff), \
    (CsrUint8)((surrogate_to_host_signal_handle) >> 8)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_C_PARAMETERS_PACK(ccp_host_transport_ie_wlan_tbus_c_parameters_ptr, to_host_bulk_slots, from_host_bulk_slots, to_host_signal_queue_size, from_host_signal_queue_size, from_host_pipe_size, min_from_host_pipe_space, surrogate_to_host_signal_handle) \
    do { \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((to_host_bulk_slots) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[1] = (CsrUint8)(((to_host_bulk_slots) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[2] = (CsrUint8)((CsrUint8)((from_host_bulk_slots) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[3] = (CsrUint8)(((from_host_bulk_slots) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[4] = (CsrUint8)((CsrUint8)((to_host_signal_queue_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[5] = (CsrUint8)(((to_host_signal_queue_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[6] = (CsrUint8)((CsrUint8)((from_host_signal_queue_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[7] = (CsrUint8)(((from_host_signal_queue_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[8] = (CsrUint8)((CsrUint8)((from_host_pipe_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[8 + 1] = (CsrUint8)(((from_host_pipe_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[10] = (CsrUint8)((CsrUint8)((min_from_host_pipe_space) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[11] = (CsrUint8)(((min_from_host_pipe_space) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[12] = (CsrUint8)((CsrUint8)((surrogate_to_host_signal_handle) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_c_parameters_ptr)->_data[13] = (CsrUint8)(((surrogate_to_host_signal_handle) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS

  DESCRIPTION

  MEMBERS
    from_host_bulk_slots          -
    signal_chunk_size             -
    to_host_signal_queue_size     -
    from_host_signal_queue_size   -
    to_host_signal_queue_handle   -
    from_host_signal_queue_handle -
    block_round_size              -
    from_host_pipe_size           -
    from_host_pipe_handle         -
    debug_handle                  -
    tx_rx_pages                   -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[22];
} CsrCcpHostTransportIeWlanTbusPParameters;

/* The following macros take CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS *ccp_host_transport_ie_wlan_tbus_p_parameters_ptr */
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_BULK_SLOTS_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_BULK_SLOTS_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_BULK_SLOTS_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, from_host_bulk_slots) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[0] = (CsrUint8)((from_host_bulk_slots) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[1] = (CsrUint8)((from_host_bulk_slots) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_SIGNAL_CHUNK_SIZE_BYTE_OFFSET (2)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_SIGNAL_CHUNK_SIZE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[3]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_SIGNAL_CHUNK_SIZE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, signal_chunk_size) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[2] = (CsrUint8)((signal_chunk_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[3] = (CsrUint8)((signal_chunk_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TO_HOST_SIGNAL_QUEUE_SIZE_BYTE_OFFSET (4)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TO_HOST_SIGNAL_QUEUE_SIZE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[5]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TO_HOST_SIGNAL_QUEUE_SIZE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, to_host_signal_queue_size) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[4] = (CsrUint8)((to_host_signal_queue_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[5] = (CsrUint8)((to_host_signal_queue_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_SIZE_BYTE_OFFSET (6)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_SIZE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[6]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[7]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_SIZE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, from_host_signal_queue_size) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[6] = (CsrUint8)((from_host_signal_queue_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[7] = (CsrUint8)((from_host_signal_queue_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TO_HOST_SIGNAL_QUEUE_HANDLE_BYTE_OFFSET (8)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TO_HOST_SIGNAL_QUEUE_HANDLE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[8]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[8 + 1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TO_HOST_SIGNAL_QUEUE_HANDLE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, to_host_signal_queue_handle) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[8] = (CsrUint8)((to_host_signal_queue_handle) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[8 + 1] = (CsrUint8)((to_host_signal_queue_handle) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_HANDLE_BYTE_OFFSET (10)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_HANDLE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[10]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[11]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_SIGNAL_QUEUE_HANDLE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, from_host_signal_queue_handle) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[10] = (CsrUint8)((from_host_signal_queue_handle) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[11] = (CsrUint8)((from_host_signal_queue_handle) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_BLOCK_ROUND_SIZE_BYTE_OFFSET (12)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_BLOCK_ROUND_SIZE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[12]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[13]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_BLOCK_ROUND_SIZE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, block_round_size) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[12] = (CsrUint8)((block_round_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[13] = (CsrUint8)((block_round_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_PIPE_SIZE_BYTE_OFFSET (14)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_PIPE_SIZE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[14]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[15]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_PIPE_SIZE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, from_host_pipe_size) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[14] = (CsrUint8)((from_host_pipe_size) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[15] = (CsrUint8)((from_host_pipe_size) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_PIPE_HANDLE_BYTE_OFFSET (16)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_PIPE_HANDLE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[16]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[17]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_FROM_HOST_PIPE_HANDLE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, from_host_pipe_handle) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[16] = (CsrUint8)((from_host_pipe_handle) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[17] = (CsrUint8)((from_host_pipe_handle) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_DEBUG_HANDLE_BYTE_OFFSET (18)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_DEBUG_HANDLE_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[18]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[18 + 1]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_DEBUG_HANDLE_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, debug_handle) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[18] = (CsrUint8)((debug_handle) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[18 + 1] = (CsrUint8)((debug_handle) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TX_RX_PAGES_BYTE_OFFSET (20)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TX_RX_PAGES_GET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)  \
    (((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[20]) | \
      ((CsrUint16)((ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[21]) << 8)))
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_TX_RX_PAGES_SET(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, tx_rx_pages) do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[20] = (CsrUint8)((tx_rx_pages) & 0xff); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[21] = (CsrUint8)((tx_rx_pages) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_BYTE_SIZE (22)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_CREATE(from_host_bulk_slots, signal_chunk_size, to_host_signal_queue_size, from_host_signal_queue_size, to_host_signal_queue_handle, from_host_signal_queue_handle, block_round_size, from_host_pipe_size, from_host_pipe_handle, debug_handle, tx_rx_pages) \
    (CsrUint8)((from_host_bulk_slots) & 0xff), \
    (CsrUint8)((from_host_bulk_slots) >> 8), \
    (CsrUint8)((signal_chunk_size) & 0xff), \
    (CsrUint8)((signal_chunk_size) >> 8), \
    (CsrUint8)((to_host_signal_queue_size) & 0xff), \
    (CsrUint8)((to_host_signal_queue_size) >> 8), \
    (CsrUint8)((from_host_signal_queue_size) & 0xff), \
    (CsrUint8)((from_host_signal_queue_size) >> 8), \
    (CsrUint8)((to_host_signal_queue_handle) & 0xff), \
    (CsrUint8)((to_host_signal_queue_handle) >> 8), \
    (CsrUint8)((from_host_signal_queue_handle) & 0xff), \
    (CsrUint8)((from_host_signal_queue_handle) >> 8), \
    (CsrUint8)((block_round_size) & 0xff), \
    (CsrUint8)((block_round_size) >> 8), \
    (CsrUint8)((from_host_pipe_size) & 0xff), \
    (CsrUint8)((from_host_pipe_size) >> 8), \
    (CsrUint8)((from_host_pipe_handle) & 0xff), \
    (CsrUint8)((from_host_pipe_handle) >> 8), \
    (CsrUint8)((debug_handle) & 0xff), \
    (CsrUint8)((debug_handle) >> 8), \
    (CsrUint8)((tx_rx_pages) & 0xff), \
    (CsrUint8)((tx_rx_pages) >> 8)
#define CCP_HOST_TRANSPORT_IE_WLAN_TBUS_P_PARAMETERS_PACK(ccp_host_transport_ie_wlan_tbus_p_parameters_ptr, from_host_bulk_slots, signal_chunk_size, to_host_signal_queue_size, from_host_signal_queue_size, to_host_signal_queue_handle, from_host_signal_queue_handle, block_round_size, from_host_pipe_size, from_host_pipe_handle, debug_handle, tx_rx_pages) \
    do { \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((from_host_bulk_slots) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[1] = (CsrUint8)(((from_host_bulk_slots) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[2] = (CsrUint8)((CsrUint8)((signal_chunk_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[3] = (CsrUint8)(((signal_chunk_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[4] = (CsrUint8)((CsrUint8)((to_host_signal_queue_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[5] = (CsrUint8)(((to_host_signal_queue_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[6] = (CsrUint8)((CsrUint8)((from_host_signal_queue_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[7] = (CsrUint8)(((from_host_signal_queue_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[8] = (CsrUint8)((CsrUint8)((to_host_signal_queue_handle) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[8 + 1] = (CsrUint8)(((to_host_signal_queue_handle) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[10] = (CsrUint8)((CsrUint8)((from_host_signal_queue_handle) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[11] = (CsrUint8)(((from_host_signal_queue_handle) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[12] = (CsrUint8)((CsrUint8)((block_round_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[13] = (CsrUint8)(((block_round_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[14] = (CsrUint8)((CsrUint8)((from_host_pipe_size) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[15] = (CsrUint8)(((from_host_pipe_size) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[16] = (CsrUint8)((CsrUint8)((from_host_pipe_handle) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[17] = (CsrUint8)(((from_host_pipe_handle) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[18] = (CsrUint8)((CsrUint8)((debug_handle) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[18 + 1] = (CsrUint8)(((debug_handle) >> 8)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[20] = (CsrUint8)((CsrUint8)((tx_rx_pages) & 0xff)); \
        (ccp_host_transport_ie_wlan_tbus_p_parameters_ptr)->_data[21] = (CsrUint8)(((tx_rx_pages) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_KICK_PARAMS

  DESCRIPTION

  MEMBERS
    block_id    -
    dest_addr   -
    status_bits -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpKickParams;

/* The following macros take CCP_KICK_PARAMS *ccp_kick_params_ptr */
#define CCP_KICK_PARAMS_BLOCK_ID_BYTE_OFFSET (0)
#define CCP_KICK_PARAMS_BLOCK_ID_GET(ccp_kick_params_ptr) ((ccp_kick_params_ptr)->_data[0])
#define CCP_KICK_PARAMS_BLOCK_ID_SET(ccp_kick_params_ptr, block_id) ((ccp_kick_params_ptr)->_data[0] = (CsrUint8)(block_id))
#define CCP_KICK_PARAMS_DEST_ADDR_BYTE_OFFSET (1)
#define CCP_KICK_PARAMS_DEST_ADDR_GET(ccp_kick_params_ptr) ((ccp_kick_params_ptr)->_data[1])
#define CCP_KICK_PARAMS_DEST_ADDR_SET(ccp_kick_params_ptr, dest_addr) ((ccp_kick_params_ptr)->_data[1] = (CsrUint8)(dest_addr))
#define CCP_KICK_PARAMS_STATUS_BITS_BYTE_OFFSET (2)
#define CCP_KICK_PARAMS_STATUS_BITS_GET(ccp_kick_params_ptr)  \
    (((CsrUint16)((ccp_kick_params_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_kick_params_ptr)->_data[3]) << 8)))
#define CCP_KICK_PARAMS_STATUS_BITS_SET(ccp_kick_params_ptr, status_bits) do { \
        (ccp_kick_params_ptr)->_data[2] = (CsrUint8)((status_bits) & 0xff); \
        (ccp_kick_params_ptr)->_data[3] = (CsrUint8)((status_bits) >> 8); } while (0)
#define CCP_KICK_PARAMS_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_KICK_PARAMS_CREATE(block_id, dest_addr, status_bits) \
    (CsrUint8)(block_id), \
    (CsrUint8)(dest_addr), \
    (CsrUint8)((status_bits) & 0xff), \
    (CsrUint8)((status_bits) >> 8)
#define CCP_KICK_PARAMS_PACK(ccp_kick_params_ptr, block_id, dest_addr, status_bits) \
    do { \
        (ccp_kick_params_ptr)->_data[0] = (CsrUint8)((CsrUint8)(block_id)); \
        (ccp_kick_params_ptr)->_data[1] = (CsrUint8)((CsrUint8)(dest_addr)); \
        (ccp_kick_params_ptr)->_data[2] = (CsrUint8)((CsrUint8)((status_bits) & 0xff)); \
        (ccp_kick_params_ptr)->_data[3] = (CsrUint8)(((status_bits) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_MESSAGE_CHANNEL_PARAMETER

  DESCRIPTION

  MEMBERS
    index_flags -
    dest_port   -
    dest_addr   -
    mmu_size    -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpMessageChannelParameter;

/* The following macros take CCP_MESSAGE_CHANNEL_PARAMETER *ccp_message_channel_parameter_ptr */
#define CCP_MESSAGE_CHANNEL_PARAMETER_INDEX_FLAGS_BYTE_OFFSET (0)
#define CCP_MESSAGE_CHANNEL_PARAMETER_INDEX_FLAGS_GET(ccp_message_channel_parameter_ptr)  \
    (((CsrUint16)((ccp_message_channel_parameter_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_message_channel_parameter_ptr)->_data[1]) << 8)))
#define CCP_MESSAGE_CHANNEL_PARAMETER_INDEX_FLAGS_SET(ccp_message_channel_parameter_ptr, index_flags) do { \
        (ccp_message_channel_parameter_ptr)->_data[0] = (CsrUint8)((index_flags) & 0xff); \
        (ccp_message_channel_parameter_ptr)->_data[1] = (CsrUint8)((index_flags) >> 8); } while (0)
#define CCP_MESSAGE_CHANNEL_PARAMETER_DEST_PORT_BYTE_OFFSET (2)
#define CCP_MESSAGE_CHANNEL_PARAMETER_DEST_PORT_GET(ccp_message_channel_parameter_ptr) ((ccp_message_channel_parameter_ptr)->_data[2])
#define CCP_MESSAGE_CHANNEL_PARAMETER_DEST_PORT_SET(ccp_message_channel_parameter_ptr, dest_port) ((ccp_message_channel_parameter_ptr)->_data[2] = (CsrUint8)(dest_port))
#define CCP_MESSAGE_CHANNEL_PARAMETER_DEST_ADDR_BYTE_OFFSET (3)
#define CCP_MESSAGE_CHANNEL_PARAMETER_DEST_ADDR_GET(ccp_message_channel_parameter_ptr) ((ccp_message_channel_parameter_ptr)->_data[3])
#define CCP_MESSAGE_CHANNEL_PARAMETER_DEST_ADDR_SET(ccp_message_channel_parameter_ptr, dest_addr) ((ccp_message_channel_parameter_ptr)->_data[3] = (CsrUint8)(dest_addr))
#define CCP_MESSAGE_CHANNEL_PARAMETER_MMU_SIZE_BYTE_OFFSET (4)
#define CCP_MESSAGE_CHANNEL_PARAMETER_MMU_SIZE_GET(ccp_message_channel_parameter_ptr)  \
    (((CsrUint16)((ccp_message_channel_parameter_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_message_channel_parameter_ptr)->_data[5]) << 8)))
#define CCP_MESSAGE_CHANNEL_PARAMETER_MMU_SIZE_SET(ccp_message_channel_parameter_ptr, mmu_size) do { \
        (ccp_message_channel_parameter_ptr)->_data[4] = (CsrUint8)((mmu_size) & 0xff); \
        (ccp_message_channel_parameter_ptr)->_data[5] = (CsrUint8)((mmu_size) >> 8); } while (0)
#define CCP_MESSAGE_CHANNEL_PARAMETER_BYTE_SIZE (6)
/*lint -e(773) allow unparenthesized*/
#define CCP_MESSAGE_CHANNEL_PARAMETER_CREATE(index_flags, dest_port, dest_addr, mmu_size) \
    (CsrUint8)((index_flags) & 0xff), \
    (CsrUint8)((index_flags) >> 8), \
    (CsrUint8)(dest_port), \
    (CsrUint8)(dest_addr), \
    (CsrUint8)((mmu_size) & 0xff), \
    (CsrUint8)((mmu_size) >> 8)
#define CCP_MESSAGE_CHANNEL_PARAMETER_PACK(ccp_message_channel_parameter_ptr, index_flags, dest_port, dest_addr, mmu_size) \
    do { \
        (ccp_message_channel_parameter_ptr)->_data[0] = (CsrUint8)((CsrUint8)((index_flags) & 0xff)); \
        (ccp_message_channel_parameter_ptr)->_data[1] = (CsrUint8)(((index_flags) >> 8)); \
        (ccp_message_channel_parameter_ptr)->_data[2] = (CsrUint8)((CsrUint8)(dest_port)); \
        (ccp_message_channel_parameter_ptr)->_data[3] = (CsrUint8)((CsrUint8)(dest_addr)); \
        (ccp_message_channel_parameter_ptr)->_data[4] = (CsrUint8)((CsrUint8)((mmu_size) & 0xff)); \
        (ccp_message_channel_parameter_ptr)->_data[5] = (CsrUint8)(((mmu_size) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_MMU_PARAMETER

  DESCRIPTION

  MEMBERS
    index_flags   -
    mmu_handle    -
    buffer_length -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpMmuParameter;

/* The following macros take CCP_MMU_PARAMETER *ccp_mmu_parameter_ptr */
#define CCP_MMU_PARAMETER_INDEX_FLAGS_BYTE_OFFSET (0)
#define CCP_MMU_PARAMETER_INDEX_FLAGS_GET(ccp_mmu_parameter_ptr)  \
    (((CsrUint16)((ccp_mmu_parameter_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_mmu_parameter_ptr)->_data[1]) << 8)))
#define CCP_MMU_PARAMETER_INDEX_FLAGS_SET(ccp_mmu_parameter_ptr, index_flags) do { \
        (ccp_mmu_parameter_ptr)->_data[0] = (CsrUint8)((index_flags) & 0xff); \
        (ccp_mmu_parameter_ptr)->_data[1] = (CsrUint8)((index_flags) >> 8); } while (0)
#define CCP_MMU_PARAMETER_MMU_HANDLE_BYTE_OFFSET (2)
#define CCP_MMU_PARAMETER_MMU_HANDLE_GET(ccp_mmu_parameter_ptr)  \
    (((CsrUint16)((ccp_mmu_parameter_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_mmu_parameter_ptr)->_data[3]) << 8)))
#define CCP_MMU_PARAMETER_MMU_HANDLE_SET(ccp_mmu_parameter_ptr, mmu_handle) do { \
        (ccp_mmu_parameter_ptr)->_data[2] = (CsrUint8)((mmu_handle) & 0xff); \
        (ccp_mmu_parameter_ptr)->_data[3] = (CsrUint8)((mmu_handle) >> 8); } while (0)
#define CCP_MMU_PARAMETER_BUFFER_LENGTH_BYTE_OFFSET (4)
#define CCP_MMU_PARAMETER_BUFFER_LENGTH_GET(ccp_mmu_parameter_ptr)  \
    (((CsrUint16)((ccp_mmu_parameter_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_mmu_parameter_ptr)->_data[5]) << 8)))
#define CCP_MMU_PARAMETER_BUFFER_LENGTH_SET(ccp_mmu_parameter_ptr, buffer_length) do { \
        (ccp_mmu_parameter_ptr)->_data[4] = (CsrUint8)((buffer_length) & 0xff); \
        (ccp_mmu_parameter_ptr)->_data[5] = (CsrUint8)((buffer_length) >> 8); } while (0)
#define CCP_MMU_PARAMETER_BYTE_SIZE (6)
/*lint -e(773) allow unparenthesized*/
#define CCP_MMU_PARAMETER_CREATE(index_flags, mmu_handle, buffer_length) \
    (CsrUint8)((index_flags) & 0xff), \
    (CsrUint8)((index_flags) >> 8), \
    (CsrUint8)((mmu_handle) & 0xff), \
    (CsrUint8)((mmu_handle) >> 8), \
    (CsrUint8)((buffer_length) & 0xff), \
    (CsrUint8)((buffer_length) >> 8)
#define CCP_MMU_PARAMETER_PACK(ccp_mmu_parameter_ptr, index_flags, mmu_handle, buffer_length) \
    do { \
        (ccp_mmu_parameter_ptr)->_data[0] = (CsrUint8)((CsrUint8)((index_flags) & 0xff)); \
        (ccp_mmu_parameter_ptr)->_data[1] = (CsrUint8)(((index_flags) >> 8)); \
        (ccp_mmu_parameter_ptr)->_data[2] = (CsrUint8)((CsrUint8)((mmu_handle) & 0xff)); \
        (ccp_mmu_parameter_ptr)->_data[3] = (CsrUint8)(((mmu_handle) >> 8)); \
        (ccp_mmu_parameter_ptr)->_data[4] = (CsrUint8)((CsrUint8)((buffer_length) & 0xff)); \
        (ccp_mmu_parameter_ptr)->_data[5] = (CsrUint8)(((buffer_length) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_PEER_INFO

  DESCRIPTION

  MEMBERS
    peer_physical_addr         - This is the physical address the receiving
                                 subsystem should use to address its peer.
    peer_curator_physical_addr - This is the physical address the receiving
                                 subsystem should use to adjust the address used
                                 for its peer subsystem.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpPeerInfo;

/* The following macros take CCP_PEER_INFO *ccp_peer_info_ptr */
#define CCP_PEER_INFO_PEER_PHYSICAL_ADDR_BYTE_OFFSET (0)
#define CCP_PEER_INFO_PEER_PHYSICAL_ADDR_GET(ccp_peer_info_ptr) ((ccp_peer_info_ptr)->_data[0])
#define CCP_PEER_INFO_PEER_PHYSICAL_ADDR_SET(ccp_peer_info_ptr, peer_physical_addr) ((ccp_peer_info_ptr)->_data[0] = (CsrUint8)(peer_physical_addr))
#define CCP_PEER_INFO_PEER_CURATOR_PHYSICAL_ADDR_BYTE_OFFSET (1)
#define CCP_PEER_INFO_PEER_CURATOR_PHYSICAL_ADDR_GET(ccp_peer_info_ptr) ((ccp_peer_info_ptr)->_data[1])
#define CCP_PEER_INFO_PEER_CURATOR_PHYSICAL_ADDR_SET(ccp_peer_info_ptr, peer_curator_physical_addr) ((ccp_peer_info_ptr)->_data[1] = (CsrUint8)(peer_curator_physical_addr))
#define CCP_PEER_INFO_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_PEER_INFO_CREATE(peer_physical_addr, peer_curator_physical_addr) \
    (CsrUint8)(peer_physical_addr), \
    (CsrUint8)(peer_curator_physical_addr)
#define CCP_PEER_INFO_PACK(ccp_peer_info_ptr, peer_physical_addr, peer_curator_physical_addr) \
    do { \
        (ccp_peer_info_ptr)->_data[0] = (CsrUint8)((CsrUint8)(peer_physical_addr)); \
        (ccp_peer_info_ptr)->_data[1] = (CsrUint8)((CsrUint8)(peer_curator_physical_addr)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SCO_FIXED_PARAMETERS

  DESCRIPTION
    This is a SCO Processing Service specific option IE

  MEMBERS
    to_air_comp_factor   -
    from_air_comp_factor -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpScoFixedParameters;

/* The following macros take CCP_SCO_FIXED_PARAMETERS *ccp_sco_fixed_parameters_ptr */
#define CCP_SCO_FIXED_PARAMETERS_TO_AIR_COMP_FACTOR_BYTE_OFFSET (0)
#define CCP_SCO_FIXED_PARAMETERS_TO_AIR_COMP_FACTOR_GET(ccp_sco_fixed_parameters_ptr)  \
    (((CsrUint16)((ccp_sco_fixed_parameters_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_sco_fixed_parameters_ptr)->_data[1]) << 8)))
#define CCP_SCO_FIXED_PARAMETERS_TO_AIR_COMP_FACTOR_SET(ccp_sco_fixed_parameters_ptr, to_air_comp_factor) do { \
        (ccp_sco_fixed_parameters_ptr)->_data[0] = (CsrUint8)((to_air_comp_factor) & 0xff); \
        (ccp_sco_fixed_parameters_ptr)->_data[1] = (CsrUint8)((to_air_comp_factor) >> 8); } while (0)
#define CCP_SCO_FIXED_PARAMETERS_FROM_AIR_COMP_FACTOR_BYTE_OFFSET (2)
#define CCP_SCO_FIXED_PARAMETERS_FROM_AIR_COMP_FACTOR_GET(ccp_sco_fixed_parameters_ptr)  \
    (((CsrUint16)((ccp_sco_fixed_parameters_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_sco_fixed_parameters_ptr)->_data[3]) << 8)))
#define CCP_SCO_FIXED_PARAMETERS_FROM_AIR_COMP_FACTOR_SET(ccp_sco_fixed_parameters_ptr, from_air_comp_factor) do { \
        (ccp_sco_fixed_parameters_ptr)->_data[2] = (CsrUint8)((from_air_comp_factor) & 0xff); \
        (ccp_sco_fixed_parameters_ptr)->_data[3] = (CsrUint8)((from_air_comp_factor) >> 8); } while (0)
#define CCP_SCO_FIXED_PARAMETERS_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_SCO_FIXED_PARAMETERS_CREATE(to_air_comp_factor, from_air_comp_factor) \
    (CsrUint8)((to_air_comp_factor) & 0xff), \
    (CsrUint8)((to_air_comp_factor) >> 8), \
    (CsrUint8)((from_air_comp_factor) & 0xff), \
    (CsrUint8)((from_air_comp_factor) >> 8)
#define CCP_SCO_FIXED_PARAMETERS_PACK(ccp_sco_fixed_parameters_ptr, to_air_comp_factor, from_air_comp_factor) \
    do { \
        (ccp_sco_fixed_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((to_air_comp_factor) & 0xff)); \
        (ccp_sco_fixed_parameters_ptr)->_data[1] = (CsrUint8)(((to_air_comp_factor) >> 8)); \
        (ccp_sco_fixed_parameters_ptr)->_data[2] = (CsrUint8)((CsrUint8)((from_air_comp_factor) & 0xff)); \
        (ccp_sco_fixed_parameters_ptr)->_data[3] = (CsrUint8)(((from_air_comp_factor) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SCO_FROM_AIR_BUFFER_HANDLES

  DESCRIPTION
    This is a SCO Processing Service specific option IE

  MEMBERS
    read_handle      -
    write_handle     -
    aux_write_handle -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpScoFromAirBufferHandles;

/* The following macros take CCP_SCO_FROM_AIR_BUFFER_HANDLES *ccp_sco_from_air_buffer_handles_ptr */
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_READ_HANDLE_BYTE_OFFSET (0)
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_READ_HANDLE_GET(ccp_sco_from_air_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_sco_from_air_buffer_handles_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_sco_from_air_buffer_handles_ptr)->_data[1]) << 8)))
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_READ_HANDLE_SET(ccp_sco_from_air_buffer_handles_ptr, read_handle) do { \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[0] = (CsrUint8)((read_handle) & 0xff); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[1] = (CsrUint8)((read_handle) >> 8); } while (0)
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_WRITE_HANDLE_BYTE_OFFSET (2)
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_WRITE_HANDLE_GET(ccp_sco_from_air_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_sco_from_air_buffer_handles_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_sco_from_air_buffer_handles_ptr)->_data[3]) << 8)))
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_WRITE_HANDLE_SET(ccp_sco_from_air_buffer_handles_ptr, write_handle) do { \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[2] = (CsrUint8)((write_handle) & 0xff); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[3] = (CsrUint8)((write_handle) >> 8); } while (0)
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_AUX_WRITE_HANDLE_BYTE_OFFSET (4)
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_AUX_WRITE_HANDLE_GET(ccp_sco_from_air_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_sco_from_air_buffer_handles_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_sco_from_air_buffer_handles_ptr)->_data[5]) << 8)))
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_AUX_WRITE_HANDLE_SET(ccp_sco_from_air_buffer_handles_ptr, aux_write_handle) do { \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[4] = (CsrUint8)((aux_write_handle) & 0xff); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[5] = (CsrUint8)((aux_write_handle) >> 8); } while (0)
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_BYTE_SIZE (6)
/*lint -e(773) allow unparenthesized*/
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_CREATE(read_handle, write_handle, aux_write_handle) \
    (CsrUint8)((read_handle) & 0xff), \
    (CsrUint8)((read_handle) >> 8), \
    (CsrUint8)((write_handle) & 0xff), \
    (CsrUint8)((write_handle) >> 8), \
    (CsrUint8)((aux_write_handle) & 0xff), \
    (CsrUint8)((aux_write_handle) >> 8)
#define CCP_SCO_FROM_AIR_BUFFER_HANDLES_PACK(ccp_sco_from_air_buffer_handles_ptr, read_handle, write_handle, aux_write_handle) \
    do { \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[0] = (CsrUint8)((CsrUint8)((read_handle) & 0xff)); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[1] = (CsrUint8)(((read_handle) >> 8)); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[2] = (CsrUint8)((CsrUint8)((write_handle) & 0xff)); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[3] = (CsrUint8)(((write_handle) >> 8)); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[4] = (CsrUint8)((CsrUint8)((aux_write_handle) & 0xff)); \
        (ccp_sco_from_air_buffer_handles_ptr)->_data[5] = (CsrUint8)(((aux_write_handle) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SCO_TO_AIR_BUFFER_HANDLES

  DESCRIPTION
    This is a SCO Processing Service specific option IE

  MEMBERS
    write_handle    -
    read_handle     -
    aux_read_handle -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpScoToAirBufferHandles;

/* The following macros take CCP_SCO_TO_AIR_BUFFER_HANDLES *ccp_sco_to_air_buffer_handles_ptr */
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_WRITE_HANDLE_BYTE_OFFSET (0)
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_WRITE_HANDLE_GET(ccp_sco_to_air_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_sco_to_air_buffer_handles_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_sco_to_air_buffer_handles_ptr)->_data[1]) << 8)))
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_WRITE_HANDLE_SET(ccp_sco_to_air_buffer_handles_ptr, write_handle) do { \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[0] = (CsrUint8)((write_handle) & 0xff); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[1] = (CsrUint8)((write_handle) >> 8); } while (0)
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_READ_HANDLE_BYTE_OFFSET (2)
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_READ_HANDLE_GET(ccp_sco_to_air_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_sco_to_air_buffer_handles_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_sco_to_air_buffer_handles_ptr)->_data[3]) << 8)))
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_READ_HANDLE_SET(ccp_sco_to_air_buffer_handles_ptr, read_handle) do { \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[2] = (CsrUint8)((read_handle) & 0xff); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[3] = (CsrUint8)((read_handle) >> 8); } while (0)
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_AUX_READ_HANDLE_BYTE_OFFSET (4)
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_AUX_READ_HANDLE_GET(ccp_sco_to_air_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_sco_to_air_buffer_handles_ptr)->_data[4]) | \
      ((CsrUint16)((ccp_sco_to_air_buffer_handles_ptr)->_data[5]) << 8)))
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_AUX_READ_HANDLE_SET(ccp_sco_to_air_buffer_handles_ptr, aux_read_handle) do { \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[4] = (CsrUint8)((aux_read_handle) & 0xff); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[5] = (CsrUint8)((aux_read_handle) >> 8); } while (0)
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_BYTE_SIZE (6)
/*lint -e(773) allow unparenthesized*/
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_CREATE(write_handle, read_handle, aux_read_handle) \
    (CsrUint8)((write_handle) & 0xff), \
    (CsrUint8)((write_handle) >> 8), \
    (CsrUint8)((read_handle) & 0xff), \
    (CsrUint8)((read_handle) >> 8), \
    (CsrUint8)((aux_read_handle) & 0xff), \
    (CsrUint8)((aux_read_handle) >> 8)
#define CCP_SCO_TO_AIR_BUFFER_HANDLES_PACK(ccp_sco_to_air_buffer_handles_ptr, write_handle, read_handle, aux_read_handle) \
    do { \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[0] = (CsrUint8)((CsrUint8)((write_handle) & 0xff)); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[1] = (CsrUint8)(((write_handle) >> 8)); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[2] = (CsrUint8)((CsrUint8)((read_handle) & 0xff)); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[3] = (CsrUint8)(((read_handle) >> 8)); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[4] = (CsrUint8)((CsrUint8)((aux_read_handle) & 0xff)); \
        (ccp_sco_to_air_buffer_handles_ptr)->_data[5] = (CsrUint8)(((aux_read_handle) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SCO_WALLCLOCK_BUFFER_LOCATION

  DESCRIPTION
    This is a SCO Processing Service specific option IE

  MEMBERS
    buffer_handle    -
    wallclock_offset -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpScoWallclockBufferLocation;

/* The following macros take CCP_SCO_WALLCLOCK_BUFFER_LOCATION *ccp_sco_wallclock_buffer_location_ptr */
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_BUFFER_HANDLE_BYTE_OFFSET (0)
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_BUFFER_HANDLE_GET(ccp_sco_wallclock_buffer_location_ptr)  \
    (((CsrUint16)((ccp_sco_wallclock_buffer_location_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_sco_wallclock_buffer_location_ptr)->_data[1]) << 8)))
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_BUFFER_HANDLE_SET(ccp_sco_wallclock_buffer_location_ptr, buffer_handle) do { \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[0] = (CsrUint8)((buffer_handle) & 0xff); \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[1] = (CsrUint8)((buffer_handle) >> 8); } while (0)
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_WALLCLOCK_OFFSET_BYTE_OFFSET (2)
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_WALLCLOCK_OFFSET_GET(ccp_sco_wallclock_buffer_location_ptr)  \
    (((CsrUint16)((ccp_sco_wallclock_buffer_location_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_sco_wallclock_buffer_location_ptr)->_data[3]) << 8)))
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_WALLCLOCK_OFFSET_SET(ccp_sco_wallclock_buffer_location_ptr, wallclock_offset) do { \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[2] = (CsrUint8)((wallclock_offset) & 0xff); \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[3] = (CsrUint8)((wallclock_offset) >> 8); } while (0)
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_CREATE(buffer_handle, wallclock_offset) \
    (CsrUint8)((buffer_handle) & 0xff), \
    (CsrUint8)((buffer_handle) >> 8), \
    (CsrUint8)((wallclock_offset) & 0xff), \
    (CsrUint8)((wallclock_offset) >> 8)
#define CCP_SCO_WALLCLOCK_BUFFER_LOCATION_PACK(ccp_sco_wallclock_buffer_location_ptr, buffer_handle, wallclock_offset) \
    do { \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[0] = (CsrUint8)((CsrUint8)((buffer_handle) & 0xff)); \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[1] = (CsrUint8)(((buffer_handle) >> 8)); \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[2] = (CsrUint8)((CsrUint8)((wallclock_offset) & 0xff)); \
        (ccp_sco_wallclock_buffer_location_ptr)->_data[3] = (CsrUint8)(((wallclock_offset) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_RECORD_HEADER

  DESCRIPTION

  MEMBERS
    Provider        -
    Service_Index   -
    Service_Class   -
    Extended        -
    Service_Version -
    Host_Flag       -
    Multiplicity    -
    reserved        -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceRecordHeader;

/* The following macros take CCP_SERVICE_RECORD_HEADER *ccp_service_record_header_ptr */
#define CCP_SERVICE_RECORD_HEADER_PROVIDER_BYTE_OFFSET (0)
#define CCP_SERVICE_RECORD_HEADER_PROVIDER_GET(ccp_service_record_header_ptr) ((CsrCcpServiceProvider)(((ccp_service_record_header_ptr)->_data[0] & 0x1f)))
#define CCP_SERVICE_RECORD_HEADER_PROVIDER_SET(ccp_service_record_header_ptr, provider) ((ccp_service_record_header_ptr)->_data[0] =  \
                                                                                             (CsrUint8)(((ccp_service_record_header_ptr)->_data[0] & ~0x1f) | (((provider)) & 0x1f)))
#define CCP_SERVICE_RECORD_HEADER_SERVICE_INDEX_GET(ccp_service_record_header_ptr) (((((ccp_service_record_header_ptr)->_data[0] & 0xe0) >> 5) |  \
                                                                                     (((ccp_service_record_header_ptr)->_data[1] & 0x3) << (8 - 5))))
#define CCP_SERVICE_RECORD_HEADER_SERVICE_INDEX_SET(ccp_service_record_header_ptr, service_index) do { \
        (ccp_service_record_header_ptr)->_data[0] = (CsrUint8)(((ccp_service_record_header_ptr)->_data[0] & ~0xe0) | (((service_index) << 5) & 0xe0)); \
        (ccp_service_record_header_ptr)->_data[1] = (CsrUint8)(((ccp_service_record_header_ptr)->_data[1] & ~0x3) | (((service_index) >> (8 - 5)) & 0x3)); } while (0)
#define CCP_SERVICE_RECORD_HEADER_SERVICE_CLASS_GET(ccp_service_record_header_ptr) ((CsrCcpServiceClass)(((ccp_service_record_header_ptr)->_data[1] & 0x7c) >> 2))
#define CCP_SERVICE_RECORD_HEADER_SERVICE_CLASS_SET(ccp_service_record_header_ptr, service_class) ((ccp_service_record_header_ptr)->_data[1] =  \
                                                                                                       (CsrUint8)(((ccp_service_record_header_ptr)->_data[1] & ~0x7c) | (((service_class) << 2) & 0x7c)))
#define CCP_SERVICE_RECORD_HEADER_EXTENDED_GET(ccp_service_record_header_ptr) ((((ccp_service_record_header_ptr)->_data[1] & 0x80) >> 7))
#define CCP_SERVICE_RECORD_HEADER_EXTENDED_SET(ccp_service_record_header_ptr, extended) ((ccp_service_record_header_ptr)->_data[1] =  \
                                                                                             (CsrUint8)(((ccp_service_record_header_ptr)->_data[1] & ~0x80) | (((extended) << 7) & 0x80)))
#define CCP_SERVICE_RECORD_HEADER_SERVICE_VERSION_BYTE_OFFSET (2)
#define CCP_SERVICE_RECORD_HEADER_SERVICE_VERSION_GET(ccp_service_record_header_ptr) ((ccp_service_record_header_ptr)->_data[2])
#define CCP_SERVICE_RECORD_HEADER_SERVICE_VERSION_SET(ccp_service_record_header_ptr, service_version) ((ccp_service_record_header_ptr)->_data[2] = (CsrUint8)(service_version))
#define CCP_SERVICE_RECORD_HEADER_HOST_FLAG_BYTE_OFFSET (3)
#define CCP_SERVICE_RECORD_HEADER_HOST_FLAG_GET(ccp_service_record_header_ptr) ((((ccp_service_record_header_ptr)->_data[3] & 0x1)))
#define CCP_SERVICE_RECORD_HEADER_HOST_FLAG_SET(ccp_service_record_header_ptr, host_flag) ((ccp_service_record_header_ptr)->_data[3] =  \
                                                                                               (CsrUint8)(((ccp_service_record_header_ptr)->_data[3] & ~0x1) | (((host_flag)) & 0x1)))
#define CCP_SERVICE_RECORD_HEADER_MULTIPLICITY_GET(ccp_service_record_header_ptr) ((CsrCcpServiceMultiplicity)(((ccp_service_record_header_ptr)->_data[3] & 0x6) >> 1))
#define CCP_SERVICE_RECORD_HEADER_MULTIPLICITY_SET(ccp_service_record_header_ptr, multiplicity) ((ccp_service_record_header_ptr)->_data[3] =  \
                                                                                                     (CsrUint8)(((ccp_service_record_header_ptr)->_data[3] & ~0x6) | (((multiplicity) << 1) & 0x6)))
#define CCP_SERVICE_RECORD_HEADER_RESERVED_GET(ccp_service_record_header_ptr) ((((ccp_service_record_header_ptr)->_data[3] & 0xf8) >> 3))
#define CCP_SERVICE_RECORD_HEADER_RESERVED_SET(ccp_service_record_header_ptr, reserved) ((ccp_service_record_header_ptr)->_data[3] =  \
                                                                                             (CsrUint8)(((ccp_service_record_header_ptr)->_data[3] & ~0xf8) | (((reserved) << 3) & 0xf8)))
#define CCP_SERVICE_RECORD_HEADER_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_SERVICE_RECORD_HEADER_CREATE(Provider, Service_Index, Service_Class, Extended, Service_Version, Host_Flag, Multiplicity, reserved) \
    (CsrUint8)(((Provider)) & 0x1f) | \
    (CsrUint8)(((Service_Index) << 5) & 0xe0), \
    (CsrUint8)(((Service_Index) >> (8 - 5)) & 0x3) | \
    (CsrUint8)(((Service_Class) << 2) & 0x7c) | \
    (CsrUint8)(((Extended) << 7) & 0x80), \
    (CsrUint8)(Service_Version), \
    (CsrUint8)(((Host_Flag)) & 0x1) | \
    (CsrUint8)(((Multiplicity) << 1) & 0x6) | \
    (CsrUint8)(((reserved) << 3) & 0xf8)
#define CCP_SERVICE_RECORD_HEADER_PACK(ccp_service_record_header_ptr, Provider, Service_Index, Service_Class, Extended, Service_Version, Host_Flag, Multiplicity, reserved) \
    do { \
        (ccp_service_record_header_ptr)->_data[0] = (CsrUint8)((CsrUint8)(((Provider)) & 0x1f) | \
                                                               (CsrUint8)(((Service_Index) << 5) & 0xe0)); \
        (ccp_service_record_header_ptr)->_data[1] = (CsrUint8)((((Service_Index) >> (8 - 5)) & 0x3) | \
                                                               (CsrUint8)(((Service_Class) << 2) & 0x7c) | \
                                                               (CsrUint8)(((Extended) << 7) & 0x80)); \
        (ccp_service_record_header_ptr)->_data[2] = (CsrUint8)((CsrUint8)(Service_Version)); \
        (ccp_service_record_header_ptr)->_data[3] = (CsrUint8)((CsrUint8)(((Host_Flag)) & 0x1) | \
                                                               (CsrUint8)(((Multiplicity) << 1) & 0x6) | \
                                                               (CsrUint8)(((reserved) << 3) & 0xf8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_TO_AIR_SHUNT_BUFFER_HANDLES

  DESCRIPTION

  MEMBERS
    write_handle -
    read_handle  -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpToAirShuntBufferHandles;

/* The following macros take CCP_TO_AIR_SHUNT_BUFFER_HANDLES *ccp_to_air_shunt_buffer_handles_ptr */
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_WRITE_HANDLE_BYTE_OFFSET (0)
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_WRITE_HANDLE_GET(ccp_to_air_shunt_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_to_air_shunt_buffer_handles_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_to_air_shunt_buffer_handles_ptr)->_data[1]) << 8)))
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_WRITE_HANDLE_SET(ccp_to_air_shunt_buffer_handles_ptr, write_handle) do { \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[0] = (CsrUint8)((write_handle) & 0xff); \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[1] = (CsrUint8)((write_handle) >> 8); } while (0)
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_READ_HANDLE_BYTE_OFFSET (2)
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_READ_HANDLE_GET(ccp_to_air_shunt_buffer_handles_ptr)  \
    (((CsrUint16)((ccp_to_air_shunt_buffer_handles_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_to_air_shunt_buffer_handles_ptr)->_data[3]) << 8)))
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_READ_HANDLE_SET(ccp_to_air_shunt_buffer_handles_ptr, read_handle) do { \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[2] = (CsrUint8)((read_handle) & 0xff); \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[3] = (CsrUint8)((read_handle) >> 8); } while (0)
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_CREATE(write_handle, read_handle) \
    (CsrUint8)((write_handle) & 0xff), \
    (CsrUint8)((write_handle) >> 8), \
    (CsrUint8)((read_handle) & 0xff), \
    (CsrUint8)((read_handle) >> 8)
#define CCP_TO_AIR_SHUNT_BUFFER_HANDLES_PACK(ccp_to_air_shunt_buffer_handles_ptr, write_handle, read_handle) \
    do { \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[0] = (CsrUint8)((CsrUint8)((write_handle) & 0xff)); \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[1] = (CsrUint8)(((write_handle) >> 8)); \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[2] = (CsrUint8)((CsrUint8)((read_handle) & 0xff)); \
        (ccp_to_air_shunt_buffer_handles_ptr)->_data[3] = (CsrUint8)(((read_handle) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_TO_AIR_SHUNT_PARAMS

  DESCRIPTION

  MEMBERS
    acl_handle    -
    l2cap_channel -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpToAirShuntParams;

/* The following macros take CCP_TO_AIR_SHUNT_PARAMS *ccp_to_air_shunt_params_ptr */
#define CCP_TO_AIR_SHUNT_PARAMS_ACL_HANDLE_BYTE_OFFSET (0)
#define CCP_TO_AIR_SHUNT_PARAMS_ACL_HANDLE_GET(ccp_to_air_shunt_params_ptr)  \
    (((CsrUint16)((ccp_to_air_shunt_params_ptr)->_data[0]) | \
      ((CsrUint16)((ccp_to_air_shunt_params_ptr)->_data[1]) << 8)))
#define CCP_TO_AIR_SHUNT_PARAMS_ACL_HANDLE_SET(ccp_to_air_shunt_params_ptr, acl_handle) do { \
        (ccp_to_air_shunt_params_ptr)->_data[0] = (CsrUint8)((acl_handle) & 0xff); \
        (ccp_to_air_shunt_params_ptr)->_data[1] = (CsrUint8)((acl_handle) >> 8); } while (0)
#define CCP_TO_AIR_SHUNT_PARAMS_L2CAP_CHANNEL_BYTE_OFFSET (2)
#define CCP_TO_AIR_SHUNT_PARAMS_L2CAP_CHANNEL_GET(ccp_to_air_shunt_params_ptr)  \
    (((CsrUint16)((ccp_to_air_shunt_params_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_to_air_shunt_params_ptr)->_data[3]) << 8)))
#define CCP_TO_AIR_SHUNT_PARAMS_L2CAP_CHANNEL_SET(ccp_to_air_shunt_params_ptr, l2cap_channel) do { \
        (ccp_to_air_shunt_params_ptr)->_data[2] = (CsrUint8)((l2cap_channel) & 0xff); \
        (ccp_to_air_shunt_params_ptr)->_data[3] = (CsrUint8)((l2cap_channel) >> 8); } while (0)
#define CCP_TO_AIR_SHUNT_PARAMS_BYTE_SIZE (4)
/*lint -e(773) allow unparenthesized*/
#define CCP_TO_AIR_SHUNT_PARAMS_CREATE(acl_handle, l2cap_channel) \
    (CsrUint8)((acl_handle) & 0xff), \
    (CsrUint8)((acl_handle) >> 8), \
    (CsrUint8)((l2cap_channel) & 0xff), \
    (CsrUint8)((l2cap_channel) >> 8)
#define CCP_TO_AIR_SHUNT_PARAMS_PACK(ccp_to_air_shunt_params_ptr, acl_handle, l2cap_channel) \
    do { \
        (ccp_to_air_shunt_params_ptr)->_data[0] = (CsrUint8)((CsrUint8)((acl_handle) & 0xff)); \
        (ccp_to_air_shunt_params_ptr)->_data[1] = (CsrUint8)(((acl_handle) >> 8)); \
        (ccp_to_air_shunt_params_ptr)->_data[2] = (CsrUint8)((CsrUint8)((l2cap_channel) & 0xff)); \
        (ccp_to_air_shunt_params_ptr)->_data[3] = (CsrUint8)(((l2cap_channel) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_UART_HARDWARE_CONFIG

  DESCRIPTION
    Definitions as in CS-208980-DD issue 6; these are compatible with CSR
    chip hardware.  These are incompatible with the previous definitions, but
    those were never used. The changed bits all have different names from the
    previous ones.

  MEMBERS
    two_stop_bits  - 0 = 1 stop bit, 1 = 2 stop bits
    one_parity_bit - 0 = no parity bits, 1 = 1 parity bit
    even_parity    - Ignored if parity_bits is 0; otherwise 0 = parity odd, 1 =
                     parity even
    flow_control   -
    reserved       -
    reserved2      -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpUartHardwareConfig;

/* The following macros take CCP_UART_HARDWARE_CONFIG *ccp_uart_hardware_config_ptr */
#define CCP_UART_HARDWARE_CONFIG_TWO_STOP_BITS_BYTE_OFFSET (0)
#define CCP_UART_HARDWARE_CONFIG_TWO_STOP_BITS_GET(ccp_uart_hardware_config_ptr) ((((ccp_uart_hardware_config_ptr)->_data[0] & 0x1)))
#define CCP_UART_HARDWARE_CONFIG_TWO_STOP_BITS_SET(ccp_uart_hardware_config_ptr, two_stop_bits) ((ccp_uart_hardware_config_ptr)->_data[0] =  \
                                                                                                     (CsrUint8)(((ccp_uart_hardware_config_ptr)->_data[0] & ~0x1) | (((two_stop_bits)) & 0x1)))
#define CCP_UART_HARDWARE_CONFIG_ONE_PARITY_BIT_GET(ccp_uart_hardware_config_ptr) ((((ccp_uart_hardware_config_ptr)->_data[0] & 0x2) >> 1))
#define CCP_UART_HARDWARE_CONFIG_ONE_PARITY_BIT_SET(ccp_uart_hardware_config_ptr, one_parity_bit) ((ccp_uart_hardware_config_ptr)->_data[0] =  \
                                                                                                       (CsrUint8)(((ccp_uart_hardware_config_ptr)->_data[0] & ~0x2) | (((one_parity_bit) << 1) & 0x2)))
#define CCP_UART_HARDWARE_CONFIG_EVEN_PARITY_GET(ccp_uart_hardware_config_ptr) ((((ccp_uart_hardware_config_ptr)->_data[0] & 0x4) >> 2))
#define CCP_UART_HARDWARE_CONFIG_EVEN_PARITY_SET(ccp_uart_hardware_config_ptr, even_parity) ((ccp_uart_hardware_config_ptr)->_data[0] =  \
                                                                                                 (CsrUint8)(((ccp_uart_hardware_config_ptr)->_data[0] & ~0x4) | (((even_parity) << 2) & 0x4)))
#define CCP_UART_HARDWARE_CONFIG_FLOW_CONTROL_GET(ccp_uart_hardware_config_ptr) ((((ccp_uart_hardware_config_ptr)->_data[0] & 0x8) >> 3))
#define CCP_UART_HARDWARE_CONFIG_FLOW_CONTROL_SET(ccp_uart_hardware_config_ptr, flow_control) ((ccp_uart_hardware_config_ptr)->_data[0] =  \
                                                                                                   (CsrUint8)(((ccp_uart_hardware_config_ptr)->_data[0] & ~0x8) | (((flow_control) << 3) & 0x8)))
#define CCP_UART_HARDWARE_CONFIG_RESERVED_GET(ccp_uart_hardware_config_ptr) ((((ccp_uart_hardware_config_ptr)->_data[0] & 0xf0) >> 4))
#define CCP_UART_HARDWARE_CONFIG_RESERVED_SET(ccp_uart_hardware_config_ptr, reserved) ((ccp_uart_hardware_config_ptr)->_data[0] =  \
                                                                                           (CsrUint8)(((ccp_uart_hardware_config_ptr)->_data[0] & ~0xf0) | (((reserved) << 4) & 0xf0)))
#define CCP_UART_HARDWARE_CONFIG_RESERVED2_BYTE_OFFSET (1)
#define CCP_UART_HARDWARE_CONFIG_RESERVED2_GET(ccp_uart_hardware_config_ptr) ((ccp_uart_hardware_config_ptr)->_data[1])
#define CCP_UART_HARDWARE_CONFIG_RESERVED2_SET(ccp_uart_hardware_config_ptr, reserved2) ((ccp_uart_hardware_config_ptr)->_data[1] = (CsrUint8)(reserved2))
#define CCP_UART_HARDWARE_CONFIG_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_UART_HARDWARE_CONFIG_CREATE(two_stop_bits, one_parity_bit, even_parity, flow_control, reserved, reserved2) \
    (CsrUint8)(((two_stop_bits)) & 0x1) | \
    (CsrUint8)(((one_parity_bit) << 1) & 0x2) | \
    (CsrUint8)(((even_parity) << 2) & 0x4) | \
    (CsrUint8)(((flow_control) << 3) & 0x8) | \
    (CsrUint8)(((reserved) << 4) & 0xf0), \
    (CsrUint8)(reserved2)
#define CCP_UART_HARDWARE_CONFIG_PACK(ccp_uart_hardware_config_ptr, two_stop_bits, one_parity_bit, even_parity, flow_control, reserved, reserved2) \
    do { \
        (ccp_uart_hardware_config_ptr)->_data[0] = (CsrUint8)((CsrUint8)(((two_stop_bits)) & 0x1) | \
                                                              (CsrUint8)(((one_parity_bit) << 1) & 0x2) | \
                                                              (CsrUint8)(((even_parity) << 2) & 0x4) | \
                                                              (CsrUint8)(((flow_control) << 3) & 0x8) | \
                                                              (CsrUint8)(((reserved) << 4) & 0xf0)); \
        (ccp_uart_hardware_config_ptr)->_data[1] = (CsrUint8)((CsrUint8)(reserved2)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_UART_SOFTWARE_PROTOCOL

  DESCRIPTION

  MEMBERS
    protocol -
    channel  -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpUartSoftwareProtocol;

/* The following macros take CCP_UART_SOFTWARE_PROTOCOL *ccp_uart_software_protocol_ptr */
#define CCP_UART_SOFTWARE_PROTOCOL_PROTOCOL_BYTE_OFFSET (0)
#define CCP_UART_SOFTWARE_PROTOCOL_PROTOCOL_GET(ccp_uart_software_protocol_ptr) ((CsrCcpUartProtocol)(ccp_uart_software_protocol_ptr)->_data[0])
#define CCP_UART_SOFTWARE_PROTOCOL_PROTOCOL_SET(ccp_uart_software_protocol_ptr, protocol) ((ccp_uart_software_protocol_ptr)->_data[0] = (CsrUint8)(protocol))
#define CCP_UART_SOFTWARE_PROTOCOL_CHANNEL_BYTE_OFFSET (1)
#define CCP_UART_SOFTWARE_PROTOCOL_CHANNEL_GET(ccp_uart_software_protocol_ptr) ((ccp_uart_software_protocol_ptr)->_data[1])
#define CCP_UART_SOFTWARE_PROTOCOL_CHANNEL_SET(ccp_uart_software_protocol_ptr, channel) ((ccp_uart_software_protocol_ptr)->_data[1] = (CsrUint8)(channel))
#define CCP_UART_SOFTWARE_PROTOCOL_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_UART_SOFTWARE_PROTOCOL_CREATE(protocol, channel) \
    (CsrUint8)(protocol), \
    (CsrUint8)(channel)
#define CCP_UART_SOFTWARE_PROTOCOL_PACK(ccp_uart_software_protocol_ptr, protocol, channel) \
    do { \
        (ccp_uart_software_protocol_ptr)->_data[0] = (CsrUint8)((CsrUint8)(protocol)); \
        (ccp_uart_software_protocol_ptr)->_data[1] = (CsrUint8)((CsrUint8)(channel)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_VAR_LEN_ARRAY_16

  DESCRIPTION

  MEMBERS
    Elements -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[CCP_PRIM_8_ANY_SIZE];
} CsrCcpVarLenArray_16;


/*******************************************************************************

  NAME
    CCP_VAR_LEN_ARRAY_32

  DESCRIPTION

  MEMBERS
    Elements -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[CCP_PRIM_8_ANY_SIZE];
} CsrCcpVarLenArray_32;


/*******************************************************************************

  NAME
    Ccp_Host_Transport_Option_Ie_Header

  DESCRIPTION

  MEMBERS
    transport_type -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostTransportOptionIeHeader;

/* The following macros take CCP_HOST_TRANSPORT_OPTION_IE_HEADER *ccp_host_transport_option_ie_header_ptr */
#define CCP_HOST_TRANSPORT_OPTION_IE_HEADER_TRANSPORT_TYPE_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_OPTION_IE_HEADER_TRANSPORT_TYPE_GET(ccp_host_transport_option_ie_header_ptr)  \
    ((CsrCcpHostTransportOptionIeType)((CsrUint16)((ccp_host_transport_option_ie_header_ptr)->_data[0]) | \
                                       ((CsrUint16)((ccp_host_transport_option_ie_header_ptr)->_data[1]) << 8)))
#define CCP_HOST_TRANSPORT_OPTION_IE_HEADER_TRANSPORT_TYPE_SET(ccp_host_transport_option_ie_header_ptr, transport_type) do { \
        (ccp_host_transport_option_ie_header_ptr)->_data[0] = (CsrUint8)((transport_type) & 0xff); \
        (ccp_host_transport_option_ie_header_ptr)->_data[1] = (CsrUint8)((transport_type) >> 8); } while (0)
#define CCP_HOST_TRANSPORT_OPTION_IE_HEADER_BYTE_SIZE (2)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_OPTION_IE_HEADER_CREATE(transport_type) \
    (CsrUint8)((transport_type) & 0xff), \
    (CsrUint8)((transport_type) >> 8)
#define CCP_HOST_TRANSPORT_OPTION_IE_HEADER_PACK(ccp_host_transport_option_ie_header_ptr, transport_type) \
    do { \
        (ccp_host_transport_option_ie_header_ptr)->_data[0] = (CsrUint8)((CsrUint8)((transport_type) & 0xff)); \
        (ccp_host_transport_option_ie_header_ptr)->_data[1] = (CsrUint8)(((transport_type) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_BLUETOOTH_INFORMATION_RSP

  DESCRIPTION

  MEMBERS
    parameter        -
    length           -
    value            -
    valuebt_address  -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrCcpBluetoothInformationRsp;

/* The following macros take CCP_BLUETOOTH_INFORMATION_RSP *ccp_bluetooth_information_rsp_ptr */
#define CCP_BLUETOOTH_INFORMATION_RSP_PARAMETER_BYTE_OFFSET (0)
#define CCP_BLUETOOTH_INFORMATION_RSP_PARAMETER_GET(ccp_bluetooth_information_rsp_ptr)  \
    ((CsrCcpBtInformationType)((CsrUint16)((ccp_bluetooth_information_rsp_ptr)->_data[0]) | \
                               ((CsrUint16)((ccp_bluetooth_information_rsp_ptr)->_data[1]) << 8)))
#define CCP_BLUETOOTH_INFORMATION_RSP_PARAMETER_SET(ccp_bluetooth_information_rsp_ptr, parameter) do { \
        (ccp_bluetooth_information_rsp_ptr)->_data[0] = (CsrUint8)((parameter) & 0xff); \
        (ccp_bluetooth_information_rsp_ptr)->_data[1] = (CsrUint8)((parameter) >> 8); } while (0)
#define CCP_BLUETOOTH_INFORMATION_RSP_LENGTH_BYTE_OFFSET (2)
#define CCP_BLUETOOTH_INFORMATION_RSP_LENGTH_GET(ccp_bluetooth_information_rsp_ptr)  \
    (((CsrUint16)((ccp_bluetooth_information_rsp_ptr)->_data[2]) | \
      ((CsrUint16)((ccp_bluetooth_information_rsp_ptr)->_data[3]) << 8)))
#define CCP_BLUETOOTH_INFORMATION_RSP_LENGTH_SET(ccp_bluetooth_information_rsp_ptr, length) do { \
        (ccp_bluetooth_information_rsp_ptr)->_data[2] = (CsrUint8)((length) & 0xff); \
        (ccp_bluetooth_information_rsp_ptr)->_data[3] = (CsrUint8)((length) >> 8); } while (0)
#define CCP_BLUETOOTH_INFORMATION_RSP_VALUE_BYTE_OFFSET (4)
#define CCP_BLUETOOTH_INFORMATION_RSP_BYTE_SIZE (10)
/*lint -e(773) allow unparenthesized*/
#define CCP_BLUETOOTH_INFORMATION_RSP_CREATE(parameter, length) \
    (CsrUint8)((parameter) & 0xff), \
    (CsrUint8)((parameter) >> 8), \
    (CsrUint8)((length) & 0xff), \
    (CsrUint8)((length) >> 8)
#define CCP_BLUETOOTH_INFORMATION_RSP_PACK(ccp_bluetooth_information_rsp_ptr, parameter, length) \
    do { \
        (ccp_bluetooth_information_rsp_ptr)->_data[0] = (CsrUint8)((CsrUint8)((parameter) & 0xff)); \
        (ccp_bluetooth_information_rsp_ptr)->_data[1] = (CsrUint8)(((parameter) >> 8)); \
        (ccp_bluetooth_information_rsp_ptr)->_data[2] = (CsrUint8)((CsrUint8)((length) & 0xff)); \
        (ccp_bluetooth_information_rsp_ptr)->_data[3] = (CsrUint8)(((length) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_IE_UART_PARAMETERS

  DESCRIPTION

  MEMBERS
    baud_rate              -
    hardware_config        -
    software_protocol_info -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpHostTransportIeUartParameters;

/* The following macros take CCP_HOST_TRANSPORT_IE_UART_PARAMETERS *ccp_host_transport_ie_uart_parameters_ptr */
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_BAUD_RATE_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_BAUD_RATE_GET(ccp_host_transport_ie_uart_parameters_ptr)  \
    (((CsrUint32)((ccp_host_transport_ie_uart_parameters_ptr)->_data[0]) | \
      ((CsrUint32)((ccp_host_transport_ie_uart_parameters_ptr)->_data[1]) << 8) | \
      ((CsrUint32)((ccp_host_transport_ie_uart_parameters_ptr)->_data[2]) << (2 * 8)) | \
      ((CsrUint32)((ccp_host_transport_ie_uart_parameters_ptr)->_data[3]) << (3 * 8))))
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_BAUD_RATE_SET(ccp_host_transport_ie_uart_parameters_ptr, baud_rate) do { \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[0] = (CsrUint8)((baud_rate) & 0xff); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[1] = (CsrUint8)(((baud_rate) >> 8) & 0xff); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[2] = (CsrUint8)(((baud_rate) >> (2 * 8)) & 0xff); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[3] = (CsrUint8)(((baud_rate) >> (3 * 8)) & 0xff); } while (0)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_HARDWARE_CONFIG_BYTE_OFFSET (4)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_HARDWARE_CONFIG_GET(ccp_host_transport_ie_uart_parameters_ptr, hardware_config_ptr) do {  \
        (hardware_config_ptr)->_data[0] = (ccp_host_transport_ie_uart_parameters_ptr)->_data[4]; \
        (hardware_config_ptr)->_data[1] = (ccp_host_transport_ie_uart_parameters_ptr)->_data[5]; } while (0)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_HARDWARE_CONFIG_SET(ccp_host_transport_ie_uart_parameters_ptr, hardware_config_ptr) do {  \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[4] = (hardware_config_ptr)->_data[0]; \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[5] = (hardware_config_ptr)->_data[1]; } while (0)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_SOFTWARE_PROTOCOL_INFO_BYTE_OFFSET (6)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_SOFTWARE_PROTOCOL_INFO_GET(ccp_host_transport_ie_uart_parameters_ptr, software_protocol_info_ptr) do {  \
        (software_protocol_info_ptr)->_data[0] = (ccp_host_transport_ie_uart_parameters_ptr)->_data[6]; \
        (software_protocol_info_ptr)->_data[1] = (ccp_host_transport_ie_uart_parameters_ptr)->_data[7]; } while (0)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_SOFTWARE_PROTOCOL_INFO_SET(ccp_host_transport_ie_uart_parameters_ptr, software_protocol_info_ptr) do {  \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[6] = (software_protocol_info_ptr)->_data[0]; \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[7] = (software_protocol_info_ptr)->_data[1]; } while (0)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_BYTE_SIZE (8)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_CREATE(baud_rate, hardware_config, software_protocol_info) \
    (CsrUint8)((baud_rate) & 0xff), \
    (CsrUint8)(((baud_rate) >> 8) & 0xff), \
    (CsrUint8)(((baud_rate) >> 2 * 8) & 0xff), \
    (CsrUint8)(((baud_rate) >> 3 * 8) & 0xff), \
    (CsrUint8), \
    (CsrUint8)
#define CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_PACK(ccp_host_transport_ie_uart_parameters_ptr, baud_rate, hardware_config_ptr, software_protocol_info_ptr) \
    do { \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[0] = (CsrUint8)((CsrUint8)((baud_rate) & 0xff)); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[1] = (CsrUint8)(((baud_rate) >> 8) & 0xff); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[2] = (CsrUint8)(((baud_rate) >> (2 * 8)) & 0xff); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[3] = (CsrUint8)((((baud_rate) >> (3 * 8)) & 0xff)); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[4] = (CsrUint8)((hardware_config_ptr)->_data[0]); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[5] = (CsrUint8)((hardware_config_ptr)->_data[1]); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[6] = (CsrUint8)((software_protocol_info_ptr)->_data[0]); \
        (ccp_host_transport_ie_uart_parameters_ptr)->_data[7] = (CsrUint8)((software_protocol_info_ptr)->_data[1]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_TRANSPORT_OPTION

  DESCRIPTION

  MEMBERS
    header                             -
    transport_param                    -
    transport_paramwlan_tbus_provider  -
    transport_paramusb                 -
    transport_paramuart                -
    transport_paramsdio                -
    transport_parambt_tbus_consumer    -
    transport_parambt_tbus_provider    -
    transport_paramwlan_tbus_consumer  -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[24];
} CsrCcpHostTransportOption;

/* The following macros take CCP_HOST_TRANSPORT_OPTION *ccp_host_transport_option_ptr */
#define CCP_HOST_TRANSPORT_OPTION_HEADER_BYTE_OFFSET (0)
#define CCP_HOST_TRANSPORT_OPTION_HEADER_GET(ccp_host_transport_option_ptr, header_ptr) do {  \
        (header_ptr)->_data[0] = (ccp_host_transport_option_ptr)->_data[0]; \
        (header_ptr)->_data[1] = (ccp_host_transport_option_ptr)->_data[1]; } while (0)
#define CCP_HOST_TRANSPORT_OPTION_HEADER_SET(ccp_host_transport_option_ptr, header_ptr) do {  \
        (ccp_host_transport_option_ptr)->_data[0] = (header_ptr)->_data[0]; \
        (ccp_host_transport_option_ptr)->_data[1] = (header_ptr)->_data[1]; } while (0)
#define CCP_HOST_TRANSPORT_OPTION_TRANSPORT_PARAM_BYTE_OFFSET (2)
#define CCP_HOST_TRANSPORT_OPTION_BYTE_SIZE (24)
/*lint -e(773) allow unparenthesized*/
#define CCP_HOST_TRANSPORT_OPTION_CREATE(header) \
    (CsrUint8)
#define CCP_HOST_TRANSPORT_OPTION_PACK(ccp_host_transport_option_ptr, header_ptr) \
    do { \
        (ccp_host_transport_option_ptr)->_data[0] = (CsrUint8)((header_ptr)->_data[0]); \
        (ccp_host_transport_option_ptr)->_data[1] = (CsrUint8)((header_ptr)->_data[1]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_IE

  DESCRIPTION
    This structure defines the information element that is an additional
    optional field to certain ccp messages. The messages instance an array of
    these elements (which may be zero length) although the autogenerated C
    structures may not reflect that. Additionally, care must be taken when
    using the autogenmerated macros giving the lengths of these messages as
    that is currently assuming that the message has a single IE of the
    maximum length.

  MEMBERS
    length
                   -
    ie_id
                   -
    payload
                   -
    bt_information_parameter
                   -
    sco_fixed_parameters
                   -
    mmu_parameter
                   -
    auto_start
                   -
    hci_connection_handle
                   -
    auxiliary_command_channel
                   -
    interface_protocol_version
                   -
    sco_wallclock_buffer_location
                   -
    from_air_shunt_buffer_handles
                   -
    to_air_shunt_params
                   -
    sco_from_air_buffer_handles
                   -
    bt_information_rsp
                   -
    message_channel_parameter
                   -
    peer_info
                   -
    sco_to_air_buffer_handles
                   -
    from_air_shunt_params
                   -
    have_dependency
                   -
    host_transport_option
                   -
    auto_start_triggered
                   -
    kick_params
                   -
    to_air_shunt_buffer_handles
                   -

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[26];
} CsrCcpIe;

/* The following macros take CCP_IE *ccp_ie_ptr */
#define CCP_IE_LENGTH_BYTE_OFFSET (0)
#define CCP_IE_LENGTH_GET(ccp_ie_ptr) ((ccp_ie_ptr)->_data[0])
#define CCP_IE_LENGTH_SET(ccp_ie_ptr, length) ((ccp_ie_ptr)->_data[0] = (CsrUint8)(length))
#define CCP_IE_IE_ID_BYTE_OFFSET (1)
#define CCP_IE_IE_ID_GET(ccp_ie_ptr) ((CsrCcpIeId)(ccp_ie_ptr)->_data[1])
#define CCP_IE_IE_ID_SET(ccp_ie_ptr, ie_id) ((ccp_ie_ptr)->_data[1] = (CsrUint8)(ie_id))
#define CCP_IE_PAYLOAD_BYTE_OFFSET (2)
#define CCP_IE_BYTE_SIZE (26)
/*lint -e(773) allow unparenthesized*/
#define CCP_IE_CREATE(length, ie_id) \
    (CsrUint8)(length), \
    (CsrUint8)(ie_id)
#define CCP_IE_PACK(ccp_ie_ptr, length, ie_id) \
    do { \
        (ccp_ie_ptr)->_data[0] = (CsrUint8)((CsrUint8)(length)); \
        (ccp_ie_ptr)->_data[1] = (CsrUint8)((CsrUint8)(ie_id)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_ALIVE

  DESCRIPTION
    DIR BOTH Sent by a subsystem to the Curator to indicate that the
    subsystem is now alive.  The same PDU is returned by the Curator.  The
    exchange of PDUs completes initialisation of intersubsystem messaging.
    DEPRECATED: this PDU is no longer required, as subsystem initialisation
    is sequenced by subsmsg link control PDUs and version information is
    passed in OPERATIONAL_IND or via the symbol look-up table. RESURRECTED:
    When sent from _host_ to a subsystem with handle == length == 0x0000 this
    triggers a panic(PANIC_TEST) to support crash recovery testing
    [B-106470].

  MEMBERS
    handle - MMU handle of the buffer the sender will use for receiving extended
             message information.  This is the Hydra native format for the MMU
             handle as the 16-bit integer understood by the hardware.
    length - Length of the buffer given in 'handle' in 16-bit words (N.B.: not
             octets, for consistency with the rest of ISSMSG.)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpAlive;

/* The following macros take CCP_ALIVE *ccp_alive_ptr or CsrUint8 *addr */
#define CCP_ALIVE_HANDLE_BYTE_OFFSET (2)
#define CCP_ALIVE_HANDLE_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_ALIVE_HANDLE_SET(addr, handle) do { \
        *((addr) + 2) = (CsrUint8)((handle) & 0xff); \
        *((addr) + 3) = (CsrUint8)((handle) >> 8); } while (0)
#define CCP_ALIVE_LENGTH_BYTE_OFFSET (4)
#define CCP_ALIVE_LENGTH_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_ALIVE_LENGTH_SET(addr, length) do { \
        *((addr) + 4) = (CsrUint8)((length) & 0xff); \
        *((addr) + 5) = (CsrUint8)((length) >> 8); } while (0)
#define CCP_ALIVE_BYTE_SIZE (6)
#define CCP_ALIVE_PACK(addr, handle, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((handle) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((handle) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((length) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((length) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_REQ

  DESCRIPTION
    DIR TO_CURATOR Request the use of a globally managed resource. The
    response is one of RESOURCE_ASSIGNED_RSP, RESOURCE_DATA_RSP,
    RESOURCE_UNAVAIL_RSP.

  MEMBERS
    res_id - Identifier for the resource being requested.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceReq;

/* The following macros take CCP_RESOURCE_REQ *ccp_resource_req_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_REQ_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_REQ_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_REQ_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_REQ_BYTE_SIZE (4)
#define CCP_RESOURCE_REQ_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_DATA_REQ

  DESCRIPTION
    DIR TO_CURATOR Request the use of a globally managed resource. This
    version of the PDU passes data to the resource. The response is one of
    RESOURCE_ASSIGNED_RSP, RESOURCE_DATA_RSP, RESOURCE_UNAVAIL_RSP.

  MEMBERS
    res_id - Identifier for the resource being requested.
    flags  - A set of bit flags for the request. The type of each individual
             flag will be CCP_RESOURCE_FLAGS. Flags may indicate data present in
             the data array argument; the documentation for the flag will
             indicate the format of the data. Flag data is in order of the
             flag's bit (data for bit 0, data for bit 1, etc.) and precedes data
             to be passed to the resource handler.
    data   - Data to be passed to the resource when acquring it.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpResourceDataReq;

/* The following macros take CCP_RESOURCE_DATA_REQ *ccp_resource_data_req_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_DATA_REQ_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_DATA_REQ_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_DATA_REQ_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_DATA_REQ_FLAGS_BYTE_OFFSET (4)
#define CCP_RESOURCE_DATA_REQ_FLAGS_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_RESOURCE_DATA_REQ_FLAGS_SET(addr, flags) do { \
        *((addr) + 4) = (CsrUint8)((flags) & 0xff); \
        *((addr) + 5) = (CsrUint8)((flags) >> 8); } while (0)
#define CCP_RESOURCE_DATA_REQ_DATA_BYTE_OFFSET (6)
#define CCP_RESOURCE_DATA_REQ_BYTE_SIZE (6)
#define CCP_RESOURCE_DATA_REQ_PACK(addr, res_id, flags) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((flags) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((flags) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_ASSIGNED_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to the requester indicating a resource has been
    assigned to it.

  MEMBERS
    res_id - Identifier for the resource that was assigned.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceAssignedRsp;

/* The following macros take CCP_RESOURCE_ASSIGNED_RSP *ccp_resource_assigned_rsp_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_ASSIGNED_RSP_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_ASSIGNED_RSP_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_ASSIGNED_RSP_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_ASSIGNED_RSP_BYTE_SIZE (4)
#define CCP_RESOURCE_ASSIGNED_RSP_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_DATA_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to the requester indicating a resource has been
    assigned to it (possibly temporarily), and passing data from the
    resource.

  MEMBERS
    res_id - Identifier for the resource that was assigned.
    flags  - A set of bit flags for the request. The flags are the same set as
             for RESOURCE_DATA_REQ and have the same rules, i.e. the presence of
             a flag may indicate the presence of data.
    data   - Data passed from the resource.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpResourceDataRsp;

/* The following macros take CCP_RESOURCE_DATA_RSP *ccp_resource_data_rsp_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_DATA_RSP_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_DATA_RSP_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_DATA_RSP_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_DATA_RSP_FLAGS_BYTE_OFFSET (4)
#define CCP_RESOURCE_DATA_RSP_FLAGS_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_RESOURCE_DATA_RSP_FLAGS_SET(addr, flags) do { \
        *((addr) + 4) = (CsrUint8)((flags) & 0xff); \
        *((addr) + 5) = (CsrUint8)((flags) >> 8); } while (0)
#define CCP_RESOURCE_DATA_RSP_DATA_BYTE_OFFSET (6)
#define CCP_RESOURCE_DATA_RSP_BYTE_SIZE (6)
#define CCP_RESOURCE_DATA_RSP_PACK(addr, res_id, flags) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((flags) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((flags) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_UNAVAIL_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to the requester indicating a resource was
    unavailable. The arguments detail why the resource was unavailable.

  MEMBERS
    res_id        - Identifier for the resource that was originally requested.
    result        - The reason for the failure.
    result_res_id - The resource that could not be acquired. This may be a
                    dependency of the requested resource.
    status        - The status of the resource result_res_id.
    subsystem     - A bitmap indicating the subsystem(s) that are currently
                    using result_res_id.  The bits correspond to subsystem bus
                    addresses, identical to ISP addresses.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[12];
} CsrCcpResourceUnavailRsp;

/* The following macros take CCP_RESOURCE_UNAVAIL_RSP *ccp_resource_unavail_rsp_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_UNAVAIL_RSP_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_UNAVAIL_RSP_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_UNAVAIL_RSP_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_UNAVAIL_RSP_RESULT_BYTE_OFFSET (4)
#define CCP_RESOURCE_UNAVAIL_RSP_RESULT_GET(addr)  \
    ((CsrCcpResourceResult)((CsrUint16)(*((addr) + 4)) | \
                            ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_RESOURCE_UNAVAIL_RSP_RESULT_SET(addr, result) do { \
        *((addr) + 4) = (CsrUint8)((result) & 0xff); \
        *((addr) + 5) = (CsrUint8)((result) >> 8); } while (0)
#define CCP_RESOURCE_UNAVAIL_RSP_RESULT_RES_ID_BYTE_OFFSET (6)
#define CCP_RESOURCE_UNAVAIL_RSP_RESULT_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 6)) | \
                        ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_RESOURCE_UNAVAIL_RSP_RESULT_RES_ID_SET(addr, result_res_id) do { \
        *((addr) + 6) = (CsrUint8)((result_res_id) & 0xff); \
        *((addr) + 7) = (CsrUint8)((result_res_id) >> 8); } while (0)
#define CCP_RESOURCE_UNAVAIL_RSP_STATUS_BYTE_OFFSET (8)
#define CCP_RESOURCE_UNAVAIL_RSP_STATUS_GET(addr)  \
    ((CsrCcpResourceStatus)((CsrUint16)(*((addr) + 8)) | \
                            ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define CCP_RESOURCE_UNAVAIL_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 8) = (CsrUint8)((status) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_RESOURCE_UNAVAIL_RSP_SUBSYSTEM_BYTE_OFFSET (10)
#define CCP_RESOURCE_UNAVAIL_RSP_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 10)) | \
      ((CsrUint16)(*((addr) + 11)) << 8)))
#define CCP_RESOURCE_UNAVAIL_RSP_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 10) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 11) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_RESOURCE_UNAVAIL_RSP_BYTE_SIZE (12)
#define CCP_RESOURCE_UNAVAIL_RSP_PACK(addr, res_id, result, result_res_id, status, subsystem) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((result) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((result) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((result_res_id) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((result_res_id) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((subsystem) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_RELEASE_REQ

  DESCRIPTION
    DIR TO_CURATOR Release a globally managed resource that was previously
    acquired. The response is one of RESOURCE_RELEASED_RSP or RESOURCE_NOT
    RELEASED_RSP.

  MEMBERS
    res_id - Identifier for the resource to release.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceReleaseReq;

/* The following macros take CCP_RESOURCE_RELEASE_REQ *ccp_resource_release_req_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_RELEASE_REQ_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_RELEASE_REQ_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_RELEASE_REQ_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_RELEASE_REQ_BYTE_SIZE (4)
#define CCP_RESOURCE_RELEASE_REQ_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_RELEASED_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to the requester indicating a resource was
    released.

  MEMBERS
    res_id - Identifier for the resource that was released.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceReleasedRsp;

/* The following macros take CCP_RESOURCE_RELEASED_RSP *ccp_resource_released_rsp_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_RELEASED_RSP_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_RELEASED_RSP_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_RELEASED_RSP_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_RELEASED_RSP_BYTE_SIZE (4)
#define CCP_RESOURCE_RELEASED_RSP_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_NOT_RELEASED_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to the requester indicating a resource could
    not be released. An argument indicates the reason for the failure.

  MEMBERS
    res_id - Identifier for the resource that was released.
    result - The reason for the failure.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpResourceNotReleasedRsp;

/* The following macros take CCP_RESOURCE_NOT_RELEASED_RSP *ccp_resource_not_released_rsp_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_NOT_RELEASED_RSP_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_NOT_RELEASED_RSP_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_NOT_RELEASED_RSP_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_NOT_RELEASED_RSP_RESULT_BYTE_OFFSET (4)
#define CCP_RESOURCE_NOT_RELEASED_RSP_RESULT_GET(addr)  \
    ((CsrCcpResourceResult)((CsrUint16)(*((addr) + 4)) | \
                            ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_RESOURCE_NOT_RELEASED_RSP_RESULT_SET(addr, result) do { \
        *((addr) + 4) = (CsrUint8)((result) & 0xff); \
        *((addr) + 5) = (CsrUint8)((result) >> 8); } while (0)
#define CCP_RESOURCE_NOT_RELEASED_RSP_BYTE_SIZE (6)
#define CCP_RESOURCE_NOT_RELEASED_RSP_PACK(addr, res_id, result) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((result) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((result) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_QUERY_REQ

  DESCRIPTION
    DIR TO_CURATOR Query the status of a global resource. The response is
    RESOURCE_QUERY_RSP.

  MEMBERS
    res_id - Identifier for the resource to release.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceQueryReq;

/* The following macros take CCP_RESOURCE_QUERY_REQ *ccp_resource_query_req_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_QUERY_REQ_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_QUERY_REQ_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_QUERY_REQ_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_QUERY_REQ_BYTE_SIZE (4)
#define CCP_RESOURCE_QUERY_REQ_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_QUERY_RSP

  DESCRIPTION
    DIR TO_CURATOR Reply to a query about a global resource.

  MEMBERS
    res_id     - Identifier for the resource in the query.
    status     - The status of the resource. If the resource is not present on
                 the current system, this is \c CCP_RESOURCE_ST_INVALID.
    subsystems - A bitmap indicating the subsystem(s) that are currently using
                 the resource.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpResourceQueryRsp;

/* The following macros take CCP_RESOURCE_QUERY_RSP *ccp_resource_query_rsp_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_QUERY_RSP_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_QUERY_RSP_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_QUERY_RSP_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_QUERY_RSP_STATUS_BYTE_OFFSET (4)
#define CCP_RESOURCE_QUERY_RSP_STATUS_GET(addr)  \
    ((CsrCcpResourceStatus)((CsrUint16)(*((addr) + 4)) | \
                            ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_RESOURCE_QUERY_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_RESOURCE_QUERY_RSP_SUBSYSTEMS_BYTE_OFFSET (6)
#define CCP_RESOURCE_QUERY_RSP_SUBSYSTEMS_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_RESOURCE_QUERY_RSP_SUBSYSTEMS_SET(addr, subsystems) do { \
        *((addr) + 6) = (CsrUint8)((subsystems) & 0xff); \
        *((addr) + 7) = (CsrUint8)((subsystems) >> 8); } while (0)
#define CCP_RESOURCE_QUERY_RSP_BYTE_SIZE (8)
#define CCP_RESOURCE_QUERY_RSP_PACK(addr, res_id, status, subsystems) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((subsystems) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((subsystems) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_REVOKE_REQ

  DESCRIPTION
    DIR FROM_CURATOR The resource indicated, owned by the addressed party, is
    revoked. This is mandatory: the recipient must tidy up any use of the
    resource and reply with RESOURCE_REVOKED_RSP.  Only resources with the
    REVOKE flag are subject to revocation.

  MEMBERS
    res_id - Identifier for the resource being revoked.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceRevokeReq;

/* The following macros take CCP_RESOURCE_REVOKE_REQ *ccp_resource_revoke_req_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_REVOKE_REQ_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_REVOKE_REQ_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_REVOKE_REQ_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_REVOKE_REQ_BYTE_SIZE (4)
#define CCP_RESOURCE_REVOKE_REQ_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_REVOKED_RSP

  DESCRIPTION
    DIR TO_CURATOR Response to RESOURCE_REVOKE_REQ. The sender is indicating
    to the Curator that it has ceased use of the indicated resource and will
    treat it as relinquished. This is the only valid response to the request.

  MEMBERS
    res_id - Identifier for the resource being revoked.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceRevokedRsp;

/* The following macros take CCP_RESOURCE_REVOKED_RSP *ccp_resource_revoked_rsp_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_REVOKED_RSP_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_REVOKED_RSP_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_REVOKED_RSP_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_REVOKED_RSP_BYTE_SIZE (4)
#define CCP_RESOURCE_REVOKED_RSP_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_WAKE_MASK

  DESCRIPTION
    DIR TO_CURATOR Supply the details of what can wake a subsystem. Sent from
    subsystem to Curator; no reply.

  MEMBERS
    wake_mask       - The mask of wake bits. Use of this is defined in the
                      Curator globsleep module which manages this message.
                      Currently the lower 16 bits are the hardware wake sources
                      for the chip, the upper 16 bits include extra definitions
                      from the type CCP_DEEP_SLEEP_WAKE_EXTRA_MASK.
    pio_wake_mask   - The mask of PIOs that should wake the subsystem.
    pio_invert_mask - The mask of PIOs for which the wake is inverted. Only
                      meaningful if the bit is also set in pio_wake_mask.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrCcpDeepSleepWakeMask;

/* The following macros take CCP_DEEP_SLEEP_WAKE_MASK *ccp_deep_sleep_wake_mask_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_WAKE_MASK_WAKE_MASK_BYTE_OFFSET (2)
#define CCP_DEEP_SLEEP_WAKE_MASK_WAKE_MASK_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_WAKE_MASK_WAKE_MASK_SET(addr, wake_mask) do { \
        *((addr) + 2) = (CsrUint8)((wake_mask) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((wake_mask) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((wake_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((wake_mask) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_WAKE_MASK_PIO_WAKE_MASK_BYTE_OFFSET (6)
#define CCP_DEEP_SLEEP_WAKE_MASK_PIO_WAKE_MASK_GET(addr)  \
    (((CsrUint32)(*((addr) + 6)) | \
      ((CsrUint32)(*((addr) + 7)) << 8) | \
      ((CsrUint32)(*((addr) + 6 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 6 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_WAKE_MASK_PIO_WAKE_MASK_SET(addr, pio_wake_mask) do { \
        *((addr) + 6) = (CsrUint8)((pio_wake_mask) & 0xff); \
        *((addr) + 7) = (CsrUint8)(((pio_wake_mask) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((pio_wake_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)(((pio_wake_mask) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_WAKE_MASK_PIO_INVERT_MASK_BYTE_OFFSET (10)
#define CCP_DEEP_SLEEP_WAKE_MASK_PIO_INVERT_MASK_GET(addr)  \
    (((CsrUint32)(*((addr) + 10)) | \
      ((CsrUint32)(*((addr) + 11)) << 8) | \
      ((CsrUint32)(*((addr) + 12)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 13)) << (3 * 8))))
#define CCP_DEEP_SLEEP_WAKE_MASK_PIO_INVERT_MASK_SET(addr, pio_invert_mask) do { \
        *((addr) + 10) = (CsrUint8)((pio_invert_mask) & 0xff); \
        *((addr) + 11) = (CsrUint8)(((pio_invert_mask) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((pio_invert_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)(((pio_invert_mask) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_WAKE_MASK_BYTE_SIZE (14)
#define CCP_DEEP_SLEEP_WAKE_MASK_PACK(addr, wake_mask, pio_wake_mask, pio_invert_mask) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((wake_mask) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((wake_mask) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((wake_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((wake_mask) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((pio_wake_mask) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((pio_wake_mask) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((pio_wake_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)((((pio_wake_mask) >> (3 * 8)) & 0xff)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((pio_invert_mask) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((pio_invert_mask) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((pio_invert_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)((((pio_invert_mask) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_READY

  DESCRIPTION
    DIR TO_CURATOR HEADER timed_event/timed_event.h Reports to the Curator
    that a subsystem is ready to enter deep sleep. See the Hydra Global
    Procedures document for the gory detail.

  MEMBERS
    deadline - The deadline by which the subsystem must be woken up. type
               depends on TIME

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpDeepSleepReady;

/* The following macros take CCP_DEEP_SLEEP_READY *ccp_deep_sleep_ready_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_READY_DEADLINE_BYTE_OFFSET (2)
#define CCP_DEEP_SLEEP_READY_DEADLINE_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_READY_DEADLINE_SET(addr, deadline) do { \
        *((addr) + 2) = (CsrUint8)((deadline) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((deadline) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((deadline) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((deadline) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_READY_BYTE_SIZE (6)
#define CCP_DEEP_SLEEP_READY_PACK(addr, deadline) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((deadline) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((deadline) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((deadline) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((deadline) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_READY_SLOPPY

  DESCRIPTION
    DIR TO_CURATOR HEADER timed_event/timed_event.h Reports to the Curator
    that a subsystem is ready to enter deep sleep. This differs from
    DEEP_SLEEP_READY in that it supplies an earliest and a latest time for
    which deep sleep is allowed.  Supplying equal values is equivalent to
    using DEEP_SLEEP_READY.

  MEMBERS
    earliest - The earliest point at which the subsystem should be woken. If the
               chip is awake at any time after this point, the subsystem will be
               woken. type depends on TIME
    latest   - The latest point by which the subsystem must be woken. type
               depends on TIME

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrCcpDeepSleepReadySloppy;

/* The following macros take CCP_DEEP_SLEEP_READY_SLOPPY *ccp_deep_sleep_ready_sloppy_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_READY_SLOPPY_EARLIEST_BYTE_OFFSET (2)
#define CCP_DEEP_SLEEP_READY_SLOPPY_EARLIEST_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_READY_SLOPPY_EARLIEST_SET(addr, earliest) do { \
        *((addr) + 2) = (CsrUint8)((earliest) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((earliest) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((earliest) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((earliest) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_READY_SLOPPY_LATEST_BYTE_OFFSET (6)
#define CCP_DEEP_SLEEP_READY_SLOPPY_LATEST_GET(addr)  \
    (((CsrUint32)(*((addr) + 6)) | \
      ((CsrUint32)(*((addr) + 7)) << 8) | \
      ((CsrUint32)(*((addr) + 6 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 6 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_READY_SLOPPY_LATEST_SET(addr, latest) do { \
        *((addr) + 6) = (CsrUint8)((latest) & 0xff); \
        *((addr) + 7) = (CsrUint8)(((latest) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((latest) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)(((latest) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_READY_SLOPPY_BYTE_SIZE (10)
#define CCP_DEEP_SLEEP_READY_SLOPPY_PACK(addr, earliest, latest) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((earliest) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((earliest) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((earliest) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((earliest) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((latest) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((latest) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((latest) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)((((latest) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_WAKE_REQ

  DESCRIPTION
    DIR BOTH Indicate the subsystem is waking or should wake. When sent from
    the Curator the arguments indicate the wakeup source; the bits are
    identical to those in CCP_DEEP_SLEEP_WAKE_MASK, i.e. the lower bits
    corresponding to chip hardware while upper bits are from the type
    CCP_DEEP_SLEEP_WAKE_EXTRA_MASK. Expects a response DEEP_SLEEP_WAKE_RSP.

  MEMBERS
    source - Bits indicating wake sources that triggered.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpDeepSleepWakeReq;

/* The following macros take CCP_DEEP_SLEEP_WAKE_REQ *ccp_deep_sleep_wake_req_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_WAKE_REQ_SOURCE_BYTE_OFFSET (2)
#define CCP_DEEP_SLEEP_WAKE_REQ_SOURCE_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_WAKE_REQ_SOURCE_SET(addr, source) do { \
        *((addr) + 2) = (CsrUint8)((source) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((source) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((source) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((source) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_WAKE_REQ_BYTE_SIZE (6)
#define CCP_DEEP_SLEEP_WAKE_REQ_PACK(addr, source) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((source) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((source) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((source) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((source) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_WAKE_RSP

  DESCRIPTION
    DIR BOTH Mandatory response to \c DEEP_SLEEP_WAKE_REQ. When sent from a
    subsystem, indicates the subsystem will remain awake until further
    notice. When sent from the Curator, indicates the Curator has updated its
    record of the subsystem state.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpDeepSleepWakeRsp;

/* The following macros take CCP_DEEP_SLEEP_WAKE_RSP *ccp_deep_sleep_wake_rsp_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_WAKE_RSP_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_SERVICE_ADVERTISEMENT_ADD_REQ

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Add an advertisement
    for a service at run time. See CS-208980-DD for service management
    interface.

  MEMBERS
    srh       - Record header for the advertisement type depends on
                CCP_SERVICE_RECORD_HEADER
    ies_array - Information elements, may be empty

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpServiceAdvertisementAddReq;

/* The following macros take CCP_SERVICE_ADVERTISEMENT_ADD_REQ *ccp_service_advertisement_add_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ADVERTISEMENT_ADD_REQ_SRH_BYTE_OFFSET (2)
#define CCP_SERVICE_ADVERTISEMENT_ADD_REQ_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 2); \
        (srh_ptr)->_data[1] = *((addr) + 3); \
        (srh_ptr)->_data[2] = *((addr) + 2 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 2 + 3); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_ADD_REQ_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 2) = (srh_ptr)->_data[0]; \
        *((addr) + 3) = (srh_ptr)->_data[1]; \
        *((addr) + 2 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 2 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_ADVERTISEMENT_ADD_REQ_IES_ARRAY_BYTE_OFFSET (6)
#define CCP_SERVICE_ADVERTISEMENT_ADD_REQ_BYTE_SIZE (6)
#define CCP_SERVICE_ADVERTISEMENT_ADD_REQ_PACK(addr, srh_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 3) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 2 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 2 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ADVERTISEMENT_ADD_RSP

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Response to adding
    an advertisement for a service at run time. See CS-208980-DD for service
    management interface.

  MEMBERS
    srh    - Record header for the advertisement type depends on
             CCP_SERVICE_RECORD_HEADER
    status - Status of the add request. type depends on CCP_SERVICE_REASON

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceAdvertisementAddRsp;

/* The following macros take CCP_SERVICE_ADVERTISEMENT_ADD_RSP *ccp_service_advertisement_add_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_SRH_BYTE_OFFSET (2)
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 2); \
        (srh_ptr)->_data[1] = *((addr) + 3); \
        (srh_ptr)->_data[2] = *((addr) + 2 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 2 + 3); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 2) = (srh_ptr)->_data[0]; \
        *((addr) + 3) = (srh_ptr)->_data[1]; \
        *((addr) + 2 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 2 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_STATUS_BYTE_OFFSET (6)
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 6)) | \
                           ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 6) = (CsrUint8)((status) & 0xff); \
        *((addr) + 7) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_BYTE_SIZE (8)
#define CCP_SERVICE_ADVERTISEMENT_ADD_RSP_PACK(addr, srh_ptr, status) \
    do { \
        *((addr) + 2) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 3) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 2 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 2 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((status) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ADVERTISEMENT_REMOVE_REQ

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Remove an
    advertisement for a service at run time. See CS-208980-DD for service
    management interface.

  MEMBERS
    srh    - Record header for the advertisement type depends on
             CCP_SERVICE_RECORD_HEADER

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpServiceAdvertisementRemoveReq;

/* The following macros take CCP_SERVICE_ADVERTISEMENT_REMOVE_REQ *ccp_service_advertisement_remove_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_REQ_SRH_BYTE_OFFSET (2)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_REQ_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 2); \
        (srh_ptr)->_data[1] = *((addr) + 3); \
        (srh_ptr)->_data[2] = *((addr) + 2 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 2 + 3); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_REQ_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 2) = (srh_ptr)->_data[0]; \
        *((addr) + 3) = (srh_ptr)->_data[1]; \
        *((addr) + 2 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 2 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_REQ_BYTE_SIZE (6)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_REQ_PACK(addr, srh_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 3) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 2 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 2 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Response to
    removing an advertisement for a service at run time. See CS-208980-DD for
    service management interface.

  MEMBERS
    srh    - Record header for the advertisement type depends on
             CCP_SERVICE_RECORD_HEADER
    status - Status of the remove request. type depends on CCP_SERVICE_REASON

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceAdvertisementRemoveRsp;

/* The following macros take CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP *ccp_service_advertisement_remove_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_SRH_BYTE_OFFSET (2)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 2); \
        (srh_ptr)->_data[1] = *((addr) + 3); \
        (srh_ptr)->_data[2] = *((addr) + 2 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 2 + 3); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 2) = (srh_ptr)->_data[0]; \
        *((addr) + 3) = (srh_ptr)->_data[1]; \
        *((addr) + 2 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 2 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_STATUS_BYTE_OFFSET (6)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 6)) | \
                           ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 6) = (CsrUint8)((status) & 0xff); \
        *((addr) + 7) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_BYTE_SIZE (8)
#define CCP_SERVICE_ADVERTISEMENT_REMOVE_RSP_PACK(addr, srh_ptr, status) \
    do { \
        *((addr) + 2) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 3) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 2 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 2 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((status) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ADVERTISEMENT_QUERY_REQ

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Query advertisements
    for services. See CS-208980-DD for service management interface.

  MEMBERS
    query_token - Arbitrary token to identify query
    flags       - Set of bits from SERVICE_QUERY_FLAGS.
    srh_array   - Array of service record headers for query type depends on
                  CCP_SERVICE_RECORD_HEADER

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpServiceAdvertisementQueryReq;

/* The following macros take CCP_SERVICE_ADVERTISEMENT_QUERY_REQ *ccp_service_advertisement_query_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_QUERY_TOKEN_BYTE_OFFSET (2)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_QUERY_TOKEN_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_QUERY_TOKEN_SET(addr, query_token) do { \
        *((addr) + 2) = (CsrUint8)((query_token) & 0xff); \
        *((addr) + 3) = (CsrUint8)((query_token) >> 8); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_FLAGS_BYTE_OFFSET (4)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_FLAGS_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_FLAGS_SET(addr, flags) do { \
        *((addr) + 4) = (CsrUint8)((flags) & 0xff); \
        *((addr) + 5) = (CsrUint8)((flags) >> 8); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_SRH_ARRAY_BYTE_OFFSET (6)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_BYTE_SIZE (6)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_PACK(addr, query_token, flags) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((query_token) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((query_token) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((flags) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((flags) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ADVERTISEMENT_QUERY_RSP

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Response to
    querying advertisements for services. See CS-208980-DD for service
    management interface.

  MEMBERS
    query_token - Token sent in original query
    status      - Status of query. type depends on CCP_SERVICE_REASON
    flags       - Query flags as set in query
    data        - Data containing the advertisements found by the query. TBD:
                  this will be moved out of bound and this field will become a
                  data reference.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[12];
} CsrCcpServiceAdvertisementQueryRsp;

/* The following macros take CCP_SERVICE_ADVERTISEMENT_QUERY_RSP *ccp_service_advertisement_query_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_QUERY_TOKEN_BYTE_OFFSET (2)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_QUERY_TOKEN_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_QUERY_TOKEN_SET(addr, query_token) do { \
        *((addr) + 2) = (CsrUint8)((query_token) & 0xff); \
        *((addr) + 3) = (CsrUint8)((query_token) >> 8); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_FLAGS_BYTE_OFFSET (6)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_FLAGS_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_FLAGS_SET(addr, flags) do { \
        *((addr) + 6) = (CsrUint8)((flags) & 0xff); \
        *((addr) + 7) = (CsrUint8)((flags) >> 8); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_DATA_BYTE_OFFSET (8)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_DATA_GET(addr, data_ptr) do {  \
        (data_ptr)->_data[0] = *((addr) + 8); \
        (data_ptr)->_data[1] = *((addr) + 8 + 1); \
        (data_ptr)->_data[2] = *((addr) + 8 + 2); \
        (data_ptr)->_data[3] = *((addr) + 8 + 3); } while (0)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_DATA_SET(addr, data_ptr) do {  \
        *((addr) + 8) = (data_ptr)->_data[0]; \
        *((addr) + 8 + 1) = (data_ptr)->_data[1]; \
        *((addr) + 8 + 2) = (data_ptr)->_data[2]; \
        *((addr) + 8 + 3) = (data_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_BYTE_SIZE (12)
#define CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_PACK(addr, query_token, status, flags, data_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((query_token) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((query_token) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((flags) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((flags) >> 8)); \
        *((addr) + 8) = (CsrUint8)((data_ptr)->_data[0]); \
        *((addr) + 8 + 1) = (CsrUint8)((data_ptr)->_data[1]); \
        *((addr) + 8 + 2) = (CsrUint8)((data_ptr)->_data[2]); \
        *((addr) + 8 + 3) = (CsrUint8)((data_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_START_REQ

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Initial request from
    a consumer to start a service. See CS-208980-DD for service management
    interface.

  MEMBERS
    srh       - Record header for service to start. type depends on
                CCP_SERVICE_RECORD_HEADER
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpServiceStartReq;

/* The following macros take CCP_SERVICE_START_REQ *ccp_service_start_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_START_REQ_SRH_BYTE_OFFSET (2)
#define CCP_SERVICE_START_REQ_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 2); \
        (srh_ptr)->_data[1] = *((addr) + 3); \
        (srh_ptr)->_data[2] = *((addr) + 2 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 2 + 3); } while (0)
#define CCP_SERVICE_START_REQ_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 2) = (srh_ptr)->_data[0]; \
        *((addr) + 3) = (srh_ptr)->_data[1]; \
        *((addr) + 2 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 2 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_START_REQ_IES_ARRAY_BYTE_OFFSET (6)
#define CCP_SERVICE_START_REQ_BYTE_SIZE (6)
#define CCP_SERVICE_START_REQ_PACK(addr, srh_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 3) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 2 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 2 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_START_PENDING_RSP

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Indicates a stag
    for a service to be started. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    srh    - Service record header for service being started. type depends on
             CCP_SERVICE_RECORD_HEADER

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStartPendingRsp;

/* The following macros take CCP_SERVICE_START_PENDING_RSP *ccp_service_start_pending_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_START_PENDING_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_START_PENDING_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_START_PENDING_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_START_PENDING_RSP_SRH_BYTE_OFFSET (4)
#define CCP_SERVICE_START_PENDING_RSP_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 4); \
        (srh_ptr)->_data[1] = *((addr) + 5); \
        (srh_ptr)->_data[2] = *((addr) + 4 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 4 + 3); } while (0)
#define CCP_SERVICE_START_PENDING_RSP_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 4) = (srh_ptr)->_data[0]; \
        *((addr) + 5) = (srh_ptr)->_data[1]; \
        *((addr) + 4 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 4 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_START_PENDING_RSP_BYTE_SIZE (8)
#define CCP_SERVICE_START_PENDING_RSP_PACK(addr, stag, srh_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 5) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 4 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 4 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ADVICE

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Indicate service to
    be started when subsystem is running. See CS-208980-DD for service
    management interface.

  MEMBERS
    srh       - Service record header for service to start type depends on
                CCP_SERVICE_RECORD_HEADER
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpServiceAdvice;

/* The following macros take CCP_SERVICE_ADVICE *ccp_service_advice_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ADVICE_SRH_BYTE_OFFSET (2)
#define CCP_SERVICE_ADVICE_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 2); \
        (srh_ptr)->_data[1] = *((addr) + 3); \
        (srh_ptr)->_data[2] = *((addr) + 2 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 2 + 3); } while (0)
#define CCP_SERVICE_ADVICE_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 2) = (srh_ptr)->_data[0]; \
        *((addr) + 3) = (srh_ptr)->_data[1]; \
        *((addr) + 2 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 2 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_ADVICE_IES_ARRAY_BYTE_OFFSET (6)
#define CCP_SERVICE_ADVICE_BYTE_SIZE (6)
#define CCP_SERVICE_ADVICE_PACK(addr, srh_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 3) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 2 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 2 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STARTING_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Initial request to
    a provider to start a service. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    srh       - Service record header for service being started. type depends on
                CCP_SERVICE_RECORD_HEADER
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStartingReq;

/* The following macros take CCP_SERVICE_STARTING_REQ *ccp_service_starting_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STARTING_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STARTING_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STARTING_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STARTING_REQ_SRH_BYTE_OFFSET (4)
#define CCP_SERVICE_STARTING_REQ_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 4); \
        (srh_ptr)->_data[1] = *((addr) + 5); \
        (srh_ptr)->_data[2] = *((addr) + 4 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 4 + 3); } while (0)
#define CCP_SERVICE_STARTING_REQ_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 4) = (srh_ptr)->_data[0]; \
        *((addr) + 5) = (srh_ptr)->_data[1]; \
        *((addr) + 4 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 4 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_STARTING_REQ_IES_ARRAY_BYTE_OFFSET (8)
#define CCP_SERVICE_STARTING_REQ_BYTE_SIZE (8)
#define CCP_SERVICE_STARTING_REQ_PACK(addr, stag, srh_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 5) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 4 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 4 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STARTING_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Response to
    SERVICE_STARTING_REQ. Also a valid rely to
    SERVICE_STARTING_ACTIVATION_REQ. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceStartingRsp;

/* The following macros take CCP_SERVICE_STARTING_RSP *ccp_service_starting_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STARTING_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STARTING_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STARTING_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STARTING_RSP_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_STARTING_RSP_BYTE_SIZE (4)
#define CCP_SERVICE_STARTING_RSP_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STARTING_ACTIVATION_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Request to a
    provider to start and activate a service. See CS-208980-DD for service
    management interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    srh       - Service record header for service being started. type depends on
                CCP_SERVICE_RECORD_HEADER
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStartingActivationReq;

/* The following macros take CCP_SERVICE_STARTING_ACTIVATION_REQ *ccp_service_starting_activation_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_SRH_BYTE_OFFSET (4)
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 4); \
        (srh_ptr)->_data[1] = *((addr) + 5); \
        (srh_ptr)->_data[2] = *((addr) + 4 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 4 + 3); } while (0)
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 4) = (srh_ptr)->_data[0]; \
        *((addr) + 5) = (srh_ptr)->_data[1]; \
        *((addr) + 4 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 4 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_IES_ARRAY_BYTE_OFFSET (8)
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_BYTE_SIZE (8)
#define CCP_SERVICE_STARTING_ACTIVATION_REQ_PACK(addr, stag, srh_ptr) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 5) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 4 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 4 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_INITIATING_CONSUMER_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Indicates values
    for service start being negotiated. Passed to consumer. See CS-208980-DD
    for service management interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceInitiatingConsumerReq;

/* The following macros take CCP_SERVICE_INITIATING_CONSUMER_REQ *ccp_service_initiating_consumer_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_INITIATING_CONSUMER_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_INITIATING_CONSUMER_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_INITIATING_CONSUMER_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_INITIATING_CONSUMER_REQ_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_INITIATING_CONSUMER_REQ_BYTE_SIZE (4)
#define CCP_SERVICE_INITIATING_CONSUMER_REQ_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_INITIATING_CONSUMER_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Response to
    SERVICE_INITIATING_CONSUMER_REQ. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceInitiatingConsumerRsp;

/* The following macros take CCP_SERVICE_INITIATING_CONSUMER_RSP *ccp_service_initiating_consumer_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_INITIATING_CONSUMER_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_INITIATING_CONSUMER_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_INITIATING_CONSUMER_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_INITIATING_CONSUMER_RSP_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_INITIATING_CONSUMER_RSP_BYTE_SIZE (4)
#define CCP_SERVICE_INITIATING_CONSUMER_RSP_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ACTIVATION_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Request provider to
    activate a service. See CS-208980-DD for service management interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceActivationReq;

/* The following macros take CCP_SERVICE_ACTIVATION_REQ *ccp_service_activation_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ACTIVATION_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_ACTIVATION_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_ACTIVATION_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_ACTIVATION_REQ_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_ACTIVATION_REQ_BYTE_SIZE (4)
#define CCP_SERVICE_ACTIVATION_REQ_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_ACTIVATION_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Response to
    SERVICE_ACTIVATION_REQ and SERVICE_STARTING_ACTIVATION_REQ. See
    CS-208980-DD for service management interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceActivationRsp;

/* The following macros take CCP_SERVICE_ACTIVATION_RSP *ccp_service_activation_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_ACTIVATION_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_ACTIVATION_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_ACTIVATION_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_ACTIVATION_RSP_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_ACTIVATION_RSP_BYTE_SIZE (4)
#define CCP_SERVICE_ACTIVATION_RSP_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_START_CFM

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Confirm to the
    consumer that a service has been started. See CS-208980-DD for service
    management interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceStartCfm;

/* The following macros take CCP_SERVICE_START_CFM *ccp_service_start_cfm_ptr or CsrUint8 *addr */
#define CCP_SERVICE_START_CFM_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_START_CFM_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_START_CFM_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_START_CFM_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_START_CFM_BYTE_SIZE (4)
#define CCP_SERVICE_START_CFM_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_START_FAILURE_CFM

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Explain gently to
    the consumer that a service has not been started. See CS-208980-DD for
    service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    srh    - Service record header for failed service. type depends on
             CCP_SERVICE_RECORD_HEADER
    status - Reason why service couldn't be started. type depends on
             CCP_SERVICE_REASON
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[12];
} CsrCcpServiceStartFailureCfm;

/* The following macros take CCP_SERVICE_START_FAILURE_CFM *ccp_service_start_failure_cfm_ptr or CsrUint8 *addr */
#define CCP_SERVICE_START_FAILURE_CFM_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_START_FAILURE_CFM_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_START_FAILURE_CFM_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_START_FAILURE_CFM_SRH_BYTE_OFFSET (4)
#define CCP_SERVICE_START_FAILURE_CFM_SRH_GET(addr, srh_ptr) do {  \
        (srh_ptr)->_data[0] = *((addr) + 4); \
        (srh_ptr)->_data[1] = *((addr) + 5); \
        (srh_ptr)->_data[2] = *((addr) + 4 + 2); \
        (srh_ptr)->_data[3] = *((addr) + 4 + 3); } while (0)
#define CCP_SERVICE_START_FAILURE_CFM_SRH_SET(addr, srh_ptr) do {  \
        *((addr) + 4) = (srh_ptr)->_data[0]; \
        *((addr) + 5) = (srh_ptr)->_data[1]; \
        *((addr) + 4 + 2) = (srh_ptr)->_data[2]; \
        *((addr) + 4 + 3) = (srh_ptr)->_data[3]; } while (0)
#define CCP_SERVICE_START_FAILURE_CFM_STATUS_BYTE_OFFSET (8)
#define CCP_SERVICE_START_FAILURE_CFM_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 8)) | \
                           ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define CCP_SERVICE_START_FAILURE_CFM_STATUS_SET(addr, status) do { \
        *((addr) + 8) = (CsrUint8)((status) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_START_FAILURE_CFM_DETAIL_BYTE_OFFSET (10)
#define CCP_SERVICE_START_FAILURE_CFM_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 10)) | \
      ((CsrUint16)(*((addr) + 11)) << 8)))
#define CCP_SERVICE_START_FAILURE_CFM_DETAIL_SET(addr, detail) do { \
        *((addr) + 10) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 11) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_START_FAILURE_CFM_BYTE_SIZE (12)
#define CCP_SERVICE_START_FAILURE_CFM_PACK(addr, stag, srh_ptr, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((srh_ptr)->_data[0]); \
        *((addr) + 5) = (CsrUint8)((srh_ptr)->_data[1]); \
        *((addr) + 4 + 2) = (CsrUint8)((srh_ptr)->_data[2]); \
        *((addr) + 4 + 3) = (CsrUint8)((srh_ptr)->_data[3]); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STARTING_FAILURE_INF

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Indicated to the
    provider that a service will not after all be started. See CS-208980-DD
    for service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service couldn't be started. type depends on
             CCP_SERVICE_REASON
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStartingFailureInf;

/* The following macros take CCP_SERVICE_STARTING_FAILURE_INF *ccp_service_starting_failure_inf_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STARTING_FAILURE_INF_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STARTING_FAILURE_INF_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STARTING_FAILURE_INF_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STARTING_FAILURE_INF_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_STARTING_FAILURE_INF_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_STARTING_FAILURE_INF_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_STARTING_FAILURE_INF_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_STARTING_FAILURE_INF_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_STARTING_FAILURE_INF_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_STARTING_FAILURE_INF_BYTE_SIZE (8)
#define CCP_SERVICE_STARTING_FAILURE_INF_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STARTING_FAILURE_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Response to service
    starting/initiation/activation indicating failure. See CS-208980-DD for
    service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service couldn't be started. type depends on
             CCP_SERVICE_REASON
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStartingFailureRsp;

/* The following macros take CCP_SERVICE_STARTING_FAILURE_RSP *ccp_service_starting_failure_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STARTING_FAILURE_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STARTING_FAILURE_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STARTING_FAILURE_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STARTING_FAILURE_RSP_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_STARTING_FAILURE_RSP_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_STARTING_FAILURE_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_STARTING_FAILURE_RSP_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_STARTING_FAILURE_RSP_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_STARTING_FAILURE_RSP_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_STARTING_FAILURE_RSP_BYTE_SIZE (8)
#define CCP_SERVICE_STARTING_FAILURE_RSP_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_AUX_CMD_CONSUMER_REQ

  DESCRIPTION
    DIR TO_CURATOR Pass an auxiliary command message from consumer. See
    CS-208980-DD for service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    data   - Opaque data to be forwarded to the provider.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceAuxCmdConsumerReq;

/* The following macros take CCP_SERVICE_AUX_CMD_CONSUMER_REQ *ccp_service_aux_cmd_consumer_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_AUX_CMD_CONSUMER_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_AUX_CMD_CONSUMER_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_AUX_CMD_CONSUMER_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_CONSUMER_REQ_DATA_BYTE_OFFSET (4)
#define CCP_SERVICE_AUX_CMD_CONSUMER_REQ_BYTE_SIZE (4)
#define CCP_SERVICE_AUX_CMD_CONSUMER_REQ_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_AUX_CMD_PROVIDER_INF

  DESCRIPTION
    DIR FROM_CURATOR Pass an auxiliary command message to provider. See
    CS-208980-DD for service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    data   - Opaque data from the consumer.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceAuxCmdProviderInf;

/* The following macros take CCP_SERVICE_AUX_CMD_PROVIDER_INF *ccp_service_aux_cmd_provider_inf_ptr or CsrUint8 *addr */
#define CCP_SERVICE_AUX_CMD_PROVIDER_INF_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_AUX_CMD_PROVIDER_INF_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_AUX_CMD_PROVIDER_INF_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_PROVIDER_INF_DATA_BYTE_OFFSET (4)
#define CCP_SERVICE_AUX_CMD_PROVIDER_INF_BYTE_SIZE (4)
#define CCP_SERVICE_AUX_CMD_PROVIDER_INF_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STOP_REQ

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Request from the
    consumer to stop a service. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service is being stopped, or SUCCESS. type depends on
             CCP_SERVICE_REASON
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStopReq;

/* The following macros take CCP_SERVICE_STOP_REQ *ccp_service_stop_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STOP_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STOP_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STOP_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STOP_REQ_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_STOP_REQ_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_STOP_REQ_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_STOP_REQ_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_STOP_REQ_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_STOP_REQ_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_STOP_REQ_BYTE_SIZE (8)
#define CCP_SERVICE_STOP_REQ_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_DEACTIVATION_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Request provider of
    autostart service to stop it. Do not yet free any resources, however. See
    CS-208980-DD for service management interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    status    - Reason why service is being stopped, or SUCCESS. type depends on
                CCP_SERVICE_REASON
    detail    - Any applicable detail for the status.
    ies_array - Information elements relating to deactivating the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceDeactivationReq;

/* The following macros take CCP_SERVICE_DEACTIVATION_REQ *ccp_service_deactivation_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_DEACTIVATION_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_DEACTIVATION_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_DEACTIVATION_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_DEACTIVATION_REQ_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_DEACTIVATION_REQ_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_DEACTIVATION_REQ_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_DEACTIVATION_REQ_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_DEACTIVATION_REQ_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_DEACTIVATION_REQ_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_DEACTIVATION_REQ_IES_ARRAY_BYTE_OFFSET (8)
#define CCP_SERVICE_DEACTIVATION_REQ_BYTE_SIZE (8)
#define CCP_SERVICE_DEACTIVATION_REQ_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_DEACTIVATION_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Response to
    SERVICE_DEACTIVATION_REQ. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceDeactivationRsp;

/* The following macros take CCP_SERVICE_DEACTIVATION_RSP *ccp_service_deactivation_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_DEACTIVATION_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_DEACTIVATION_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_DEACTIVATION_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_DEACTIVATION_RSP_BYTE_SIZE (4)
#define CCP_SERVICE_DEACTIVATION_RSP_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STOPPING_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Request to the
    provider to stop a service. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service is being stopped, or SUCCESS. type depends on
             CCP_SERVICE_REASON
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStoppingReq;

/* The following macros take CCP_SERVICE_STOPPING_REQ *ccp_service_stopping_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STOPPING_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STOPPING_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STOPPING_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_REQ_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_STOPPING_REQ_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_STOPPING_REQ_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_REQ_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_STOPPING_REQ_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_STOPPING_REQ_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_REQ_BYTE_SIZE (8)
#define CCP_SERVICE_STOPPING_REQ_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STOPPING_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Response to
    SERVICE_STOPPING_REQ. See CS-208980-DD for service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceStoppingRsp;

/* The following macros take CCP_SERVICE_STOPPING_RSP *ccp_service_stopping_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STOPPING_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STOPPING_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STOPPING_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_RSP_BYTE_SIZE (4)
#define CCP_SERVICE_STOPPING_RSP_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STOP_CFM

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Indicate to
    consumer service is stopped. See CS-208980-DD for service management
    interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceStopCfm;

/* The following macros take CCP_SERVICE_STOP_CFM *ccp_service_stop_cfm_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STOP_CFM_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STOP_CFM_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STOP_CFM_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STOP_CFM_BYTE_SIZE (4)
#define CCP_SERVICE_STOP_CFM_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STOP_FAILURE_CFM

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Indicate to
    consumer service could not be stopped. See CS-208980-DD for service
    management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service could not be stopped. type depends on
             CCP_SERVICE_REASON
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStopFailureCfm;

/* The following macros take CCP_SERVICE_STOP_FAILURE_CFM *ccp_service_stop_failure_cfm_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STOP_FAILURE_CFM_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STOP_FAILURE_CFM_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STOP_FAILURE_CFM_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STOP_FAILURE_CFM_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_STOP_FAILURE_CFM_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_STOP_FAILURE_CFM_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_STOP_FAILURE_CFM_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_STOP_FAILURE_CFM_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_STOP_FAILURE_CFM_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_STOP_FAILURE_CFM_BYTE_SIZE (8)
#define CCP_SERVICE_STOP_FAILURE_CFM_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STOPPING_FAILURE_INF

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Reply to an invalid
    stopping message. This means globserv couldn't understand a message about
    service stopping.  See CS-208980-DD for service managment interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service could not be stopped.
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStoppingFailureInf;

/* The following macros take CCP_SERVICE_STOPPING_FAILURE_INF *ccp_service_stopping_failure_inf_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STOPPING_FAILURE_INF_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STOPPING_FAILURE_INF_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STOPPING_FAILURE_INF_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_FAILURE_INF_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_STOPPING_FAILURE_INF_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_STOPPING_FAILURE_INF_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_FAILURE_INF_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_STOPPING_FAILURE_INF_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_STOPPING_FAILURE_INF_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_FAILURE_INF_BYTE_SIZE (8)
#define CCP_SERVICE_STOPPING_FAILURE_INF_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Failure reply to
    SERVICE_AUX_CMD_CONSUMER_REQ. There is no reply to a successful request;
    the message is simply forwarded See CS-208980-DD for service managment
    interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why the message failed.
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceAuxCmdConsumerFailureRsp;

/* The following macros take CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP *ccp_service_aux_cmd_consumer_failure_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_BYTE_SIZE (8)
#define CCP_SERVICE_AUX_CMD_CONSUMER_FAILURE_RSP_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_STOPPING_FAILURE_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Failure reply to
    SERVICE_STOPPING_REQ. See CS-208980-DD for service managment interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service could not be stopped.
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceStoppingFailureRsp;

/* The following macros take CCP_SERVICE_STOPPING_FAILURE_RSP *ccp_service_stopping_failure_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_STOPPING_FAILURE_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_STOPPING_FAILURE_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_STOPPING_FAILURE_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_FAILURE_RSP_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_STOPPING_FAILURE_RSP_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_STOPPING_FAILURE_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_FAILURE_RSP_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_STOPPING_FAILURE_RSP_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_STOPPING_FAILURE_RSP_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_STOPPING_FAILURE_RSP_BYTE_SIZE (8)
#define CCP_SERVICE_STOPPING_FAILURE_RSP_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_INITIATING_PROVIDER_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Indicates values
    for service start being negotiated. Passed to provider. See CS-208980-DD
    for service managment interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceInitiatingProviderReq;

/* The following macros take CCP_SERVICE_INITIATING_PROVIDER_REQ *ccp_service_initiating_provider_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_INITIATING_PROVIDER_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_INITIATING_PROVIDER_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_INITIATING_PROVIDER_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_INITIATING_PROVIDER_REQ_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_INITIATING_PROVIDER_REQ_BYTE_SIZE (4)
#define CCP_SERVICE_INITIATING_PROVIDER_REQ_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_INITIATING_PROVIDER_RSP

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Response to
    SERVICE_INITIATING_PROVIDER_REQ. See CS-208980-DD for service managment
    interface.

  MEMBERS
    stag      - Service tag for the service. type depends on STAG
    ies_array - Information elements for the service.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceInitiatingProviderRsp;

/* The following macros take CCP_SERVICE_INITIATING_PROVIDER_RSP *ccp_service_initiating_provider_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_INITIATING_PROVIDER_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_INITIATING_PROVIDER_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_INITIATING_PROVIDER_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_INITIATING_PROVIDER_RSP_IES_ARRAY_BYTE_OFFSET (4)
#define CCP_SERVICE_INITIATING_PROVIDER_RSP_BYTE_SIZE (4)
#define CCP_SERVICE_INITIATING_PROVIDER_RSP_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_TERMINATED_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Request to the
    consumer to stop abnormally terminated service. See CS-208980-DD for
    service managment interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why service is being stopped, or SUCCESS.
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceTerminatedReq;

/* The following macros take CCP_SERVICE_TERMINATED_REQ *ccp_service_terminated_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_TERMINATED_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_TERMINATED_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_TERMINATED_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_TERMINATED_REQ_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_TERMINATED_REQ_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_TERMINATED_REQ_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_TERMINATED_REQ_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_TERMINATED_REQ_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_TERMINATED_REQ_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_TERMINATED_REQ_BYTE_SIZE (8)
#define CCP_SERVICE_TERMINATED_REQ_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_TERMINATED_RSP

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Request to the
    consumer to stop abnormally terminated service. See CS-208980-DD for
    service managment interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceTerminatedRsp;

/* The following macros take CCP_SERVICE_TERMINATED_RSP *ccp_service_terminated_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_TERMINATED_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_TERMINATED_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_TERMINATED_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_TERMINATED_RSP_BYTE_SIZE (4)
#define CCP_SERVICE_TERMINATED_RSP_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_AUX_CMD_PROVIDER_REQ

  DESCRIPTION
    DIR TO_CURATOR Pass an auxiliary command message from provider to
    consumer. See CS-208980-DD for service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    data   - Opaque data to be forwarded to the consumer.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceAuxCmdProviderReq;

/* The following macros take CCP_SERVICE_AUX_CMD_PROVIDER_REQ *ccp_service_aux_cmd_provider_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_AUX_CMD_PROVIDER_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_AUX_CMD_PROVIDER_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_AUX_CMD_PROVIDER_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_PROVIDER_REQ_DATA_BYTE_OFFSET (4)
#define CCP_SERVICE_AUX_CMD_PROVIDER_REQ_BYTE_SIZE (4)
#define CCP_SERVICE_AUX_CMD_PROVIDER_REQ_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_AUX_CMD_CONSUMER_INF

  DESCRIPTION
    DIR FROM_CURATOR Pass an auxiliary command message from provider to
    consumer. See CS-208980-DD for service management interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    data   - Opaque data from the provider for the consumer.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceAuxCmdConsumerInf;

/* The following macros take CCP_SERVICE_AUX_CMD_CONSUMER_INF *ccp_service_aux_cmd_consumer_inf_ptr or CsrUint8 *addr */
#define CCP_SERVICE_AUX_CMD_CONSUMER_INF_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_AUX_CMD_CONSUMER_INF_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_AUX_CMD_CONSUMER_INF_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_CONSUMER_INF_DATA_BYTE_OFFSET (4)
#define CCP_SERVICE_AUX_CMD_CONSUMER_INF_BYTE_SIZE (4)
#define CCP_SERVICE_AUX_CMD_CONSUMER_INF_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Failure reply to
    SERVICE_AUX_CMD_PROVIDER_REQ. There is no reply to a successful request;
    the message is simply forwarded See CS-208980-DD for service managment
    interface.

  MEMBERS
    stag   - Service tag for the service. type depends on STAG
    status - Reason why passing the message failed.
    detail - Any applicable detail for the status.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpServiceAuxCmdProviderFailureRsp;

/* The following macros take CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP *ccp_service_aux_cmd_provider_failure_rsp_ptr or CsrUint8 *addr */
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_STATUS_BYTE_OFFSET (4)
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_STATUS_GET(addr)  \
    ((CsrCcpServiceReason)((CsrUint16)(*((addr) + 4)) | \
                           ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 4) = (CsrUint8)((status) & 0xff); \
        *((addr) + 5) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_DETAIL_BYTE_OFFSET (6)
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_DETAIL_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_DETAIL_SET(addr, detail) do { \
        *((addr) + 6) = (CsrUint8)((detail) & 0xff); \
        *((addr) + 7) = (CsrUint8)((detail) >> 8); } while (0)
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_BYTE_SIZE (8)
#define CCP_SERVICE_AUX_CMD_PROVIDER_FAILURE_RSP_PACK(addr, stag, status, detail) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((status) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((detail) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((detail) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_PANIC

  DESCRIPTION
    DIR TO_CURATOR Panic report sent unreliably from subsystem when it
    panics.

  MEMBERS
    id     - Panic code private to subsystem. The range 0x1000 - 0x3fff is used
             by Hydra common panic codes
    arg    - Argument providing extra detail about the panic. Set to zero if no
             extra detail is provided

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpSubsystemPanic;

/* The following macros take CCP_SUBSYSTEM_PANIC *ccp_subsystem_panic_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_PANIC_ID_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_PANIC_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SUBSYSTEM_PANIC_ID_SET(addr, id) do { \
        *((addr) + 2) = (CsrUint8)((id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((id) >> 8); } while (0)
#define CCP_SUBSYSTEM_PANIC_ARG_BYTE_OFFSET (4)
#define CCP_SUBSYSTEM_PANIC_ARG_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SUBSYSTEM_PANIC_ARG_SET(addr, arg) do { \
        *((addr) + 4) = (CsrUint8)((arg) & 0xff); \
        *((addr) + 5) = (CsrUint8)((arg) >> 8); } while (0)
#define CCP_SUBSYSTEM_PANIC_BYTE_SIZE (6)
#define CCP_SUBSYSTEM_PANIC_PACK(addr, id, arg) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((arg) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((arg) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_FAULT

  DESCRIPTION
    DIR TO_CURATOR Report from subsystem that a non-fatal error has occurred

  MEMBERS
    id          - Fault code private to subsystem. The range 0x1000 - 0x3fff is
                  used by Hydra common fault codes
    cpu         - The CPU, numbered from 0, on which the fault occurred.
                  Multi-CPU subsystems have their own private numbering. Other
                  subsystems used 0.
    occurrences - The number of occurrences of the fault recorded since the
                  previous report, or since the earliest in the database as yet
                  unreported.  Not all occurrences of the fault necessary have
                  the same arg value.
    timestamp   - The timestamp on the system's microsecond clock when the first
                  fault reported occurred. type depends on TIME
    arg         - Arbitrary extra detail supplied with the fault

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrCcpSubsystemFault;

/* The following macros take CCP_SUBSYSTEM_FAULT *ccp_subsystem_fault_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_FAULT_ID_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_FAULT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SUBSYSTEM_FAULT_ID_SET(addr, id) do { \
        *((addr) + 2) = (CsrUint8)((id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((id) >> 8); } while (0)
#define CCP_SUBSYSTEM_FAULT_CPU_BYTE_OFFSET (4)
#define CCP_SUBSYSTEM_FAULT_CPU_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SUBSYSTEM_FAULT_CPU_SET(addr, cpu) do { \
        *((addr) + 4) = (CsrUint8)((cpu) & 0xff); \
        *((addr) + 5) = (CsrUint8)((cpu) >> 8); } while (0)
#define CCP_SUBSYSTEM_FAULT_OCCURRENCES_BYTE_OFFSET (6)
#define CCP_SUBSYSTEM_FAULT_OCCURRENCES_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SUBSYSTEM_FAULT_OCCURRENCES_SET(addr, occurrences) do { \
        *((addr) + 6) = (CsrUint8)((occurrences) & 0xff); \
        *((addr) + 7) = (CsrUint8)((occurrences) >> 8); } while (0)
#define CCP_SUBSYSTEM_FAULT_TIMESTAMP_BYTE_OFFSET (8)
#define CCP_SUBSYSTEM_FAULT_TIMESTAMP_GET(addr)  \
    (((CsrUint32)(*((addr) + 8)) | \
      ((CsrUint32)(*((addr) + 8 + 1)) << 8) | \
      ((CsrUint32)(*((addr) + 8 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 8 + 3)) << (3 * 8))))
#define CCP_SUBSYSTEM_FAULT_TIMESTAMP_SET(addr, timestamp) do { \
        *((addr) + 8) = (CsrUint8)((timestamp) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)(((timestamp) >> 8) & 0xff); \
        *((addr) + 8 + 2) = (CsrUint8)(((timestamp) >> (2 * 8)) & 0xff); \
        *((addr) + 8 + 3) = (CsrUint8)(((timestamp) >> (3 * 8)) & 0xff); } while (0)
#define CCP_SUBSYSTEM_FAULT_ARG_BYTE_OFFSET (12)
#define CCP_SUBSYSTEM_FAULT_ARG_GET(addr)  \
    (((CsrUint16)(*((addr) + 12)) | \
      ((CsrUint16)(*((addr) + 13)) << 8)))
#define CCP_SUBSYSTEM_FAULT_ARG_SET(addr, arg) do { \
        *((addr) + 12) = (CsrUint8)((arg) & 0xff); \
        *((addr) + 13) = (CsrUint8)((arg) >> 8); } while (0)
#define CCP_SUBSYSTEM_FAULT_BYTE_SIZE (14)
#define CCP_SUBSYSTEM_FAULT_PACK(addr, id, cpu, occurrences, timestamp, arg) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((cpu) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((cpu) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((occurrences) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((occurrences) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((timestamp) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((timestamp) >> 8) & 0xff); \
        *((addr) + 8 + 2) = (CsrUint8)(((timestamp) >> (2 * 8)) & 0xff); \
        *((addr) + 8 + 3) = (CsrUint8)((((timestamp) >> (3 * 8)) & 0xff)); \
        *((addr) + 12) = (CsrUint8)((CsrUint8)((arg) & 0xff)); \
        *((addr) + 13) = (CsrUint8)(((arg) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_EVENT_REPORT

  DESCRIPTION
    DIR TO_CURATOR Report from subsystem that an event has occurred. Events
    are a generalisation of panic (level 0), fault (level 1) and subsystem
    watchdog (level 2). Note the ordering does not necessarily indicate
    severity.

  MEMBERS
    level       - Severity level of the event
    id          - Identifier for the event in question
    cpu         - The CPU, numbered from 0, on which the event occurred.
                  Multi-CPU subsystems have their own private numbering. Other
                  subsystems used 0.
    occurrences - The number of occurrences of the event being reported here.
    timestamp   - The timestamp on the system's microsecond clock when the first
                  event reported occurred. type depends on TIME
    arg         - Arbitrary extra detail supplied with the event

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrCcpSubsystemEventReport;

/* The following macros take CCP_SUBSYSTEM_EVENT_REPORT *ccp_subsystem_event_report_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_EVENT_REPORT_LEVEL_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_EVENT_REPORT_LEVEL_GET(addr)  \
    ((CsrCcpEventLevel)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SUBSYSTEM_EVENT_REPORT_LEVEL_SET(addr, level) do { \
        *((addr) + 2) = (CsrUint8)((level) & 0xff); \
        *((addr) + 3) = (CsrUint8)((level) >> 8); } while (0)
#define CCP_SUBSYSTEM_EVENT_REPORT_ID_BYTE_OFFSET (4)
#define CCP_SUBSYSTEM_EVENT_REPORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SUBSYSTEM_EVENT_REPORT_ID_SET(addr, id) do { \
        *((addr) + 4) = (CsrUint8)((id) & 0xff); \
        *((addr) + 5) = (CsrUint8)((id) >> 8); } while (0)
#define CCP_SUBSYSTEM_EVENT_REPORT_CPU_BYTE_OFFSET (6)
#define CCP_SUBSYSTEM_EVENT_REPORT_CPU_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SUBSYSTEM_EVENT_REPORT_CPU_SET(addr, cpu) do { \
        *((addr) + 6) = (CsrUint8)((cpu) & 0xff); \
        *((addr) + 7) = (CsrUint8)((cpu) >> 8); } while (0)
#define CCP_SUBSYSTEM_EVENT_REPORT_OCCURRENCES_BYTE_OFFSET (8)
#define CCP_SUBSYSTEM_EVENT_REPORT_OCCURRENCES_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define CCP_SUBSYSTEM_EVENT_REPORT_OCCURRENCES_SET(addr, occurrences) do { \
        *((addr) + 8) = (CsrUint8)((occurrences) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((occurrences) >> 8); } while (0)
#define CCP_SUBSYSTEM_EVENT_REPORT_TIMESTAMP_BYTE_OFFSET (10)
#define CCP_SUBSYSTEM_EVENT_REPORT_TIMESTAMP_GET(addr)  \
    (((CsrUint32)(*((addr) + 10)) | \
      ((CsrUint32)(*((addr) + 11)) << 8) | \
      ((CsrUint32)(*((addr) + 12)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 13)) << (3 * 8))))
#define CCP_SUBSYSTEM_EVENT_REPORT_TIMESTAMP_SET(addr, timestamp) do { \
        *((addr) + 10) = (CsrUint8)((timestamp) & 0xff); \
        *((addr) + 11) = (CsrUint8)(((timestamp) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((timestamp) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)(((timestamp) >> (3 * 8)) & 0xff); } while (0)
#define CCP_SUBSYSTEM_EVENT_REPORT_ARG_BYTE_OFFSET (14)
#define CCP_SUBSYSTEM_EVENT_REPORT_BYTE_SIZE (14)
#define CCP_SUBSYSTEM_EVENT_REPORT_PACK(addr, level, id, cpu, occurrences, timestamp) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((level) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((level) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((id) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((id) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((cpu) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((cpu) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((occurrences) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((occurrences) >> 8)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((timestamp) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((timestamp) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((timestamp) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)((((timestamp) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_EVENT_REPORT

  DESCRIPTION
    DIR FROM_CURATOR Report from Curator to host that an event has occurred.
    Events are a generalisation of panic (level 0), fault (level 1) and
    subsystem watchdog (level 2). Not the ordering does not necesarily
    indicate severity.

  MEMBERS
    subsystem   - The type of the subsystem reporting the event. This is one of
                  the values from the enumeration SYSTEM_SUBSYSTEM_TYPE in the
                  system.xml interface.
    spare       - Spare
    level       - Severity level of the event
    id          - Identifier for the event in question
    cpu         - The CPU, numbered from 0, on which the event occurred.
                  Multi-CPU subsystems have their own private numbering. Other
                  subsystems used 0.
    occurrences - The number of occurrences of the event being reported here.
    timestamp   - The timestamp on the system's microsecond clock when the first
                  event reported occurred. type depends on TIME
    arg         - Arbitrary extra detail supplied with the event

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[16];
} CsrCcpHostEventReport;

/* The following macros take CCP_HOST_EVENT_REPORT *ccp_host_event_report_ptr or CsrUint8 *addr */
#define CCP_HOST_EVENT_REPORT_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_HOST_EVENT_REPORT_SUBSYSTEM_GET(addr) ((CsrSystemSubsystemType)((*((addr) + 2) & 0xf)))
#define CCP_HOST_EVENT_REPORT_SUBSYSTEM_SET(addr, subsystem) (*((addr) + 2) =  \
                                                                  (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsystem)) & 0xf)))
#define CCP_HOST_EVENT_REPORT_LEVEL_BYTE_OFFSET (4)
#define CCP_HOST_EVENT_REPORT_LEVEL_GET(addr)  \
    ((CsrCcpEventLevel)((CsrUint16)(*((addr) + 4)) | \
                        ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_HOST_EVENT_REPORT_LEVEL_SET(addr, level) do { \
        *((addr) + 4) = (CsrUint8)((level) & 0xff); \
        *((addr) + 5) = (CsrUint8)((level) >> 8); } while (0)
#define CCP_HOST_EVENT_REPORT_ID_BYTE_OFFSET (6)
#define CCP_HOST_EVENT_REPORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_HOST_EVENT_REPORT_ID_SET(addr, id) do { \
        *((addr) + 6) = (CsrUint8)((id) & 0xff); \
        *((addr) + 7) = (CsrUint8)((id) >> 8); } while (0)
#define CCP_HOST_EVENT_REPORT_CPU_BYTE_OFFSET (8)
#define CCP_HOST_EVENT_REPORT_CPU_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define CCP_HOST_EVENT_REPORT_CPU_SET(addr, cpu) do { \
        *((addr) + 8) = (CsrUint8)((cpu) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((cpu) >> 8); } while (0)
#define CCP_HOST_EVENT_REPORT_OCCURRENCES_BYTE_OFFSET (10)
#define CCP_HOST_EVENT_REPORT_OCCURRENCES_GET(addr)  \
    (((CsrUint16)(*((addr) + 10)) | \
      ((CsrUint16)(*((addr) + 11)) << 8)))
#define CCP_HOST_EVENT_REPORT_OCCURRENCES_SET(addr, occurrences) do { \
        *((addr) + 10) = (CsrUint8)((occurrences) & 0xff); \
        *((addr) + 11) = (CsrUint8)((occurrences) >> 8); } while (0)
#define CCP_HOST_EVENT_REPORT_TIMESTAMP_BYTE_OFFSET (12)
#define CCP_HOST_EVENT_REPORT_TIMESTAMP_GET(addr)  \
    (((CsrUint32)(*((addr) + 12)) | \
      ((CsrUint32)(*((addr) + 13)) << 8) | \
      ((CsrUint32)(*((addr) + 12 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 12 + 3)) << (3 * 8))))
#define CCP_HOST_EVENT_REPORT_TIMESTAMP_SET(addr, timestamp) do { \
        *((addr) + 12) = (CsrUint8)((timestamp) & 0xff); \
        *((addr) + 13) = (CsrUint8)(((timestamp) >> 8) & 0xff); \
        *((addr) + 12 + 2) = (CsrUint8)(((timestamp) >> (2 * 8)) & 0xff); \
        *((addr) + 12 + 3) = (CsrUint8)(((timestamp) >> (3 * 8)) & 0xff); } while (0)
#define CCP_HOST_EVENT_REPORT_ARG_BYTE_OFFSET (16)
#define CCP_HOST_EVENT_REPORT_BYTE_SIZE (16)
#define CCP_HOST_EVENT_REPORT_PACK(addr, subsystem, level, id, cpu, occurrences, timestamp) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsystem)) & 0xf)); \
        *((addr) + 3) = (0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((level) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((level) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((id) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((id) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((cpu) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((cpu) >> 8)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((occurrences) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((occurrences) >> 8)); \
        *((addr) + 12) = (CsrUint8)((CsrUint8)((timestamp) & 0xff)); \
        *((addr) + 13) = (CsrUint8)(((timestamp) >> 8) & 0xff); \
        *((addr) + 12 + 2) = (CsrUint8)(((timestamp) >> (2 * 8)) & 0xff); \
        *((addr) + 12 + 3) = (CsrUint8)((((timestamp) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_CHIP_INIT_REQ

  DESCRIPTION
    DIR TO_CURATOR Request the chip to start. The response is returned once
    the curator has downloaded the patch and config data

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpChipInitReq;

/* The following macros take CCP_CHIP_INIT_REQ *ccp_chip_init_req_ptr or CsrUint8 *addr */
#define CCP_CHIP_INIT_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_CHIP_INIT_RSP

  DESCRIPTION
    DIR FROM_CURATOR Indicates that the curator has started and completed
    downloading the patch and config data

  MEMBERS
    protocol_version - The version of the CCP protocol implemented by the
                       firmware.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpChipInitRsp;

/* The following macros take CCP_CHIP_INIT_RSP *ccp_chip_init_rsp_ptr or CsrUint8 *addr */
#define CCP_CHIP_INIT_RSP_PROTOCOL_VERSION_BYTE_OFFSET (2)
#define CCP_CHIP_INIT_RSP_PROTOCOL_VERSION_GET(addr)  \
    ((CsrCcpProtocolVersion)((CsrUint16)(*((addr) + 2)) | \
                             ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_CHIP_INIT_RSP_PROTOCOL_VERSION_SET(addr, protocol_version) do { \
        *((addr) + 2) = (CsrUint8)((protocol_version) & 0xff); \
        *((addr) + 3) = (CsrUint8)((protocol_version) >> 8); } while (0)
#define CCP_CHIP_INIT_RSP_BYTE_SIZE (4)
#define CCP_CHIP_INIT_RSP_PACK(addr, protocol_version) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((protocol_version) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((protocol_version) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_WARM_RESTART_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to the Curator to request a warm
    restart (e.g. BT SS will send this after patching is complete). CCP
    channel will need to be re-established.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpWarmRestartReq;

/* The following macros take CCP_WARM_RESTART_REQ *ccp_warm_restart_req_ptr or CsrUint8 *addr */
#define CCP_WARM_RESTART_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_SELF_RESTART_IND

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to the Curator to indicate that it is
    restarting. (e.g. WIFI SS will send this after patching is complete, just
    before it jumps to the main image it has just loaded). CCP channel will
    need to be re-established.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpSelfRestartInd;

/* The following macros take CCP_SELF_RESTART_IND *ccp_self_restart_ind_ptr or CsrUint8 *addr */
#define CCP_SELF_RESTART_IND_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_OPERATIONAL_IND

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to the Curator to indicate that the
    firmware is now configured (e.g. aftrer patching & rebooting) and it is
    ready to receive service requests etc.

  MEMBERS
    patched_fw_version - The level to which the firmware being started has been
                         patched. This is the fw version of the subsystem after
                         it has been patched, or 0xFFFFFFFF if the subsystem has
                         not yet been started. Zero indicates the subsystem was
                         started but no patch was available.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpOperationalInd;

/* The following macros take CCP_OPERATIONAL_IND *ccp_operational_ind_ptr or CsrUint8 *addr */
#define CCP_OPERATIONAL_IND_PATCHED_FW_VERSION_BYTE_OFFSET (2)
#define CCP_OPERATIONAL_IND_PATCHED_FW_VERSION_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define CCP_OPERATIONAL_IND_PATCHED_FW_VERSION_SET(addr, patched_fw_version) do { \
        *((addr) + 2) = (CsrUint8)((patched_fw_version) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((patched_fw_version) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((patched_fw_version) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((patched_fw_version) >> (3 * 8)) & 0xff); } while (0)
#define CCP_OPERATIONAL_IND_BYTE_SIZE (6)
#define CCP_OPERATIONAL_IND_PACK(addr, patched_fw_version) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((patched_fw_version) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((patched_fw_version) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((patched_fw_version) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((patched_fw_version) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_TUNNEL_DEBUG_CMD

  DESCRIPTION
    DIR BOTH Temporary messages needed as a quick method of setting MIB items
    and poking values into embedded digits registers for imminent NFC ROM
    release. file.

  MEMBERS
    Payload - A debug command message as defined in debug_cmd.xml

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpTunnelDebugCmd;

/* The following macros take CCP_TUNNEL_DEBUG_CMD *ccp_tunnel_debug_cmd_ptr or CsrUint8 *addr */
#define CCP_TUNNEL_DEBUG_CMD_PAYLOAD_BYTE_OFFSET (2)
#define CCP_TUNNEL_DEBUG_CMD_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_CREATE_HOST_ISP_LINK_REQ

  DESCRIPTION
    DIR BOTH Chip internal message used by a subsystem to request that the
    curator create an isp link to the subsystem so it can send pdus to the
    host. This is needed by protocols such as MIBCMD.

  MEMBERS
    Isp_Port  - isp port number for link
    Link_Type - Whether link is out_band

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpCreateHostIspLinkReq;

/* The following macros take CCP_CREATE_HOST_ISP_LINK_REQ *ccp_create_host_isp_link_req_ptr or CsrUint8 *addr */
#define CCP_CREATE_HOST_ISP_LINK_REQ_ISP_PORT_BYTE_OFFSET (2)
#define CCP_CREATE_HOST_ISP_LINK_REQ_ISP_PORT_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_CREATE_HOST_ISP_LINK_REQ_ISP_PORT_SET(addr, isp_port) do { \
        *((addr) + 2) = (CsrUint8)((isp_port) & 0xff); \
        *((addr) + 3) = (CsrUint8)((isp_port) >> 8); } while (0)
#define CCP_CREATE_HOST_ISP_LINK_REQ_LINK_TYPE_BYTE_OFFSET (4)
#define CCP_CREATE_HOST_ISP_LINK_REQ_LINK_TYPE_GET(addr)  \
    ((CsrCcpIspLinkType)((CsrUint16)(*((addr) + 4)) | \
                         ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_CREATE_HOST_ISP_LINK_REQ_LINK_TYPE_SET(addr, link_type) do { \
        *((addr) + 4) = (CsrUint8)((link_type) & 0xff); \
        *((addr) + 5) = (CsrUint8)((link_type) >> 8); } while (0)
#define CCP_CREATE_HOST_ISP_LINK_REQ_BYTE_SIZE (6)
#define CCP_CREATE_HOST_ISP_LINK_REQ_PACK(addr, Isp_Port, Link_Type) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((Isp_Port) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((Isp_Port) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((Link_Type) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((Link_Type) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_CREATE_HOST_ISP_LINK_RSP

  DESCRIPTION
    DIR BOTH Chip internal message sent by the curator to a subsystem in
    response to the Ccp_Create_Host_Link_Req to indicate that the isp link
    creation has been initiated and the subsystem can now create and activate
    its end of the link.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpCreateHostIspLinkRsp;

/* The following macros take CCP_CREATE_HOST_ISP_LINK_RSP *ccp_create_host_isp_link_rsp_ptr or CsrUint8 *addr */
#define CCP_CREATE_HOST_ISP_LINK_RSP_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_WATCHDOG_CHIP_PING_REQ

  DESCRIPTION
    DIR TO_CURATOR Request by the host for the Curator to confirm that the
    chip is still functioning.  The Curator shall return to its main
    scheduler and return Ccp_Watchdog_Chip_Ping_Rsp to the host. This signal
    may be used by the host as a more efficient alternative to the chip's
    built-in watchdog circuite.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpWatchdogChipPingReq;

/* The following macros take CCP_WATCHDOG_CHIP_PING_REQ *ccp_watchdog_chip_ping_req_ptr or CsrUint8 *addr */
#define CCP_WATCHDOG_CHIP_PING_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_WATCHDOG_CHIP_PING_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response from the Curator to the host to
    Ccp_Watchdog_Chip_Ping_Req.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpWatchdogChipPingRsp;

/* The following macros take CCP_WATCHDOG_CHIP_PING_RSP *ccp_watchdog_chip_ping_rsp_ptr or CsrUint8 *addr */
#define CCP_WATCHDOG_CHIP_PING_RSP_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_WATCHDOG_SUBSYSTEM_PING_REQ

  DESCRIPTION
    DIR FROM_CURATOR Request by the Curator for a subsystem to confirm that
    it is still functioning.  The subsystem shall return to its main
    scheduler and return Ccp_Watchdog_Subsystem_Ping_Rsp. In normal operation
    this signal is not used by the host, however for the purpose of debugging
    the host may send this to a subsystem, typically using standard ISP
    routing via the Curator. To this end the subsystem shall ensure the
    response is sent back to the originator, not necessarily the Curator.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpWatchdogSubsystemPingReq;

/* The following macros take CCP_WATCHDOG_SUBSYSTEM_PING_REQ *ccp_watchdog_subsystem_ping_req_ptr or CsrUint8 *addr */
#define CCP_WATCHDOG_SUBSYSTEM_PING_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_WATCHDOG_SUBSYSTEM_PING_RSP

  DESCRIPTION
    DIR TO_CURATOR Response from a subsystem to the originator of a
    Ccp_Watchdog_Subsystem_Ping_Req.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpWatchdogSubsystemPingRsp;

/* The following macros take CCP_WATCHDOG_SUBSYSTEM_PING_RSP *ccp_watchdog_subsystem_ping_rsp_ptr or CsrUint8 *addr */
#define CCP_WATCHDOG_SUBSYSTEM_PING_RSP_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_CRASHED_IND

  DESCRIPTION
    DIR FROM_CURATOR Notification from curator to host that a subsystem crash
    has been detected.

  MEMBERS
    subsystem - The crashed subsystem bus id (ISP address)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpSubsystemCrashedInd;

/* The following macros take CCP_SUBSYSTEM_CRASHED_IND *ccp_subsystem_crashed_ind_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_CRASHED_IND_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_CRASHED_IND_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SUBSYSTEM_CRASHED_IND_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_SUBSYSTEM_CRASHED_IND_BYTE_SIZE (4)
#define CCP_SUBSYSTEM_CRASHED_IND_PACK(addr, subsystem) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_RECOVERED_IND

  DESCRIPTION
    DIR FROM_CURATOR Notification from curator to host that a crashed
    subsystem has been reset.

  MEMBERS
    subsystem - The recovered subsystem bus id (ISP address)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpSubsystemRecoveredInd;

/* The following macros take CCP_SUBSYSTEM_RECOVERED_IND *ccp_subsystem_recovered_ind_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_RECOVERED_IND_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_RECOVERED_IND_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SUBSYSTEM_RECOVERED_IND_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_SUBSYSTEM_RECOVERED_IND_BYTE_SIZE (4)
#define CCP_SUBSYSTEM_RECOVERED_IND_PACK(addr, subsystem) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_VERSION_REQ

  DESCRIPTION
    DIR TO_CURATOR Request for version information on a subsystem.  The call
    is handled within the Curator.

  MEMBERS
    subsystem - The subsystem type identifier.  This is one of the values from
                the enumeration SYSTEM_SUBSYSTEM_TYPE in the system.xml
                interface.
    spare     - Spare

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpSubsystemVersionReq;

/* The following macros take CCP_SUBSYSTEM_VERSION_REQ *ccp_subsystem_version_req_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_VERSION_REQ_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_VERSION_REQ_SUBSYSTEM_GET(addr) ((CsrSystemSubsystemType)((*((addr) + 2) & 0xf)))
#define CCP_SUBSYSTEM_VERSION_REQ_SUBSYSTEM_SET(addr, subsystem) (*((addr) + 2) =  \
                                                                      (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsystem)) & 0xf)))
#define CCP_SUBSYSTEM_VERSION_REQ_BYTE_SIZE (4)
#define CCP_SUBSYSTEM_VERSION_REQ_PACK(addr, subsystem) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsystem)) & 0xf)); \
        *((addr) + 3) = (0); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_VERSION_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to CCP_SUBSYSTEM_VERSION_REQ.

  MEMBERS
    subsystem          - The subsystem type identifier.  This is one of the
                         values from the enumeration SYSTEM_SUBSYSTEM_TYPE in
                         the system.xml interface.
    spare              - Spare
    hw_version         - The subsystem hardware version ID, from
                         SUB_SYS_CHIP_VERSION. At the time of writing this is
                         the same for all subsystems. For subsystems other than
                         the Curator the address of this register is looked up
                         in the subsystem symbol lookup table.  The value zero
                         here indicates the table could not be accessed; this
                         may be either because no subsystem of the given type
                         was present, or because there was no firmware present
                         in the subsystem.
    fw_rom_version     - The subsystem firmware ROM version. The meaning of this
                         value is specific to the subsystem. A 16-bit version
                         number will be suitably padded. For subsystems other
                         than the Curator the address of this 16-bit register is
                         looked up in the subsystem symbol lookup table.
    patched_fw_version - The level to which the firmware being started has been
                         patched. This is the fw version of the subsystem after
                         it has been patched, or 0xFFFFFFFF if the subsystem has
                         not yet been started. This is passed to the Curator in
                         the OPERATIONAL_IND message. If the subsystem has never
                         been started, the value is
                         CCP_PATCH_LEVEL_NOT_YET_PATCHED = 0xFFFFFFFF. This is
                         defined within the firmware as it does not fit within
                         the size of a XAP enumeration.  The value zero
                         indicates the subsystem was started but no patch was
                         available.
    id_string          - An optional identifier string for the firmware. This is
                         an identifier string consisting of octets in the
                         subsystem's usual representation, typically UTF-8 if
                         not US ASCII.  The octets are packed little-endian into
                         16-bit words.  If the length is an odd number of octets
                         the upper octet of the last word is zero.  If the
                         length is an even number of octets, there is no extra
                         padding (the type "NullTermString" is a barefaced lie;
                         it may be a hack to keep the autogeneration tools
                         happy). For subsystems other than the Curator the
                         address of this 16-bit register is looked up in the
                         subsystem symbol lookup table.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrCcpSubsystemVersionRsp;

/* The following macros take CCP_SUBSYSTEM_VERSION_RSP *ccp_subsystem_version_rsp_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_VERSION_RSP_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_VERSION_RSP_SUBSYSTEM_GET(addr) ((CsrSystemSubsystemType)((*((addr) + 2) & 0xf)))
#define CCP_SUBSYSTEM_VERSION_RSP_SUBSYSTEM_SET(addr, subsystem) (*((addr) + 2) =  \
                                                                      (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsystem)) & 0xf)))
#define CCP_SUBSYSTEM_VERSION_RSP_HW_VERSION_BYTE_OFFSET (4)
#define CCP_SUBSYSTEM_VERSION_RSP_HW_VERSION_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SUBSYSTEM_VERSION_RSP_HW_VERSION_SET(addr, hw_version) do { \
        *((addr) + 4) = (CsrUint8)((hw_version) & 0xff); \
        *((addr) + 5) = (CsrUint8)((hw_version) >> 8); } while (0)
#define CCP_SUBSYSTEM_VERSION_RSP_FW_ROM_VERSION_BYTE_OFFSET (6)
#define CCP_SUBSYSTEM_VERSION_RSP_FW_ROM_VERSION_GET(addr)  \
    (((CsrUint32)(*((addr) + 6)) | \
      ((CsrUint32)(*((addr) + 7)) << 8) | \
      ((CsrUint32)(*((addr) + 6 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 6 + 3)) << (3 * 8))))
#define CCP_SUBSYSTEM_VERSION_RSP_FW_ROM_VERSION_SET(addr, fw_rom_version) do { \
        *((addr) + 6) = (CsrUint8)((fw_rom_version) & 0xff); \
        *((addr) + 7) = (CsrUint8)(((fw_rom_version) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((fw_rom_version) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)(((fw_rom_version) >> (3 * 8)) & 0xff); } while (0)
#define CCP_SUBSYSTEM_VERSION_RSP_PATCHED_FW_VERSION_BYTE_OFFSET (10)
#define CCP_SUBSYSTEM_VERSION_RSP_PATCHED_FW_VERSION_GET(addr)  \
    (((CsrUint32)(*((addr) + 10)) | \
      ((CsrUint32)(*((addr) + 11)) << 8) | \
      ((CsrUint32)(*((addr) + 12)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 13)) << (3 * 8))))
#define CCP_SUBSYSTEM_VERSION_RSP_PATCHED_FW_VERSION_SET(addr, patched_fw_version) do { \
        *((addr) + 10) = (CsrUint8)((patched_fw_version) & 0xff); \
        *((addr) + 11) = (CsrUint8)(((patched_fw_version) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((patched_fw_version) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)(((patched_fw_version) >> (3 * 8)) & 0xff); } while (0)
#define CCP_SUBSYSTEM_VERSION_RSP_ID_STRING_BYTE_OFFSET (14)
#define CCP_SUBSYSTEM_VERSION_RSP_BYTE_SIZE (14)
#define CCP_SUBSYSTEM_VERSION_RSP_PACK(addr, subsystem, hw_version, fw_rom_version, patched_fw_version) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsystem)) & 0xf)); \
        *((addr) + 3) = (0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((hw_version) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((hw_version) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((fw_rom_version) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((fw_rom_version) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((fw_rom_version) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)((((fw_rom_version) >> (3 * 8)) & 0xff)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((patched_fw_version) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((patched_fw_version) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((patched_fw_version) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)((((patched_fw_version) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_RESOURCE_REVOKED_CNF

  DESCRIPTION
    DIR FROM_CURATOR Confirmation following RESOURCE_REVOKED_RSP. The Curator
    indicates that the revocation has taken effect, including any change of
    ownership of corresponding hardware, so the recipient is no longer the
    owner of the resource.

  MEMBERS
    res_id - Identifier for the resource that has been revoked.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpResourceRevokedCnf;

/* The following macros take CCP_RESOURCE_REVOKED_CNF *ccp_resource_revoked_cnf_ptr or CsrUint8 *addr */
#define CCP_RESOURCE_REVOKED_CNF_RES_ID_BYTE_OFFSET (2)
#define CCP_RESOURCE_REVOKED_CNF_RES_ID_GET(addr)  \
    ((CsrCcpResourceId)((CsrUint16)(*((addr) + 2)) | \
                        ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_RESOURCE_REVOKED_CNF_RES_ID_SET(addr, res_id) do { \
        *((addr) + 2) = (CsrUint8)((res_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((res_id) >> 8); } while (0)
#define CCP_RESOURCE_REVOKED_CNF_BYTE_SIZE (4)
#define CCP_RESOURCE_REVOKED_CNF_PACK(addr, res_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((res_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((res_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_COMMAND_FAILURE_IND

  DESCRIPTION
    DIR FROM_CURATOR Indicates that a ccp command could not be processed.

  MEMBERS
    ccp_cmd - ID of the CCP Command that failed
    reason  - Why the command failed

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpCommandFailureInd;

/* The following macros take CCP_COMMAND_FAILURE_IND *ccp_command_failure_ind_ptr or CsrUint8 *addr */
#define CCP_COMMAND_FAILURE_IND_CCP_CMD_BYTE_OFFSET (2)
#define CCP_COMMAND_FAILURE_IND_CCP_CMD_GET(addr)  \
    ((CsrCcpSignalId)((CsrUint16)(*((addr) + 2)) | \
                      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_COMMAND_FAILURE_IND_CCP_CMD_SET(addr, ccp_cmd) do { \
        *((addr) + 2) = (CsrUint8)((ccp_cmd) & 0xff); \
        *((addr) + 3) = (CsrUint8)((ccp_cmd) >> 8); } while (0)
#define CCP_COMMAND_FAILURE_IND_REASON_BYTE_OFFSET (4)
#define CCP_COMMAND_FAILURE_IND_REASON_GET(addr)  \
    ((CsrCcpCommandFailureReason)((CsrUint16)(*((addr) + 4)) | \
                                  ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_COMMAND_FAILURE_IND_REASON_SET(addr, reason) do { \
        *((addr) + 4) = (CsrUint8)((reason) & 0xff); \
        *((addr) + 5) = (CsrUint8)((reason) >> 8); } while (0)
#define CCP_COMMAND_FAILURE_IND_BYTE_SIZE (6)
#define CCP_COMMAND_FAILURE_IND_PACK(addr, ccp_cmd, reason) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((ccp_cmd) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((ccp_cmd) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((reason) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((reason) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SYMBOL_LOOKUP_REQ

  DESCRIPTION
    DIR TO_CURATOR Request a value from a subsystem's symbol lookup table.
    For security reasons this command is not available in production builds.

  MEMBERS
    subsystem   - The subsystem bus ID (ISP address).  It may be the Curator or
                  any other subsystem other than the host interface subsystem.
    identifier  - The identifier of the symbol lookup table entry whose value is
                  to be retrieved.  Identifiers are defined separately for each
                  subsystem.
    access_mode - The manner in which the value is to be retrieved.  The issuer
                  of the command is required to know how the value behaves.
    length      - The length of the data to be retrieved.  Except in the case of
                  CCP_SYMBOL_LOOKUP_ACCESS_POINTER_NULL, the issuer of the
                  command is required to know the length of data to retrieve;
                  this may come from a previous symbol lookup. In the case of
                  CCP_SYMBOL_LOOKUP_ACCESS_POINTER_NULL the length is determined
                  automatically and this value is ignored.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrCcpSymbolLookupReq;

/* The following macros take CCP_SYMBOL_LOOKUP_REQ *ccp_symbol_lookup_req_ptr or CsrUint8 *addr */
#define CCP_SYMBOL_LOOKUP_REQ_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SYMBOL_LOOKUP_REQ_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SYMBOL_LOOKUP_REQ_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_SYMBOL_LOOKUP_REQ_IDENTIFIER_BYTE_OFFSET (4)
#define CCP_SYMBOL_LOOKUP_REQ_IDENTIFIER_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SYMBOL_LOOKUP_REQ_IDENTIFIER_SET(addr, identifier) do { \
        *((addr) + 4) = (CsrUint8)((identifier) & 0xff); \
        *((addr) + 5) = (CsrUint8)((identifier) >> 8); } while (0)
#define CCP_SYMBOL_LOOKUP_REQ_ACCESS_MODE_BYTE_OFFSET (6)
#define CCP_SYMBOL_LOOKUP_REQ_ACCESS_MODE_GET(addr)  \
    ((CsrCcpSymbolLookupAccessMode)((CsrUint16)(*((addr) + 6)) | \
                                    ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SYMBOL_LOOKUP_REQ_ACCESS_MODE_SET(addr, access_mode) do { \
        *((addr) + 6) = (CsrUint8)((access_mode) & 0xff); \
        *((addr) + 7) = (CsrUint8)((access_mode) >> 8); } while (0)
#define CCP_SYMBOL_LOOKUP_REQ_LENGTH_BYTE_OFFSET (8)
#define CCP_SYMBOL_LOOKUP_REQ_LENGTH_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define CCP_SYMBOL_LOOKUP_REQ_LENGTH_SET(addr, length) do { \
        *((addr) + 8) = (CsrUint8)((length) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((length) >> 8); } while (0)
#define CCP_SYMBOL_LOOKUP_REQ_BYTE_SIZE (10)
#define CCP_SYMBOL_LOOKUP_REQ_PACK(addr, subsystem, identifier, access_mode, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((identifier) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((identifier) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((access_mode) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((access_mode) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((length) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((length) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SYMBOL_LOOKUP_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to CCP_SYMBOL_LOOKUP_REQ.

  MEMBERS
    subsystem  - The subsystem bus ID (ISP address), as given in the request.
    identifier - The identifier of the symbol lookup table entry, as in the
                 request.
    status     - The status of the lookup.  If this is not
                 CCP_SYMBOL_LOOKUP_STATUS_SUCCESS no value is returned.
    value      - The value returned, its length as determined by the request.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpSymbolLookupRsp;

/* The following macros take CCP_SYMBOL_LOOKUP_RSP *ccp_symbol_lookup_rsp_ptr or CsrUint8 *addr */
#define CCP_SYMBOL_LOOKUP_RSP_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SYMBOL_LOOKUP_RSP_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SYMBOL_LOOKUP_RSP_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_SYMBOL_LOOKUP_RSP_IDENTIFIER_BYTE_OFFSET (4)
#define CCP_SYMBOL_LOOKUP_RSP_IDENTIFIER_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SYMBOL_LOOKUP_RSP_IDENTIFIER_SET(addr, identifier) do { \
        *((addr) + 4) = (CsrUint8)((identifier) & 0xff); \
        *((addr) + 5) = (CsrUint8)((identifier) >> 8); } while (0)
#define CCP_SYMBOL_LOOKUP_RSP_STATUS_BYTE_OFFSET (6)
#define CCP_SYMBOL_LOOKUP_RSP_STATUS_GET(addr)  \
    ((CsrCcpSymbolLookupStatus)((CsrUint16)(*((addr) + 6)) | \
                                ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_SYMBOL_LOOKUP_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 6) = (CsrUint8)((status) & 0xff); \
        *((addr) + 7) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_SYMBOL_LOOKUP_RSP_VALUE_BYTE_OFFSET (8)
#define CCP_SYMBOL_LOOKUP_RSP_BYTE_SIZE (8)
#define CCP_SYMBOL_LOOKUP_RSP_PACK(addr, subsystem, identifier, status) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((identifier) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((identifier) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((status) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_META_SYMBOL_LOOKUP_REQ

  DESCRIPTION
    DIR TO_CURATOR Request a value from a subsystem's symbol lookup table
    using a global ID known to the Curator.  This is more convenient where
    available as the Curator is able to work out the size of the information
    to return by itself. This is a low-level interface to the information in
    question. In most cases it will be more convenient to retrieve the
    information either via CCP_SIGNAL_ID_SUBSYSTEM_VERSION_REQ or via
    CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_QUERY_REQ.

  MEMBERS
    subsystem  - The subsystem bus ID (ISP address).  It may be the Curator or
                 any other subsystem other than the host interface subsystem.
                 Note that not all identifiers may be available on the Curator
                 as it typically retrieves information another way.
    identifier - The identifier of the symbol lookup table entry whose value is
                 to be retrieved.  Identifiers are defined separately for each
                 subsystem.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpMetaSymbolLookupReq;

/* The following macros take CCP_META_SYMBOL_LOOKUP_REQ *ccp_meta_symbol_lookup_req_ptr or CsrUint8 *addr */
#define CCP_META_SYMBOL_LOOKUP_REQ_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_META_SYMBOL_LOOKUP_REQ_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_META_SYMBOL_LOOKUP_REQ_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_META_SYMBOL_LOOKUP_REQ_IDENTIFIER_BYTE_OFFSET (4)
#define CCP_META_SYMBOL_LOOKUP_REQ_IDENTIFIER_GET(addr)  \
    ((CsrCcpMetaSymbolId)((CsrUint16)(*((addr) + 4)) | \
                          ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_META_SYMBOL_LOOKUP_REQ_IDENTIFIER_SET(addr, identifier) do { \
        *((addr) + 4) = (CsrUint8)((identifier) & 0xff); \
        *((addr) + 5) = (CsrUint8)((identifier) >> 8); } while (0)
#define CCP_META_SYMBOL_LOOKUP_REQ_BYTE_SIZE (6)
#define CCP_META_SYMBOL_LOOKUP_REQ_PACK(addr, subsystem, identifier) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((identifier) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((identifier) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_META_SYMBOL_LOOKUP_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to CCP_META_SYMBOL_LOOKUP_REQ.

  MEMBERS
    subsystem  - The subsystem bus ID (ISP address), as given in the request.
    identifier - The identifier of the meta symbol lookup table entry, as in the
                 request.
    status     - The status of the lookup.  If this is not
                 CCP_SYMBOL_LOOKUP_STATUS_SUCCESS no value is returned.
    value      - The value returned.  The length and formatting is as defined
                 for the identifer in question.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpMetaSymbolLookupRsp;

/* The following macros take CCP_META_SYMBOL_LOOKUP_RSP *ccp_meta_symbol_lookup_rsp_ptr or CsrUint8 *addr */
#define CCP_META_SYMBOL_LOOKUP_RSP_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_META_SYMBOL_LOOKUP_RSP_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_META_SYMBOL_LOOKUP_RSP_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_META_SYMBOL_LOOKUP_RSP_IDENTIFIER_BYTE_OFFSET (4)
#define CCP_META_SYMBOL_LOOKUP_RSP_IDENTIFIER_GET(addr)  \
    ((CsrCcpMetaSymbolId)((CsrUint16)(*((addr) + 4)) | \
                          ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_META_SYMBOL_LOOKUP_RSP_IDENTIFIER_SET(addr, identifier) do { \
        *((addr) + 4) = (CsrUint8)((identifier) & 0xff); \
        *((addr) + 5) = (CsrUint8)((identifier) >> 8); } while (0)
#define CCP_META_SYMBOL_LOOKUP_RSP_STATUS_BYTE_OFFSET (6)
#define CCP_META_SYMBOL_LOOKUP_RSP_STATUS_GET(addr)  \
    ((CsrCcpSymbolLookupStatus)((CsrUint16)(*((addr) + 6)) | \
                                ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_META_SYMBOL_LOOKUP_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 6) = (CsrUint8)((status) & 0xff); \
        *((addr) + 7) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_META_SYMBOL_LOOKUP_RSP_VALUE_BYTE_OFFSET (8)
#define CCP_META_SYMBOL_LOOKUP_RSP_BYTE_SIZE (8)
#define CCP_META_SYMBOL_LOOKUP_RSP_PACK(addr, subsystem, identifier, status) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((identifier) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((identifier) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((status) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_CRASHED_WAITING_IND

  DESCRIPTION
    DIR FROM_CURATOR This indication is sent from the curator to the host
    following a CCP_SUBSYSTEM_CRASHED_IND once the subsystem resources and
    services have been torn-down. It indicates that the subsystem is now held
    in a "crashed-waiting" state. The subsystem will remain in the
    crashed-waiting state until the host sends a
    CCP_SUBSYSTEM_CRASH_CLEAR_REQ. The subsystem will then be restored to the
    idle state. The CCP_SUBSYSTEM_CRASHED_WAITING_IND &
    CCP_SUBSYSTEM_CRASH_CLEAR_REQ handshake allows the host to scrape a
    core-dump or debug a crashed subsystem before it is reset.

  MEMBERS
    subsystem - The crashed subsystem bus id (ISP address)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpSubsystemCrashedWaitingInd;

/* The following macros take CCP_SUBSYSTEM_CRASHED_WAITING_IND *ccp_subsystem_crashed_waiting_ind_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_CRASHED_WAITING_IND_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_CRASHED_WAITING_IND_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SUBSYSTEM_CRASHED_WAITING_IND_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_SUBSYSTEM_CRASHED_WAITING_IND_BYTE_SIZE (4)
#define CCP_SUBSYSTEM_CRASHED_WAITING_IND_PACK(addr, subsystem) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_CRASH_CLEAR_REQ

  DESCRIPTION
    DIR TO_CURATOR This request must be sent by the host to the curator to
    release a subsystem from a "crashed-waiting" state after receiving a
    CCP_SUBSYSTEM_CRASHED_WAITING_IND from the curator. The subsystem will
    then be restored to the idle state and a CCP_SUBSYSTEM_RECOVERED_IND sent
    to the host once ready for re-activation. The
    CCP_SUBSYSTEM_CRASHED_WAITING_IND & CCP_SUBSYSTEM_CRASH_CLEAR_REQ
    handshake allows the host to scrape a core-dump or debug a crashed
    subsystem before it is reset.

  MEMBERS
    subsystem - The crashed subsystem bus id (ISP address)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpSubsystemCrashClearReq;

/* The following macros take CCP_SUBSYSTEM_CRASH_CLEAR_REQ *ccp_subsystem_crash_clear_req_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_CRASH_CLEAR_REQ_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_CRASH_CLEAR_REQ_SUBSYSTEM_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SUBSYSTEM_CRASH_CLEAR_REQ_SUBSYSTEM_SET(addr, subsystem) do { \
        *((addr) + 2) = (CsrUint8)((subsystem) & 0xff); \
        *((addr) + 3) = (CsrUint8)((subsystem) >> 8); } while (0)
#define CCP_SUBSYSTEM_CRASH_CLEAR_REQ_BYTE_SIZE (4)
#define CCP_SUBSYSTEM_CRASH_CLEAR_REQ_PACK(addr, subsystem) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((subsystem) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((subsystem) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_BIT_CONFIG_REQ

  DESCRIPTION
    DIR TO_CURATOR Request for bit configuration data stored in non-volatile
    memory. This may be eFuse or some other mechanism.

  MEMBERS
    position - Bit position of the first bit requested.  The
               CCP_BIT_CONFIG_POS_* values from CCP_BIT_CONFIG give the location
               of useful values, however any position within the range may be
               specified.
    length   - Number of bits required.  The CCP_BIG_CONFIG_LEN_* values from
               CCP_BIT_CONFIG give the lengths of useful values, however the
               length is only constrained by the range of available bits and the
               size of the message.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpBitConfigReq;

/* The following macros take CCP_BIT_CONFIG_REQ *ccp_bit_config_req_ptr or CsrUint8 *addr */
#define CCP_BIT_CONFIG_REQ_POSITION_BYTE_OFFSET (2)
#define CCP_BIT_CONFIG_REQ_POSITION_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_BIT_CONFIG_REQ_POSITION_SET(addr, position) do { \
        *((addr) + 2) = (CsrUint8)((position) & 0xff); \
        *((addr) + 3) = (CsrUint8)((position) >> 8); } while (0)
#define CCP_BIT_CONFIG_REQ_LENGTH_BYTE_OFFSET (4)
#define CCP_BIT_CONFIG_REQ_LENGTH_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_BIT_CONFIG_REQ_LENGTH_SET(addr, length) do { \
        *((addr) + 4) = (CsrUint8)((length) & 0xff); \
        *((addr) + 5) = (CsrUint8)((length) >> 8); } while (0)
#define CCP_BIT_CONFIG_REQ_BYTE_SIZE (6)
#define CCP_BIT_CONFIG_REQ_PACK(addr, position, length) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((position) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((position) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((length) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((length) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_BIT_CONFIG_RSP

  DESCRIPTION
    DIR FROM_CURATOR Response to CCP_BIT_CONFIG_REQ containing the requested
    information.

  MEMBERS
    position - Bit position of the first bit requested, copied from the request.
    length   - Number of bits required, copied from the request.
    status   - Status of request.  If this is not CCP_BIT_CONFIG_STATUS success
               no data is supplied.
    value    - The data requested.  Bit zero of the first 16-bit word of the
               value corresponds to the bit at "position", and so on. The last
               word is zero-filled if the "length" is not a multiple of 16.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpBitConfigRsp;

/* The following macros take CCP_BIT_CONFIG_RSP *ccp_bit_config_rsp_ptr or CsrUint8 *addr */
#define CCP_BIT_CONFIG_RSP_POSITION_BYTE_OFFSET (2)
#define CCP_BIT_CONFIG_RSP_POSITION_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_BIT_CONFIG_RSP_POSITION_SET(addr, position) do { \
        *((addr) + 2) = (CsrUint8)((position) & 0xff); \
        *((addr) + 3) = (CsrUint8)((position) >> 8); } while (0)
#define CCP_BIT_CONFIG_RSP_LENGTH_BYTE_OFFSET (4)
#define CCP_BIT_CONFIG_RSP_LENGTH_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_BIT_CONFIG_RSP_LENGTH_SET(addr, length) do { \
        *((addr) + 4) = (CsrUint8)((length) & 0xff); \
        *((addr) + 5) = (CsrUint8)((length) >> 8); } while (0)
#define CCP_BIT_CONFIG_RSP_STATUS_BYTE_OFFSET (6)
#define CCP_BIT_CONFIG_RSP_STATUS_GET(addr)  \
    ((CsrCcpBitConfigStatus)((CsrUint16)(*((addr) + 6)) | \
                             ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_BIT_CONFIG_RSP_STATUS_SET(addr, status) do { \
        *((addr) + 6) = (CsrUint8)((status) & 0xff); \
        *((addr) + 7) = (CsrUint8)((status) >> 8); } while (0)
#define CCP_BIT_CONFIG_RSP_VALUE_BYTE_OFFSET (8)
#define CCP_BIT_CONFIG_RSP_BYTE_SIZE (8)
#define CCP_BIT_CONFIG_RSP_PACK(addr, position, length, status) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((position) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((position) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((length) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((length) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((status) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((status) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SMPS_8MHZ_CLOCK_CONFIG

  DESCRIPTION
    DIR TO_CURATOR Request to set the configuration for the ~8 MHz clock used
    to drive the switched mode power supply in certain modes, and also the
    PIO charge pump, on chips with the Amber PMU and PIO arrangement.  There
    is no response to this signal, although if the feature is unimplemented
    the chip will generate a fault.  A CCP RESOURCE_QUERY_REQ for the
    resource smps_8mhz_clock can be used to disover if the feature is
    present.

  MEMBERS
    divisor_80mhz  - The divisor to use for generating the ~8 Mhz clock when the
                     input clock is 80 MHz.  The values 9, 10, 11 are valid.
    divisor_240mhz - The divisor to use for generating the ~8 Mhz clock when the
                     input clock is 240 MHz.  Values from 27 to 34 inclusive are
                     valid.
    phase_clock_1  - 4-bit phase selection for clock 1, the core SMPS clock.
    phase_clock_2  - 4-bit phase selection for clock 2, the PA SMPS clock.
    phase_clock_3  - 4-bit phase selection for clock 3, the charge pump clock.
    invert_clock_1 - Whether to invert clock 1, the core SMPS clock.
    invert_clock_2 - Whether to invert clock 2, the PA SMPS clock.
    invert_clock_3 - Whether to invert clock 3, the charge pump clock.
    reserved       - Fill in for the last bit.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpSmps_8mhzClockConfig;

/* The following macros take CCP_SMPS_8MHZ_CLOCK_CONFIG *ccp_smps_8mhz_clock_config_ptr or CsrUint8 *addr */
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_DIVISOR_80MHZ_BYTE_OFFSET (2)
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_DIVISOR_80MHZ_GET(addr) (*((addr) + 2))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_DIVISOR_80MHZ_SET(addr, divisor_80mhz) (*((addr) + 2) = (CsrUint8)(divisor_80mhz))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_DIVISOR_240MHZ_BYTE_OFFSET (3)
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_DIVISOR_240MHZ_GET(addr) (*((addr) + 3))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_DIVISOR_240MHZ_SET(addr, divisor_240mhz) (*((addr) + 3) = (CsrUint8)(divisor_240mhz))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_1_BYTE_OFFSET (4)
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_1_GET(addr) (((*((addr) + 4) & 0xf)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_1_SET(addr, phase_clock_1) (*((addr) + 4) =  \
                                                                               (CsrUint8)((*((addr) + 4) & ~0xf) | (((phase_clock_1)) & 0xf)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_2_GET(addr) (((*((addr) + 4) & 0xf0) >> 4))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_2_SET(addr, phase_clock_2) (*((addr) + 4) =  \
                                                                               (CsrUint8)((*((addr) + 4) & ~0xf0) | (((phase_clock_2) << 4) & 0xf0)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_3_BYTE_OFFSET (5)
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_3_GET(addr) (((*((addr) + 5) & 0xf)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PHASE_CLOCK_3_SET(addr, phase_clock_3) (*((addr) + 5) =  \
                                                                               (CsrUint8)((*((addr) + 5) & ~0xf) | (((phase_clock_3)) & 0xf)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_INVERT_CLOCK_1_GET(addr) (((*((addr) + 5) & 0x10) >> 4))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_INVERT_CLOCK_1_SET(addr, invert_clock_1) (*((addr) + 5) =  \
                                                                                 (CsrUint8)((*((addr) + 5) & ~0x10) | (((invert_clock_1) << 4) & 0x10)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_INVERT_CLOCK_2_GET(addr) (((*((addr) + 5) & 0x20) >> 5))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_INVERT_CLOCK_2_SET(addr, invert_clock_2) (*((addr) + 5) =  \
                                                                                 (CsrUint8)((*((addr) + 5) & ~0x20) | (((invert_clock_2) << 5) & 0x20)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_INVERT_CLOCK_3_GET(addr) (((*((addr) + 5) & 0x40) >> 6))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_INVERT_CLOCK_3_SET(addr, invert_clock_3) (*((addr) + 5) =  \
                                                                                 (CsrUint8)((*((addr) + 5) & ~0x40) | (((invert_clock_3) << 6) & 0x40)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_RESERVED_GET(addr) (((*((addr) + 5) & 0x80) >> 7))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_RESERVED_SET(addr, reserved) (*((addr) + 5) =  \
                                                                     (CsrUint8)((*((addr) + 5) & ~0x80) | (((reserved) << 7) & 0x80)))
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_BYTE_SIZE (6)
#define CCP_SMPS_8MHZ_CLOCK_CONFIG_PACK(addr, divisor_80mhz, divisor_240mhz, phase_clock_1, phase_clock_2, phase_clock_3, invert_clock_1, invert_clock_2, invert_clock_3, reserved) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(divisor_80mhz)); \
        *((addr) + 3) = (CsrUint8)((CsrUint8)(divisor_240mhz)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)(((phase_clock_1)) & 0xf) | \
                                   (CsrUint8)(((phase_clock_2) << 4) & 0xf0)); \
        *((addr) + 5) = (CsrUint8)((CsrUint8)(((phase_clock_3)) & 0xf) | \
                                   (CsrUint8)(((invert_clock_1) << 4) & 0x10) | \
                                   (CsrUint8)(((invert_clock_2) << 5) & 0x20) | \
                                   (CsrUint8)(((invert_clock_3) << 6) & 0x40) | \
                                   (CsrUint8)(((reserved) << 7) & 0x80)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_WAKE_PIO_REQ

  DESCRIPTION
    DIR FROM_CURATOR This signal is an extended form of
    CCP_DEEP_SLEEP_WAKE_REQ. It includes the same "source" field as
    CCP_DEEP_SLEEP_WAKE_REQ, but also indicates a mask of PIOs (0 to 31) that
    have caused the chip to wake from deep sleep.  The signal is only sent on
    chips that have hardware to detect PIO events separately in deep sleep.

  MEMBERS
    source   - Bits indicating wake sources that triggered. Identical to
               corresponding field in CCP_DEEP_SLEEP_WAKE_REQ.
    pio_mask - Bit mask of PIOs that caused the chip to wake from deep sleep. As
               the signal is only sent when there is PIO information to send,
               this field should not normally be zero.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrCcpDeepSleepWakePioReq;

/* The following macros take CCP_DEEP_SLEEP_WAKE_PIO_REQ *ccp_deep_sleep_wake_pio_req_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_SOURCE_BYTE_OFFSET (2)
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_SOURCE_GET(addr)  \
    (((CsrUint32)(*((addr) + 2)) | \
      ((CsrUint32)(*((addr) + 3)) << 8) | \
      ((CsrUint32)(*((addr) + 2 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 2 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_SOURCE_SET(addr, source) do { \
        *((addr) + 2) = (CsrUint8)((source) & 0xff); \
        *((addr) + 3) = (CsrUint8)(((source) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((source) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)(((source) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_PIO_MASK_BYTE_OFFSET (6)
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_PIO_MASK_GET(addr)  \
    (((CsrUint32)(*((addr) + 6)) | \
      ((CsrUint32)(*((addr) + 7)) << 8) | \
      ((CsrUint32)(*((addr) + 6 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 6 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_PIO_MASK_SET(addr, pio_mask) do { \
        *((addr) + 6) = (CsrUint8)((pio_mask) & 0xff); \
        *((addr) + 7) = (CsrUint8)(((pio_mask) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((pio_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)(((pio_mask) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_BYTE_SIZE (10)
#define CCP_DEEP_SLEEP_WAKE_PIO_REQ_PACK(addr, source, pio_mask) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((source) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((source) >> 8) & 0xff); \
        *((addr) + 2 + 2) = (CsrUint8)(((source) >> (2 * 8)) & 0xff); \
        *((addr) + 2 + 3) = (CsrUint8)((((source) >> (3 * 8)) & 0xff)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((pio_mask) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((pio_mask) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((pio_mask) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)((((pio_mask) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_MEASUREMENT_REQ

  DESCRIPTION
    DIR BOTH Request for measurement from host to Curator or from Curator to
    subsystem

  MEMBERS
    type   - Indication of what measurement has been requested

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpMeasurementReq;

/* The following macros take CCP_MEASUREMENT_REQ *ccp_measurement_req_ptr or CsrUint8 *addr */
#define CCP_MEASUREMENT_REQ_TYPE_BYTE_OFFSET (2)
#define CCP_MEASUREMENT_REQ_TYPE_GET(addr)  \
    ((CsrCcpMeasurableQuantity)((CsrUint16)(*((addr) + 2)) | \
                                ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_MEASUREMENT_REQ_TYPE_SET(addr, type) do { \
        *((addr) + 2) = (CsrUint8)((type) & 0xff); \
        *((addr) + 3) = (CsrUint8)((type) >> 8); } while (0)
#define CCP_MEASUREMENT_REQ_BYTE_SIZE (4)
#define CCP_MEASUREMENT_REQ_PACK(addr, type) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((type) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((type) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_MEASUREMENT_RSP

  DESCRIPTION
    DIR BOTH Measured value passed up to host by Curator or to Curator by
    subsystem

  MEMBERS
    type   - Indication of what quantity is being supplied
    value  - List of values supplied by subsystem.  When sending from multiple
             subsystems to the host, this will contain a concatenation of all
             the subsystem lists in subsystem order.  At this level it is
             assumed that the sender and receiver will know and agree on the
             number and meaning of the entries in this array because this is a
             relatively rarely-changing property of the hardware

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpMeasurementRsp;

/* The following macros take CCP_MEASUREMENT_RSP *ccp_measurement_rsp_ptr or CsrUint8 *addr */
#define CCP_MEASUREMENT_RSP_TYPE_BYTE_OFFSET (2)
#define CCP_MEASUREMENT_RSP_TYPE_GET(addr)  \
    ((CsrCcpMeasurableQuantity)((CsrUint16)(*((addr) + 2)) | \
                                ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_MEASUREMENT_RSP_TYPE_SET(addr, type) do { \
        *((addr) + 2) = (CsrUint8)((type) & 0xff); \
        *((addr) + 3) = (CsrUint8)((type) >> 8); } while (0)
#define CCP_MEASUREMENT_RSP_VALUE_BYTE_OFFSET (4)
#define CCP_MEASUREMENT_RSP_BYTE_SIZE (4)
#define CCP_MEASUREMENT_RSP_PACK(addr, type) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((type) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((type) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_MEASUREMENT_IND

  DESCRIPTION
    DIR TO_CURATOR Indication from subsystem of a measurement, presumably
    triggered by some internal event.

  MEMBERS
    type   - Indication of what quantity is being supplied
    value  - List of values supplied by subsystem. This must always contain the
             complete set of the subsystem's sensor readings for the specified
             quantity.   At this level it is assumed that both the sender and
             receiver will know and agree on the number and meaning of the
             entries in this array because this is a relatively rarely-changing
             property of the hardware

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpMeasurementInd;

/* The following macros take CCP_MEASUREMENT_IND *ccp_measurement_ind_ptr or CsrUint8 *addr */
#define CCP_MEASUREMENT_IND_TYPE_BYTE_OFFSET (2)
#define CCP_MEASUREMENT_IND_TYPE_GET(addr)  \
    ((CsrCcpMeasurableQuantity)((CsrUint16)(*((addr) + 2)) | \
                                ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_MEASUREMENT_IND_TYPE_SET(addr, type) do { \
        *((addr) + 2) = (CsrUint8)((type) & 0xff); \
        *((addr) + 3) = (CsrUint8)((type) >> 8); } while (0)
#define CCP_MEASUREMENT_IND_VALUE_BYTE_OFFSET (4)
#define CCP_MEASUREMENT_IND_BYTE_SIZE (4)
#define CCP_MEASUREMENT_IND_PACK(addr, type) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((type) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((type) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_CLOCK_INFO_REQ

  DESCRIPTION
    DIR TO_CURATOR This signal allows a subsystem to request clock info such
    as frequencies, dividers etc. Some subsystems need this, some don't,
    hence the provision of a request. It has no parameters

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpClockInfoReq;

/* The following macros take CCP_CLOCK_INFO_REQ *ccp_clock_info_req_ptr or CsrUint8 *addr */
#define CCP_CLOCK_INFO_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_CLOCK_INFO_RSP

  DESCRIPTION
    DIR FROM_CURATOR This signal provides a subsystem with clock info such as
    frequencies, dividers etc. Some subsystems need this, some don't. Its
    parameters are keyword/value pairs

  MEMBERS
    data   - Key/value pairs. Keys are each one uint16; value lengths depend on
             the key so the resulting array needs to be analysed one element at
             a time.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpClockInfoRsp;

/* The following macros take CCP_CLOCK_INFO_RSP *ccp_clock_info_rsp_ptr or CsrUint8 *addr */
#define CCP_CLOCK_INFO_RSP_DATA_BYTE_OFFSET (2)
#define CCP_CLOCK_INFO_RSP_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_PMU_CONFIG_REQ

  DESCRIPTION
    DIR TO_CURATOR A request for information about the state of the Power
    Management Unit (PMU). At least one bit must be set in
    pmu_config_req_flags for the request to be useful.

  MEMBERS
    pmu_config_req_flags - A set of bit flags for the request from the type
                           CCP_PMU_CONFIG_REQ_FLAGS.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpPmuConfigReq;

/* The following macros take CCP_PMU_CONFIG_REQ *ccp_pmu_config_req_ptr or CsrUint8 *addr */
#define CCP_PMU_CONFIG_REQ_PMU_CONFIG_REQ_FLAGS_BYTE_OFFSET (2)
#define CCP_PMU_CONFIG_REQ_PMU_CONFIG_REQ_FLAGS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_PMU_CONFIG_REQ_PMU_CONFIG_REQ_FLAGS_SET(addr, pmu_config_req_flags) do { \
        *((addr) + 2) = (CsrUint8)((pmu_config_req_flags) & 0xff); \
        *((addr) + 3) = (CsrUint8)((pmu_config_req_flags) >> 8); } while (0)
#define CCP_PMU_CONFIG_REQ_BYTE_SIZE (4)
#define CCP_PMU_CONFIG_REQ_PACK(addr, pmu_config_req_flags) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((pmu_config_req_flags) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((pmu_config_req_flags) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_PMU_CONFIG_RSP

  DESCRIPTION
    DIR FROM_CURATOR A response to PMU_CONFIG_REQ if the bit was set in
    pmu_config_req_flags to indicate a response was required. It contains
    information about the state of the Power Management Unit (PMU).

  MEMBERS
    pmu_config_rsp_flags - A set of bit flags from the type
                           CCP_PMU_CONFIG_RSP_FLAGS indicating the state of the
                           PMU.
    use_case             - The use case for the PMU as documented in the CSR
                           document CS-212104-DD; these are already numeric, so
                           there is no special enumeration.  The value 0xFFFF
                           indicates the PMU is configured in some manner out of
                           the scope of that document or its successors.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpPmuConfigRsp;

/* The following macros take CCP_PMU_CONFIG_RSP *ccp_pmu_config_rsp_ptr or CsrUint8 *addr */
#define CCP_PMU_CONFIG_RSP_PMU_CONFIG_RSP_FLAGS_BYTE_OFFSET (2)
#define CCP_PMU_CONFIG_RSP_PMU_CONFIG_RSP_FLAGS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_PMU_CONFIG_RSP_PMU_CONFIG_RSP_FLAGS_SET(addr, pmu_config_rsp_flags) do { \
        *((addr) + 2) = (CsrUint8)((pmu_config_rsp_flags) & 0xff); \
        *((addr) + 3) = (CsrUint8)((pmu_config_rsp_flags) >> 8); } while (0)
#define CCP_PMU_CONFIG_RSP_USE_CASE_BYTE_OFFSET (4)
#define CCP_PMU_CONFIG_RSP_USE_CASE_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_PMU_CONFIG_RSP_USE_CASE_SET(addr, use_case) do { \
        *((addr) + 4) = (CsrUint8)((use_case) & 0xff); \
        *((addr) + 5) = (CsrUint8)((use_case) >> 8); } while (0)
#define CCP_PMU_CONFIG_RSP_BYTE_SIZE (6)
#define CCP_PMU_CONFIG_RSP_PACK(addr, pmu_config_rsp_flags, use_case) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((pmu_config_rsp_flags) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((pmu_config_rsp_flags) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((use_case) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((use_case) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_PMU_SUPPLY_VOLTAGE_IND

  DESCRIPTION
    DIR FROM_CURATOR Indication to a subsystem (or the host) that has
    requested notification of supply voltage changes.  In that case the PDU
    will always be sent once in response to the original CCP_PMU_CONFIG_REQ
    in order to indicate the current supply voltage.  Updates will be sent as
    available until a PMU_CONFIG_REQ signal is received turning indications
    off.

  MEMBERS
    min_supply_voltage_mv - A lower bound on the raw supply voltage.  Increases
                            in voltage are reported after a delay in an attempt
                            to detect the minimum voltage that can be relied on
                            over long periods. Note this means that requests for
                            voltage monitoring shortly after system start may
                            not report the current supply voltage immediately,
                            but will do so after a delay.  The delay is
                            configurable by the Curator MIB attribute
                            PmuVoltageMonitoringConfig. Only certain voltages to
                            which the hardware is sensitive can be reported.  If
                            all inputs to the chip are from an already regulated
                            source no supply voltage is reported.  If the chip
                            is connected directly to the raw supply then the
                            values 2200, 2500 and 2700 mV can always be
                            reported.  If the switched mode power supply is also
                            connected to the external supply the supply voltages
                            2800, 3000, 3200 and 3400 mV can also be reported.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpPmuSupplyVoltageInd;

/* The following macros take CCP_PMU_SUPPLY_VOLTAGE_IND *ccp_pmu_supply_voltage_ind_ptr or CsrUint8 *addr */
#define CCP_PMU_SUPPLY_VOLTAGE_IND_MIN_SUPPLY_VOLTAGE_MV_BYTE_OFFSET (2)
#define CCP_PMU_SUPPLY_VOLTAGE_IND_MIN_SUPPLY_VOLTAGE_MV_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_PMU_SUPPLY_VOLTAGE_IND_MIN_SUPPLY_VOLTAGE_MV_SET(addr, min_supply_voltage_mv) do { \
        *((addr) + 2) = (CsrUint8)((min_supply_voltage_mv) & 0xff); \
        *((addr) + 3) = (CsrUint8)((min_supply_voltage_mv) >> 8); } while (0)
#define CCP_PMU_SUPPLY_VOLTAGE_IND_BYTE_SIZE (4)
#define CCP_PMU_SUPPLY_VOLTAGE_IND_PACK(addr, min_supply_voltage_mv) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((min_supply_voltage_mv) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((min_supply_voltage_mv) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SUBSYSTEM_VERSION_IND

  DESCRIPTION
    DIR FROM_CURATOR Sent spontaneously to the host when a subsystem is fully
    operational.

  MEMBERS
    subsystem          - The subsystem type identifier.  This is one of the
                         values from the enumeration SYSTEM_SUBSYSTEM_TYPE in
                         the system.xml interface.
    spare              - Spare
    hw_version         - The subsystem hardware version ID, from
                         SUB_SYS_CHIP_VERSION. At the time of writing this is
                         the same for all subsystems. For subsystems other than
                         the Curator the address of this register is looked up
                         in the subsystem symbol lookup table.  The value zero
                         here indicates the table could not be accessed; this
                         may be either because no subsystem of the given type
                         was present, or because there was no firmware present
                         in the subsystem.
    fw_rom_version     - The subsystem firmware ROM version. The meaning of this
                         value is specific to the subsystem. A 16-bit version
                         number will be suitably padded. For subsystems other
                         than the Curator the address of this 16-bit register is
                         looked up in the subsystem symbol lookup table.
    patched_fw_version - The level to which the firmware being started has been
                         patched. This is the fw version of the subsystem after
                         it has been patched, which it has been at the point the
                         current message is sent; the special value 0xFFFFFFFF
                         would only be seen if the subsystem was immediately
                         turned off.  The value zero indicates the subsystem was
                         started but no patch was available.
    id_string          - An optional identifier string for the firmware. This is
                         an identifier string consisting of octets in the
                         subsystem's usual representation, typically UTF-8 if
                         not US ASCII.  The octets are packed little-endian into
                         16-bit words.  If the length is an odd number of octets
                         the upper octet of the last word is zero.  If the
                         length is an even number of octets, there is no extra
                         padding (the type "NullTermString" is a barefaced lie;
                         it may be a hack to keep the autogeneration tools
                         happy). For subsystems other than the Curator the
                         address of this 16-bit register is looked up in the
                         subsystem symbol lookup table.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrCcpSubsystemVersionInd;

/* The following macros take CCP_SUBSYSTEM_VERSION_IND *ccp_subsystem_version_ind_ptr or CsrUint8 *addr */
#define CCP_SUBSYSTEM_VERSION_IND_SUBSYSTEM_BYTE_OFFSET (2)
#define CCP_SUBSYSTEM_VERSION_IND_SUBSYSTEM_GET(addr) ((CsrSystemSubsystemType)((*((addr) + 2) & 0xf)))
#define CCP_SUBSYSTEM_VERSION_IND_SUBSYSTEM_SET(addr, subsystem) (*((addr) + 2) =  \
                                                                      (CsrUint8)((*((addr) + 2) & ~0xf) | (((subsystem)) & 0xf)))
#define CCP_SUBSYSTEM_VERSION_IND_HW_VERSION_BYTE_OFFSET (4)
#define CCP_SUBSYSTEM_VERSION_IND_HW_VERSION_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_SUBSYSTEM_VERSION_IND_HW_VERSION_SET(addr, hw_version) do { \
        *((addr) + 4) = (CsrUint8)((hw_version) & 0xff); \
        *((addr) + 5) = (CsrUint8)((hw_version) >> 8); } while (0)
#define CCP_SUBSYSTEM_VERSION_IND_FW_ROM_VERSION_BYTE_OFFSET (6)
#define CCP_SUBSYSTEM_VERSION_IND_FW_ROM_VERSION_GET(addr)  \
    (((CsrUint32)(*((addr) + 6)) | \
      ((CsrUint32)(*((addr) + 7)) << 8) | \
      ((CsrUint32)(*((addr) + 6 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 6 + 3)) << (3 * 8))))
#define CCP_SUBSYSTEM_VERSION_IND_FW_ROM_VERSION_SET(addr, fw_rom_version) do { \
        *((addr) + 6) = (CsrUint8)((fw_rom_version) & 0xff); \
        *((addr) + 7) = (CsrUint8)(((fw_rom_version) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((fw_rom_version) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)(((fw_rom_version) >> (3 * 8)) & 0xff); } while (0)
#define CCP_SUBSYSTEM_VERSION_IND_PATCHED_FW_VERSION_BYTE_OFFSET (10)
#define CCP_SUBSYSTEM_VERSION_IND_PATCHED_FW_VERSION_GET(addr)  \
    (((CsrUint32)(*((addr) + 10)) | \
      ((CsrUint32)(*((addr) + 11)) << 8) | \
      ((CsrUint32)(*((addr) + 12)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 13)) << (3 * 8))))
#define CCP_SUBSYSTEM_VERSION_IND_PATCHED_FW_VERSION_SET(addr, patched_fw_version) do { \
        *((addr) + 10) = (CsrUint8)((patched_fw_version) & 0xff); \
        *((addr) + 11) = (CsrUint8)(((patched_fw_version) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((patched_fw_version) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)(((patched_fw_version) >> (3 * 8)) & 0xff); } while (0)
#define CCP_SUBSYSTEM_VERSION_IND_ID_STRING_BYTE_OFFSET (14)
#define CCP_SUBSYSTEM_VERSION_IND_BYTE_SIZE (14)
#define CCP_SUBSYSTEM_VERSION_IND_PACK(addr, subsystem, hw_version, fw_rom_version, patched_fw_version) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((subsystem)) & 0xf)); \
        *((addr) + 3) = (0); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((hw_version) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((hw_version) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((fw_rom_version) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((fw_rom_version) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((fw_rom_version) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)((((fw_rom_version) >> (3 * 8)) & 0xff)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((patched_fw_version) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((patched_fw_version) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((patched_fw_version) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)((((patched_fw_version) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_WAKE_SLEEP_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by the host to ask the chip permission to go to sleep

  MEMBERS
    can_wake - Bitmap indicating subsystems that are allowed to wake the host.
               This is to satisfy a Windows device manager option to prevent
               devices waking the host

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpHostWakeSleepReq;

/* The following macros take CCP_HOST_WAKE_SLEEP_REQ *ccp_host_wake_sleep_req_ptr or CsrUint8 *addr */
#define CCP_HOST_WAKE_SLEEP_REQ_CAN_WAKE_BYTE_OFFSET (2)
#define CCP_HOST_WAKE_SLEEP_REQ_CAN_WAKE_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOST_WAKE_SLEEP_REQ_CAN_WAKE_SET(addr, can_wake) do { \
        *((addr) + 2) = (CsrUint8)((can_wake) & 0xff); \
        *((addr) + 3) = (CsrUint8)((can_wake) >> 8); } while (0)
#define CCP_HOST_WAKE_SLEEP_REQ_BYTE_SIZE (4)
#define CCP_HOST_WAKE_SLEEP_REQ_PACK(addr, can_wake) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((can_wake) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((can_wake) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOST_WAKE_SLEEP_ACK_RSP

  DESCRIPTION
    DIR BOTH Sent (by subsystems to the Curator, and by the Curator to the
    host) to grant permission for the host to go to sleep

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostWakeSleepAckRsp;

/* The following macros take CCP_HOST_WAKE_SLEEP_ACK_RSP *ccp_host_wake_sleep_ack_rsp_ptr or CsrUint8 *addr */
#define CCP_HOST_WAKE_SLEEP_ACK_RSP_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOST_WAKE_SLEEP_NAK_RSP

  DESCRIPTION
    DIR BOTH Sent (by subsystems to the Curator, and by the Curator to the
    host) to deny permission for the host to go to sleep

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostWakeSleepNakRsp;

/* The following macros take CCP_HOST_WAKE_SLEEP_NAK_RSP *ccp_host_wake_sleep_nak_rsp_ptr or CsrUint8 *addr */
#define CCP_HOST_WAKE_SLEEP_NAK_RSP_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOST_WAKE_WAKE_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by subsystems to request the Curator to wake the host
    up

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostWakeWakeReq;

/* The following macros take CCP_HOST_WAKE_WAKE_REQ *ccp_host_wake_wake_req_ptr or CsrUint8 *addr */
#define CCP_HOST_WAKE_WAKE_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOST_WAKE_AWAKE_IND

  DESCRIPTION
    DIR BOTH Sent (by the host to the Curator, and by the Curator to
    subsystems) to indicate that the host is awake

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostWakeAwakeInd;

/* The following macros take CCP_HOST_WAKE_AWAKE_IND *ccp_host_wake_awake_ind_ptr or CsrUint8 *addr */
#define CCP_HOST_WAKE_AWAKE_IND_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_READY_NO_DEADLINE

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to the Curator to indicate the
    subsystem is ready to sleep and does not need to be owken by the timer.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpDeepSleepReadyNoDeadline;

/* The following macros take CCP_DEEP_SLEEP_READY_NO_DEADLINE *ccp_deep_sleep_ready_no_deadline_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_READY_NO_DEADLINE_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_DEEP_SLEEP_READY_ANY

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to the Curator to indicate the
    subsystem is ready to sleep.  This PDU is a superset of other
    DEEP_SLEEP_READY PDUs and also provides a set of bit flags for additional
    options.

  MEMBERS
    deep_sleep_ready_flags - A set of bit flags drawn from the type
                             CCP_DEEP_SLEEP_READY_FLAGS
    deadline               - This field may appear zero, one or two times in the
                             PDU. If it does not appear, there is no wake
                             deadline. This mimics
                             CCP_DEEP_SLEEP_READY_NO_DEADLINE. If it appears
                             once, there is a single hard deadline. This mimics
                             CCP_DEEP_SLEEP_READY. If it appears twice, the
                             first deadline is the earliest wake time and the
                             second the latest wake time.  This mimics
                             CCP_DEEP_SLEEP_READY_SLOPPY.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpDeepSleepReadyAny;

/* The following macros take CCP_DEEP_SLEEP_READY_ANY *ccp_deep_sleep_ready_any_ptr or CsrUint8 *addr */
#define CCP_DEEP_SLEEP_READY_ANY_DEEP_SLEEP_READY_FLAGS_BYTE_OFFSET (2)
#define CCP_DEEP_SLEEP_READY_ANY_DEEP_SLEEP_READY_FLAGS_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_DEEP_SLEEP_READY_ANY_DEEP_SLEEP_READY_FLAGS_SET(addr, deep_sleep_ready_flags) do { \
        *((addr) + 2) = (CsrUint8)((deep_sleep_ready_flags) & 0xff); \
        *((addr) + 3) = (CsrUint8)((deep_sleep_ready_flags) >> 8); } while (0)
#define CCP_DEEP_SLEEP_READY_ANY_DEADLINE_BYTE_OFFSET (4)
#define CCP_DEEP_SLEEP_READY_ANY_DEADLINE_GET(addr)  \
    (((CsrUint32)(*((addr) + 4)) | \
      ((CsrUint32)(*((addr) + 5)) << 8) | \
      ((CsrUint32)(*((addr) + 4 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 4 + 3)) << (3 * 8))))
#define CCP_DEEP_SLEEP_READY_ANY_DEADLINE_SET(addr, deadline) do { \
        *((addr) + 4) = (CsrUint8)((deadline) & 0xff); \
        *((addr) + 5) = (CsrUint8)(((deadline) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((deadline) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)(((deadline) >> (3 * 8)) & 0xff); } while (0)
#define CCP_DEEP_SLEEP_READY_ANY_BYTE_SIZE (8)
#define CCP_DEEP_SLEEP_READY_ANY_PACK(addr, deep_sleep_ready_flags, deadline) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((deep_sleep_ready_flags) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((deep_sleep_ready_flags) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((deadline) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((deadline) >> 8) & 0xff); \
        *((addr) + 4 + 2) = (CsrUint8)(((deadline) >> (2 * 8)) & 0xff); \
        *((addr) + 4 + 3) = (CsrUint8)((((deadline) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_AUX_TEMPERATURE_REQ

  DESCRIPTION
    DIR TO_CURATOR Request for a reading of the temperature sensor in the
    chip's AUX macro.  The result is returned in CCP_AUX_TEMPERATURE_RSP.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpAuxTemperatureReq;

/* The following macros take CCP_AUX_TEMPERATURE_REQ *ccp_aux_temperature_req_ptr or CsrUint8 *addr */
#define CCP_AUX_TEMPERATURE_REQ_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_AUX_TEMPERATURE_RSP

  DESCRIPTION
    DIR FROM_CURATOR Reading of the temperature sensor in the chip's AUX
    macro in response to CCP_AUX_TEMPERATURE_REQ.  The result is supplied as
    a raw reading that will need processing; these values require knowledge
    of the characteristics of the hardware to interpret.  In addition, an
    estimate of the actual temperature in degrees Celsius may be supplied
    using any conversion factors available in the Curator.

  MEMBERS
    v_ptat      - The value of the PTAT voltage reading from the AUX temperature
                  sensor.  The reading is renormalised against a reference
                  voltage of 1023 mV.
    v_bg        - The value of the bandgap voltage reading from the AUX
                  temperature sensor.  The reading is renormalised against a
                  reference voltage of 1023 mV.
    t_aux_deg_c - If available using conversion factors supplied in the Curator
                  MIB, an estimate of the temperature in degrees Celsius. This
                  may be the special value 0x7FFF if no conversion is available;
                  the values of v_ptat and v_bg are still usable in this case.
                  Note that the default conversion factors may not be correct,
                  so this value may not be reliable.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpAuxTemperatureRsp;

/* The following macros take CCP_AUX_TEMPERATURE_RSP *ccp_aux_temperature_rsp_ptr or CsrUint8 *addr */
#define CCP_AUX_TEMPERATURE_RSP_V_PTAT_BYTE_OFFSET (2)
#define CCP_AUX_TEMPERATURE_RSP_V_PTAT_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_AUX_TEMPERATURE_RSP_V_PTAT_SET(addr, v_ptat) do { \
        *((addr) + 2) = (CsrUint8)((v_ptat) & 0xff); \
        *((addr) + 3) = (CsrUint8)((v_ptat) >> 8); } while (0)
#define CCP_AUX_TEMPERATURE_RSP_V_BG_BYTE_OFFSET (4)
#define CCP_AUX_TEMPERATURE_RSP_V_BG_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_AUX_TEMPERATURE_RSP_V_BG_SET(addr, v_bg) do { \
        *((addr) + 4) = (CsrUint8)((v_bg) & 0xff); \
        *((addr) + 5) = (CsrUint8)((v_bg) >> 8); } while (0)
#define CCP_AUX_TEMPERATURE_RSP_T_AUX_DEG_C_BYTE_OFFSET (6)
#define CCP_AUX_TEMPERATURE_RSP_T_AUX_DEG_C_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_AUX_TEMPERATURE_RSP_T_AUX_DEG_C_SET(addr, t_aux_deg_c) do { \
        *((addr) + 6) = (CsrUint8)((t_aux_deg_c) & 0xff); \
        *((addr) + 7) = (CsrUint8)((t_aux_deg_c) >> 8); } while (0)
#define CCP_AUX_TEMPERATURE_RSP_BYTE_SIZE (8)
#define CCP_AUX_TEMPERATURE_RSP_PACK(addr, v_ptat, v_bg, t_aux_deg_c) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((v_ptat) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((v_ptat) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((v_bg) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((v_bg) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((t_aux_deg_c) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((t_aux_deg_c) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_DEPENDENCY_START_REQ

  DESCRIPTION
    DIR FROM_CURATOR HEADER hydra_service/hydra_service.h Sent to provider
    when a START_CONFIRM would have been sent to the consumer except that the
    provider has indicated it has dependency services it needs to start
    before the service can finally be indicated to the consumer as available.
     This works around globserv's inability to handle more than one service
    start at once in a way that gives more flexibility than the autostart
    mechanism was designed for.

  MEMBERS
    stag   - Service tag for the service that has been started and is waiting
             for the provider's OK to be confirmed to the consumer.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceDependencyStartReq;

/* The following macros take CCP_SERVICE_DEPENDENCY_START_REQ *ccp_service_dependency_start_req_ptr or CsrUint8 *addr */
#define CCP_SERVICE_DEPENDENCY_START_REQ_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_DEPENDENCY_START_REQ_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_DEPENDENCY_START_REQ_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_DEPENDENCY_START_REQ_BYTE_SIZE (4)
#define CCP_SERVICE_DEPENDENCY_START_REQ_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_DEPENDENCY_START_CFM

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Sent to the Curator
    by a provider which requested leave to start up dependency services
    before the original service was notified to the conumer as started,
    indicating that it's now appropriate to send the consumer the START_CFM
    Note: in principle it would be possible to send additional IEs in this
    message for globserv to add in to those supplied in the original
    START_CONFIRM, but we don't need that at the time of writing, so for the
    sake of simplicity we'll leave it out

  MEMBERS
    stag   - Service tag for the service whose START_CFM can now be sent.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceDependencyStartCfm;

/* The following macros take CCP_SERVICE_DEPENDENCY_START_CFM *ccp_service_dependency_start_cfm_ptr or CsrUint8 *addr */
#define CCP_SERVICE_DEPENDENCY_START_CFM_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_DEPENDENCY_START_CFM_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_DEPENDENCY_START_CFM_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_DEPENDENCY_START_CFM_BYTE_SIZE (4)
#define CCP_SERVICE_DEPENDENCY_START_CFM_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_SERVICE_DEPENDENCY_START_FAILURE_CFM

  DESCRIPTION
    DIR TO_CURATOR HEADER hydra_service/hydra_service.h Sent to the Curator
    by a provider which requested leave to start up dependency services
    before the original service was notified to the consumer as started,
    indicating that something has gone wrong, and that globserv needs to
    abort the pending START_CFM

  MEMBERS
    stag   - Service tag for the service which should now be stopped and marked
             as failing.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpServiceDependencyStartFailureCfm;

/* The following macros take CCP_SERVICE_DEPENDENCY_START_FAILURE_CFM *ccp_service_dependency_start_failure_cfm_ptr or CsrUint8 *addr */
#define CCP_SERVICE_DEPENDENCY_START_FAILURE_CFM_STAG_BYTE_OFFSET (2)
#define CCP_SERVICE_DEPENDENCY_START_FAILURE_CFM_STAG_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_SERVICE_DEPENDENCY_START_FAILURE_CFM_STAG_SET(addr, stag) do { \
        *((addr) + 2) = (CsrUint8)((stag) & 0xff); \
        *((addr) + 3) = (CsrUint8)((stag) >> 8); } while (0)
#define CCP_SERVICE_DEPENDENCY_START_FAILURE_CFM_BYTE_SIZE (4)
#define CCP_SERVICE_DEPENDENCY_START_FAILURE_CFM_PACK(addr, stag) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((stag) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((stag) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_SDIO_ENABLE_FN_IND

  DESCRIPTION
    DIR BOTH Sent from curator to a sub system to indicate that the host has
    enabled its function. The curator expects a \c
    CCP_SIGNAL_ID_HOSTIO_SDIO_FN_READY_IND response from the sub system once
    it has initialised its own data structures (and particularly its to host
    scratch registers).

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostioSdioEnableFnInd;

/* The following macros take CCP_HOSTIO_SDIO_ENABLE_FN_IND *ccp_hostio_sdio_enable_fn_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_SDIO_ENABLE_FN_IND_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOSTIO_SDIO_DISABLE_FN_IND

  DESCRIPTION
    DIR BOTH Sent from the curator to a sub system to indicate that the host
    has disabled its sdio function. No response is expected.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostioSdioDisableFnInd;

/* The following macros take CCP_HOSTIO_SDIO_DISABLE_FN_IND *ccp_hostio_sdio_disable_fn_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_SDIO_DISABLE_FN_IND_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOSTIO_SDIO_FN_READY_IND

  DESCRIPTION
    DIR BOTH Sent by a sub system to the curator in response to the \c
    CCP_SIGNAL_ID_HOSTIO_SDIO_ENABLE_FN_IND message. The sub system sends
    this when its internal data structures and the to-host scratch registers
    have been initialised. The curator sets the sdio function ready bit on
    reception of this message.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostioSdioFnReadyInd;

/* The following macros take CCP_HOSTIO_SDIO_FN_READY_IND *ccp_hostio_sdio_fn_ready_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_SDIO_FN_READY_IND_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOSTIO_SDIO_FN_RUNNING_IND

  DESCRIPTION
    DIR BOTH Sent by the curator to a sub system to indicate when the running
    bit has been set. The sub system can use this as a cue for initiating
    transfers to the host.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostioSdioFnRunningInd;

/* The following macros take CCP_HOSTIO_SDIO_FN_RUNNING_IND *ccp_hostio_sdio_fn_running_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_SDIO_FN_RUNNING_IND_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOSTIO_SDIO_FIFO_ERROR_IND

  DESCRIPTION
    DIR TO_CURATOR Sent by a sub system to the curator to indicate that a
    fifo error interrupt has occurred. The curator reads the type of fifo
    error and returns it in the response hostio_sdio_fifo_error_rsp. It also
    clears the error.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostioSdioFifoErrorInd;

/* The following macros take CCP_HOSTIO_SDIO_FIFO_ERROR_IND *ccp_hostio_sdio_fifo_error_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_SDIO_FIFO_ERROR_IND_BYTE_SIZE (2)


/*******************************************************************************

  NAME
    CCP_HOSTIO_SDIO_FIFO_ERROR_RSP

  DESCRIPTION
    DIR FROM_CURATOR Sent by the curator to a sub system in response to the
    hostio_sdio_fifo_error_ind pdu to indicate the type of fifo error that
    has occurred.

  MEMBERS
    fifo_error - For Amber D00 and Waldo D00 this value has bits arranged the
                 same as the DEBUG_OUT1 signal from sdio_buffer.v shifted right
                 by 9 bits - i.e. fifo errors are in bits 0 to 3. For later
                 chips with B-106118 fixed the value here will be zero since the
                 subsystems can read the FIFO reason for themselves. In that
                 case this message is sent by the curator just in case the
                 subsystem needs to know when the FIFO error has been cleared.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpHostioSdioFifoErrorRsp;

/* The following macros take CCP_HOSTIO_SDIO_FIFO_ERROR_RSP *ccp_hostio_sdio_fifo_error_rsp_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_SDIO_FIFO_ERROR_RSP_FIFO_ERROR_BYTE_OFFSET (2)
#define CCP_HOSTIO_SDIO_FIFO_ERROR_RSP_FIFO_ERROR_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_SDIO_FIFO_ERROR_RSP_FIFO_ERROR_SET(addr, fifo_error) do { \
        *((addr) + 2) = (CsrUint8)((fifo_error) & 0xff); \
        *((addr) + 3) = (CsrUint8)((fifo_error) >> 8); } while (0)
#define CCP_HOSTIO_SDIO_FIFO_ERROR_RSP_BYTE_SIZE (4)
#define CCP_HOSTIO_SDIO_FIFO_ERROR_RSP_PACK(addr, fifo_error) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((fifo_error) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((fifo_error) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_NBCSP_CHANNEL_ALLOC_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem (possibly the Curator itself) to the
    Curator requesting that an NBCSP channel be allocated.

  MEMBERS
    reqid          - Request ID, generated by the requesting subsystem to
                     distinguish requests
    channel_id     - Channel ID, set to 0 when making an initial request
    subchannel_id  - Subchannel can be anything, really.  Not sure this should
                     be CAP's business.
    reliable       - Is the channel to be sequenced?
    use_crc        - Is the channel to use checksum?
    tx_winsize     - Window size for transmit (from subsystem's point of view)
    rx_winsize     - Window size for receive (from subsystem's point of view)
    tx_max_msgsize - Largest allowable transmitted message
    rx_max_msgsize - Largest receivable message

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpNbcspChannelAllocReq;

/* The following macros take CCP_NBCSP_CHANNEL_ALLOC_REQ *ccp_nbcsp_channel_alloc_req_ptr or CsrUint8 *addr */
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_REQID_BYTE_OFFSET (2)
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_REQID_GET(addr) (((*((addr) + 2) & 0xf)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_REQID_SET(addr, reqid) (*((addr) + 2) =  \
                                                                (CsrUint8)((*((addr) + 2) & ~0xf) | (((reqid)) & 0xf)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_CHANNEL_ID_GET(addr) (((*((addr) + 2) & 0xf0) >> 4))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_CHANNEL_ID_SET(addr, channel_id) (*((addr) + 2) =  \
                                                                          (CsrUint8)((*((addr) + 2) & ~0xf0) | (((channel_id) << 4) & 0xf0)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_SUBCHANNEL_ID_BYTE_OFFSET (3)
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_SUBCHANNEL_ID_GET(addr) ((((*((addr) + 3) & 0xff)) |  \
                                                              ((*((addr) + 4) & 0xf) << (8 - 0))))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_SUBCHANNEL_ID_SET(addr, subchannel_id) do { \
        *((addr) + 3) = (CsrUint8)((*((addr) + 3) & ~0xff) | (((subchannel_id)) & 0xff)); \
        *((addr) + 4) = (CsrUint8)((*((addr) + 4) & ~0xf) | (((subchannel_id) >> (8 - 0)) & 0xf)); } while (0)
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_RELIABLE_GET(addr) (((*((addr) + 4) & 0x10) >> 4))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_RELIABLE_SET(addr, reliable) (*((addr) + 4) =  \
                                                                      (CsrUint8)((*((addr) + 4) & ~0x10) | (((reliable) << 4) & 0x10)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_USE_CRC_GET(addr) (((*((addr) + 4) & 0x20) >> 5))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_USE_CRC_SET(addr, use_crc) (*((addr) + 4) =  \
                                                                    (CsrUint8)((*((addr) + 4) & ~0x20) | (((use_crc) << 5) & 0x20)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_TX_WINSIZE_GET(addr) (((*((addr) + 4) & 0xc0) >> 6))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_TX_WINSIZE_SET(addr, tx_winsize) (*((addr) + 4) =  \
                                                                          (CsrUint8)((*((addr) + 4) & ~0xc0) | (((tx_winsize) << 6) & 0xc0)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_RX_WINSIZE_BYTE_OFFSET (5)
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_RX_WINSIZE_GET(addr) (((*((addr) + 5) & 0x3)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_RX_WINSIZE_SET(addr, rx_winsize) (*((addr) + 5) =  \
                                                                          (CsrUint8)((*((addr) + 5) & ~0x3) | (((rx_winsize)) & 0x3)))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_TX_MAX_MSGSIZE_GET(addr) ((((*((addr) + 5) & 0xfc) >> 2) |  \
                                                               ((*((addr) + 6) & 0x1f) << (8 - 2))))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_TX_MAX_MSGSIZE_SET(addr, tx_max_msgsize) do { \
        *((addr) + 5) = (CsrUint8)((*((addr) + 5) & ~0xfc) | (((tx_max_msgsize) << 2) & 0xfc)); \
        *((addr) + 6) = (CsrUint8)((*((addr) + 6) & ~0x1f) | (((tx_max_msgsize) >> (8 - 2)) & 0x1f)); } while (0)
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_RX_MAX_MSGSIZE_GET(addr) ((((*((addr) + 6) & 0xe0) >> 5) |  \
                                                               ((*((addr) + 7) & 0xff) << (8 - 5))))
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_RX_MAX_MSGSIZE_SET(addr, rx_max_msgsize) do { \
        *((addr) + 6) = (CsrUint8)((*((addr) + 6) & ~0xe0) | (((rx_max_msgsize) << 5) & 0xe0)); \
        *((addr) + 7) = (CsrUint8)((*((addr) + 7) & ~0xff) | (((rx_max_msgsize) >> (8 - 5)) & 0xff)); } while (0)
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_BYTE_SIZE (8)
#define CCP_NBCSP_CHANNEL_ALLOC_REQ_PACK(addr, reqid, channel_id, subchannel_id, reliable, use_crc, tx_winsize, rx_winsize, tx_max_msgsize, rx_max_msgsize) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((reqid)) & 0xf) | \
                                   (CsrUint8)(((channel_id) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)((CsrUint8)(((subchannel_id)) & 0xff)); \
        *((addr) + 4) = (CsrUint8)((((subchannel_id) >> (8 - 0)) & 0xf) | \
                                   (CsrUint8)(((reliable) << 4) & 0x10) | \
                                   (CsrUint8)(((use_crc) << 5) & 0x20) | \
                                   (CsrUint8)(((tx_winsize) << 6) & 0xc0)); \
        *((addr) + 5) = (CsrUint8)((CsrUint8)(((rx_winsize)) & 0x3) | \
                                   (CsrUint8)(((tx_max_msgsize) << 2) & 0xfc)); \
        *((addr) + 6) = (CsrUint8)((((tx_max_msgsize) >> (8 - 2)) & 0x1f) | \
                                   (CsrUint8)(((rx_max_msgsize) << 5) & 0xe0)); \
        *((addr) + 7) = (CsrUint8)((((rx_max_msgsize) >> (8 - 5)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_NBCSP_CHANNEL_ALLOC_RSP

  DESCRIPTION
    DIR FROM_CURATOR Sent to a subsystem (possibly the Curator itself) by the
    Curator indicating whether an NBCSP channel was allocated or not.

  MEMBERS
    reqid         - Request ID, generated by the requesting subsystem to
                    distinguish requests
    channel_id    - Channel ID, assigned by the Curator CAP layer
    subchannel_id - Subchannel can be anything, really.  Not sure this should be
                    CAP's business.
    allocated     - Whether the channel was allocated or not

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[5];
} CsrCcpNbcspChannelAllocRsp;

/* The following macros take CCP_NBCSP_CHANNEL_ALLOC_RSP *ccp_nbcsp_channel_alloc_rsp_ptr or CsrUint8 *addr */
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_REQID_BYTE_OFFSET (2)
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_REQID_GET(addr) (((*((addr) + 2) & 0xf)))
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_REQID_SET(addr, reqid) (*((addr) + 2) =  \
                                                                (CsrUint8)((*((addr) + 2) & ~0xf) | (((reqid)) & 0xf)))
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_CHANNEL_ID_GET(addr) (((*((addr) + 2) & 0xf0) >> 4))
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_CHANNEL_ID_SET(addr, channel_id) (*((addr) + 2) =  \
                                                                          (CsrUint8)((*((addr) + 2) & ~0xf0) | (((channel_id) << 4) & 0xf0)))
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_SUBCHANNEL_ID_BYTE_OFFSET (3)
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_SUBCHANNEL_ID_GET(addr) ((((*((addr) + 3) & 0xff)) |  \
                                                              ((*((addr) + 4) & 0xf) << (8 - 0))))
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_SUBCHANNEL_ID_SET(addr, subchannel_id) do { \
        *((addr) + 3) = (CsrUint8)((*((addr) + 3) & ~0xff) | (((subchannel_id)) & 0xff)); \
        *((addr) + 4) = (CsrUint8)((*((addr) + 4) & ~0xf) | (((subchannel_id) >> (8 - 0)) & 0xf)); } while (0)
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_ALLOCATED_GET(addr) (((*((addr) + 4) & 0x10) >> 4))
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_ALLOCATED_SET(addr, allocated) (*((addr) + 4) =  \
                                                                        (CsrUint8)((*((addr) + 4) & ~0x10) | (((allocated) << 4) & 0x10)))
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_BYTE_SIZE (5)
#define CCP_NBCSP_CHANNEL_ALLOC_RSP_PACK(addr, reqid, channel_id, subchannel_id, allocated) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((reqid)) & 0xf) | \
                                   (CsrUint8)(((channel_id) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)((CsrUint8)(((subchannel_id)) & 0xff)); \
        *((addr) + 4) = (CsrUint8)((((subchannel_id) >> (8 - 0)) & 0xf) | \
                                   (CsrUint8)(((allocated) << 4) & 0x10)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_NBCSP_CHANNEL_REFINE_RSP

  DESCRIPTION
    DIR FROM_CURATOR Sent to a subsystem (possibly the Curator itself) by the
    Curator to pass on the host's request for refinements to the channel
    parameters.

  MEMBERS
    reqid          - Request ID, generated by the requesting subsystem to
                     distinguish requests
    channel_id     - Channel ID
    subchannel_id  - Subchannel can be anything, really.  Not sure this should
                     be CAP's business.
    reliable       - Is the channel to be sequenced?
    use_crc        - Is the channel to use checksum?
    tx_winsize     - Window size for transmit (from subsystem's point of view)
    rx_winsize     - Window size for receive (from subsystem's point of view)
    tx_max_msgsize - Largest allowable transmitted message
    rx_max_msgsize - Largest receivable message

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[8];
} CsrCcpNbcspChannelRefineRsp;

/* The following macros take CCP_NBCSP_CHANNEL_REFINE_RSP *ccp_nbcsp_channel_refine_rsp_ptr or CsrUint8 *addr */
#define CCP_NBCSP_CHANNEL_REFINE_RSP_REQID_BYTE_OFFSET (2)
#define CCP_NBCSP_CHANNEL_REFINE_RSP_REQID_GET(addr) (((*((addr) + 2) & 0xf)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_REQID_SET(addr, reqid) (*((addr) + 2) =  \
                                                                 (CsrUint8)((*((addr) + 2) & ~0xf) | (((reqid)) & 0xf)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_CHANNEL_ID_GET(addr) (((*((addr) + 2) & 0xf0) >> 4))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_CHANNEL_ID_SET(addr, channel_id) (*((addr) + 2) =  \
                                                                           (CsrUint8)((*((addr) + 2) & ~0xf0) | (((channel_id) << 4) & 0xf0)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_SUBCHANNEL_ID_BYTE_OFFSET (3)
#define CCP_NBCSP_CHANNEL_REFINE_RSP_SUBCHANNEL_ID_GET(addr) ((((*((addr) + 3) & 0xff)) |  \
                                                               ((*((addr) + 4) & 0xf) << (8 - 0))))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_SUBCHANNEL_ID_SET(addr, subchannel_id) do { \
        *((addr) + 3) = (CsrUint8)((*((addr) + 3) & ~0xff) | (((subchannel_id)) & 0xff)); \
        *((addr) + 4) = (CsrUint8)((*((addr) + 4) & ~0xf) | (((subchannel_id) >> (8 - 0)) & 0xf)); } while (0)
#define CCP_NBCSP_CHANNEL_REFINE_RSP_RELIABLE_GET(addr) (((*((addr) + 4) & 0x10) >> 4))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_RELIABLE_SET(addr, reliable) (*((addr) + 4) =  \
                                                                       (CsrUint8)((*((addr) + 4) & ~0x10) | (((reliable) << 4) & 0x10)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_USE_CRC_GET(addr) (((*((addr) + 4) & 0x20) >> 5))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_USE_CRC_SET(addr, use_crc) (*((addr) + 4) =  \
                                                                     (CsrUint8)((*((addr) + 4) & ~0x20) | (((use_crc) << 5) & 0x20)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_TX_WINSIZE_GET(addr) (((*((addr) + 4) & 0xc0) >> 6))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_TX_WINSIZE_SET(addr, tx_winsize) (*((addr) + 4) =  \
                                                                           (CsrUint8)((*((addr) + 4) & ~0xc0) | (((tx_winsize) << 6) & 0xc0)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_RX_WINSIZE_BYTE_OFFSET (5)
#define CCP_NBCSP_CHANNEL_REFINE_RSP_RX_WINSIZE_GET(addr) (((*((addr) + 5) & 0x3)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_RX_WINSIZE_SET(addr, rx_winsize) (*((addr) + 5) =  \
                                                                           (CsrUint8)((*((addr) + 5) & ~0x3) | (((rx_winsize)) & 0x3)))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_TX_MAX_MSGSIZE_GET(addr) ((((*((addr) + 5) & 0xfc) >> 2) |  \
                                                                ((*((addr) + 6) & 0x1f) << (8 - 2))))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_TX_MAX_MSGSIZE_SET(addr, tx_max_msgsize) do { \
        *((addr) + 5) = (CsrUint8)((*((addr) + 5) & ~0xfc) | (((tx_max_msgsize) << 2) & 0xfc)); \
        *((addr) + 6) = (CsrUint8)((*((addr) + 6) & ~0x1f) | (((tx_max_msgsize) >> (8 - 2)) & 0x1f)); } while (0)
#define CCP_NBCSP_CHANNEL_REFINE_RSP_RX_MAX_MSGSIZE_GET(addr) ((((*((addr) + 6) & 0xe0) >> 5) |  \
                                                                ((*((addr) + 7) & 0xff) << (8 - 5))))
#define CCP_NBCSP_CHANNEL_REFINE_RSP_RX_MAX_MSGSIZE_SET(addr, rx_max_msgsize) do { \
        *((addr) + 6) = (CsrUint8)((*((addr) + 6) & ~0xe0) | (((rx_max_msgsize) << 5) & 0xe0)); \
        *((addr) + 7) = (CsrUint8)((*((addr) + 7) & ~0xff) | (((rx_max_msgsize) >> (8 - 5)) & 0xff)); } while (0)
#define CCP_NBCSP_CHANNEL_REFINE_RSP_BYTE_SIZE (8)
#define CCP_NBCSP_CHANNEL_REFINE_RSP_PACK(addr, reqid, channel_id, subchannel_id, reliable, use_crc, tx_winsize, rx_winsize, tx_max_msgsize, rx_max_msgsize) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((reqid)) & 0xf) | \
                                   (CsrUint8)(((channel_id) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)((CsrUint8)(((subchannel_id)) & 0xff)); \
        *((addr) + 4) = (CsrUint8)((((subchannel_id) >> (8 - 0)) & 0xf) | \
                                   (CsrUint8)(((reliable) << 4) & 0x10) | \
                                   (CsrUint8)(((use_crc) << 5) & 0x20) | \
                                   (CsrUint8)(((tx_winsize) << 6) & 0xc0)); \
        *((addr) + 5) = (CsrUint8)((CsrUint8)(((rx_winsize)) & 0x3) | \
                                   (CsrUint8)(((tx_max_msgsize) << 2) & 0xfc)); \
        *((addr) + 6) = (CsrUint8)((((tx_max_msgsize) >> (8 - 2)) & 0x1f) | \
                                   (CsrUint8)(((rx_max_msgsize) << 5) & 0xe0)); \
        *((addr) + 7) = (CsrUint8)((((rx_max_msgsize) >> (8 - 5)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_NBCSP_CHANNEL_DEALLOC_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem (possibly the Curator itself) to the
    Curator requesting that an open NBCSP channel be deallocated. There is no
    corresponding response because this will always succeed and the
    requesting subsystem can assume the channel is deallocated immediately.

  MEMBERS
    channel_id    - Channel ID
    subchannel_id - Subchannel can be anything, really.  Not sure this should be
                    CAP's business.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpNbcspChannelDeallocReq;

/* The following macros take CCP_NBCSP_CHANNEL_DEALLOC_REQ *ccp_nbcsp_channel_dealloc_req_ptr or CsrUint8 *addr */
#define CCP_NBCSP_CHANNEL_DEALLOC_REQ_CHANNEL_ID_BYTE_OFFSET (2)
#define CCP_NBCSP_CHANNEL_DEALLOC_REQ_CHANNEL_ID_GET(addr) (((*((addr) + 2) & 0xf)))
#define CCP_NBCSP_CHANNEL_DEALLOC_REQ_CHANNEL_ID_SET(addr, channel_id) (*((addr) + 2) =  \
                                                                            (CsrUint8)((*((addr) + 2) & ~0xf) | (((channel_id)) & 0xf)))
#define CCP_NBCSP_CHANNEL_DEALLOC_REQ_SUBCHANNEL_ID_GET(addr) ((((*((addr) + 2) & 0xf0) >> 4) |  \
                                                                ((*((addr) + 3) & 0xff) << (8 - 4))))
#define CCP_NBCSP_CHANNEL_DEALLOC_REQ_SUBCHANNEL_ID_SET(addr, subchannel_id) do { \
        *((addr) + 2) = (CsrUint8)((*((addr) + 2) & ~0xf0) | (((subchannel_id) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)((*((addr) + 3) & ~0xff) | (((subchannel_id) >> (8 - 4)) & 0xff)); } while (0)
#define CCP_NBCSP_CHANNEL_DEALLOC_REQ_BYTE_SIZE (4)
#define CCP_NBCSP_CHANNEL_DEALLOC_REQ_PACK(addr, channel_id, subchannel_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)(((channel_id)) & 0xf) | \
                                   (CsrUint8)(((subchannel_id) << 4) & 0xf0)); \
        *((addr) + 3) = (CsrUint8)((((subchannel_id) >> (8 - 4)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_ATTACH_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to request attachment of a USB device.
    CCP_HOSTIO_USB_ATTACH_RSP indicates whether the attachment was successful
    or not.  The subsystem sends a home-made device ID that is a temporary
    identifier until a port is allocated.

  MEMBERS
    device_id - Temporary request identifier; won't be referred to again once
                the port_is made available by response.

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpHostioUsbAttachReq;

/* The following macros take CCP_HOSTIO_USB_ATTACH_REQ *ccp_hostio_usb_attach_req_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_ATTACH_REQ_DEVICE_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_ATTACH_REQ_DEVICE_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_ATTACH_REQ_DEVICE_ID_SET(addr, device_id) do { \
        *((addr) + 2) = (CsrUint8)((device_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((device_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_ATTACH_REQ_BYTE_SIZE (4)
#define CCP_HOSTIO_USB_ATTACH_REQ_PACK(addr, device_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((device_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((device_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_ATTACH_RSP

  DESCRIPTION
    DIR FROM_CURATOR Sent by a subsystem in response to a request for
    attachment of a device. If successful, the port field contains the portID
    the device is attached to.  This is the identifier by which all future
    hub messages will be parametrised. If unsuccessful, it contains 0.

  MEMBERS
    device_id - Temporary request identifier; won't be referred to again now
                that the port_id is available
    port_id   - Port number: (0 => couldn't attach)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[6];
} CsrCcpHostioUsbAttachRsp;

/* The following macros take CCP_HOSTIO_USB_ATTACH_RSP *ccp_hostio_usb_attach_rsp_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_ATTACH_RSP_DEVICE_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_ATTACH_RSP_DEVICE_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_ATTACH_RSP_DEVICE_ID_SET(addr, device_id) do { \
        *((addr) + 2) = (CsrUint8)((device_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((device_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_ATTACH_RSP_PORT_ID_BYTE_OFFSET (4)
#define CCP_HOSTIO_USB_ATTACH_RSP_PORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_HOSTIO_USB_ATTACH_RSP_PORT_ID_SET(addr, port_id) do { \
        *((addr) + 4) = (CsrUint8)((port_id) & 0xff); \
        *((addr) + 5) = (CsrUint8)((port_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_ATTACH_RSP_BYTE_SIZE (6)
#define CCP_HOSTIO_USB_ATTACH_RSP_PACK(addr, device_id, port_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((device_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((device_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((port_id) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((port_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_DETACH_IND

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to indicate that it is detaching the
    device on the given port.  There is no need for a response; the subsystem
    can start ignoring the USB bus as soon as it likes.

  MEMBERS
    port_id - Port number: (0 => invalid)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpHostioUsbDetachInd;

/* The following macros take CCP_HOSTIO_USB_DETACH_IND *ccp_hostio_usb_detach_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_DETACH_IND_PORT_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_DETACH_IND_PORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_DETACH_IND_PORT_ID_SET(addr, port_id) do { \
        *((addr) + 2) = (CsrUint8)((port_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((port_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_DETACH_IND_BYTE_SIZE (4)
#define CCP_HOSTIO_USB_DETACH_IND_PACK(addr, port_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((port_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((port_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_ENDPOINT_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to request a certain number of in and
    out endpoints. Note that we use the USB standard's meaning of "in" and
    "out", i.e. from the host's point of view.

  MEMBERS
    port_id              - Port number: (0 => invalid)
    allocate_control_eps - Whether to allocate a control endpoints pair
    num_out_eps          - Required number of out endpoints
    num_in_eps           - Required number of in endpoints

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[10];
} CsrCcpHostioUsbEndpointReq;

/* The following macros take CCP_HOSTIO_USB_ENDPOINT_REQ *ccp_hostio_usb_endpoint_req_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_ENDPOINT_REQ_PORT_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_PORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_ENDPOINT_REQ_PORT_ID_SET(addr, port_id) do { \
        *((addr) + 2) = (CsrUint8)((port_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((port_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_ALLOCATE_CONTROL_EPS_BYTE_OFFSET (4)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_ALLOCATE_CONTROL_EPS_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_HOSTIO_USB_ENDPOINT_REQ_ALLOCATE_CONTROL_EPS_SET(addr, allocate_control_eps) do { \
        *((addr) + 4) = (CsrUint8)((allocate_control_eps) & 0xff); \
        *((addr) + 5) = (CsrUint8)((allocate_control_eps) >> 8); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_NUM_OUT_EPS_BYTE_OFFSET (6)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_NUM_OUT_EPS_GET(addr)  \
    (((CsrUint16)(*((addr) + 6)) | \
      ((CsrUint16)(*((addr) + 7)) << 8)))
#define CCP_HOSTIO_USB_ENDPOINT_REQ_NUM_OUT_EPS_SET(addr, num_out_eps) do { \
        *((addr) + 6) = (CsrUint8)((num_out_eps) & 0xff); \
        *((addr) + 7) = (CsrUint8)((num_out_eps) >> 8); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_NUM_IN_EPS_BYTE_OFFSET (8)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_NUM_IN_EPS_GET(addr)  \
    (((CsrUint16)(*((addr) + 8)) | \
      ((CsrUint16)(*((addr) + 8 + 1)) << 8)))
#define CCP_HOSTIO_USB_ENDPOINT_REQ_NUM_IN_EPS_SET(addr, num_in_eps) do { \
        *((addr) + 8) = (CsrUint8)((num_in_eps) & 0xff); \
        *((addr) + 8 + 1) = (CsrUint8)((num_in_eps) >> 8); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_BYTE_SIZE (10)
#define CCP_HOSTIO_USB_ENDPOINT_REQ_PACK(addr, port_id, allocate_control_eps, num_out_eps, num_in_eps) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((port_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((port_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((allocate_control_eps) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((allocate_control_eps) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((num_out_eps) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((num_out_eps) >> 8)); \
        *((addr) + 8) = (CsrUint8)((CsrUint8)((num_in_eps) & 0xff)); \
        *((addr) + 8 + 1) = (CsrUint8)(((num_in_eps) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_ENDPOINT_RSP

  DESCRIPTION
    DIR FROM_CURATOR Sent by the Curator to indicate to a subsystem the
    endpoints it has been allocated.  This may not be as many as requested;
    it's up to the recipient to decide whether it can live with that.  If
    not, it should send a DETACH_IND. There are 32 endpoints of each type in
    the Hydra USB block, so we use bitmaps to indicate which have been
    allocated

  MEMBERS
    port_id               - Port number: (0 => invalid)
    allocated_control_eps - Indicates that a control endpoints pair has been
                            allocated
    out_ep_bitmap         - Bitmap of assigned out endpoints
    in_ep_bitmap          - Bitmap of assigned in endpoints

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[14];
} CsrCcpHostioUsbEndpointRsp;

/* The following macros take CCP_HOSTIO_USB_ENDPOINT_RSP *ccp_hostio_usb_endpoint_rsp_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_ENDPOINT_RSP_PORT_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_PORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_ENDPOINT_RSP_PORT_ID_SET(addr, port_id) do { \
        *((addr) + 2) = (CsrUint8)((port_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((port_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_ALLOCATED_CONTROL_EPS_BYTE_OFFSET (4)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_ALLOCATED_CONTROL_EPS_GET(addr)  \
    (((CsrUint16)(*((addr) + 4)) | \
      ((CsrUint16)(*((addr) + 5)) << 8)))
#define CCP_HOSTIO_USB_ENDPOINT_RSP_ALLOCATED_CONTROL_EPS_SET(addr, allocated_control_eps) do { \
        *((addr) + 4) = (CsrUint8)((allocated_control_eps) & 0xff); \
        *((addr) + 5) = (CsrUint8)((allocated_control_eps) >> 8); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_OUT_EP_BITMAP_BYTE_OFFSET (6)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_OUT_EP_BITMAP_GET(addr)  \
    (((CsrUint32)(*((addr) + 6)) | \
      ((CsrUint32)(*((addr) + 7)) << 8) | \
      ((CsrUint32)(*((addr) + 6 + 2)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 6 + 3)) << (3 * 8))))
#define CCP_HOSTIO_USB_ENDPOINT_RSP_OUT_EP_BITMAP_SET(addr, out_ep_bitmap) do { \
        *((addr) + 6) = (CsrUint8)((out_ep_bitmap) & 0xff); \
        *((addr) + 7) = (CsrUint8)(((out_ep_bitmap) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((out_ep_bitmap) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)(((out_ep_bitmap) >> (3 * 8)) & 0xff); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_IN_EP_BITMAP_BYTE_OFFSET (10)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_IN_EP_BITMAP_GET(addr)  \
    (((CsrUint32)(*((addr) + 10)) | \
      ((CsrUint32)(*((addr) + 11)) << 8) | \
      ((CsrUint32)(*((addr) + 12)) << (2 * 8)) | \
      ((CsrUint32)(*((addr) + 13)) << (3 * 8))))
#define CCP_HOSTIO_USB_ENDPOINT_RSP_IN_EP_BITMAP_SET(addr, in_ep_bitmap) do { \
        *((addr) + 10) = (CsrUint8)((in_ep_bitmap) & 0xff); \
        *((addr) + 11) = (CsrUint8)(((in_ep_bitmap) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((in_ep_bitmap) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)(((in_ep_bitmap) >> (3 * 8)) & 0xff); } while (0)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_BYTE_SIZE (14)
#define CCP_HOSTIO_USB_ENDPOINT_RSP_PACK(addr, port_id, allocated_control_eps, out_ep_bitmap, in_ep_bitmap) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((port_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((port_id) >> 8)); \
        *((addr) + 4) = (CsrUint8)((CsrUint8)((allocated_control_eps) & 0xff)); \
        *((addr) + 5) = (CsrUint8)(((allocated_control_eps) >> 8)); \
        *((addr) + 6) = (CsrUint8)((CsrUint8)((out_ep_bitmap) & 0xff)); \
        *((addr) + 7) = (CsrUint8)(((out_ep_bitmap) >> 8) & 0xff); \
        *((addr) + 6 + 2) = (CsrUint8)(((out_ep_bitmap) >> (2 * 8)) & 0xff); \
        *((addr) + 6 + 3) = (CsrUint8)((((out_ep_bitmap) >> (3 * 8)) & 0xff)); \
        *((addr) + 10) = (CsrUint8)((CsrUint8)((in_ep_bitmap) & 0xff)); \
        *((addr) + 11) = (CsrUint8)(((in_ep_bitmap) >> 8) & 0xff); \
        *((addr) + 12) = (CsrUint8)(((in_ep_bitmap) >> (2 * 8)) & 0xff); \
        *((addr) + 13) = (CsrUint8)((((in_ep_bitmap) >> (3 * 8)) & 0xff)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_RESET_IND

  DESCRIPTION
    DIR FROM_CURATOR Sent by the Curator to indicate to a subsystem that a
    reset event has been seen on the bus (if port_id is 0) or a selective
    reset has been requested by the host (if port_id is non-zero)

  MEMBERS
    port_id - Port number (0 => all ports)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpHostioUsbResetInd;

/* The following macros take CCP_HOSTIO_USB_RESET_IND *ccp_hostio_usb_reset_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_RESET_IND_PORT_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_RESET_IND_PORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_RESET_IND_PORT_ID_SET(addr, port_id) do { \
        *((addr) + 2) = (CsrUint8)((port_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((port_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_RESET_IND_BYTE_SIZE (4)
#define CCP_HOSTIO_USB_RESET_IND_PACK(addr, port_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((port_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((port_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_SUSPEND_IND

  DESCRIPTION
    DIR FROM_CURATOR Sent by the Curator to indicate to a subsystem that a
    suspend event has been seen on the bus (if port_id is 0) or a selective
    suspend has been requested by the host (if port_id is non-zero)

  MEMBERS
    port_id - Port number (0 => all ports)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpHostioUsbSuspendInd;

/* The following macros take CCP_HOSTIO_USB_SUSPEND_IND *ccp_hostio_usb_suspend_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_SUSPEND_IND_PORT_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_SUSPEND_IND_PORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_SUSPEND_IND_PORT_ID_SET(addr, port_id) do { \
        *((addr) + 2) = (CsrUint8)((port_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((port_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_SUSPEND_IND_BYTE_SIZE (4)
#define CCP_HOSTIO_USB_SUSPEND_IND_PACK(addr, port_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((port_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((port_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_RESUME_IND

  DESCRIPTION
    DIR FROM_CURATOR Sent by the Curator to indicate to a subsystem that a
    resume event has been seen on the bus (if port_id is 0) or a selective
    resume has been requested by the host (if port_id is non-zero)

  MEMBERS
    port_id - Port number (0 => all ports)

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[4];
} CsrCcpHostioUsbResumeInd;

/* The following macros take CCP_HOSTIO_USB_RESUME_IND *ccp_hostio_usb_resume_ind_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_RESUME_IND_PORT_ID_BYTE_OFFSET (2)
#define CCP_HOSTIO_USB_RESUME_IND_PORT_ID_GET(addr)  \
    (((CsrUint16)(*((addr) + 2)) | \
      ((CsrUint16)(*((addr) + 3)) << 8)))
#define CCP_HOSTIO_USB_RESUME_IND_PORT_ID_SET(addr, port_id) do { \
        *((addr) + 2) = (CsrUint8)((port_id) & 0xff); \
        *((addr) + 3) = (CsrUint8)((port_id) >> 8); } while (0)
#define CCP_HOSTIO_USB_RESUME_IND_BYTE_SIZE (4)
#define CCP_HOSTIO_USB_RESUME_IND_PACK(addr, port_id) \
    do { \
        *((addr) + 2) = (CsrUint8)((CsrUint8)((port_id) & 0xff)); \
        *((addr) + 3) = (CsrUint8)(((port_id) >> 8)); \
    } while (0)


/*******************************************************************************

  NAME
    CCP_HOSTIO_USB_RESUME_REQ

  DESCRIPTION
    DIR TO_CURATOR Sent by a subsystem to indicate that it is asserting
    remote wakeup. It doesn't matter which device is asserting wakeup; the
    hub will send RESUME_INDs to everybody. In reality it's likely this
    signal won't be used because remote wakeup will be handled by a different
    on-chip mechanism.  However, we add this in now for completeness.

  MEMBERS

*******************************************************************************/
typedef struct
{
    CsrUint8 _data[2];
} CsrCcpHostioUsbResumeReq;

/* The following macros take CCP_HOSTIO_USB_RESUME_REQ *ccp_hostio_usb_resume_req_ptr or CsrUint8 *addr */
#define CCP_HOSTIO_USB_RESUME_REQ_BYTE_SIZE (2)


#ifdef __cplusplus
}
#endif

#endif /* CCP_PRIM_H__ */
