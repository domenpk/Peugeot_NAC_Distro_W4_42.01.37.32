DESCRIPTION = "Tools for the Linux Standard Wireless Extension Subsystem"
HOMEPAGE = "http://www.hpl.hp.com/personal/Jean_Tourrilhes/Linux/Tools.html"
SECTION = "base"
PRIORITY = "optional"
LICENSE = "GPLv2"

SRC_URI = "\
  http://www.hpl.hp.com/personal/Jean_Tourrilhes/Linux/wireless_tools.${PV}.tar.gz \
  file://man.patch;apply=yes \
  file://shared_lib_ldflags.patch;apply=yes \
  file://wireless-tools.if-pre-up.patch;apply=yes \
  file://zzz-wireless.if-pre-up.patch;apply=yes"

S = "${WORKDIR}/wireless_tools.${PV}"

CFLAGS =+ "-I${S}"

EXTRA_OEMAKE = "-e 'BUILD_SHARED=n' \
		'INSTALL_DIR=${D}${base_sbindir}' \
		'INSTALL_LIB=${D}${libdir}' \
		'INSTALL_INC=${D}${includedir}' \
		'INSTALL_MAN=${D}${mandir}'"

do_compile() {
	oe_runmake all libiw.a
}

do_stage() {
	install -m 0644 wireless.h ${STAGING_INCDIR}/
	install -m 0644 iwlib.h ${STAGING_INCDIR}/
#	oe_libinstall -so libiw ${STAGING_LIBDIR}/
}

do_install() {
    oe_runmake PREFIX=${D} install-iwmulticall install-man install-hdr
    install -d ${D}${sbindir}
    install -m 0755 ifrename ${D}${sbindir}/ifrename
    install -d ${D}${sysconfdir}/network/if-pre-up.d
    install ${WORKDIR}/wireless_tools.${PV}/wireless-tools.if-pre-up ${D}${sysconfdir}/network/if-pre-up.d/wireless-tools
    install ${WORKDIR}/wireless_tools.${PV}/zzz-wireless.if-pre-up ${D}${sysconfdir}/network/if-pre-up.d/zzz-wireless
}

PACKAGES =+ "wireless-tools-libiw wireless-tools-libiw-dev wireless-tools-libiw-doc wireless-tools-libiw-dbg wireless-tools-ifrename \
             wireless-tools-ifrename-dbg wireless-tools-ifrename-doc"
FILES_wireless-tools-libiw = "${libdir}/*.so.*"
FILES_wireless-tools-libiw-dbg = "${libdir}/.debug/*.so.*"
FILES_wireless-tools-libiw-dev = "${libdir}/*.so ${includedir}"
FILES_wireless-tools-libiw-doc = "${mandir}/man7"
FILES_wireless-tools-ifrename = "${sbindir}/ifrename"
FILES_wireless-tools-ifrename-dbg = "${sbindir}/.debug/ifrename"
FILES_wireless-tools-ifrename-doc = "${mandir}/man8/ifrename.8 ${mandir}/man5/iftab.5"
FILES_${PN} += "${sysconfdir}/network"
