###############################################################################
#
# Copyright (c) 2012-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

csr_set_cache_parameter(CSR_WIFI_SECURITY_ENABLE                            VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_PMK_CACHING_ENABLE                VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_WPA_PERSONAL_SUPPLICANT_ENABLE    VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_WPS_ENABLE                        VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_EAP_ENABLE                        VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_TLS_ENABLE                        VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_TTLS_ENABLE                       VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_LEAP_ENABLE                       VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_FAST_ENABLE                       VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_SIM_ENABLE                        VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_AKA_ENABLE                        VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_PEAP_ENABLE                       VALUE ON)

if (EXISTS ${CSR_WIFI_ROOT}/src/security/csr_wapi)
    csr_set_cache_parameter(CSR_WIFI_SECURITY_WAPI_ENABLE                   VALUE ON)
endif()
