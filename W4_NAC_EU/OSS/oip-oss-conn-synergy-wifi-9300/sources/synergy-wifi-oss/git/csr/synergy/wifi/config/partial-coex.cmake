###############################################################################
#
# Copyright (c) 2012-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

csr_set_cache_parameter(CSR_WIFI_COEX_ENABLE        VALUE ON)

# Optional Internal Development configuration
include(${CSR_WIFI_ROOT}/config/devel/partial-coex.cmake OPTIONAL)