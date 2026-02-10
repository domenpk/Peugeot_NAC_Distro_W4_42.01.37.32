
SRC_URI += "\
  file://ts-egalax.conf \
  file://tslib-egalax \
  file://tslib-egalax.sh \
  file://60-persistent-touchscreen.rules \
  file://pointercal-egalax \
"

INC_PR = "r29"

inherit autotools pkgconfig

EXTRA_OECONF = "--enable-shared \
                --disable-linear-h2200 \
                --disable-ucb1x00 \
                --disable-cy8mrln-palmpre \
                --disable-corgi \
                --disable-collie \
                --disable-h3600 \
                --disable-mk712 \
                --disable-arctic2 \
                --disable-tatung \
                --disable-dmc \
                --enable-input \
                --enable-touchkit \
                --enable-egalax \
                "

do_install_append () {
	install -d ${D}${libdir}/udev/rules.d
	install -d ${D}${sysconfdir}/{default,profile.d,wayland}
	install -d ${D}${datadir}/tslib
	install -m 0644 ${WORKDIR}/60-persistent-touchscreen.rules ${D}${libdir}/udev/rules.d
	install -m 0755 ${WORKDIR}/tslib-egalax.sh ${D}${sysconfdir}/profile.d/
	install -m 0644 ${WORKDIR}/tslib-egalax ${D}${sysconfdir}/default/
	install -m 0644 ${WORKDIR}/ts-egalax.conf ${D}${datadir}/tslib/
	install -m 0644 ${WORKDIR}/pointercal-egalax ${D}${sysconfdir}
}

SRC_URI_OVERRIDES_PACKAGE_ARCH = "0"

PACKAGES =+ "pointercal tslib-conf libts-dev tslib-calibrate tslib-test"

RPROVIDES_tslib-conf = "libts-1.8-conf"
PROVIDES += "pointercal"
RREPLACES += "pointercal"

DEBIAN_NOAUTONAME_tslib-conf = "1"
DEBIAN_NOAUTONAME_tslib-test = "1"
DEBIAN_NOAUTONAME_tslib-calibrate = "1"

RDEPENDS_${PN} = "tslib-conf"

RRECOMMENDS_${PN} = "pointercal"

PACKAGE_ARCH_pointercal = "${MACHINE_ARCH}"

FILES_${PN}-dbg += "${libdir}/ts/.debug*"
FILES_pointercal = "${sysconfdir}/pointercal*"
FILES_tslib-conf = "${sysconfdir} ${datadir} ${libdir}/udev"
FILES_libts-dev = "${FILES_tslib-dev} ${libdir}/ts/*.la"
FILES_tslib-calibrate += "${bindir}/ts_calibrate"
FILES_tslib-test = "${bindir}"
FILES_${PN} = "${libdir}/*.so.* ${libdir}/ts/*.so*"
