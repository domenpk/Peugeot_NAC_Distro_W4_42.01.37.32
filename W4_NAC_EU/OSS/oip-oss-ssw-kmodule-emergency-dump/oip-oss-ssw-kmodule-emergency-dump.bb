DESCRIPTION = "kernel-module to dump system information on the uart"
AUTHOR = "Alexander Block <Alexander.Block@continental-corporation.com>"
MAINTAINER = "Continental"
SECTION  = "devel"
LICENSE = "GPL-2.0"
LIC_FILES_CHKSUM = "file://COPYING;md5=b234ee4d69f5fce4486a80fdaf4a4263"
PR       = "r1"
PV       = "1.0"
DEPENDS += "virtual/kernel"

ARTIFACT  = "oip_ssw_emergency_dump"
INTERFACE = ""
SRC_URI   = "file://${ARTIFACT}"
S = "${WORKDIR}/${ARTIFACT}"

inherit module


EXTRA_OEMAKE = "\
	-C ${STAGING_KERNEL_DIR}\
	M=${S}\
	"

MODULE_MAKE_FLAGS += '"CALLED_BY_BITBAKE=1"'
MAKE_TARGETS       = "modules"

do_compile_prepend () {
	make distclean
}

do_install () {
	install -d ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip
	install -m 0644 ${S}/${ARTIFACT}.ko ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip
	if [ -n "${INTERFACE}" ] ; then
		install -d ${D}${includedir}/$(dirname ${INTERFACE})
		install -m 0644 ${S}/${INTERFACE} ${D}${includedir}/${INTERFACE}
	fi
}

do_stage () {
	if [ -n "`cat ${S}/Module.symvers`" ] ; then
		install -m 0644 ${S}/Module.symvers ${STAGING_KERNEL_DIR}/Module.symvers-${ARTIFACT}
		sed -i "s@${S}@oip@g" ${STAGING_KERNEL_DIR}/Module.symvers-${ARTIFACT}
	fi
	install -d ${STAGING_DIR_HOST}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip
	install -m 0644 ${S}/${ARTIFACT}.ko ${STAGING_DIR_HOST}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip
	if [ -n "${INTERFACE}" ] ; then
		install -d ${STAGING_DIR_HOST}${includedir}/$(dirname ${INTERFACE})
		install -m 0644 ${S}/${INTERFACE} ${STAGING_DIR_HOST}${includedir}/${INTERFACE}
	fi
}

PACKAGES = "oip-oss-ssw-kmodule-emergency-dump"

FILES_oip-oss-ssw-kmodule-emergency-dump = "${base_libdir}"
FILES_${PN}-dev = "${includedir}"

