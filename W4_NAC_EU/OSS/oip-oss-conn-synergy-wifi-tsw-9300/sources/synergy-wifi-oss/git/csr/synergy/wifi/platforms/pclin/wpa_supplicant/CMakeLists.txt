###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
#  
###############################################################################

# Add the WPA suuplicant patch files to the WIFI GPL component 
csr_add_files(COMPONENT CSR_COMPONENT_WIFI_GPL
              FILES
              wpa_supplicant_0.5.11_csr.patch
              wpa_supplicant_0.6.8_csr.patch
              wpa_supplicant_0.7.3_csr.patch
              wpa_supplicant_2.0_csr.patch)
