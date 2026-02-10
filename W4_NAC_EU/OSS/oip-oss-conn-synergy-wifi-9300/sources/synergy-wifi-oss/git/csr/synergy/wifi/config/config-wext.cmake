###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

csr_set_cache_parameter(CSR_WIFI_APP_CONTROL_SOCKET_ENABLE  VALUE ON)
csr_set_cache_parameter(CSR_WIFI_PORTING_FILE_FS_ONLY       VALUE ON)

# Partial Feature Configuration
include(${CSR_WIFI_ROOT}/config/partial-debug.cmake)

# Optional Internal Development configuration
include(${CSR_WIFI_ROOT}/config/partial-test_engine.cmake OPTIONAL)
include(${CSR_WIFI_ROOT}/config/devel/partial-omnicli.cmake OPTIONAL)

