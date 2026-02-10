DESCRIPTION = "Library interface to the XKB compiler"
HOMEPAGE = "http://xkbcommon.org"
AUTHOR = "xkbcommon.org"
MAINTAINER = "xkbcommon.org"

LICENSE = "MIT-X"
LIC_FILES_CHKSUM = "file://COPYING;md5=469a86f811ec5d6bba592811c3005a2a"    

GITREV = "2cb6c35b8788add691ef619a6111c6e67b252089"

SRC_URI = " \
   http://xkbcommon.org/download/libxkbcommon-${PV}.tar.bz2 \
   file://remove_unknown_xorg_testset_declaration.patch \
"

SRC_URI[md5sum] = "2be3d4a255d02c7d46fc6a9486f21f6a"
SRC_URI[sha256sum] = "74eb0a121ca3998015fd687591426bb15c524645a72cf602831b2e729172fb42"

PV = "0.2.0"
PR = "r1"
DEPENDS = "xproto kbproto util-macros bison-native flex-native"

S = "${WORKDIR}/libxkbcommon-0.2.0"

inherit autotools pkgconfig

FILES_${PN} += " \
   ${datadir}/X11/xkb/* \
"
