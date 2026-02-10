################################################################################
# Manually-generated file. You are allowed to edit!
################################################################################
SUMMARY = "GENIVI Persistence administration service"
MAINTAINER = "Continental"
HOMEPAGE = "http://www.genivi.org"
DESCRIPTION = "Persistence administration service"
SECTION = "base"
LICENSE = "MPLv2"
PR = "r17"
PV = "1.0.11"
DEPENDS = "glib-2.0 dlt-daemon libjson oip-oss-ssw-pers-common-lib oip-oss-ssw-libarchive oip-oss-ssw-node-state-manager systemd"

# Specifying which folder our package extracts to
S = "${WORKDIR}/git"

# The build system uses the S variable as the default directory when searching files listed in LIC_FILES_CHKSUM.
LIC_FILES_CHKSUM = "file://COPYING;md5=815ca599c9df247a0c7f619bab123dad"

SRC_URI = "${CONTI_GIT_SERVER}/persistence/genivi/persistence-administrator;${CONTI_GIT_PARAMS}branch=Continental_1"
SRCREV = "447a04215581e422a782deebc4388c31e446fb39"

inherit autotools systemd pkgconfig

# Set variables for systemd base class
SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE = "pas-daemon.service"

# Pass extra parameters to configure to adjust includedir
EXTRA_OECONF  = "--includedir=${includedir}/oip/public/OIP_SSW/Persistence/PersistenceMgmt/Administrator"

FILES_${PN}-systemd += "${systemd_unitdir}/system/pas-daemon.service"
FILES_${PN}-systemd += "${datadir}/dbus-1/system-services"

do_configure_prepend () { 
mkdir -p ${S}/m4
}

PACKAGES =+ "${PN}-test"
FILES_${PN}-test = "${bindir}/*test*"



