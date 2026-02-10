###############################################################################
#
#   Copyright (c) 2015 The Linux Foundation.All rights reserved.
#
#   Redistribution and use in source and binary forms, with or without
# modification, are permitted (subject to the limitations in the disclaimer
# below) provided that the following conditions are met:
#
#    * Redistributions of source code must retain the above copyright notice,
#      this list of conditions and the following disclaimer.
#    * Redistributions in binary form must reproduce the above copyright
#      notice, this list of conditions and the following disclaimer in the
#      documentation and/or other materials provided with the distribution.

#   NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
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
###############################################################################

csr_include_directories(COMPONENT CSR_COMPONENT_FRW_BSP_CORE ${CSR_FRW_ROOT}/bsp/ports/bdb3/inc PLATFORM BDB3)
csr_include_directories(COMPONENT CSR_COMPONENT_FRW_BSP_CORE ${CSR_FRW_ROOT}/bsp/ports/pcwin/inc PLATFORM WINDOWS)
csr_include_directories(COMPONENT CSR_COMPONENT_FRW_BSP_CORE ${CSR_FRW_ROOT}/bsp/ports/pclin/inc PLATFORM LINUX ANDROID)
csr_include_directories(COMPONENT CSR_COMPONENT_FRW ${CSR_FRW_ROOT}/gsp/inc)
csr_include_directories(COMPONENT CSR_COMPONENT_FRW ${CSR_FRW_ROOT}/bsp/inc)
csr_include_directories(COMPONENT CSR_COMPONENT_TOOLS_CASTE_COMMON ${CSR_FRW_ROOT}/tools/caste/inc)
