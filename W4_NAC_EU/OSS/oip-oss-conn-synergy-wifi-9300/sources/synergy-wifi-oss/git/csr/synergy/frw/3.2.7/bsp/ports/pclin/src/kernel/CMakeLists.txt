##############################################################################
#
#       Copyright (c) 2012-2015 The Linux Foundation.
#
#
#       Redistribution and use in source and binary forms, with or without
# modification, are permitted (subject to the limitations in the disclaimer
# below) provided that the following conditions are met:
#
#    * Redistributions of source code must retain the above copyright notice,
#      this list of conditions and the following disclaimer.
#    * Redistributions in binary form must reproduce the above copyright
#      notice, this list of conditions and the following disclaimer in the
#      documentation and/or other materials provided with the distribution.

#       NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
# THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
# CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
# BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
# FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
# OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
# WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
# OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
# ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
##############################################################################

set(SRCS
    ${CSR_FRW_ROOT}/bsp/ports/pclin/src/kernel/framework_ext/csr_framework_ext.c
    ${CSR_FRW_ROOT}/bsp/ports/pclin/src/kernel/time/csr_time.c
    ${CSR_FRW_ROOT}/bsp/ports/pclin/src/kernel/panic/csr_panic.c
    ${CSR_FRW_ROOT}/bsp/ports/pclin/src/kernel/pmem/csr_pmem.c
    ${CSR_FRW_ROOT}/bsp/ports/pclin/src/kernel/util/csr_util.c
    ${CSR_FRW_ROOT}/gsp/src/utils/formatted_io/csr_formatted_io.c
    ${CSR_FRW_ROOT}/gsp/src/utils/msgconv/csr_msgconv.c
    ${CSR_FRW_ROOT}/gsp/src/utils/msgconv/csr_serialize_primitive_types.c
    ${CSR_FRW_ROOT}/gsp/src/utils/unicode/csr_utf16.c)

set(HDRS
    ${CSR_FRW_ROOT}/bsp/inc/csr_sched.h
    ${CSR_FRW_ROOT}/bsp/inc/csr_framework_ext.h
    ${CSR_FRW_ROOT}/bsp/inc/csr_sdio.h
    ${CSR_FRW_ROOT}/bsp/inc/csr_pmem.h
    ${CSR_FRW_ROOT}/bsp/inc/csr_util.h
    ${CSR_FRW_ROOT}/bsp/inc/csr_time.h
    ${CSR_FRW_ROOT}/bsp/inc/csr_panic.h
    ${CSR_FRW_ROOT}/bsp/inc/csr_msg_transport.h
    ${CSR_FRW_ROOT}/bsp/ports/pclin/inc/csr_framework_ext_types.h
    ${CSR_FRW_ROOT}/bsp/ports/pclin/inc/csr_types.h
    ${CSR_FRW_ROOT}/bsp/ports/pclin/inc/platform/csr_panic_init.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_result.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_macro.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_prim_defs.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_lib.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_log_text.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_log_text_2.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_log_configure.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_log.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_msgconv.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_unicode.h
    ${CSR_FRW_ROOT}/gsp/inc/csr_formatted_io.h)

csr_add_linux_kernel_module(csr_frw_kernel_module
                            SOURCES ${SRCS}
                            HEADERS ${HDRS})

# Package files
csr_add_files(COMPONENT CSR_COMPONENT_FRW_GPL
              FILES
              ${HDRS} ${SRCS})
