###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

csr_set_cache_parameter(CSR_WIFI_NME_ENABLE VALUE ON)

# Partial Feature Configuration
include(${CSR_WIFI_ROOT}/config/partial-debug.cmake)
include(${CSR_WIFI_ROOT}/config/partial-security-sta.cmake)
include(${CSR_WIFI_ROOT}/config/partial-test_engine.cmake OPTIONAL)

# Optional Internal Development configuration
include(${CSR_WIFI_ROOT}/config/devel/partial-omnicli.cmake OPTIONAL)
include(${CSR_WIFI_ROOT}/config/devel/partial-sim_sim.cmake OPTIONAL)
include(${CSR_WIFI_ROOT}/config/devel/partial-te_wifi.cmake OPTIONAL)

