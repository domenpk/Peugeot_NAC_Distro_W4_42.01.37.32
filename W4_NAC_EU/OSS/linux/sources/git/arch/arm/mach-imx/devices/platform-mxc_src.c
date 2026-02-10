/*
 *  Copyright 2014 Freescale Semiconductor 
 *  Copyright 2013 Continental Automotive AG, All Rights Reserved.
 * 
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

*/
#include "../hardware.h"
#include "devices-common.h"

#define MXC_INT_SRC	123

struct platform_device *__init imx_add_src_mxc(void)
{
	struct resource res[] = {
                {
                        .start = MX6Q_SRC_BASE_ADDR,
                        .end = MX6Q_SRC_BASE_ADDR + SZ_4K - 1,
                        .flags = IORESOURCE_MEM,
                }, {
                        .start = MXC_INT_SRC,
                        .end = MXC_INT_SRC,
                        .flags = IORESOURCE_IRQ,
                }

	};

	return imx_add_platform_device("mxc_src", -1,
			res, ARRAY_SIZE(res), NULL, 0);
}

