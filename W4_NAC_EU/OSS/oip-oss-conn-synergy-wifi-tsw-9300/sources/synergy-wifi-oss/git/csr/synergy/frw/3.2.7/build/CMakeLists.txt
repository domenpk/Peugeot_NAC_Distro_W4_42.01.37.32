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

csr_install_directory(COMPONENT CSR_COMPONENT_FRW_BUILD Compiler)
#csr_add_subdirectory(Compiler)
csr_add_subdirectory(config)
csr_add_subdirectory(package)

set(FILES
    build_system.cmake
    build_system_java_class_list.cmake
    build_system_linux_kernel_module.cmake
    build_system_macros.cmake
    build_system_override.cmake
    build_system_quality.cmake
    build_system_tools.cmake
    build_system_tools_wireshark.cmake
    platform-ANDROID.cmake
    platform-BDB3.cmake
    platform-LINUX.cmake
    platform-WINDOWS.cmake
    platformlibs-ANDROID.cmake
    platformlibs-LINUX.cmake
    platformlibs-WINDOWS.cmake
    toolchain-android.cmake
    toolchain-clang.cmake
    toolchain-linux-cross.cmake
	toolchain-linux-cross-prima2.cmake
    toolchain-linux-cross-atlas6.cmake
    toolchain-realview-arm-2_2.cmake
    toolchain-realview-arm-3_0.cmake
    toolchain-realview-arm-3_1.cmake
    toolchain-realview-arm-4_0.cmake
    toolchain-realview-arm-4_1.cmake)

csr_add_files(COMPONENT CSR_COMPONENT_FRW_BUILD FILES ${FILES})
