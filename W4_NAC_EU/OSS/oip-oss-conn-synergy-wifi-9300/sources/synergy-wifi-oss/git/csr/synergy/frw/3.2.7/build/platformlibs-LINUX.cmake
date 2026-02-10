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

find_package(Threads)
if (CMAKE_USE_PTHREADS_INIT)
    list(APPEND CSR_SYSTEM_LIBS ${CMAKE_THREAD_LIBS_INIT})
endif()

include(CheckLibraryExists)
check_library_exists("rt" "clock_gettime" "" RT_HAS_CLOCK_GETTIME)
if(RT_HAS_CLOCK_GETTIME)
    list(APPEND CSR_SYSTEM_LIBS "-lrt")
endif(RT_HAS_CLOCK_GETTIME)

#Cmake is not able to find if clock_gettime exists inside cross-compiled librt.
if (${CSR_PLATFORM_ARM})
    list(APPEND CSR_SYSTEM_LIBS "-lrt")
endif()

find_package(SDL)
if (SDL_FOUND)
    list(APPEND CSR_SYSTEM_LIBS ${SDL_LIBRARY})
    include_directories(${SDL_INCLUDE_DIR})
endif()

find_package(OpenSSL)
if (OPENSSL_FOUND)
    list(APPEND CSR_SYSTEM_LIBS ${OPENSSL_LIBRARIES})
    include_directories(${OPENSSL_INCLUDE_DIR})
endif()
