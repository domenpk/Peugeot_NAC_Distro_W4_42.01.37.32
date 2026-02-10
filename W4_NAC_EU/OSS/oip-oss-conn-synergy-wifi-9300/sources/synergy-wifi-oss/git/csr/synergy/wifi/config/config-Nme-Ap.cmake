###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

include(${CSR_WIFI_ROOT}/config/config-Nme.cmake)

csr_set_cache_parameter(CSR_WIFI_AP_ENABLE   VALUE ON)
csr_set_cache_parameter(CSR_WIFI_DHCP_ENABLE VALUE ON)
csr_set_cache_parameter(CSR_WIFI_P2P_INVITATION_PERSISTENT_ENABLE   VALUE ON)
csr_set_cache_parameter(CSR_WIFI_11H_ENABLE   VALUE ON)

# Partial Feature Configuration
include(${CSR_WIFI_ROOT}/config/partial-security-ap.cmake)
