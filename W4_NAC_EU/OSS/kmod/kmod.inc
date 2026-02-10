# Copyright (C) 2012 Khem Raj <raj.khem@gmail.com>
# Released under the MIT license (see LICENSE.MIT for the terms)

DESCRIPTION = "kmod is a set of tools to handle common tasks with Linux kernel modules like \
               insert, remove, list, check properties, resolve dependencies and aliases."
HOMEPAGE = "http://packages.profusion.mobi/kmod/"
LICENSE = "GPL-2.0+ & LGPL-2.1+"
SECTION = "base"
PV = "8"
INC_PR = "r4"
DEPENDS += "gnome-doc-utils-native"
LIC_FILES_CHKSUM = "file://COPYING;md5=751419260aa954499f7abaabaa882bbe \
                    file://libkmod/COPYING;md5=a6f89e2100d9b6cdffcea4f398e37343 \
                   "
inherit autotools

SRC_URI = "https://www.kernel.org/pub/linux/utils/kernel/kmod/kmod-${PV}.tar.gz  \
  	   file://001.depmod-search.conf.patch \
           file://0001-man-disable-man-page-generation-because-we-don-t-hav.patch \
          "

SRC_URI[md5sum] = "26fd65fd121756252ba99abe952fc38e"
SRC_URI[sha256sum] = "32f26a5187862eea81dd76e9576f8686ca7f7c426bd6ccfbe2ea569e0301df5f"

S = "${WORKDIR}/kmod-${PV}"

EXTRA_AUTORECONF += "--install --symlink"
EXTRA_OECONF +="--enable-debug --enable-logging --enable-tools"

do_configure_prepend () {
        gtkdocize --docdir ${S}/libkmod/docs || touch ${S}/libkmod/docs/gtk-doc.make
}
