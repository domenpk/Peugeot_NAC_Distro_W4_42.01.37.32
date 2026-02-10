require dlt-daemon-base.inc

PR .= ".4"

inherit gzipnative
inherit systemd
inherit cmake binconfig harden-security-autotools harden-security-cmake

DEPENDS += "zlib"
DEPENDS += "systemd"
# for -DWITH_MAN=ON
DEPENDS += "gzip-native"

BUILD_HARDEN_PIE = "0"
BUILD_HARDEN_PIC = "0"

FILES_${PN}-doc += "/usr/share/*"
FILES_${PN}-systemd += "${systemd_unitdir}/system/"

SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE = "dlt.service"
FILES_dlt-daemon += "${sysconfdir}"

EXTRA_OECONF += "-DWITH_SYSTEMD=ON"
EXTRA_OECMAKE = "-DWITH_SYSTEMD=ON"
EXTRA_OECMAKE += "-DWITH_SYSTEMD_WATCHDOG=ON"
EXTRA_OECMAKE += "-DWITH_SYSTEMD_JOURNAL=ON"

PACKAGES =+ "dlt-adaptors dlt-adaptors-dbg"
FILES_dlt-adaptors = "${bindir}/dlt-adaptor-*"
FILES_dlt-adaptors-dbg = "${bindir}/.debug/dlt-adaptor-*"

PACKAGES =+ "libdlt libdlt-dev libdlt-dbg"
FILES_libdlt = "${libdir}/libdlt.so.*"
FILES_libdlt-dev = "${libdir}/libdlt.* ${libdir}/pkgconfig ${includedir}"
FILES_libdlt-dbg = "${libdir}/.debug/"

PACKAGES =+ "dlt-test dlt-test-dbg"
FILES_dlt-test = "${bindir}/dlt-test*"
FILES_dlt-test-dbg = "${bindir}/.debug/dlt-test*"

PACKAGES =+ "dlt-example dlt-example-dbg"
FILES_dlt-example = "${bindir}/dlt-example*"
FILES_dlt-example-dbg = "${bindir}/.debug/dlt-example*"

do_install_prepend () {
        install -d ${D}${systemd_unitdir}/system
}

do_install_append () {
	rm ${D}${sysconfdir}/dlt.conf
	rm ${D}${sysconfdir}/dlt-system.conf
	rm ${D}${sysconfdir}/dlt-dbus.conf
}

