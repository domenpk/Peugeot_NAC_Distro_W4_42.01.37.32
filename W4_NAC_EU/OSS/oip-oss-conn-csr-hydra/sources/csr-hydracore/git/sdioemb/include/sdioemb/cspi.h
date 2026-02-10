/*
 * CSPI definitions.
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
#ifndef SDIOEMB_CSPI_H
#define SDIOEMB_CSPI_H

/**
 * @addtogroup sdriver
 *@{*/

#define CSPI_FUNC(f) (f)
#define CSPI_READ    0x10
#define CSPI_WRITE   0x20
#define CSPI_BURST   0x40
#define CSPI_TYPE_MASK 0x70

/**
 * CSPI_MODE function 0 register.
 *
 * Various CSPI mode settings.
 *
 * @see CSPI specification (CS-110124-SP)
 */
#define CSPI_MODE 0xf7
#  define CSPI_MODE_PADDED_WRITE_HDRS      (1 << 7)
#  define CSPI_MODE_PADDED_READ_HDRS       (1 << 6)
/**
 * BigEndianRegisters bit of \ref CSPI_MODE -- enable big-endian CSPI
 * register reads and writes.
 *
 * @warning This bit should never be set as it's not possible to use
 * this mode without knowledge of which registers are 8 bit and which
 * are 16 bit.
 */
#  define CSPI_MODE_BE_REG                 (1 << 5)
#  define CSPI_MODE_BE_BURST               (1 << 4)
#  define CSPI_MODE_INT_ACTIVE_HIGH        (1 << 3)
#  define CSPI_MODE_INT_ON_ERR             (1 << 2)
#  define CSPI_MODE_LEN_FIELD_PRESENT      (1 << 1)
#  define CSPI_MODE_DRV_MISO_ON_RISING_CLK (1 << 0)

#define CSPI_STATUS 0xf8

#define CSPI_PADDING 0xf9
#  define CSPI_PADDING_REG(p)   ((p) << 0)
#  define CSPI_PADDING_BURST(p) ((p) << 4)

#define CSPI_PADDING_MAX       15
#define CSPI_PADDING_REG_DFLT   0
#define CSPI_PADDING_BURST_DFLT 2

/* cmd byte, 3 byte addr, padding, error byte, data word */
#define CSPI_REG_TRANSFER_LEN (1 + 3 + CSPI_PADDING_MAX + 1 + 2)

/*@}*/

#endif /* #ifndef SDIOEMB_CSPI_H */
