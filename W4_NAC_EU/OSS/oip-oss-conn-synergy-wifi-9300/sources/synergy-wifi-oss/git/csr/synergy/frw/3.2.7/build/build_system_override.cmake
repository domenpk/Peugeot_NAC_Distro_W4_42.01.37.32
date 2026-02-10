##############################################################################
#
#       Copyright (c) 2015 The Linux Foundation.All rights reserved.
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

# Lock selected platform
if (NOT CSR_PLATFORM)
    if (NOT CSR_PLATFORM_DEFAULT)
        string(TOUPPER ${CMAKE_SYSTEM_NAME} CSR_PLATFORM_DEFAULT)
    endif()
    set(CSR_PLATFORM ${CSR_PLATFORM_DEFAULT} CACHE STRING "Platform - cannot be changed." FORCE)
endif()
if (CSR_PLATFORM_FIXED AND NOT CSR_PLATFORM_FIXED STREQUAL CSR_PLATFORM)
    message(FATAL_ERROR "CSR_PLATFORM=${CSR_PLATFORM_FIXED} cannot be changed once set")
endif()
set(CSR_PLATFORM_FIXED ${CSR_PLATFORM} CACHE UNINITIALIZED "" FORCE)

# Include platform definition file (if exists)
include("${CSR_BUILD_ROOT}/platform-${CSR_PLATFORM}.cmake" OPTIONAL)
