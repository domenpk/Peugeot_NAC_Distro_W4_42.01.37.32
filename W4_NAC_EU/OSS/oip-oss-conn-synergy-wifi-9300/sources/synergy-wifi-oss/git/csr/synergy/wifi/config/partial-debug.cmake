###############################################################################
#
# Copyright (c) 2012-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

csr_set_cache_parameter(CSR_WIFI_FSM_DUMP_ENABLE           VALUE OFF)
csr_set_cache_parameter(CSR_WIFI_PBC_ENABLE                VALUE OFF)
csr_set_cache_parameter(CSR_WIFI_PROFILING_ENABLE          VALUE OFF)
csr_set_cache_parameter(CSR_WIFI_PROFILING_CRYPTO_ENABLE   VALUE OFF)
csr_set_cache_parameter(CSR_WIFI_PROFILING_SECURITY_ENABLE VALUE OFF)

if(CSR_LOG_ENABLE)
    csr_set_cache_parameter(CSR_WIFI_PORTING_MIB_TEXT_NAME_LOOKUP_ENABLE VALUE ON)
endif(CSR_LOG_ENABLE)

# Optional Internal Development configuration
include(${CSR_WIFI_ROOT}/config/devel/partial-debug.cmake OPTIONAL)