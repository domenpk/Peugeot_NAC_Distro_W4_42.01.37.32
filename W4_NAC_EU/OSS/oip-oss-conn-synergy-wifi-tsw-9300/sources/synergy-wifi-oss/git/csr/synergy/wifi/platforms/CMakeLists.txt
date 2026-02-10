###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
#  
###############################################################################

csr_include_directories(COMPONENT CSR_COMPONENT_WIFI_GPL ${CSR_WIFI_ROOT}/src/inc)
csr_include_directories(COMPONENT CSR_COMPONENT_WIFI_CSR_ONLY_NATIVE_DRIVER ${CSR_WIFI_ROOT}/src/inc)

csr_add_subdirectory(pclin PLATFORM LINUX ANDROID)
