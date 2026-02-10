/*
 * Hydra driver -- service driver API (basic types).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
#ifndef HYDRA_TYPES_H
#define HYDRA_TYPES_H

/**
 * @addtogroup service_driver
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Direction of a queue.
 *
 * A queue pair (struct hydra_q_pair) can transfer mbufs in both
 * directions.
 *
 * - To the host (drivers) from the chip (to-host).
 * - From the host (drivers) to the chip (from-host).
 */
enum hydra_q_dir {
	HYDRA_Q_FROM_HOST = 0, /**< To-host. */
	HYDRA_Q_TO_HOST   = 1  /**< From-host. */
};

/**
 * Service classes.
 *
 * This service class is used to match drivers to services.  The
 * (drivers') service class uses the class \e and index fields from
 * the CCP service record.
 *
 * @see hydra_service_record_to_class().
 */
enum hydra_service_class {
	HYDRA_SERVICE_CLASS_MISC   = 0x0000,    /* CCP_SERVICE_CLASS_MISC << 8      */
	HYDRA_SERVICE_CLASS_BLUETOOTH = 0x0100, /* CCP_SERVICE_CLASS_BLUETOOTH << 8 */
	HYDRA_SERVICE_CLASS_WLAN      = 0x0200, /* CCP_SERVICE_CLASS_WLAN << 8      */
	HYDRA_SERVICE_CLASS_GNSS      = 0x0300, /* CCP_SERVICE_CLASS_GNSS << 8      */
	HYDRA_SERVICE_CLASS_NFC       = 0x0400, /* CCP_SERVICE_CLASS_NFC << 8       */
	HYDRA_SERVICE_CLASS_AUDIO     = 0x0500, /* CCP_SERVICE_CLASS_AUDIO << 8     */
	HYDRA_SERVICE_CLASS_KALIMBA   = 0x0600, /* CCP_SERVICE_CLASS_KALIMBA << 8   */
	HYDRA_SERVICE_CLASS_ARM       = 0x0700, /* CCP_SERVICE_CLASS_ARM << 8       */
	HYDRA_SERVICE_CLASS_CURATOR   = 0xFF00  /* Defined only for HOST             */
};

enum hydra_conid {
	CONID_DEFAULT = 0x0000,

	CONID_BLUETOOTH_HCI_CMD_EVT = 0x1000,
	CONID_BLUETOOTH_HCI_ACL     = 0x2000,
	CONID_BLUETOOTH_HCI_SCO     = 0x3000,
	CONID_BLUETOOTH_HCI_VENDOR  = 0x4000,
	CONID_BLUETOOTH_HCI_BCCMD   = 0x0002,
	CONID_BLUETOOTH_HCI_HQ      = 0x0003,
	CONID_BLUETOOTH_HCI_DM      = 0x0004,
	CONID_BLUETOOTH_HCI_L2CAP   = 0x0008,
	CONID_BLUETOOTH_HCI_RFCOMM  = 0x0009,
	CONID_BLUETOOTH_HCI_SDP     = 0x000A,
	CONID_BLUETOOTH_HCI_DFU     = 0x000C,
	CONID_BLUETOOTH_HCI_VM      = 0x000D
};

#define CONID_BLUETOOTH_HCI_TYPE(conid) ((conid) & 0x7000)
#define CONID_BLUETOOTH_HCI_ALT 0x8000

#ifdef __cplusplus
}
#endif

/* size_t format specifier for windows is "I" and size_t format specifier for Linux is "z" */
#ifndef _WIN32
#define PR_SIZET "z"
#else
#define PR_SIZET "I"
#endif

/*@}*/

#endif /* #ifndef HYDRA_TYPES_H */
