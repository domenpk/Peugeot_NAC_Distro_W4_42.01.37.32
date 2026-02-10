/*
 * PCIe TrB register header file
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
 */
#ifndef __PCIE_TRB_REG_H
#define __PCIE_TRB_REG_H

extern unsigned const VBR1_COMMAND;
extern unsigned const VBR1_STATUS;
extern unsigned const VBR1_TXQ1_ADDR_LSW;
extern unsigned const VBR1_TXQ1_ADDR_MSW;
extern unsigned const VBR1_TXQ2_ADDR_LSW;
extern unsigned const VBR1_TXQ2_ADDR_MSW;
extern unsigned const VBR1_RXQ_ADDR_LSW;
extern unsigned const VBR1_RXQ_ADDR_MSW;
extern unsigned const VBR1_TXQ1_ENTRIES;
extern unsigned const VBR1_TXQ2_ENTRIES;
extern unsigned const VBR1_RXQ_ENTRIES;
extern unsigned const VBR1_TXQ1_INDEX;
extern unsigned const VBR1_TXQ1_OUTDEX;
extern unsigned const VBR1_TXQ2_INDEX;
extern unsigned const VBR1_TXQ2_OUTDEX;
extern unsigned const VBR1_RXQ_INDEX;
extern unsigned const VBR1_RXQ_OUTDEX;
extern unsigned const VBR1_RXQ_BATCH_SIZE;
extern unsigned const VBR1_RXQ_INT_INTERVAL;
extern unsigned const VBR1_RXQ_LAST_INT_INDEX;
extern unsigned const VBR1_TXQ_INT_LEVEL;
extern unsigned const VBR1_DEVICE_CHIP_ID;
extern unsigned const VBR1_LINK_STATUS_RX;
extern unsigned const VBR1_LINK_STATUS_TX;
extern unsigned const VBR1_TRANS_BUS_DEBUG;
extern unsigned const VBR1_HTBB_CLK_PRG_DM;

extern unsigned const VBR1M_COMMAND_RUN;
extern unsigned const VBR1M_COMMAND_RXIRQEN;
extern unsigned const VBR1M_COMMAND_TX1IRQEN;
extern unsigned const VBR1M_COMMAND_TX2IRQEN;
extern unsigned const VBR1M_COMMAND_SPIIRQEN;
extern unsigned const VBR1M_COMMAND_SPIACC; /*SPI acceleration ON*/

extern unsigned const VBR1M_STATUS_RUNNING;
extern unsigned const VBR1M_STATUS_RXIRQ;
extern unsigned const VBR1M_STATUS_TX1IRQ;
extern unsigned const VBR1M_STATUS_TX2IRQ;
extern unsigned const VBR1M_STATUS_SPIIRQ;

#endif
