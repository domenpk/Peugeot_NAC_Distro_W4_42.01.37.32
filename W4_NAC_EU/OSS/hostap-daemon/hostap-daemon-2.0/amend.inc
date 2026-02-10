PR .= ".6"

DEPENDS += "libnl"

SRC_URI += "file://add_config_to_use_libnl-3.patch \
           "
do_install() {
        install -d ${D}${sbindir} ${D}${sysconfdir}/init.d
        make TARGET_PREFIX=${D}${sbindir} install
        install -m 0644 hostapd.conf ${D}${sysconfdir}
}



