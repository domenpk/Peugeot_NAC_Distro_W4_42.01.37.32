###############################################################################
#
# Copyright (c) 2012-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

csr_set_cache_parameter(CSR_WIFI_SECURITY_ENABLE                             VALUE ON)
csr_set_cache_parameter(CSR_WIFI_SECURITY_WPA_PERSONAL_AUTHENTICATOR_ENABLE  VALUE ON)

if (EXISTS ${CSR_WIFI_ROOT}/src/security/csr_wapi)
    csr_set_cache_parameter(CSR_WIFI_SECURITY_WAPI_ENABLE                    VALUE ON)
    csr_set_cache_parameter(CSR_WIFI_SECURITY_WAPI_AUTHENTICATOR_ENABLE      VALUE ON)
endif()
