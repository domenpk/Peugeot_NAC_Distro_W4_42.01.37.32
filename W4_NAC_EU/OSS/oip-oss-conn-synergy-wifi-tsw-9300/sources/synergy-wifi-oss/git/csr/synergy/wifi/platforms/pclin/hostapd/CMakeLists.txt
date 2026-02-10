###############################################################################
#
# Copyright (c) 2014-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
#  
###############################################################################

# Add the hostapd patch files to the WIFI GPL component 
csr_add_files(COMPONENT CSR_COMPONENT_WIFI_GPL
              FILES
              hostapd_2.0_csr.patch)
