inherit autotools pkgconfig

DESCRIPTION = "Wayland library"
HOMEPAGE    = "http://wayland.freedesktop.org"
AUTHOR      = "freedesktop.org"
MAINTAINER  = "freedesktop.org"
LICENSE     = "MIT"
INC_PR      = "r3"

PACKAGES = "${PN}-dev ${PN} ${PN}-dbg"

DEPENDS = "wayland-scanner-native expat libffi libxml2"

do_install_append() {
   rm -f ${D}${bindir}/wayland-scanner
   rm -f ${D}${libdir}/pkgconfig/wayland-scanner.pc
}

FILES_${PN}-dev += " \
   ${datadir}/wayland/wayland-scanner.mk \
   ${datadir}/wayland/wayland.dtd \
   ${datadir}/wayland/wayland.xml \
"
