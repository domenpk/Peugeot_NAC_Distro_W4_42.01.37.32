###############################################################################
#
# Copyright (c) 2016, The Linux Foundation.
# All rights reserved.
# Redistribution and use in source and binary forms, with or without 
# modification, are permitted (subject to the limitations in the disclaimer 
# below) provided that the following conditions are met : 
#  	Redistributions of source code must retain the above copyright notice,
#	   this list of conditions and the following disclaimer. 
#  	Redistributions in binary form must reproduce the above copyright 
#	   notice, this list of conditions and the following disclaimer in the
#   	   documentation and/or other materials provided with the distribution.
# NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY 
# THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND 
# CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT 
# NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR  
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
# OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
# EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
# OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
# WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR 
# OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF 
# ADVISED OF THE POSSIBILITY OF SUCH DAMAGE
#
###############################################################################

# The uname command can not be run from within the CMakeLists.txt file of
# as it will run the command at generate time, thus locking the build system
# to the currect linux version.

# This script is run at build time (by using the cmake script mode -P) so the
# linux version will be generate then rather than fixed at build system generate time.  
execute_process(COMMAND uname -r OUTPUT_VARIABLE CSR_WIFI_UNAME_RESULT OUTPUT_STRIP_TRAILING_WHITESPACE)

# The script must be called with the linux kernel version to check the output of
# uname -r against
if(CSR_WIFI_BUILD_LINUX_VERSION)
    if (CSR_WIFI_UNAME_RESULT STREQUAL CSR_WIFI_BUILD_LINUX_VERSION)
        # The same version, do nothing    
    else(CSR_WIFI_UNAME_RESULT STREQUAL CSR_WIFI_BUILD_LINUX_VERSION)
        # The versions are different
        message(WARNING "Build system generated for linux version ${CSR_WIFI_BUILD_LINUX_VERSION} different to installed version ${CSR_WIFI_UNAME_RESULT}")
    endif(CSR_WIFI_UNAME_RESULT STREQUAL CSR_WIFI_BUILD_LINUX_VERSION)
endif(CSR_WIFI_BUILD_LINUX_VERSION)
