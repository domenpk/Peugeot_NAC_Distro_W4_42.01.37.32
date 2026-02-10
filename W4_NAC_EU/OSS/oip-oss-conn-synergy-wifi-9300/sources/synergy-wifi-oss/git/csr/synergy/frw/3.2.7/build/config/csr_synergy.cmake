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

####### Build
csr_define_cache_parameter(CSR_BACKWARDS_COMPATIBILITY_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable backwards compatibility (allow building against older versions)")

csr_define_cache_parameter(CSR_DUMP_FILES_INTO_SINGLE_DIR
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Dump all source files/headers into single directory")

csr_define_cache_parameter(CSR_PROFILING_SUPPORT
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Setting this to enable will compiler profiling if supported by the toolchain")

csr_define_cache_parameter(CSR_ALLOW_WARNINGS
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable this option to allow compiler warnings globally")

csr_define_cache_parameter(CSR_ALLOW_NON_ANSI
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable this option to allow non ANSI/ISO compiler language features globally")

csr_define_cache_parameter(CSR_PERFORM_BUILD
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Build libraries/executable/archives")

csr_define_cache_parameter(CSR_CODESIZE_LIB_OPTIONS
                           TYPE STRING
                           DEFAULT "--symbols"
                           DESCRIPTION "Codesize options for <lib>-codesize targets")

csr_define_cache_parameter(CSR_LINUX_KERNEL_DIR
                           TYPE STRING
                           DEFAULT "/lib/modules/${CMAKE_HOST_SYSTEM_VERSION}/build"
                           DESCRIPTION "The Linux kernel Module Symvers path")

csr_define_cache_parameter(CSR_TARGET_PATHS
                           TYPE STRING
                           DEFAULT "/usr/lib"
                           DESCRIPTION "used to set the CMAKE_FIND_ROOT_PATH for target libraries")

csr_define_cache_parameter(CSR_PLATFORM_ARM
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "used to set the platform to ARM.This is 'ON' automatically for both Atlas6 or Prima2 builds")

csr_define_cache_parameter(CSR_BUILD_TYPE
                           TYPE STRING
                           DEFAULT debug
                           DESCRIPTION "used to set build type to debug/release/relwithdebinfo/minsizerel/custom.These options control debug symbols and optimization level of binary generated")

####### Features
csr_define_cache_parameter(CSR_LOG_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Logging support")

csr_define_cache_parameter(CSR_ENABLE_SHUTDOWN
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Enable scheduler shutdown support")

csr_define_cache_parameter(CSR_EXCEPTION_HANDLER
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Enables exception handling")

csr_define_cache_parameter(CSR_EXCEPTION_PANIC
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Exception should cause a panic")

csr_define_cache_parameter(CSR_CHIP_MANAGER_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Chip manager support")

csr_define_cache_parameter(CSR_CHIP_MANAGER_QUERY
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Chip manager query support"
                           DEPENDS CSR_CHIP_MANAGER_ENABLE)

csr_define_cache_parameter(CSR_CHIP_MANAGER_TEST
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Chip manager test support"
                           DEPENDS CSR_CHIP_MANAGER_ENABLE)

if (CSR_PLATFORM STREQUAL BDB3)
    csr_define_cache_parameter(CSR_INSTRUMENTED_PROFILING_SERVICE
                               TYPE BOOL
                               DEFAULT OFF
                               DESCRIPTION "Instrumented profiling support")


endif()

if (DEFINED CSR_COMPONENT_BT AND DEFINED CSR_COMPONENT_WIFI)
    csr_define_cache_parameter(CSR_BLUETOOTH_WIFI_COEX
                               TYPE BOOL
                               DEFAULT OFF
                               DESCRIPTION "Software co-existance support")
endif()

if (DEFINED CSR_COMPONENT_BT)
    csr_define_cache_parameter(CSR_AMP_ENABLE
                               TYPE BOOL
                               DEFAULT OFF
                               DESCRIPTION "AMP Support")

    csr_define_cache_parameter(CSR_BT_LE_ENABLE
                               TYPE BOOL
                               DEFAULT OFF
                               DESCRIPTION "Bluetooth Low Energy support")

    csr_define_cache_parameter(CSR_APP_AMP_FAKE
                               TYPE BOOL
                               DEFAULT OFF
                               DESCRIPTION "AMP - Fake PHY support")

    if (DEFINED CSR_COMPONENT_WIFI)
        csr_define_cache_parameter(CSR_APP_AMP_WIFI
                                   TYPE BOOL
                                   DEFAULT OFF
                                   DESCRIPTION "AMP - WiFi PHY support")
    endif()

    if (DEFINED CSR_COMPONENT_UWB)
        csr_define_cache_parameter(CSR_APP_AMP_UWB
                                   TYPE BOOL
                                   DEFAULT OFF
                                   DESCRIPTION "AMP - UWB PHY support")
    endif()
endif()

####### FTS
csr_define_cache_parameter(CSR_EXTERNAL_FTS_VER
                           TYPE STRING
                           DEFAULT "9.9.19.0"
                           DESCRIPTION "FTS Version")
