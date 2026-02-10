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

#
# This is an example of a toolchain file for cross compiling for a generic
# Linux target platform. For validation and demonstration purposes, the actual
# values configured result in a cross compilation for the host platform, which
# is technically not a cross compile. The values should be changed to fit the
# desired target platform, as described in the individual comments below.
#

#
# Setting CMAKE_SYSTEM_NAME causes CMake to enter cross compilation mode
# (CMAKE_CROSSCOMPILE will be set automatically). The name "Linux" is
# recognized by CMake internally and configures CMake for targetting a generic
# Linux platform.
#
set(CMAKE_SYSTEM_NAME Linux)
set(CSR_PLATFORM_ARM ON)
#
# Specify the desired C and C++ cross compilers. The second parameter is
# the compiler identification. Refer to the CMake documentation for possible
# values (GNU is applicable when using gcc in any form).
#
set(CSR_CROSS_COMPILER "arm-none-linux-gnueabi-")
set(CMAKE_C_COMPILER "${CSR_CROSS_COMPILER}gcc")
set(CMAKE_CXX_COMPILER "${CSR_CROSS_COMPILER}c++")

include(CMakeForceCompiler)
CMAKE_FORCE_C_COMPILER(arm-none-linux-gnueabi-gcc GNU)
CMAKE_FORCE_CXX_COMPILER(arm-none-linux-gnueabi-g++ GNU)

#
# Options for enabling compiling of kernel modules. Adjust to the
# desired values for the Linux kernel of the target platform. See also the
# comments in build_system_linux_kernel_module.cmake for a more detailed
# description of these parameters.
#
set(CSR_KERNEL_DIR "${CSR_LINUX_KERNEL_DIR}")
set(CSR_KERNEL_ARCH "arm")

#CSR_LINUX_KERNEL_DIR and CSR_LINUX_KERNEL_CROSS_COMPILE should be passed from the command line. if not this needs to be hardcoded here.
set(CSR_LINUX_KERNEL_ARCH "arm")

#
# Set the path to search for libraries/headers, and instruct CMake to never
# search for programs and only search for libraries/headers in the given
# location. See platformlibs-LINUX.cmake which indirectly uses these paths
# to search for libraries/headers.
#
set(CMAKE_FIND_ROOT_PATH
            "${CSR_ATLAS6_PREBUILT_DIR_PREFIX}/prebuilt/linux-x86/toolchain/linaro-201105-csr-build-armv7-vfpv3/lib"
            "${CSR_ATLAS6_PREBUILT_DIR_PREFIX}/prebuilt/linux-x86/toolchain/linaro-201105-csr-build-armv7-vfpv3/lib/gcc/arm-none-linux-gnueabi/4.5.4"
            )
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
