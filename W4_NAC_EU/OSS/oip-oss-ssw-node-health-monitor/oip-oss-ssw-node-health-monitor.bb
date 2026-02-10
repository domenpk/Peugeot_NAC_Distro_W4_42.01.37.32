# Recipe meta data
SUMMARY = "Node Health Monitor - Observer system health"
DESCRIPTION = "The Node Health Monitor (NHM) will usually be started by   \
               systemd and will interact with application plug-ins to     \
               inform it that a component has failed in the system.       \
               Additionally the NHM will test a number of product defined \
               criteria with the aim to ensure that userland is stable    \
               and functional."
AUTHOR = "Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>"
HOMEPAGE = "http://www.genivi.org"
BUGTRACKER = "http://www.genivi.org"
SECTION = "base"
LICENSE = "MPLv2"

# Name (PN) is derived from recipe name. Set version and revision here
PV = "2.2.9"
PR = "r0"

# Compile time dependencies of the NHM
DEPENDS = "glib-2.0 dlt-daemon systemd dbus oip-oss-ssw-node-state-manager oip-oss-ssw-persistence-client-library"

# Set the source directory S
SRC_URI = "${CONTI_GIT_SERVER}/lifecycle-support/node-health-monitor;${CONTI_GIT_PARAMS}branch=master"
SRCREV = "b00be7aec27666932848c778855aa31f8ef88dcd"
S = "${WORKDIR}/git"


inherit autotools systemd pkgconfig

# Set variables for systemd base class
SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE = "node-health-monitor.service"

# Pass extra parameters to configure to adjust includedir and dbusinterfacesdir
EXTRA_OECONF  = "--includedir=${includedir}/oip/public/OIP_SSW/Lifecycle/node-health-monitor"
EXTRA_OECONF += "--with-dbusinterfacesdir=/usr/share/dbus-1/interfaces/oip/public"

# Create package to store configuration
PACKAGES =+ "${PN}-cfg"

# Fill cfg package and add dbus interfaces to dev package
FILES_${PN}     += "${sysconfdir}/dbus-1"
FILES_${PN}     += "/usr/share/dbus-1/system-services"
FILES_${PN}-cfg += "${sysconfdir}/node-health-monitor.conf"
FILES_${PN}-dev += "${datadir}/dbus-1/interfaces"
