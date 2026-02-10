# Copyright (C) 2014 Continental Automotive GmbH
SUMMARY = "Persistence gpt for eMMC"
DESCRIPTION = "This component provides tools to partition an eMMC device."
MAINTAINER = "Continental I IC SW SSW ISB"
HOMEPAGE = "http://www.rodsbooks.com/gdisk/"
SECTION = "console/utils"
DEPENDS += "popt e2fsprogs"
# We need the libpopt.so during runtime as well as libmount1 and all that util-linux for "mkfs"
RDEPENDS += "popt util-linux"
#util-linux-fsck util-linux-mountall util-linux-swaponoff
LICENSE = "GPL-2.0"

PR = "r2"

inherit gzipnative

LIC_FILES_CHKSUM = "file://COPYING;md5=59530BDF33659B29E73D4ADB9F9F6552"

MVPREMIRRORS = "http://.*/.*/.*/.*/.*/ file://${BUILDROOT_CPI_OSS}/OSS_SSW/src/Persistence/gpt/"

SRC_URI = "http://downloads.sourceforge.net/project/gptfdisk/gptfdisk/0.8.10/gptfdisk-0.8.10.tar.gz"
SRC_URI[md5sum] = "9cf4246c181c324bdbd553fe9b348373"
SRC_URI[sha256sum] = "73e64151203ae0c347c488358e71ca582bb7fb7f0d66df86b71c42050390eb9b"

S = "${WORKDIR}/gptfdisk-0.8.10"

do_install() {
   install -d ${D}/usr/bin
   install -m 755 ${S}/gdisk ${D}/usr/bin
   install -m 755 ${S}/sgdisk ${D}/usr/bin
}


do_compile(){
 oe_runmake sgdisk
 oe_runmake gdisk
}
