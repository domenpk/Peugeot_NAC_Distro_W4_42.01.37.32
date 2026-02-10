/*
 * SDIO CIS access.
 *
 * Copyright (c) 2006-2015 The Linux Foundation. All rights reserved.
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
#include <sdioemb/sdio_cis.h>

#include "sdio_internal.h"

/**
 * Read a 24 bit CIS pointer register.
 */
int sdio_cis_read_ptr_reg(struct sdioemb_dev *fdev, uint32_t addr, uint32_t *ptr)
{
	uint32_t cis_ptr = 0;
	int      b;

	for (b = 0; b < 3; b++) {
		uint8_t p;
		int     ret = sdioemb_f0_read8(fdev, addr + b, &p);
		if (ret < 0)
			return ret;
		cis_ptr |= p << (b * 8);
	}
	*ptr = cis_ptr;
	return 0;
}

/**
 * Read a CIS tuple.
 *
 * Copies the specified function's CIS tuple into a buffer.  The tuple
 * ID and link pointer are not copied.
 *
 * @param fdev  function to read CIS from.
 * @param tuple ID of tuple to find.
 * @param buf   destination buffer for tuple data.
 * @param len   length of \a buf.
 *
 * @returns 0 on success; -ve on error:
 *          -ENXIO - no such tuple found,
 *          -EINVAL - buffer is shorter than the tuple,
 *          -EIO,-ETIMEDOUT - I/O error while reading from card.
 *
 * @ingroup fdriver
 */
int sdioemb_cis_get_tuple(struct sdioemb_dev *fdev, uint8_t tuple,
			  void *buf, size_t len)
{
	struct sdioemb_dev_priv *fdevp = fdev->priv;
	uint8_t                 *bbuf = buf;
	uint32_t                cis_ptr;
	uint8_t                 tpl, lnk;

	/* find tuple */
	cis_ptr = fdevp->cis_ptr;
	for (;; ) {
		int ret;

		if (cis_ptr >= 0x17000)
			/* Valid CIS should have a CISTPL_END so this shouldn't happen. */
			return -ENXIO;

		ret = sdioemb_f0_read8(fdev, cis_ptr++, &tpl);
		if (ret < 0)
			return ret;
		ret = sdioemb_f0_read8(fdev, cis_ptr++, &lnk);
		if (ret < 0)
			return ret;

		if (tpl == CISTPL_END)
			return -ENXIO;
		if (tpl == tuple)
			break;
		cis_ptr += lnk;
	}

	if (lnk > len)
		return -EINVAL;

	/* copy tuple data */
	for (; lnk > 0; lnk--) {
		int ret;

		ret = sdioemb_f0_read8(fdev, cis_ptr++, bbuf++);
		if (ret < 0)
			return ret;
	}

	return 0;
}
