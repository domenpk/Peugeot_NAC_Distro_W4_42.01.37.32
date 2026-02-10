################################################################################
# Manually-generated file. You are allowed to edit!
################################################################################
SUMMARY = "GENIVI Persistence common"
MAINTAINER = "Continental"
HOMEPAGE = "http://www.genivi.org"
DESCRIPTION = "Persistence common library"
SECTION = "base"
LICENSE = "MPLv2"
PR = "r20"
PV = "2.1.6"
DEPENDS = "dlt-daemon glib-2.0 sqlite3 oip-oss-ssw-node-state-manager-headers"

# Specifying which folder our package extracts to
S = "${WORKDIR}/git"

# The build system uses the S variable as the default directory when searching files listed in LIC_FILES_CHKSUM.
LIC_FILES_CHKSUM = "file://COPYING;md5=815ca599c9df247a0c7f619bab123dad"

SRC_URI = "${CONTI_GIT_SERVER}/persistence/genivi/persistence-common-object;${CONTI_GIT_PARAMS}branch=Continental_1"
SRCREV = "438fb154f7a2dca25ad5289eacf526cb4d3089ff"

inherit autotools pkgconfig

EXTRA_OECONF = "--includedir=${includedir}/oip/public/OIP_SSW/Persistence/PersistenceMgmt/common"
EXTRA_OECONF += "--with-dbusinterfacesdir=/usr/share/dbus-1/interfaces/protected"

do_configure_prepend () { 
mkdir -p ${S}/m4
}
