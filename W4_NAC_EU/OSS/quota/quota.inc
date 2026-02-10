# Copyright (c) 2009,2011 MontaVista Software, Inc.  All rights reserved.
#

SECTION = "utils"
DESCRIPTION = "System administration tools for monitoring users' disk usage."

LICENSE = "BSD & GPLv2 & LGPLv2.1"

PR = "r${DPR}.6"

SRC_URI = " \
	${DEBIAN_MIRROR}/main/q/${PN}/${PN}_${PV}.orig.tar.gz \
	${DEBIAN_MIRROR}/main/q/${PN}/${PN}_${PV}-${DPR}.diff.gz \
"
S = "${WORKDIR}/${PN}-tools"

inherit autotools gettext pkgconfig

do_install () {
	oe_runmake install ROOTDIR=${D} STRIP=""
	mv ${D}${mandir}/man2/quotactl.2 ${D}${mandir}/man2/quotactl.2.${PN}
	install -d ${D}${includedir}/quota
	mv ${D}${includedir}/rpcsvc ${D}${includedir}/quota
}

do_stage () {
	install -d ${STAGING_INCDIR}/quota/rpcsvc
	install -m 644 rquota.h rquota.x ${STAGING_INCDIR}/quota/rpcsvc
}

pkg_postinst_${PN}-doc () {
	update-alternatives --install ${mandir}/man2/quotactl.2 quotactl.2 quotactl.2.${PN} 100
}

pkg_prerm_${PN}-doc () {
	update-alternatives --remove quotactl.2 quotactl.2.${PN} 100
}
