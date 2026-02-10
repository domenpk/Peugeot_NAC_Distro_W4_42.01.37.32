# Copyright (c) Continental AG and subsidiaries 2016
# Alle Rechte vorbehalten. All Rights Reserved.
# The reproduction, transmission or use of this document or its contents is
# not permitted without express written authority.
# Offenders will be liable for damages. All rights, including rights created
# by patent grant or registration of a utility model or design, are reserved.
#
SUMMARY = "GENIVI Node State Manager"
DESCRIPTION = "Node State Manager"
SECTION = "base"
LICENSE = "MPLv2"
PV = "2.8.9"
PR = "r0"

DEPENDS = "glib-2.0 dlt-daemon systemd dbus oip-oss-ssw-persistence-client-library  oip-oss-ssw-node-state-manager-headers"

require oip-oss-ssw-node-state-manager.inc

S = "${WORKDIR}/git"

inherit autotools systemd pkgconfig

# Set variables for systemd base class
SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE = "nodestatemanager-daemon.service"

# Since BitBake doesn't call autogen.sh, do the necessary preparation here
do_configure_prepend () {
  mkdir -p m4
  mkdir -p doc
}

do_install_append() {
    rm -f ${D}${libdir}/pkgconfig/node-state-manager.pc
    rm -rf ${D}${datadir}/dbus-1/interfaces
    rm -rf ${D}${prefix}/include/
}

# Pass extra parameters to configure to adjust includedir and dbusinterfacesdir
EXTRA_OECONF  = "--includedir=${includedir}/oip/public/OIP_SSW/Lifecycle/NodeStateManagement"
EXTRA_OECONF += "--with-dbusinterfacesdir=/usr/share/dbus-1/interfaces/oip/public"
EXTRA_OECONF += "--with-nodestatemanager-user=lcnsm"

# Add a test package to the packages cerated by this recipe and install test binaries there
PACKAGES =+ " ${PN}-test"
FILES_${PN}-test = "${libdir}/libNodeStateMachineTest.so ${bindir}/NodeStateTest"

# Add dbus system bus configuration to packaged files
FILES_${PN} += "${sysconfdir}/dbus-1"

# Add service file for dbus activation
FILES_${PN}-systemd += "/usr/share/dbus-1/system-services"

# Include the dbus interface descriptions in the dev package
FILES_${PN}-dev += "${datadir}/dbus-1/interfaces"

# Add a configuration package
PACKAGES =+ " ${PN}-cfg"
FILES_${PN}-cfg += " ${sysconfdir}/node-state-manager.conf"
FILES_${PN}-cfg += " ${sysconfdir}/nsm-shutdown-groups.conf"

# The node-state-manager recipe before was missing the prefix "oip-oss-ssw".
# Therefore old recipe versions may exist. Replace their outcome...
RREPLACES_${PN} = "node-state-manager"
RREPLACES_${PN}-dbg = "node-state-manager-dbg"
RREPLACES_${PN}-dev = "node-state-manager-dev"

RPROVIDES_${PN} += "node-state-manager"
PROVIDES += "node-state-manager"
