###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
#  
###############################################################################

csr_add_subdirectory(common)
csr_install_directory(COMPONENT CSR_COMPONENT_WIFI_GPL common)
csr_install_directory(COMPONENT CSR_COMPONENT_WIFI_CSR_ONLY_NATIVE_DRIVER common)
csr_add_subdirectory(driver)
csr_add_subdirectory(hostapd)
csr_add_subdirectory(tools)
csr_add_subdirectory(wpa_supplicant)
