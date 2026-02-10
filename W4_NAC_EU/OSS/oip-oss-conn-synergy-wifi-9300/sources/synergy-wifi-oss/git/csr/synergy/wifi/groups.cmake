###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################
csr_define_group(CSR_WIFI_GROUP_ROUTER "Wifi Router Implementation" 
                 OPTION "Router" DEFAULT
                 OPTION "Router_Remote" PLATFORM_DEFAULT LINUX ANDROID)
                 
csr_define_group(CSR_WIFI_GROUP_PTEST  "Wifi PTest Implementation" 
                 OPTION "c_version" DEFAULT
                 OPTION "cpp_version")
