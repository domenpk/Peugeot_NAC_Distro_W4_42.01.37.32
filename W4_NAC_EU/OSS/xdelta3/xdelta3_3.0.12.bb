DESCRIPTION = "Xdelta version 3 is a C library and command-line tool for delta compression using VCDIFF/RFC 3284 streams"
HOMEPAGE = "http://xdelta.org/"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=cf96fa0d649f7c7b16616d95e7880a73"

SRC_URI = "file://xdelta-release3_0_apl.zip \
           file://adapt_autoconf.patch"

S = "${WORKDIR}/xdelta-release3_0_apl/xdelta3"

PR = "r0"
PV = "3.0.12"

inherit autotools
