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
#ifndef __QUICKSILVER_IOCTLS_H
#define __QUICKSILVER_IOCTLS_H



struct pcietrb_ioctl_reg {
        unsigned int offset;//Quick Silver BAR Register offset (input)
        unsigned int val;//Quick Silver BAR Register value (output)
        unsigned char bar_number;//0 for BAR0 and 2 for BAR2
};

struct pcietrb_block_io
{
        unsigned char *tx_buf; // pointer to the Tx buffer
        unsigned char *rx_buf; // pointer to the Rx buffer
        unsigned int buf_len;  // Buffer length of Tx buffer; Set by application
        unsigned int rx_buf_len;  // Buffer length of Rx buffer; updated by driver
};

/* QUICKSILVER timeouts structure */
struct pcietrb_timeouts
{
    unsigned int write_timeout;//write timeout in micro seconds.
    unsigned int  drop_packet_timeout;//Drop packet timeout in micro seconds.
    unsigned int read_timeout;//read timeout in micro seconds.
};

typedef enum {
    QS_TRB, //QuickSilver TrB
    MURPHY_TRB, //Murphy TrB
}Trb_Device_Type_t;

#define PCIE_TRB_MAGIC                'N'    /* 78 */
#define IOCTL_PRINT_PCIET_BAR0_SPACE                 _IOR(PCIE_TRB_MAGIC, 0x0043, int)
#define IOCTL_PCIETRB_REGISTER_LOGGER                 _IOWR(PCIE_TRB_MAGIC, 0x0048, int)
#define IOCTL_PCIETRB_UNREGISTER_LOGGER               _IOWR(PCIE_TRB_MAGIC, 0x0049, int)
#define IOCTL_PCIETRB_READ_REGISTER_VAL               _IOR(PCIE_TRB_MAGIC, 0x004C, struct pcietrb_ioctl_reg *)
#define IOCTL_PCIETRB_BLOCK_IO                        _IOWR(PCIE_TRB_MAGIC, 0x0050, struct pcietrb_block_io *)
#define IOCTL_PCIETRB_SET_TIMEOUTS                    _IOWR(PCIE_TRB_MAGIC, 0x0051, struct pcietrb_timeouts *)
#define IOCTL_PCIETRB_GET_RECV_BUF_LIST_CNT           _IOR(PCIE_TRB_MAGIC, 0x0052, int)
#define IOCTL_PCIETRB_GET_TRB_DEVICE_TYPE             _IOR(PCIE_TRB_MAGIC, 0x0053, Trb_Device_Type_t *)


#endif
