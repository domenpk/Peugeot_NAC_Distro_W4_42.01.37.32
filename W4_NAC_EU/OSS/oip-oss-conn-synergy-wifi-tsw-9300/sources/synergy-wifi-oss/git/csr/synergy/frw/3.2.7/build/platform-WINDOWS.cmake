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

# Ensure newer CL compiler doesn't complain about using 'old' C standard library functionality
add_definitions("-D_CRT_SECURE_NO_WARNINGS")
add_definitions("-D_CRT_SECURE_NO_DEPRECATE")

if( NOT DEFINED CSR_BUILD_TYPE)
    set(CSR_BUILD_TYPE "debug")
endif()

if(${CSR_BUILD_TYPE} STREQUAL "debug")
   set(CMAKE_BUILD_TYPE "debug")
elseif(${CSR_BUILD_TYPE} STREQUAL "release")
   set(CMAKE_BUILD_TYPE "Release")
elseif(${CSR_BUILD_TYPE} STREQUAL "relwithdebinfo")
   set(CMAKE_BUILD_TYPE "relwithdebinfo")
elseif(${CSR_BUILD_TYPE} STREQUAL "minsizerel")
   set(CMAKE_BUILD_TYPE "minsizerel")
else()
   set(CMAKE_BUILD_TYPE "none")
endif()

# Use static libraries
foreach (_lang C CXX)
    foreach (_config DEBUG MINSIZEREL RELEASE RELWITHDEBINFO)
        if ( NOT ("${CMAKE_${_lang}_FLAGS_${_config}_INIT}" STREQUAL "") )
            string (REPLACE "/MD" "/MT" CMAKE_${_lang}_FLAGS_${_config}_INIT ${CMAKE_${_lang}_FLAGS_${_config}_INIT})
        endif()
    endforeach()
endforeach()

# Optional definitions of compiler switches for profilling, warnings as error and force ANSI.
set(CSR_BUILD_PROFILING_COMPILE_FLAGS)
set(CSR_BUILD_PROFILING_LIBS)
set(CSR_BUILD_NOWARNINGS               "-WX")
set(CSR_BUILD_FORCEANSI)
set(CSR_BUILD_LINK_START_GROUP)
set(CSR_BUILD_LINK_END_GROUP)
set(CSR_FUNCATTR_NORETURN              "_declspec(noreturn) x")
