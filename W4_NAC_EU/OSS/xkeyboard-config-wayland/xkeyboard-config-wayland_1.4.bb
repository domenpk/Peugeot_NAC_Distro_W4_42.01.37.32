DESCRIPTION = "Common X11 Keyboard layouts"
HOMEPAGE = "http://www.freedesktop.org/wiki/Software/XKeyboardConfig"
AUTHOR = "freedesktop.org"
MAINTAINER = "freedesktop.org"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://COPYING;md5=42fb5e87e0d45120809ed5866524834c"  

MVPREMIRRORS = "http://.*/.*/ file:////${BUILDROOT_XSE}/OSS_XSE/src/OssGraphics/"

#http://xlibs.freedesktop.org/xkbdesc/xkeyboard-config-1.4.tar.bz2
SRC_URI = "http://xlibs.freedesktop.org/xkbdesc/xkeyboard-config-${PV}.tar.bz2 \
           file://abnt2-fixes.patch \
"

SRC_URI[archive.md5sum] = "a9fe7efbc67a6966c4d4501f0cf88073"
SRC_URI[archive.sha256sum] = "921a857dcf90a59df7feb26da5aabcf0bbfb749c46e2a46c3bc7a0280b83b0e1"

DEPENDS = "intltool glib-2.0"
PR = "r4"

inherit autotools

S = ${WORKDIR}/xkeyboard-config-${PV}

addtask fixaccessrights after do_unpack before do_patch

do_fixaccessrights() {
    chmod -R u+w ${S}
}

do_stage() {
        autotools_stage_all
}

do_install_append () {
    install -d ${D}/usr/share/X11/xkb/compiled
    cd ${D}${datadir}/X11/xkb/rules && ln -sf base xorg
}

FILES_${PN} += "${datadir}/X11/xkb"
