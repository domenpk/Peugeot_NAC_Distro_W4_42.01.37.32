##############################################################################
#
# Copyright (c) 2011-2016 Qualcomm Technologies International, Ltd.
#       All rights reserved
#
##############################################################################

csr_include_directories(COMPONENT CSR_COMPONENT_WIFI
                                  ${CSR_WIFI_ROOT}/inc
                                  ${CSR_WIFI_ROOT}/src/inc
                                  ${CSR_WIFI_ROOT}/src/hip/inc
                                  ${CSR_WIFI_ROOT}/platforms/pclin/driver
                                  ${CSR_FRW_ROOT}/gsp/inc
                                  ${CSR_FRW_ROOT}/bsp/inc
                                  ${CSR_FRW_ROOT}/bsp/ports/pclin/inc
                        COMPONENT CSR_COMPONENT_WIFI_CSR_ONLY_NATIVE_DRIVER
                                  ${CSR_WIFI_ROOT}/inc
                                  ${CSR_WIFI_ROOT}/src/inc
                                  ${CSR_WIFI_ROOT}/src/hip/inc
                                  ${CSR_WIFI_ROOT}/platforms/pclin/driver
                                  ${CSR_FRW_ROOT}/gsp/inc
                                  ${CSR_FRW_ROOT}/bsp/inc
                                  ${CSR_FRW_ROOT}/bsp/ports/pclin/inc)

set(FRW_LIBS
    csr_framework_ext
    csr_fs
    csr_formatted_io
    csr_log
    csr_core_msg_converter
    csr_panic
    csr_pmem
    csr_unicode
    csr_util)

set(WIFI_LIBS
    csr_wifi_mib
    csr_wifi_router_lib
    csr_wifi_router_ctrl_lib
    csr_wifi_sme_lib
    csr_wifi_util
    csr_wifi_porting_extra)

set(SRCS
    csr_wifi_driver_ioctl.c
    csr_wifi_driver_log.c
    csr_wifi_driver_log_decode.c
    csr_wifi_driver_log_decode_hip.c
    csr_wifi_driver_mib.c
    csr_wifi_driver_sme_drv.c
    csr_wifi_driver_config.c
    csr_wifi_driver_config_lib.c
    csr_wifi_driver_manager.c)

if (CSR_PLATFORM STREQUAL "LINUX")
else (CSR_PLATFORM STREQUAL "LINUX")
    set(SRCS ${SRCS} android/getsubopt.c)
endif (CSR_PLATFORM STREQUAL "LINUX")

set(HDRS
    csr_wifi_driver_ioctl.h
    csr_wifi_driver_sme_drv.h
    csr_wifi_driver_config_lib.h
    csr_wifi_driver_log.h
    ${CSR_WIFI_ROOT}/inc/csr_wifi_mib.h
    ${CSR_WIFI_ROOT}/inc/csr_wifi_sme_prim.h)

set(PURGE_CODE PURGE_DEFINES CSR_ONLY_NOTES CSR_ONLY_DEBUG)

# ----------------------------------------------------------------
# Build targets
# ----------------------------------------------------------------
csr_add_executable(csr_wifi_driver_config 
                   COMPONENT CSR_COMPONENT_WIFI
                   ${PURGE_CODE} SOURCES csr_wifi_driver_config_lib.c csr_wifi_driver_config.c
                   ${PURGE_CODE} HEADERS ${HDRS}
                   LIBRARIES SYSTEM)

csr_add_executable(csr_wifi_driver_manager
                   COMPONENT CSR_COMPONENT_WIFI
                   ${PURGE_CODE} SOURCES csr_wifi_driver_manager.c csr_wifi_driver_sme_drv.c
                   ${PURGE_CODE} HEADERS ${HDRS}
                   LIBRARIES SYSTEM)

csr_add_executable(csr_wifi_driver_config_native
                   COMPONENT CSR_COMPONENT_WIFI_CSR_ONLY_NATIVE_DRIVER
                   SOURCES csr_wifi_driver_config_lib.c csr_wifi_driver_config.c
                   HEADERS ${HDRS}
                   LIBRARIES SYSTEM)

csr_add_executable(csr_wifi_driver_manager_native
                   COMPONENT CSR_COMPONENT_WIFI_CSR_ONLY_NATIVE_DRIVER
                   ${PURGE_CODE} SOURCES csr_wifi_driver_manager.c csr_wifi_driver_sme_drv.c
                   ${PURGE_CODE} HEADERS ${HDRS}
                   LIBRARIES SYSTEM)

