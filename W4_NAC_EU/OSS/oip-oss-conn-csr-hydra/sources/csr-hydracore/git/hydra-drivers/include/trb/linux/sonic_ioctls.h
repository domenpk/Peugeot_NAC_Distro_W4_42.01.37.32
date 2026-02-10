/*
 * PCIe TrB file operations header file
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
#ifndef __SONIC_IOCTLS_H
#define __SONIC_IOCTLS_H

/* The below structure for sending encapsulated command and getting the response */
struct sonic_encap_cmd_resp
{
        unsigned int len; /* valid length of the buffer */
        void *buf; /* actual buffer */
};

/* Structure for sending ENCAPSULATED_COMMAND & getting ENCAPSULATED_RESPONSE to & from control endpoint 0 */

#define USB_TRB_MAGIC                                '#'    /* 35 */
#define IOCTL_START_USB_TRB_STREAMING                _IOWR(USB_TRB_MAGIC, 0x0043, int)
#define IOCTL_STOP_USB_TRB_STREAMING                 _IOWR(USB_TRB_MAGIC, 0x0044, int)
#define IOCTL_PRINT_BUFFER_STATUS                    _IOWR(USB_TRB_MAGIC, 0x0045, int)
#define IOCTL_TRB_DRIVER_SYNC_READ_TEST              _IOWR(USB_TRB_MAGIC, 0x0046, int)
#define IOCTL_TRB_DRIVER_BUF_READ_TEST               _IOWR(USB_TRB_MAGIC, 0x0047, int)
#define IOCTL_USBTRB_REGISTER_LOGGER                 _IOWR(USB_TRB_MAGIC, 0x0048, int)
#define IOCTL_USBTRB_UNREGISTER_LOGGER               _IOWR(USB_TRB_MAGIC, 0x0049, int)
#define IOCTL_USBTRB_SEND_ENCAPSULATED_COMMAND       _IOW(USB_TRB_MAGIC, 0x004A, struct sonic_encap_cmd_resp *)
#define IOCTL_USBTRB_GET_ENCAPSULATED_RESPONSE       _IOR(USB_TRB_MAGIC, 0x004B, struct sonic_encap_cmd_resp *)

#endif
