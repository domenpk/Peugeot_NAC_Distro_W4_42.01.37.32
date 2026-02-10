SUMMARY = "GENIVI Node Startup Controller"
SECTION = "base"
LICENSE = "MPLv2"
PR = "r4"
HOMEPAGE = "https://git.genivi.org/git/gitweb.cgi?p=node-startup-controller;a=summary"
DEPENDS = "glib-2.0 dlt-daemon systemd gtk-doc"

PACKAGES =+ "${PN}-systemd"

SRC_URI = "${GENIVI_LOCAL_SOURCES}/node-startup-controller-${PV}.tar.bz2  \
	 file://remove_the_type_from_the_service_file.patch " 

S = "${WORKDIR}/node-startup-controller-${PV}"

SRC_URI[md5sum] = "08b8a27bfd559e6bdfae0d50c11e3d15"
SRC_URI[sha256sum] = "55d0f7edd76766e5354105d208d5440135c2c0f7e9947407d35d36dc29eac1ba"

inherit autotools 
inherit systemd

do_configure_prepend () {
	((test -d m4 || mkdir m4) && gtkdocize) || touch gtk-doc.make
}

do_install_append () {
	# This is supplied by node-state-manager package
	rm -f ${D}/etc/dbus-1/system.d/org.genivi.NodeStateManager.conf
}

SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE_${PN}-systemd = "${PN}.service"

FILES_${PN} += "\
	${libdir}/${PN}-1/${PN} \
	${libdir}/${PN}-1/legacy-app-handler \
	${libdir}/systemd/system/${PN}.service \
	${datadir}/dbus-1/system-services/org.genivi.NodeStartupController1.service \
	"

FILES_${PN}-dbg += "\
	${libdir}/${PN}-1/.debug/*ler \
	"
