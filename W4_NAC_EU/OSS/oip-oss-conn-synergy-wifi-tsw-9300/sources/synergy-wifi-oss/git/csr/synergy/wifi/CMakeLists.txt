##############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#       All rights reserved
#
##############################################################################

###### Include Wifi Version Numbers
include(${CSR_WIFI_ROOT}/ver.cmake)

###### Include the local configuration
set(CSR_WIFI_CONFIG_ROOT ${CSR_WIFI_ROOT}/config)
include(${CSR_WIFI_CONFIG_ROOT}/csr_wifi_config.cmake)
csr_add_subdirectory(config) 
include(${CSR_WIFI_CONFIG_ROOT}/csr_wifi_config.cmake)

csr_configure_install(paths.mk.in CSR_COMPONENT_WIFI)

csr_add_subdirectory(platforms)
csr_add_subdirectory(porting)
csr_add_subdirectory(src)
csr_add_subdirectory(test_engine)
csr_add_subdirectory(test)
csr_add_subdirectory(applications)
csr_add_subdirectory(example_apps)
csr_add_subdirectory(tools/java PLATFORM LINUX WINDOWS)
csr_add_subdirectory(tools/logtool)
csr_add_subdirectory(tools/mib PLATFORM LINUX WINDOWS)
csr_add_subdirectory(tools/codecheck)
csr_add_subdirectory(tools/release)

# Build system install rules
csr_install_buildsystem()
