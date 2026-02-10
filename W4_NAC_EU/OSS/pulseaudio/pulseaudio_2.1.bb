require pulseaudio.inc

PR = "r24"

DEPENDS += "systemd libjson gdbm libxml-parser-perl-native"

inherit gettext perlnative

MG_SUFFIX = "-mg3"
PATCHIFY_PATH = "package-integration"

RDEPENDS_${PN} += "systemd"

SRC_URI = "ftp://example.com/pulseaudio-${PV}${MG_SUFFIX}.tar.gz \
          file://0001-patchify-Integrate-pulseaudiosettings.service.patch \
          file://0002-patchify-Integrate-volatiles.04_pulse.patch \
          file://0003-patchify-Integrate-systemd-default_pulseaudio_settin.patch \
          file://0004-Fixed-sound-getting-chopped-with-pulseaudio-plugin-i.patch \
	  	  file://Systemd_linking.patch \
	      file://Daemon_startup_notification.patch \
"
S = "${WORKDIR}/pulseaudio-${PV}${MG_SUFFIX}"

SRC_URI[md5sum] = "37076018a0de5d0d05d7c6d33780cdcb"
SRC_URI[sha256sum] = "51c5a7c297d5fb1ce1cbeda81acc5665c83da97f1524a88c9c1c8aca33fc242f"

do_compile_prepend() {
    cd ${S}
    mkdir -p ${S}/libltdl
    cp ${STAGING_LIBDIR}/libltdl* ${S}/libltdl
}

do_install_append() {
	install -d ${D}${sysconfdir}/default/volatiles
	install -m 0644 ${S}/${PATCHIFY_PATH}/volatiles.04_pulse  ${D}${sysconfdir}/default/volatiles/volatiles.04_pulse
	
	if [ "x${TARGET_PFPU}" == "xsoft" ] ; then 
	     sed -i -e s:\;\ resample-method\ =\ sinc-fastest:resample-method\ =\ trivial: ${D}${sysconfdir}/pulse/daemon.conf
	fi

#Add systemd service to do default amixer settings
	install -d ${D}${libdir}/systemd/
	install ${S}/${PATCHIFY_PATH}/systemd-default_pulseaudio_settings ${D}${libdir}/systemd/

	ln -sf pulseaudio/libpulsecommon-2.1.so ${D}${libdir}/libpulsecommon-2.1.so
#	ln -sf pulseaudio/libpulsedsp.so ${D}${libdir}/libpulsedsp.so
}

inherit systemd

do_install_prepend() {
        echo "Moving service to workdir..."
        cp -a ${S}/${PATCHIFY_PATH}/pulseaudiosettings.service ${WORKDIR}/
}

SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE_${PN}-systemd = "pulseaudiosettings.service"
PACKAGES += "${PN}-systemd"
