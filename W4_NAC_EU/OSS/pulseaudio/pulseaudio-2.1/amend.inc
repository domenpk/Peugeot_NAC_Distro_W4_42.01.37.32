# Copyright (c) 2012 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".8"

SRC_URI += "file://Remove_unneeded_modules.patch"

DEPENDS += "${@base_contains('DISTRO_FEATURES', 'x11', 'virtual/libx11 libxtst libice libsm libxcb gtk+', '', d)}"

inherit  useradd

EXTRA_OECONF += " --disable-orc --enable-tcpwrap=no --disable-jack --with-udev-rules-dir=${libdir}/udev/rules.d --disable-esound --disable-systemd --without-speex"

USERADD_PACKAGES = "pulseaudio-server"

GROUPADD_PARAM_pulseaudio-server += "audpls"
USERADD_PARAM_pulseaudio-server += "--system --home /var/run/pulse \
                              --no-create-home --shell /bin/false \
                              --groups audpls --gid audpls audpls"


pkg_postinst_${PN}-server() {
        # can't do this offline
        if [ "x$D" != "x" ]; then
                exit 1
        fi

        if [ -e ${sysconfdir}/init.d/populate-volatile.sh ] ; then
            ${sysconfdir}/init.d/populate-volatile.sh update
        fi
}

RDEPENDS_pulseaudio-server += " pulseaudio-module-filter-apply \
                                pulseaudio-module-filter-heuristics \
                              "

FILES_pulseaudio-server += "${libdir}/udev/rules.d/*.rules"
FILES_libpulsecommon += "${libdir}/pulseaudio/libpulsecommon*.so"
FILES_libpulsedsp += "${libdir}/pulseaudio/libpulsedsp*.so"