csr_add_executable(csr_wifi_driver_mib
                   COMPONENT CSR_COMPONENT_WIFI
                   ${PURGE_CODE} SOURCES csr_wifi_driver_mib.c csr_wifi_driver_ioctl.c
                   ${PURGE_CODE} HEADERS ${HDRS}
                   LIBRARIES ${WIFI_LIBS} ${FRW_LIBS} SYSTEM)

csr_add_executable(csr_wifi_driver_log
                   COMPONENT CSR_COMPONENT_WIFI
                   ${PURGE_CODE} SOURCES csr_wifi_driver_log.c csr_wifi_driver_ioctl.c
                   ${PURGE_CODE} HEADERS ${HDRS}
                   LIBRARIES ${WIFI_LIBS} ${FRW_LIBS} SYSTEM)

csr_add_executable(csr_wifi_driver_log_decode
                   COMPONENT CSR_COMPONENT_WIFI
                   ${PURGE_CODE} SOURCES csr_wifi_driver_log_decode.c csr_wifi_driver_log_decode_hip.c
                   ${PURGE_CODE} HEADERS ${HDRS}
                   LIBRARIES ${WIFI_LIBS} ${FRW_LIBS} SYSTEM)

add_custom_target(csr_wifi_driver_tools
                  COMMAND ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_manager
                  COMMAND ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_config
                  COMMAND ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_mib
                  COMMAND ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_log
                  COMMAND ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_log_decode
                 )
# ----------------------------------------------------------------

# ----------------------------------------------------------------
# Install target
# ----------------------------------------------------------------
if (CSR_PLATFORM STREQUAL "LINUX")
add_custom_target(csr_wifi_driver_tools_install
                  COMMAND cp -f ${PROJECT_BINARY_DIR}/bin/wifi/csr_wifi_driver_config     /usr/sbin/csr_wifi_driver_config
                  COMMAND cp -f ${PROJECT_BINARY_DIR}/bin/wifi/csr_wifi_driver_manager    /usr/sbin/csr_wifi_driver_manager
                  COMMAND cp -f ${PROJECT_BINARY_DIR}/bin/wifi/csr_wifi_driver_mib        /usr/sbin/csr_wifi_driver_mib
                  COMMAND cp -f ${PROJECT_BINARY_DIR}/bin/wifi/csr_wifi_driver_log        /usr/sbin/csr_wifi_driver_log
                  COMMAND cp -f ${PROJECT_BINARY_DIR}/bin/wifi/csr_wifi_driver_log_decode /usr/sbin/csr_wifi_driver_log_decode
                  COMMAND cp -f ${CSR_WIFI_ROOT}/platforms/pclin/tools/unififw            /usr/sbin/unififw
                  COMMAND ln -sf /usr/sbin/csr_wifi_driver_config                         /usr/sbin/unifi_config
                  COMMAND ln -sf /usr/sbin/csr_wifi_driver_manager                        /usr/sbin/unifi_manager
                  DEPENDS csr_wifi_driver_tools)

add_custom_target(csr_wifi_driver_tools_install_sudo
                  COMMAND sudo ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_tools_install
                  DEPENDS csr_wifi_driver_tools)
endif (CSR_PLATFORM STREQUAL "LINUX")
# ----------------------------------------------------------------

# ----------------------------------------------------------------
# Native Install target
# ----------------------------------------------------------------
add_custom_target(csr_wifi_driver_tools_native
                  COMMAND ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_config_native
                  COMMAND ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_manager_native
                 )

add_custom_target(csr_wifi_driver_tools_native_install
                  COMMAND cp -f ${PROJECT_BINARY_DIR}/bin/wifi/csr/only/native/driver/csr_wifi_driver_config_native   /usr/sbin/csr_wifi_driver_config
                  COMMAND cp -f ${PROJECT_BINARY_DIR}/bin/wifi/csr/only/native/driver/csr_wifi_driver_manager_native  /usr/sbin/csr_wifi_driver_manager
                  COMMAND cp -f ${CSR_WIFI_ROOT}/platforms/pclin/tools/unififw                                        /usr/sbin/unififw
                  COMMAND ln -sf /usr/sbin/csr_wifi_driver_config                                                     /usr/sbin/unifi_config
                  COMMAND ln -sf /usr/sbin/csr_wifi_driver_manager                                                    /usr/sbin/unifi_manager
                  DEPENDS csr_wifi_driver_tools_native)

add_custom_target(csr_wifi_driver_tools_native_install_sudo
                  COMMAND sudo ${CMAKE_MAKE_PROGRAM} csr_wifi_driver_tools_native_install
                  DEPENDS csr_wifi_driver_tools_native)
# ----------------------------------------------------------------
