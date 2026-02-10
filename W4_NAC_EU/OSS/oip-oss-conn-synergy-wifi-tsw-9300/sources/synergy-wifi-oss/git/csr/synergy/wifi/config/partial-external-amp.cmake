###############################################################################
#
# Copyright (c) 2012-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

csr_set_cache_parameter(CSR_WIFI_PORTING_EXTERNAL_AMP_ENABLE VALUE ON)
csr_set_cache_parameter(CSR_AMP_ENABLE                       VALUE ON)

include(${CSR_WIFI_ROOT}/config/partial-security-amp.cmake)