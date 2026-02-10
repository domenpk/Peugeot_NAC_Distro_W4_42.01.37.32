
# Copyright (c) 2011 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .=".3"

FILES_sln = "${base_sbindir}/sln.${PN}"

RRECOMMENDS += "tzdata tzdata-misc tzdata-posix tzdata-right tzdata-africa \
    tzdata-americas tzdata-antarctica tzdata-arctic tzdata-asia \
    tzdata-atlantic tzdata-australia tzdata-europe tzdata-pacific"

# AF-Bus Support
SRC_URI += " file://generate-supported_mk.patch \
             file://shlib_lds.patch  \
             file://0001-Resize-DTV-if-the-current-DTV-isn-t-big-enough.patch \
           "

do_configure_prepend () {
# move the pathify files to work directory
mv ${S}/generate-supported.mk      ${WORKDIR}/
}



do_install_append () {
	mv ${D}${sbindir}/nscd ${D}${sbindir}/nscd.${PN}
	mv ${D}${base_sbindir}/sln ${D}${base_sbindir}/sln.${PN}

	# We get timezones from the tzdata package so they can be updated
	# more easily than in glibc.
	rm -rf ${D}${datadir}/zoneinfo

	# libstdc++ comes from g++.  Make sure to get them all.
	rm -f ${D}/usr/lib/libstdc++*
	rm -f ${D}/usr/lib32/libstdc++*
	rm -f ${D}/usr/lib64/libstdc++*
	sed -i ${D}${libdir}/libc.so -e "s,\ /,\ ../../,g"
	sed -i ${D}${libdir}/libpthread.so -e "s,\ /,\ ../../,g"
}

pkg_postinst_sln () {
    	update-alternatives --install ${base_sbindir}/sln sln sln.${PN} 100
}

pkg_prerm_sln () {
    	update-alternatives --remove sln sln.${PN}
}

pkg_postinst_nscd() {
	update-alternatives --install ${sbindir}/nscd nscd nscd.${PN} 100
}

pkg_prerm_nscd() {
	update-alternatives --remove nscd nscd.${PN}
}
