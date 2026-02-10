# Copyright (c) 2014-2015 Mentor Graphics Corporation.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)
#

DEPENDS_virtclass-native += "e2fsprogs-native"

CFLAGS_virtclass-native += "-D_GNU_SOURCE"
LDFLAGS_virtclass-native += "-L${STAGING_DIR_NATIVE}/lib -L${STAGING_DIR_NATIVE}/usr/lib"
DEPENDS += "${@base_contains("DISTRO_FEATURES", "selinux", "libselinux", "",d)}"
XATTR_DEF = "${@base_contains("DISTRO_FEATURES", "selinux", "", "-DWITHOUT_XATTR",d)}"
EXTRA_OEMAKE = "'CC=${CC}' 'CFLAGS=${CFLAGS} -I${S}/include ${XATTR_DEF}'"
EXTRA_OEMAKE += "RANLIB='${RANLIB}' AR='${AR}' V=1"

PR .= ".9"

do_stage () {
	for binary in ${mtd_utils}; do
		if [ -f $binary ]; then
			install -m 0755 $binary ${STAGING_BINDIR}
		fi
	done
}
do_compile_append () {
	   make -C ${S}tests/fs-tests
}

do_install () {
	install -d ${D}${bindir}
	for binary in ${mtd_utils}; do
		if [ -f $binary ]; then
			install -m 0755 $binary ${D}${bindir}
		fi
	done
	cp  ${S}tests/fs-tests/integrity/integck ${D}${bindir}/integck
}

do_configure () {
        base_do_configure
}

mtd_utils = " docfdisk \
        doc_loadbios \
        flashcp \
        flash_erase \
        flash_eraseall \
        flash_info \
        flash_lock \
        flash_otp_dump \
        flash_otp_info \
        flash_unlock \
        ftl_check \
        ftl_format \
        jffs2dump \
        mkfs.jffs2 \
        mtd_debug \
        nanddump \
        nandtest \
        nandwrite \
        nftldump \
        nftl_format \
        recv_image \
        rfddump \
        rfdformat \
        serve_image \
        sumtool \
        mkfs.ubifs/mkfs.ubifs \
	ubi-utils/mtdinfo \
        ubi-utils/ubiattach \
        ubi-utils/ubicrc32 \
        ubi-utils/ubidetach \
        ubi-utils/ubiformat \
        ubi-utils/ubimkvol \
        ubi-utils/ubinfo \
        ubi-utils/ubinize \
        ubi-utils/ubirmvol \
        ubi-utils/ubiupdatevol \
	ubi-utils/ubirename \
	ubi-utils/ubirmvol"

PACKAGES =+ " ${PN}-extra mkfs-jffs mkfs-jffs2 mkfs-ubifs"
FILES_${PN}-extra = "${bindir}/integck"
FILES_mkfs-jffs = "${bindir}/mkfs.jffs"
FILES_mkfs-jffs2 = "${bindir}/mkfs.jffs2"
FILES_mkfs-ubifs = "${bindir}/mkfs.ubifs"
