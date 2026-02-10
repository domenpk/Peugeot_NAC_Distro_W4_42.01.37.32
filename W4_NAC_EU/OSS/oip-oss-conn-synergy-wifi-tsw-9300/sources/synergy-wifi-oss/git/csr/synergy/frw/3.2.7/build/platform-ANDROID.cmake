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

# Preprocessor arguments
set(CMAKE_C_FLAGS_INIT "-D__ARM_ARCH_5__ -D__ARM_ARCH_5T__ -D__ARM_ARCH_5E__ -D__ARM_ARCH_5TE__ -DANDROID -DANDROID_BUILD -DSK_RELEASE -DNDEBUG")
set(CMAKE_C_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -include ${ANDROID_BUILD_TOP}/system/core/include/arch/linux-arm/AndroidConfig.h -UDEBUG")

# Warning arguments
set(CMAKE_C_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -Wall -Wno-unused -Wno-multichar -Wstrict-aliasing=2 -fno-strict-aliasing")

# Compile arguments
set(CMAKE_C_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -march=armv5te -mtune=xscale -msoft-float -mthumb-interwork -fpic -fno-exceptions -ffunction-sections -funwind-tables -fstack-protector -fmessage-length=0 -fno-short-enums")

# Optimize arguments
set(CMAKE_C_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -finline-functions -finline-limit=300 -fno-inline-functions-called-once -fgcse-after-reload -frename-registers -fomit-frame-pointer -funswitch-loops")

# Linker flags
set(CMAKE_EXE_LINKER_FLAGS_INIT "-Bdynamic -Wl,-T,${ANDROID_BUILD_TOP}/build/core/armelf.x -Wl,-dynamic-linker,/system/bin/linker -Wl,--gc-sections -Wl,-z,nocopyreloc -Wl,--no-undefined")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${CMAKE_EXE_LINKER_FLAGS_INIT} -Wl,-rpath-link=${ANDROID_LIBRARY_PATH} -L${ANDROID_LIBRARY_PATH} -nostdlib ${ANDROID_LIBRARY_PATH}/crtend_android.o")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${CMAKE_EXE_LINKER_FLAGS_INIT} ${ANDROID_LIBRARY_PATH}/crtbegin_dynamic.o ${ANDROID_TOOLCHAIN}/../lib/gcc/arm-eabi/${ANDROID_COMPILER_VERSION}/libgcc.a -lc -lm -lcutils")

# Optional definitions of compiler switches for profiling, warnings as error and force ANSI.
set(CSR_BUILD_PROFILING_COMPILE_FLAGS)
set(CSR_BUILD_PROFILING_LIBS)
set(CSR_BUILD_NOWARNINGS       "-Werror")
set(CSR_BUILD_FORCEANSI)       # Bionic does not support this
set(CSR_BUILD_LINK_START_GROUP "-Wl,--start-group")
set(CSR_BUILD_LINK_END_GROUP   "-Wl,--end-group")
set(CSR_FUNCATTR_NORETURN      "x __attribute__ ((noreturn))")

# Optional options for enabling compiling of kernel modules
set(CSR_LINUX_KERNEL_DIR "${ANDROID_BUILD_TOP}/kernel/common")
set(CSR_LINUX_KERNEL_ARCH "arm")
set(CSR_LINUX_KERNEL_CROSS_COMPILE "${ANDROID_TOOLCHAIN}/arm-eabi-")
set(CSR_LINUX_KERNEL_C_FLAGS "-DANDROID -DANDROID_BUILD")
