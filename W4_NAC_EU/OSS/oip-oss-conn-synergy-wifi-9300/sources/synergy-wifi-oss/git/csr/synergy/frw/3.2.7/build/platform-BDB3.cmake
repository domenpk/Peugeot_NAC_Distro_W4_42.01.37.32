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

if (CSR_ARM_COMPILER_VERSION VERSION_EQUAL "4.1")
    set(CSR_ARM_COMPILER_EXTRA_TOOL_FLAGS "--licretry")
endif()

# C Compiler Flags
set(CMAKE_C_FLAGS_INIT                "-g ${CSR_ARM_COMPILER_EXTRA_TOOL_FLAGS} --diag_suppress=9931,9933 --thumb --cpu ARM1176JZ-S --fpu SoftVFP+VFPv2 --no_unaligned_access")
set(CMAKE_C_FLAGS_DEBUG_INIT          "-O1")
set(CMAKE_C_FLAGS_MINSIZEREL_INIT     "-O3 -Ospace")
set(CMAKE_C_FLAGS_RELEASE_INIT        "-O2 -Otime")
set(CMAKE_C_FLAGS_RELWITHDEBINFO_INIT "-O2 -Otime")

# C++ Compiler Flags
set(CMAKE_CXX_FLAGS_INIT                "-g ${CSR_ARM_COMPILER_EXTRA_TOOL_FLAGS} --diag_suppress=9931,9933 --thumb --using_std --no_exceptions --no_rtti --cpu ARM1176JZ-S --fpu SoftVFP+VFPv2 --no_unaligned_access")
set(CMAKE_CXX_FLAGS_DEBUG_INIT          "-O1")
set(CMAKE_CXX_FLAGS_MINSIZEREL_INIT     "-O3 -Ospace")
set(CMAKE_CXX_FLAGS_RELEASE_INIT        "-O2 -Otime")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO_INIT "-O2 -Otime")

# Assembler Flags
set(CMAKE_ASM_FLAGS_INIT "-g --keep --apcs interwork ${CSR_ARM_COMPILER_EXTRA_TOOL_FLAGS} --diag_suppress=9931,9933 --cpu ARM1176JZ-S --fpu SoftVFP+VFPv2 --no_unaligned_access")
set(CMAKE_ASM_COMPILER_ID "ARM")

# Linker Flags
set(CMAKE_EXE_LINKER_FLAGS_INIT "--xref --nolocals --entry __main ${CSR_ARM_COMPILER_EXTRA_TOOL_FLAGS} --diag_suppress=9931,9933 --info totals --info unused --info veneers --info sizes --symbols --map --scatter ${CSR_FRW_ROOT}/bsp/ports/bdb3/scripts/bdb3.sct")
set(CMAKE_EXECUTABLE_SUFFIX ".axf")

macro(csr_executable_poststep name dest)
    get_target_property(_exe_loc ${name} LOCATION)
    string(REGEX REPLACE ".axf$" ".bin" BIN_LOC ${_exe_loc})
    add_custom_command(TARGET ${name} POST_BUILD COMMAND ${CMAKE_ARM_TRANSLATOR} ARGS --bin --output "${BIN_LOC}" "${_exe_loc}" )
    get_target_property(_component ${name} COMPONENT)
    csr_install_files(COMPONENT ${_component} "${BIN_LOC}")
endmacro()

# Optional definitions of compiler switches for profilling, warnings as error and force ANSI.
set(CSR_BUILD_PROFILING_COMPILE_FLAGS)
set(CSR_BUILD_PROFILING_LIBS)
if (CSR_ARM_COMPILER_VERSION VERSION_LESS "4.0")
    set(CSR_BUILD_NOWARNINGS  "--diag_error 1,9,69,111,144,167,174,175,177,181,186,187,188,223,224,260,513,550,767,940,1134,1166,1293,1295,1441,3017")
else()
    set(CSR_BUILD_NOWARNINGS  "--diag_error=warning")
endif()
set(CSR_BUILD_FORCEANSI)
set(CSR_BUILD_LINK_START_GROUP)
set(CSR_BUILD_LINK_END_GROUP)
set(CSR_FUNCATTR_NORETURN "__declspec(noreturn) x")
