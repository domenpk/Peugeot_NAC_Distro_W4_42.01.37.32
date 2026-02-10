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

# Additional compiler options
if(CSR_PLATFORM_ARM)
set(CSR_32BIT_BUILD_FLAG "")
else()
set(CSR_32BIT_BUILD_FLAG "-m32")
endif()

if( NOT DEFINED CSR_BUILD_TYPE)
    set(CSR_BUILD_TYPE "debug")
endif()

if(${CSR_BUILD_TYPE} STREQUAL "debug")
   set(CMAKE_BUILD_TYPE "Debug")
elseif(${CSR_BUILD_TYPE} STREQUAL "release")
   set(CMAKE_BUILD_TYPE "Release")
elseif(${CSR_BUILD_TYPE} STREQUAL "relwithdebinfo")
   set(CMAKE_BUILD_TYPE "RelWithDebInfo")
elseif(${CSR_BUILD_TYPE} STREQUAL "minsizerel")
   set(CMAKE_BUILD_TYPE "MinSizeRel")
else()
   set(CMAKE_BUILD_TYPE "None")
endif()

if(CSR_HYDRA_SSD)
set(CMAKE_C_FLAGS_INIT   "-W -Wall -Wno-unused-parameter -Wno-unused-function -Wdeclaration-after-statement -D_REENTRANT -fno-strict-aliasing ${CSR_32BIT_BUILD_FLAG}")
set(CMAKE_CXX_FLAGS_INIT "-W -Wall -Wno-unused-parameter -Wno-unused-function -Wdeclaration-after-statement -D_REENTRANT -fno-strict-aliasing ${CSR_32BIT_BUILD_FLAG}")
else()
set(CMAKE_C_FLAGS_INIT   "-W -Wall -Wno-unused-parameter  -Wdeclaration-after-statement -D_REENTRANT -fno-strict-aliasing ${CSR_32BIT_BUILD_FLAG}")
set(CMAKE_CXX_FLAGS_INIT "-W -Wall -Wno-unused-parameter  -Wdeclaration-after-statement -D_REENTRANT -fno-strict-aliasing ${CSR_32BIT_BUILD_FLAG}")
endif()
# Optional definitions of compiler switches for profiling, warnings as error and force ANSI.
set(CSR_BUILD_PROFILING_COMPILE_FLAGS "--coverage -fprofile-arcs -ftest-coverage")
set(CSR_BUILD_PROFILING_LIBS          "gcov")
set(CSR_BUILD_NOWARNINGS              "-Werror")
set(CSR_BUILD_FORCEANSI               "-ansi -pedantic")
set(CSR_BUILD_LINK_START_GROUP        "-Wl,--start-group")
set(CSR_BUILD_LINK_END_GROUP          "-Wl,--end-group")
set(CSR_FUNCATTR_NORETURN             "x __attribute__ ((noreturn))")
