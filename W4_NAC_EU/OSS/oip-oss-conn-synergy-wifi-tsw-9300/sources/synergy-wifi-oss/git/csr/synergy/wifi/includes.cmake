##############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#       All rights reserved
#

#       .
#
##############################################################################

csr_include_directories(COMPONENT CSR_COMPONENT_WIFI ${CSR_WIFI_ROOT}/inc)
csr_include_directories(COMPONENT CSR_COMPONENT_WIFI ${CSR_WIFI_ROOT}/porting/extra/inc)
csr_include_directories(COMPONENT CSR_COMPONENT_WIFI ${CSR_WIFI_ROOT}/porting/ports/common/inc)
csr_include_directories(COMPONENT CSR_COMPONENT_WIFI ${CSR_WIFI_ROOT}/porting/ports/pclin/inc PLATFORM LINUX ANDROID)
