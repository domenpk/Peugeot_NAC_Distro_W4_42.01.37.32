DESCRIPTION = "With FUSE it is possible to implement a fully functional filesystem in a userspace program"
HOMEPAGE = "http://fuse.sf.net"

INC_PR = "r1"
LICENSE = "GPLv2 & LGPLv2.1"

DEPENDS = "fakeroot-native gettext-native"
RRECOMMENDS_fuse = "${@base_contains("MACHINE_FEATURES","kernel26","kernel-module-fuse","fuse-module",d)}"

SRC_URI = "${SOURCEFORGE_MIRROR}/fuse/fuse-${PV}.tar.gz \
            file://0001-Forward-port-remove_fuse_sysV_init_script.patch \ 
          "

inherit autotools pkgconfig

fakeroot do_install() {
    oe_runmake install DESTDIR=${D}
}
