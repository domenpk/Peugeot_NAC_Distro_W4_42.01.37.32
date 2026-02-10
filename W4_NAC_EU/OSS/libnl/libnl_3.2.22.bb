DESCRIPTION = "libnl is a library for applications dealing with netlink sockets."
HOMEPAGE = "http://www.infradead.org/~tgr/libnl/"
SECTION = "libs/network"

PR = "r6"

LICENSE = "GPLv2 & LGPLv2.1"
LIC_FILES_CHKSUM = "file://COPYING;md5=4fbd65380cdd255951079008b364516c"

DEPENDS = "flex-native bison-native"

SRC_URI = "http://www.infradead.org/~tgr/${BPN}/files/${BP}.tar.gz \
           file://fix-pktloc_syntax_h-race.patch \
           file://fix-pc-file.patch \
           file://fix-lib-cache_mngr.c-two-parentheses-bugs.patch"

SRC_URI[md5sum] = "2e1c889494d274aca24ce5f6a748e66e"
SRC_URI[sha256sum] = "c7c5f267dfeae0c1a530bf96b71fb7c8dbbb07d54beef49b6712d8d6166f629b"

inherit autotools pkgconfig

LIC_FILES_CHKSUM =+ "file://libnl-3.2.9/lib/route/route.c;endline=11;md5=e9f6fc007e8a93953a070650a3e67f02 \
                    file://libnl-3.2.9/lib/cli/cls/basic.c;endline=11;md5=9dcef966bcf950cac742d6eebe33788f \
                    file://libnl-3.2.9/lib/cli/cls/cgroup.c;endline=11;md5=230d6d60e42bb82b32939423dc1d3e1d \
                    file://libnl-3.2.9/lib/netfilter/netfilter.c;endline=11;md5=de09077d7277de3814f9afdf20d60951 \
                    file://libnl-3.2.9/lib/netfilter/nfnl.c;endline=13;md5=ca2f26a15155e3d1534849a8d00a5e58 \
                    file://libnl-3.2.9/lib/genl/genl.c;endline=11;md5=7f1e853bfaad4082c45e7515e7cf048c \
                    file://libnl-3.2.9/include/linux/if.h;endline=18;md5=dc206d1a9b57836dcaa293ed7accfa3f \
                    file://libnl-3.2.9/include/linux/if_arp.h;endline=22;md5=dd8fdf7e3732abbdebbdf039fe99c778 \
                   "

LICENSE_${PN}-cli   = "GPLv2 & LGPLv2.1"
LICENSE_${PN}-route = "GPLv2 & LGPLv2.1"
LICENSE_${PN}-nf    = "GPLv2 & LGPLv2.1"
LICENSE_${PN}-genl  = "GPLv2 & LGPLv2.1"

FILES_${PN} = "${libdir}/libnl-3.so.* \
               ${libdir}/libnl.so.* \
               ${sysconfdir}"
RREPLACES_${PN} = "libnl2"
RCONFLICTS_${PN} = "libnl2"
FILES_${PN}-dbg += "${libdir}/libnl/cli/*/.debug"
FILES_${PN}-dev += "${libdir}/libnl/cli/*/*.so \
                    ${libdir}/libnl/cli/*/*.la"


PACKAGES += "${PN}-cli ${PN}-route ${PN}-nf ${PN}-genl"
FILES_${PN}-cli   = "${libdir}/libnl-cli-3.so.* \
                     ${libdir}/libnl/cli/*/*.so.* \
                     ${sbindir}/nl-* \
                     ${sbindir}/genl-ctrl-list"

FILES_${PN}-route = "${libdir}/libnl-route-3.so.*"
FILES_${PN}-nf    = "${libdir}/libnl-nf-3.so.*"
FILES_${PN}-genl  = "${libdir}/libnl-genl-3.so.* \
                     ${libdir}/libnl-genl.so.*"

RREPLACES_${PN}-genl = "libnl-genl2 libnl-genl-3-200"
RCONFLICTS_${PN}-genl = "libnl-genl2 libnl-genl-3-200"
