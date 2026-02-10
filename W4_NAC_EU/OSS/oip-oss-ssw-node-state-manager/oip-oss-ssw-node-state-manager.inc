###############################################################################
#
# Copyright (C) 2017 Continental Automotive Systems, Inc.
#
# Alle Rechte vorbehalten. All Rights Reserved.
# The reproduction, transmission or use of this document or its contents is
# not permitted without express written authority.
# Offenders will be liable for damages. All rights, including rights created
# by patent grant or registration of a utility model or design, are reserved.
#
###############################################################################

LICENSE = "MPLv2"
# Configure the license file and its checksum
LIC_FILES_CHKSUM = "file://COPYING;md5=815ca599c9df247a0c7f619bab123dad"

VERSION="2.8.11"
SRCREV = "75be33e9e15293847c8be7b64600f709ac06fd47"
PV = "${VERSION}+git${SRCPV}"

SRC_URI = "${CONTI_GIT_SERVER}/lifecycle-support/node-state-manager;${CONTI_GIT_PARAMS}branch=master_continental"

NSM_includedir = "oip/public/OIP_SSW/Lifecycle/NodeStateManagement"
dbusinterfacesdir = "/usr/share/dbus-1/interfaces/oip/public"
