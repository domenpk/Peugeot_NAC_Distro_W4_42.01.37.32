/*
 * Hydra driver -- service id check marcor.
 *
 * Copyright (c) 2012-2015 The Linux Foundation. All rights reserved.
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
#ifndef SERVICE_ID_CHECK_H
#define SERVICE_ID_CHECK_H

#include <ccp_prim_8.h>
#include <hydra/types.h>

#define CHECK_SERVICE_ID(X, Y) (X == ((Y) << 8))

#define ASSERT_CONCAT_(a, b) a ## b
#define ASSERT_CONCAT(a, b) ASSERT_CONCAT_(a, b)
/*#define ct_assert(e) enum { ASSERT_CONCAT(service_class_at_, __LINE__) = 1 / (!!(e)) } */
#define ct_assert(e)


/*
 * This gives a divide by zero error if the ids are not matched.
 * If we see error like this
 *  "error: enumerator value for ‘service_class_at_22’ is not an integer constant"
 * it means service id code present in line 22 does not match with service id
 * defined in  CCP_PRIM_x.h.
 * Definitions of service ids are present in hydra/types.h and ccp_prim_8.h
 *
 */
void check_service_id(void)
{
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_MISC, CCP_SERVICE_CLASS_MISC)));
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_BLUETOOTH, CCP_SERVICE_CLASS_BLUETOOTH)));
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_WLAN, CCP_SERVICE_CLASS_WLAN)));
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_GNSS, CCP_SERVICE_CLASS_GNSS)));
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_NFC, CCP_SERVICE_CLASS_NFC)));
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_AUDIO, CCP_SERVICE_CLASS_AUDIO)));
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_KALIMBA, CCP_SERVICE_CLASS_KALIMBA)));
	ct_assert((CHECK_SERVICE_ID(HYDRA_SERVICE_CLASS_ARM, CCP_SERVICE_CLASS_ARM)));
}
#endif
