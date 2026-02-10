# Copyright (c) 2013 Mentor Graphics, Inc. All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)
PR .= ".5"
PACKAGES = "libproc ${PN}-top ${PN} ${PN}-doc"


FILES_libproc += "${base_libdir}/libproc-*.so"
FILES_${PN}-top += "${bindir}/top.procps"


pkg_postinst_${PN}() {
	update-alternatives --install ${bindir}/uptime uptime uptime.${PN} 90
	update-alternatives --install ${base_bindir}/ps ps ps.${PN} 90
	update-alternatives --install ${base_bindir}/kill kill kill.${PN} 90
	update-alternatives --install ${bindir}/free free free.${PN} 90
	update-alternatives --install ${bindir}/pkill pkill pkill.${PN} 90
	update-alternatives --install ${bindir}/pgrep pgrep pgrep.${PN} 90
	update-alternatives --install ${bindir}/pmap pmap pmap.${PN} 90
}

pkg_postrm_${PN}() {
	update-alternatives --remove ps ps.${PN}
	update-alternatives --remove uptime uptime.${PN}
	update-alternatives --remove kill kill.${PN}
	update-alternatives --remove free free.${PN}
	update-alternatives --remove pkill pkill.${PN}
	update-alternatives --remove pgrep pgrep.${PN}
	update-alternatives --remove pmap pmap.${PN}
}

do_install_append() {
        mv ${D}${bindir}/pwdx ${D}${bindir}/pwdx.${PN}
        mv ${D}${bindir}/top ${D}${bindir}/top.${PN}
}

pkg_postinst_append() {
        update-alternatives --install ${bindir}/top top top.${PN} 90
        update-alternatives --install ${bindir}/pwdx pwdx pwdx.${PN} 90
}

pkg_postrm_append() {
        update-alternatives --remove top top.${PN}
        update-alternatives --remove pwdx pwdx.${PN}
}


