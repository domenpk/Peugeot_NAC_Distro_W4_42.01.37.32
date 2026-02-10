# Recipe meta data
SUMMARY = "Node Resource Manager"
DESCRIPTION = "Links dbus methods and signals with cgroups monitoring"
AUTHOR = "Corneliu Manea <corneliu.manea@continental-corporation.com">
HOMEPAGE = "http://www.genivi.org"
BUGTRACKER = "http://www.genivi.org"
SECTION = "base"
LICENSE = "MPLv2"

# Name (PN) is derived from recipe name. Set version and revision here
PV = "1.1.1"
PR = "r3"

# Compile time dependencies of the NRM
DEPENDS = "dbus glib-2.0 dlt-daemon systemd dbus oip-oss-ssw-node-state-manager"

# Set the source directory S
SRC_URI = "${CONTI_GIT_SERVER}/lifecycle-support/node-resource-manager;${CONTI_GIT_PARAMS}branch=master"
SRCREV = "81a8fc241e3892bacae4433934e12faed52b95a4"
S = "${WORKDIR}/git"

inherit autotools systemd pkgconfig

# Set variables for systemd base class
SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE = "nrm.service"

# Pass extra parameters to configure to adjust includedir and dbusinterfacesdir
EXTRA_OECONF  = "--includedir=${includedir}/oip/public/OIP_SSW/Lifecycle/NodeResourceManager"
EXTRA_OECONF += "--with-dbusinterfacesdir=/usr/share/dbus-1/interfaces/oip/public"


# Create package to store configuration
PACKAGES =+ "${PN}-cfg"

# Fill cfg package and add dbus interfaces to dev package
FILES_${PN}-cfg     += "${sysconfdir}/dbus-1"
FILES_${PN}-cfg     += "${sysconfdir}/node-resource-manager.conf"
FILES_${PN}-systemd += "/usr/share/dbus-1/system-services"
FILES_${PN}-dev += "${datadir}/dbus-1/interfaces"
