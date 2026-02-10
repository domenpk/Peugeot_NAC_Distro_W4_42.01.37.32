/*****************************************************************************
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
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
 *****************************************************************************/

#include "csr_types.h"
#include "csr_pmem.h"
#include "csr_util.h"
#include "csr_time.h"

/* Notes about the algorithm:
 *
 *  Name: 32bit KISS by George Marsaglia
 *  Published: http://groups.google.com/group/comp.lang.fortran/msg/6edb8ad6ec5421a5
 *  Period: ~2^121
 *
 *  Seeding requirements:
 *      x = any 32bit integer
 *      y != 0
 *      z/w = any 31bit unsigned integer, not a multiple of 7559
 *      c = 0 or 1
 *
 *  Actual seeding uses the timestamp along with the address of the state
 *  structure to add a non-time related component to the entropy. */

struct CsrRandomState {
	CsrUint32 x;
	CsrUint32 y;
	CsrUint32 z;
	CsrUint32 w;
	CsrUint32 c;
};

void *CsrRandomSeed(void)
{
	struct CsrRandomState *s = CsrPmemAlloc(sizeof(struct CsrRandomState));
	CsrTimeUtc     tod;
	CsrTime        low, high;

	if (s) {
		CsrTimeUtcGet(&tod, &low, &high);
		s->x = tod.sec + tod.msec + low + high;
		s->y = (CsrUint32)(uintptr_t)s;
		s->z = s->w = (s->x + s->y) & ~(((CsrUint32)1) << 31);
		if ((s->z % 7559) == 0) {
			s->z++;
			s->w++;
		}
		s->c = 0;
	}
	return s;
}

CsrUint32 CsrRandom(void *randomState)
{
	struct CsrRandomState *s = (struct CsrRandomState *)randomState;
	CsrUint32      t;

	s->x += 545925293;
	s->y ^= (s->y << 13);
	s->y ^= (s->y >> 17);
	s->y ^= (s->y << 5);
	t = s->z + s->w + s->c;
	s->z = s->w;
	s->c = (t >> 31);
	s->w = t & 0x7FFFFFFF;

	return s->x + s->y + s->w;
}
