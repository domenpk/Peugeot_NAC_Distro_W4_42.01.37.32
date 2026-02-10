###############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#
#                All rights reserved
#
#
###############################################################################

# ------------------------------------------------------------------------------
# TEMPORARY DEFINES
# ------------------------------------------------------------------------------
# Enable this to enable logging.
# 0 -> 5
# 0 == No  Logging
# 5 == All Logging
csr_define_cache_parameter(CSR_LOG_TEXT_LEVEL
                           TYPE STRING
                           DEFAULT 5
                           DESCRIPTION "Set the Level of Trace to be compiled in"
                           STRINGS 0 1 2 3 4 5)

# ------------------------------------------------------------------------------
# Wifi Chip Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_CHIP_TYPE
                           TYPE STRING
                           DEFAULT CSR603X
                           DESCRIPTION "Wi-Fi Chip Type"
                           STRINGS CSR603X)
if (CSR_WIFI_CHIP_TYPE STREQUAL "CSR603X")
    set (CSR_WIFI_CHIP_TYPE_CSR603X 1)
endif()
                           
# ------------------------------------------------------------------------------
# Core Wifi Stack Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_NME_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Nme Support")

csr_define_cache_parameter(CSR_WIFI_PTEST_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Ptest Support")

csr_define_cache_parameter(CSR_WIFI_PTEST_CPP_VERSION_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Ptest CPP version"
                           DEPENDS CSR_WIFI_PTEST_ENABLE)

csr_define_cache_parameter(CSR_WIFI_PTEST_PS_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Ptest Persistant Store Operations (cpp_version only)"
                           DEPENDS CSR_WIFI_PTEST_CPP_VERSION_ENABLE)

csr_define_cache_parameter(CSR_WIFI_COEX_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Bt Coexistance Support")

csr_define_cache_parameter(CSR_WIFI_80211_K_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable 802.11 K Radio Measurement functionality")

csr_define_cache_parameter(CSR_WIFI_80211_R_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable 802.11 R Fast Roaming functionality")

csr_define_cache_parameter(CSR_WIFI_MAX_INTERFACES
                           TYPE STRING
                           DEFAULT 3
                           DESCRIPTION "Max supported interfaces")

csr_define_cache_parameter(CSR_WIFI_11H_ENABLE
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Enable 802.11 H Spectrum Management Functionality")

csr_define_cache_parameter(CSR_WIFI_DFS_ENABLE
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Enable new code for 802.11 DFS")


if (CSR_WIFI_PTEST_CPP_VERSION_ENABLE)
    set (CSR_WIFI_GROUP_PTEST cpp_version)
elseif (CSR_WIFI_PTEST_ENABLE)
    set (CSR_WIFI_GROUP_PTEST c_version)
endif()

# ------------------------------------------------------------------------------
# Access Point Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_AP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable AP/P2P Support")

csr_define_cache_parameter(CSR_WIFI_P2P_INVITATION_PERSISTENT_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable P2P Invitation and Persistent Support")

csr_define_cache_parameter(CSR_WIFI_AP_USE_PSCHED_MCAST_BURST_MODE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Packet Scheduler burst mode for the multicast queue")

# ------------------------------------------------------------------------------
# Wifi Security Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_SECURITY_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security")

csr_define_cache_parameter(CSR_WIFI_SECURITY_PMK_CACHING_ENABLE
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "PMK Caching for faster WPA2 Enterprise roaming"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_WPA_PERSONAL_SUPPLICANT_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security Wpa/Wpa2 Personel Supplicant"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_WPA_PERSONAL_AUTHENTICATOR_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security Wpa/Wpa2 Personel Authenicator"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_WPS_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security WPS"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

if (CSR_COMPONENT_WIFI_WAPI)
    csr_define_cache_parameter(CSR_WIFI_SECURITY_WAPI_ENABLE
                               TYPE BOOL
                               DEFAULT OFF
                               DESCRIPTION "Enable Security Wapi"
                               DEPENDS CSR_WIFI_SECURITY_ENABLE)

    csr_define_cache_parameter(CSR_WIFI_SECURITY_WAPI_AUTHENTICATOR_ENABLE
                               TYPE BOOL
                               DEFAULT OFF
                               DESCRIPTION "Enable Security Wapi Authenticator"
                               DEPENDS CSR_WIFI_SECURITY_WAPI_ENABLE)
endif()

csr_define_cache_parameter(CSR_WIFI_80211_W_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable 802.11 W Management Frame Protection")

csr_define_cache_parameter(CSR_WIFI_SECURITY_EAP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security EAP plugins"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_TLS_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security plugin TLS"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_TTLS_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security plugin TTLS"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_LEAP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security plugin LEAP"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_FAST_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security plugin FAST"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_SIM_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security plugin SIM"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_AKA_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security plugin AKA"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

csr_define_cache_parameter(CSR_WIFI_SECURITY_PEAP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Security plugin PEAP"
                           DEPENDS CSR_WIFI_SECURITY_ENABLE)

# ------------------------------------------------------------------------------
# Debug Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_PBC_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Wifi Programming By Contract assetsr")

csr_define_cache_parameter(CSR_WIFI_FSM_DUMP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Wifi FSM Dump facility. (Disable to limit FSM memory use)")

csr_define_cache_parameter(CSR_WIFI_PROFILING_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable profiling code")

csr_define_cache_parameter(CSR_WIFI_PROFILING_CRYPTO_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable profiling code : Crypto")

csr_define_cache_parameter(CSR_WIFI_PROFILING_SECURITY_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable profiling code : Security")

# ------------------------------------------------------------------------------
# Porting Code Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_PORTING_EXTERNAL_AMP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Csr Wifi Amp Api for external BT Stacks and Unit Test support")

csr_define_cache_parameter(CSR_WIFI_PORTING_FILE_ACCESS
                           TYPE STRING
                           DEFAULT CsrFileAndStatic
                           DESCRIPTION "Select Ported File implementation to use (CsrFile, Static, CsrFileAndStatic)"
                           STRINGS CsrFile Static CsrFileAndStatic)
if (CSR_WIFI_PORTING_FILE_ACCESS STREQUAL "CsrFile")
    set (CSR_WIFI_PORTING_FILE_FS_ONLY 1)
elseif (CSR_WIFI_PORTING_FILE_ACCESS STREQUAL "Static")
    set (CSR_WIFI_PORTING_FILE_STATIC_ONLY 1)
endif()

# Do not use fflush when on Nuclues BDB2/BDB3 as it is not supported
set(CSR_WIFI_PORTING_LOG_PRINTF_FLUSH_ENABLE_DEFAULT ON)
if (CSR_PLATFORM STREQUAL "BDB2" OR CSR_PLATFORM STREQUAL "BDB3")
    # Do not use fflush() when on BDB Nucleus as it is not supported
    set(CSR_WIFI_PORTING_LOG_PRINTF_FLUSH_ENABLE_DEFAULT OFF)
endif()
csr_define_cache_parameter(CSR_WIFI_PORTING_LOG_PRINTF_FLUSH_ENABLE
                           TYPE BOOL
                           DEFAULT ${CSR_WIFI_PORTING_LOG_PRINTF_FLUSH_ENABLE_DEFAULT}
                           DESCRIPTION "Use fflush with the Wifi Porting Printf implementation")

set(CSR_WIFI_PORTING_LOG_PRINTF_FORMATTED_TIMESTAMP_ENABLE_DEFAULT ON)
if (CSR_PLATFORM STREQUAL "WINDOWS")
    # Do not use localtime_r when on WINDOWS as it is not supported
    set(CSR_WIFI_PORTING_LOG_PRINTF_FORMATTED_TIMESTAMP_ENABLE_DEFAULT OFF)
endif()

if (CSR_PLATFORM STREQUAL "LINUX")
# Set the default warnings for the compiler
set (CMAKE_C_FLAGS_INIT                         "-W -Wall -Wno-unused-parameter -Wdeclaration-after-statement -D_REENTRANT -fno-strict-aliasing")
set (CMAKE_CXX_FLAGS_INIT                       "-W -Wall -Wno-unused-parameter -Wdeclaration-after-statement -D_REENTRANT -fno-strict-aliasing")

# Definition of compiler switches for profilling, warnings as error and force ANSI. 
set (CSR_BUILD_PROFILING_COMPILE_FLAGS          "--coverage -fprofile-arcs -ftest-coverage")
set (CSR_BUILD_PROFILING_LIBS                   "gcov")
if (CSR_WIFI_PTEST_CPP_VERSION_ENABLE)
set (CSR_BUILD_NOWARNINGS                       "")
else ()
set (CSR_BUILD_NOWARNINGS                       "-Werror")
endif()
set (CSR_BUILD_FORCEANSI                        "-ansi -pedantic")
set (CSR_FUNCATTR_NORETURN                      "x __attribute__ ((noreturn))")
endif()

csr_define_cache_parameter(CSR_WIFI_PORTING_LOG_PRINTF_FORMATTED_TIMESTAMP_ENABLE
                           TYPE BOOL
                           DEFAULT ${CSR_WIFI_PORTING_LOG_PRINTF_FORMATTED_TIMESTAMP_ENABLE_DEFAULT}
                           DESCRIPTION "Use YYYY/MM/DD-HH:MM:SS.ms timestampformat with the Wifi Porting Printf implementation")

csr_define_cache_parameter(CSR_WIFI_PORTING_ROUTER_IPC_TX_THREAD_ENABLE
                           TYPE BOOL
                           DEFAULT TRUE
                           DESCRIPTION "Use a thread when write the the Linux drivers char device")

csr_define_cache_parameter(CSR_WIFI_PORTING_PMEM_DEBUG_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enables CsrPmemAlloc and CsrPmemFree tracking and reporting")

csr_define_cache_parameter(CSR_WIFI_PORTING_MIB_TEXT_NAME_LOOKUP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enables Mib Name Lookup functions. (Useful for Debug but has a performance and Code Size Hit)")

if (CSR_WIFI_GROUP_ROUTER STREQUAL "Router_Remote")
    set(CSR_WIFI_REMOTE_ROUTING_ENABLE ON)
endif()

# ------------------------------------------------------------------------------
# Test Engine Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_TE_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Test Engine support")

csr_define_cache_parameter(CSR_WIFI_TE_SOCK_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Test Engine Socket support")


# ------------------------------------------------------------------------------
# Csr Wifi Hip
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_HIP_TRACE_LEVEL
                           TYPE STRING
                           DEFAULT 0
                           DESCRIPTION "Enable this option to generate trace output from the HIP.")

csr_define_cache_parameter(CSR_WIFI_HIP_SDIO_BLOCK_SIZE
                           TYPE STRING
                           DEFAULT 256
                           DESCRIPTION "Set the SDIO block size. 0: Use recommended SDIO block size.")

csr_define_cache_parameter(CSR_WIFI_HIP_PRIORITY
                           TYPE STRING
                           DEFAULT 2
                           DESCRIPTION "Thread priority of HIP 0: Highest -> 4: Lowest"
                           STRINGS 0 1 2 3 4)

csr_define_cache_parameter(CSR_WIFI_HIP_NUM_COREDUMP_BUFFERS
                           TYPE STRING
                           DEFAULT 5
                           DESCRIPTION "Number of mini-coredump buffers to allocate at startup")

csr_define_cache_parameter(CSR_WIFI_HIP_SUSPEND_ENABLE
                           TYPE BOOL 
                           DEFAULT ON
                           DESCRIPTION "HIP supports suspend/resume")

csr_define_cache_parameter(CSR_WIFI_HIP_SUSPEND_WOL
                           TYPE BOOL 
                           DEFAULT OFF
                           DESCRIPTION "Wifi chip remains on during suspend")

csr_define_cache_parameter(CSR_WIFI_HIP_SUSPEND_WAKE_PIO
                           TYPE BOOL 
                           DEFAULT OFF
                           DESCRIPTION "Wifi chip wakes host with PIO")

csr_define_cache_parameter(CSR_WIFI_HIP_PSCHED_MOD
                           TYPE STRING
                           DEFAULT 32
                           DESCRIPTION "Packet Scheduler maximum outstanding data")

csr_define_cache_parameter(CSR_WIFI_HIP_PSCHED_MOD_ALGO
                           TYPE STRING
                           DEFAULT 2
                           DESCRIPTION "Packet Scheduler maximum outstanding data algorithm: 1: Ignore next VIF signal 2: Use next VIF signal"
                           STRINGS 1 2)

csr_define_cache_parameter(CSR_WIFI_HIP_PSCHED_SMOD_HIST
                           TYPE STRING
                           DEFAULT 20
                           DESCRIPTION "Packet Scheduler percentage of SMOD available before QS re-enabled.")

csr_define_cache_parameter(CSR_WIFI_HIP_EMULATE_SDIO_ERRORS
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Create SDIO errors to test f/w rewind")

csr_define_cache_parameter(CSR_WIFI_HIP_DEBUG_OFFLINE_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable this option to use debug features that use buffers for recording information to be interpreted offline.")

csr_define_cache_parameter(CSR_WIFI_HIP_SDIO_TRACE_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable this option to record SDIO transactions in an offline debug buffer.")

csr_define_cache_parameter(CSR_WIFI_HIP_DATA_PLANE_PROFILE_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable this option to record SDIO data plane indicators in an offline debug buffer.")

if (CSR_PLATFORM STREQUAL "LINUX" OR CSR_PLATFORM STREQUAL "ANDROID")
csr_define_cache_parameter(CSR_WIFI_SPINLOCK_SUPPORT
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Spinlock support")
else (CSR_PLATFORM STREQUAL "LINUX" OR CSR_PLATFORM STREQUAL "ANDROID")
csr_define_cache_parameter(CSR_WIFI_SPINLOCK_SUPPORT
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Spinlock support")
endif (CSR_PLATFORM STREQUAL "LINUX" OR CSR_PLATFORM STREQUAL "ANDROID")

# ------------------------------------------------------------------------------
# Csr Wifi Linux Driver
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_DRIVER_SDIO_DRIVER
                           TYPE STRING
                           DEFAULT "mmc"
                           DESCRIPTION "Linux Driver SDIO Type: mmc, emb, mmc_fs, mobstor, emb_csr"
                           STRINGS mmc emb mmc_fs mobstor emb_csr)

csr_define_cache_parameter(CSR_WIFI_DRIVER_USE_HYDRA_DRIVER
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Use Hydra Driver API. ON - Auto mode, OFF - Manual mode - Used when CSR_WIFI_DRIVER_HYDRA on")

csr_define_cache_parameter(CSR_WIFI_DRIVER_HYDRA_PATH
                           TYPE STRING
                           DESCRIPTION "Linux Hydra Driver Path: Used when CSR_WIFI_DRIVER_USE_HYDRA_DRIVER=ON")

csr_define_cache_parameter(CSR_WIFI_DRIVER_HYDRA
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Support the Hydra chip architecture (as opposed to Cinderella)")

csr_define_cache_parameter(CSR_WIFI_DRIVER_EMB_BUILD_DEPENDENCIES_ENABLE
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Build the OSKA and SDIOEMB dependencies")

csr_define_cache_parameter(CSR_WIFI_DRIVER_SDIO_EMB_PATH
                           TYPE STRING
                           DEFAULT ${CSR_WIFI_ROOT}/platforms/pclin/common/sdioemb/main
                           DESCRIPTION "Linux Driver SDIO emb Path: Used when CSR_WIFI_DRIVER_SDIO_DRIVER=emb*")

csr_define_cache_parameter(CSR_WIFI_DRIVER_OSKA_PATH
                           TYPE STRING
                           DEFAULT ${CSR_WIFI_ROOT}/platforms/pclin/common/oska/main
                           DESCRIPTION "Linux Driver OSKA Path: Used when CSR_WIFI_DRIVER_SDIO_DRIVER=emb*")

csr_define_cache_parameter(CSR_WIFI_DRIVER_SDIO_EMB_CONFIG
                           TYPE STRING
                           DEFAULT "synergy"
                           DESCRIPTION "Linux Driver SDIOemb/OSKA/Hydra build type: debug, generic, synergy"
                           STRINGS debug generic synergy)

csr_define_cache_parameter(CSR_WIFI_DRIVER_EXTRA_SYMVERS
                           TYPE STRING
                           DESCRIPTION "Allow additional Module.symvers files to be passed to the driver build system")

csr_define_cache_parameter(CSR_WIFI_DRIVER_DEFER_TH_PROCESSING
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Linux Driver defer processing of to-host data until sdio from-host transactions have completed.")

csr_define_cache_parameter(CSR_WIFI_DRIVER_USE_NETIF_RX
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Linux Driver use netif_rx() instead of netif_rx_ni()")

csr_define_cache_parameter(CSR_WIFI_SINGLE_FUNCTION
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Single function card optimisation. Ignored for multifuction card. ON - Enable the optimisation, OFF - Disable the optimisation")

# CSR9800
csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_FIRMWARE_INSTALL_PATH
                           TYPE STRING
                           DEFAULT /lib/firmware
                           DESCRIPTION "Path to install Hydra patch and config files")

csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_MIB_INSTALL_PATH
                           TYPE STRING
                           DEFAULT ${CSR_WIFI_LINUX_HYDRA_FIRMWARE_INSTALL_PATH}/unifi-sdio-0
                           DESCRIPTION "Path to install Hydra WLAN MIB file")

csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_FIRMWARE_INSTALL_PATCH_FILE
                           TYPE STRING
                           DEFAULT ${CSR_WIFI_ROOT}/porting/files/patches/subsys2_patch0_fw0001870B.hcf
                           DESCRIPTION "Firmware patch file to install when installing the linux driver")

# csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_FIRMWARE_INSTALL_CURATOR_PATCH_FILE
#                            TYPE STRING
#                            DEFAULT ${CSR_WIFI_ROOT}/porting/files/patches/subsys0_patch0_fw000000b9.hcf
#                            DESCRIPTION "Curator firmware patch file to install when installing the linux driver")

# csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_FIRMWARE_CURATOR_LPC
#                            TYPE BOOL
#                            DEFAULT OFF
#                            DESCRIPTION "ON: Curator in LPC, OFF: Curator in ROM with a patch")

# csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_FIRMWARE_INSTALL_CURATOR_LPC_CONFIG_FILE
#                            TYPE STRING
#                            DEFAULT ${CSR_WIFI_ROOT}/porting/files/patches/subsys0_config0_lpc.hcf
#                            DESCRIPTION "Path to config file telling Curator to run from LPC")

# csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_FIRMWARE_INSTALL_CURATOR_CONFIG_FILE
#                            TYPE STRING
#                            DEFAULT ${CSR_WIFI_ROOT}/porting/files/patches/subsys0_config0.hcf
#                            DESCRIPTION "Path to config file telling Curator to run from ROM")

csr_define_cache_parameter(CSR_WIFI_LINUX_HYDRA_FIRMWARE_INSTALL_MIB_FILE
                           TYPE STRING
                           DEFAULT ${CSR_WIFI_ROOT}/porting/files/mibs/ufmib_9800_012D.dat
                           DESCRIPTION "Mib file to install when installing the linux driver")
# CSR6xxx
csr_define_cache_parameter(CSR_WIFI_LINUX_FIRMWARE_INSTALL_PATH
                           TYPE STRING
                           DEFAULT /lib/firmware/unifi-sdio-0
                           DESCRIPTION "Path to install Firmware Patch and Mib file")

csr_define_cache_parameter(CSR_WIFI_LINUX_FIRMWARE_INSTALL_PATCH_FILE
                           TYPE STRING
                           DEFAULT ${CSR_WIFI_ROOT}/porting/files/patches/sta.1404.xbv
                           DESCRIPTION "Firmware Patch file to install when installing the linux driver")

csr_define_cache_parameter(CSR_WIFI_LINUX_FIRMWARE_INSTALL_MIB_FILE
                           TYPE STRING
                           DEFAULT ${CSR_WIFI_ROOT}/porting/files/mibs/ufmib_m2501_no_coex.dat
                           DESCRIPTION "Mib file to install when installing the linux driver")

csr_define_cache_parameter(CSR_WIFI_DRIVER_COMPAT_OLD_USERMODEHELPER_API
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Force the Linux driver built for a 2.6.34 vanilla kernel to use the kernel API for launching user space programs defined in vanilla kernel version 2.6.34. This is only necessary when a 2.6.34 kernel has not been patched with the API used in kernels 2.6.35 onwards.")

csr_define_cache_parameter(CSR_WIFI_DRIVER_COMPAT_NEW_USERMODEHELPER_API
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Force the Linux driver to use the kernel API for launching user space programs defined in vanilla kernel version 2.6.34. This is only necessary when a 2.6.34 kernel has not been patched with the API used in kernels 2.6.35 onwards.")

csr_define_cache_parameter(CSR_WIFI_HYDRA_MIB_FETCH
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Ask the Hydra framework to fetch the MIB files.")

csr_define_cache_parameter(CSR_WIFI_DRIVER_SDIO_100MHZ
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable it when SDIO v3 is supported")


# ------------------------------------------------------------------------------
# Csr Wifi Application Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_APP_IP_TASK_ENABLE
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Enable Ip Stack support")

csr_define_cache_parameter(CSR_WIFI_APP_CONTROL_SOCKET_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "DemoBoot support for signalling via a control socket")

csr_define_cache_parameter(CSR_WIFI_APP_EXTERNAL_BT_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Application support for using an external Bt stack (like Bluez)")

csr_define_cache_parameter(CSR_WIFI_APP_LOG_PCAP_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Pcap logging code")

csr_define_cache_parameter(CSR_WIFI_APP_PORTING_LOG_PRINTF_ENABLE
                           TYPE BOOL
                           DEFAULT ON
                           DESCRIPTION "Enable Wifi Porting Printf implementation")

csr_define_cache_parameter(CSR_WIFI_SHIM_ENABLE
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable Wifi Shim layer for open source interface")
					   
						   
if (CSR_PLATFORM STREQUAL "BDB2" OR CSR_PLATFORM STREQUAL "BDB3")
    csr_define_cache_parameter(CSR_WIFI_APP_ETHERNET_ENABLE
                               TYPE BOOL
                               DESCRIPTION "Enable the Ethernet task in this application"
                               DEFAULT ON)
endif()

# ------------------------------------------------------------------------------
# Csr Wifi BT Stacks Combined Build Options
# ------------------------------------------------------------------------------
csr_define_cache_parameter(CSR_WIFI_BT_COMBINED_BUILD
                           TYPE BOOL
                           DEFAULT OFF
                           DESCRIPTION "Enable CSR Wifi BT Stack Combined Build support")

# Optional Internal Development configuration
include(${CSR_WIFI_ROOT}/config/devel/csr_wifi_devel_config.cmake OPTIONAL)

