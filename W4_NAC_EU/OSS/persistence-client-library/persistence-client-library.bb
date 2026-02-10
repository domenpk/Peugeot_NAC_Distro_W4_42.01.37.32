#######################################################################################################################
#
# Copyright (C) 2012 Continental Automotive Systems, Inc.
#
# Manually-generated file. You are allowed to edit!
#
#######################################################################################################################

S = "${WORKDIR}/git"
PR = "r45"
PV = "0.8.0"
AUTHOR = "Ingo.Huerner@xse.de"
LICENSE = "MPLv2"
SECTION = "libs"
SUMMARY = "Persistence Client Library"
DEPENDS = "dlt-daemon oip-oss-ssw-pers-common-lib oip-ssw-pers-com-cache oip-oss-ssw-node-state-manager-headers"
HOMEPAGE = "http://persistctrlmgr.sourceforge.net/"
MAINTAINER = "Continental"
DESCRIPTION = "The Persistence Subsystem is responsible to load and store persistent data. It is developed for the automotive industry in the context of the GENIVI Alliance to reflect the special demands for persistency during system start-up, during run-time and in the case of system shutdown."

# The build system uses the S variable as the default directory when searching files listed in LIC_FILES_CHKSUM.
LIC_FILES_CHKSUM = "file://COPYING;md5=6161c6840f21a000e9b52af81d2ca823"

inherit oip_git_submodule autotools pkgconfig
inherit oip-ssw-conti-patches

PACKAGES =+ "lib${PN} lib${PN}-static ${PN}-test"
EXTRA_OECONF += "--disable-static --enable-tests --includedir=${includedir}/oip/public/OIP_SSW/Persistence/ClientLibrary"

SRC_URI = "${CONTI_GIT_SERVER}/persistence/genivi/persistence-client-library;${CONTI_GIT_PARAMS}branch=master"
SRC_URI .= ";scmdata=keep"

SRCREV = "da863e2e60b23b1fd718b39e12a5ed26807dc752"

do_configure_prepend() {
    sed -i -e 's,noinst_PROGRAMS,bin_PROGRAMS,' ${S}/test/test_conti/Makefile.am
}

FILES_${PN}-test = "${bindir}/persistence_client_library_test_conti"
FILES_lib${PN} = "${libdir}/*.so.* ${sysconfdir}"
FILES_lib${PN}-static = "${libdir}/*.a"

RPROVIDES_lib${PN} += "liboip-oss-ssw-persistence-client-library"
PROVIDES += "oip-oss-ssw-persistence-client-library"
