############################################################################  
# %name:              oip-oss-ssw-security-cryptodev.bb %
# %version:           3 %
# %created_by:        uidu5846 %
# %date_created:      Mon Jul 15 13:59:22 2013 %
#
# Author initial:     Victor Marian Popa
# Date initial:       2013-06-07
#
#
# Description:        cryptodev kernel module       
#
############################################################################

SECTION = "devel"
SUMMARY = "Linux Cryptodev KERNEL MODULE"
DESCRIPTION = "The Cryptodev package contains the kernel /dev/crypto module"
HOMEPAGE = "http://cryptodev-linux.org"
LICENSE = "GPLv2"
PV       = "1.6"
PR       = "r6"

ARTIFACT = "cryptodev"
BUILDROOT = "${BUILDROOT_SSW}"
SRC_URI = "file://cryptodev-linux-1.6.tar.gz \
	   file://cryptodev_makefile.patch \
           file://conti_0001-Add-aes_blob-cipher.patch"


S = ${WORKDIR}/${ARTIFACT}-linux-${PV}

EXTRA_INC = "${S}"

PSTAGING_DISABLED="1"

inherit module

EXTRA_OEMAKE = "\
	-C ${STAGING_KERNEL_DIR}\
	M=${S}\
	"

KCFLAGS           += -I${STAGING_INCDIR} ${EXTRA_INC}
KCFLAGS           += -I${EXTRA_INC}
MODULE_MAKE_FLAGS += '"KCFLAGS=${KCFLAGS}" "CALLED_BY_BITBAKE=1"'
MAKE_TARGETS       = modules

do_install () {
	install -d ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/crypto/
	install -m 0644 ${S}/${ARTIFACT}.ko ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/crypto/

	install -d  ${D}${includedir}/crypto
    install -m 644 ${S}/crypto/cryptodev.h ${D}${includedir}/crypto/cryptodev.h
}

do_stage () {

	if [ -n "`cat ${S}/Module.symvers`" ] ; then
		install -m 0644 ${S}/Module.symvers ${STAGING_KERNEL_DIR}/Module.symvers-${ARTIFACT}
		sed -i "s@${S}@oip@g" ${STAGING_KERNEL_DIR}/Module.symvers-${ARTIFACT}
	fi

	install -d ${STAGING_DIR_HOST}${base_libdir}/modules/${KERNEL_VERSION}/kernel/crypto
	install -m 0644 ${S}/${ARTIFACT}.ko ${STAGING_DIR_HOST}${base_libdir}/modules/${KERNEL_VERSION}/kernel/crypto
    
    install -d ${STAGING_DIR_HOST}${includedir}/crypto
    install -m 644 ${S}/crypto/cryptodev.h ${STAGING_DIR_HOST}${includedir}/crypto/cryptodev.h
}

FILES_${PN} = "${base_libdir}"

