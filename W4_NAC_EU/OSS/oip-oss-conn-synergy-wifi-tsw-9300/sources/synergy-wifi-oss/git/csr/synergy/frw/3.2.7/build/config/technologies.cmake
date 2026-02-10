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

# Add the technologies to the build system.

if (CSR_PLATFORM STREQUAL BDB3)
    if (NOT CSR_NUCLEUS_ROOT OR "${CSR_NUCLEUS_ROOT}" STREQUAL "")
        set(CSR_NUCLEUS_ROOT "${CSR_INSTALL_ROOT}/nucleus/2.6.2")
    endif()

    # Backward compatibility with Nucleus 2.6.2 which tries to include
    # ${CSR_BUILD_ROOT}/{CSR_BUILD_RULES} which does not exist anymore.
    set(CSR_BUILD_RULES Compiler/ARM-ASM.cmake)

    csr_add_technology(NAME NUCLEUS
                       DISPLAY_NAME "Nucleus"
                       DESCRIPTION "Nucleus")
endif()

csr_add_technology(NAME FRW
                   DISPLAY_NAME "Framework"
                   DESCRIPTION "Synergy Framework")

csr_add_technology(NAME BT
                   DISPLAY_NAME "Bluetooth"
                   DESCRIPTION "Synergy Bluetooth")

csr_add_technology(NAME WIFI
                   DISPLAY_NAME "Wi-Fi"
                   DESCRIPTION "Synergy Wi-Fi")

csr_add_technology(NAME MERCURY
                   DISPLAY_NAME "Mercury"
                   DESCRIPTION "Synergy Mercury")
