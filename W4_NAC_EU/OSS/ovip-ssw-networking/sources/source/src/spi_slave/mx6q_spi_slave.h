/*
 *       Copyright (c) Continental AG and subsidiaries 2010.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#ifndef __MX53_SPI_SLAVE_H__
#define __MX53_SPI_SLAVE_H__

#include <linux/clk.h>

#define MX6Q_ECSPX_RX_DATA(x)\
(void __force __iomem *) \
(((x) == 1) ? MX6Q_ECSPI1_BASE_ADDR: ((x) == 2) ? MX6Q_ECSPI2_BASE_ADDR:\
((x) == 3) ? MX6Q_ECSPI3_BASE_ADDR: ((x) == 4) ? MX6Q_ECSPI4_BASE_ADDR:\
((x) == 5) ? MX6Q_ECSPI5_BASE_ADDR: 0xDEADBEEF)

#define MX6Q_ECSPX_TX_DATA(x)\
(void __force __iomem *) \
(((x) == 1) ? (MX6Q_ECSPI1_BASE_ADDR + 0x04): ((x) == 2) ? (MX6Q_ECSPI2_BASE_ADDR + 0x04):\
((x) == 3) ? (MX6Q_ECSPI3_BASE_ADDR + 0x04):((x) == 4) ? (MX6Q_ECSPI4_BASE_ADDR + 0x04):\
((x) == 5) ? (MX6Q_ECSPI5_BASE_ADDR + 0x04):0xDEADBEEF)

#define MX6Q_ECSPX_CTRL_REG(x)\
(void __force __iomem *) \
(((x) == 1) ? (MX6Q_ECSPI1_BASE_ADDR + 0x08):((x) == 2) ? (MX6Q_ECSPI1_BASE_ADDR + 0x08):\
((x) == 3) ? (MX6Q_ECSPI1_BASE_ADDR + 0x08):((x) == 4) ? (MX6Q_ECSPI1_BASE_ADDR + 0x08):\
((x) == 5) ? (MX6Q_ECSPI1_BASE_ADDR + 0x08):0xDEADBEEF)

#define MX6Q_ECSPX_CFG_REG(x)\
(void __force __iomem *) \
(((x) == 1) ? (MX6Q_ECSPI1_BASE_ADDR + 0x0C):((x) == 2) ? (MX6Q_ECSPI1_BASE_ADDR + 0x0C):\
((x) == 3) ? (MX6Q_ECSPI1_BASE_ADDR + 0x0C):((x) == 4) ? (MX6Q_ECSPI1_BASE_ADDR + 0x0C):\
((x) == 5) ? (MX6Q_ECSPI1_BASE_ADDR + 0x0C):0xDEADBEEF)

#define MX6Q_ECSPX_INT_REG(x)\
(void __force __iomem *) \
(((x) == 1) ? (MX6Q_ECSPI1_BASE_ADDR + 0x10):((x) == 2) ? (MX6Q_ECSPI1_BASE_ADDR + 0x10):\
((x) == 3) ? (MX6Q_ECSPI1_BASE_ADDR + 0x10):((x) == 4) ? (MX6Q_ECSPI1_BASE_ADDR + 0x10):\
((x) == 5) ? (MX6Q_ECSPI1_BASE_ADDR + 0x10):0xDEADBEEF)


#define MX6Q_ECSPX_STATUS_REG(x)\
(void __force __iomem *) \
(((x) == 1) ? (MX6Q_ECSPI1_BASE_ADDR + 0x18):((x) == 2) ? (MX6Q_ECSPI1_BASE_ADDR + 0x18):\
((x) == 3) ? (MX6Q_ECSPI1_BASE_ADDR + 0x18):((x) == 4) ? (MX6Q_ECSPI1_BASE_ADDR + 0x18):\
((x) == 5) ? (MX6Q_ECSPI1_BASE_ADDR + 0x18):0xDEADBEEF)

#endif
