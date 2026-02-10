# Copyright (c) 2010,2011 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".6"


PACKAGES =+ "e2fsprogs-extra"
FILES_e2fsprogs-extra = "\
                         ${base_sbindir}/e2image \
                         ${base_sbindir}/filefrag \
                         ${base_sbindir}/resize2fs \
                         ${base_sbindir}/mklost+found \
                         ${base_sbindir}/dumpe2fs \
                         ${base_sbindir}/logsave \
                         ${base_sbindir}/debugfs \
                         ${base_sbindir}/e2undo \
                         ${base_sbindir}/e2freefrag \
                         ${base_sbindir}/e4defrag \
                         ${bindir}/lsattr  \
                         ${base_bindir}/chattr.${PN} \
                         "

SYSROOT_PREPROCESS_FUNCS += "e2fsprogs_sysroot_preprocess"

# Remove the blkid.pc from the staging, blkid is taken from util-linux now
e2fsprogs_sysroot_preprocess() {
        rm -rf ${SYSROOT_DESTDIR}${STAGING_LIBDIR}/pkgconfig/blkid.pc
        rm -rf ${SYSROOT_DESTDIR}${MANDIR}/man8/blkid.8
        rm -rf ${SYSROOT_DESTDIR}${MANDIR}/man3/libblkid.3

}
