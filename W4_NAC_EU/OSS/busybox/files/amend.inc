# Copyright (c) 2009,2011-2012, MontaVista Software, LLC.  All rights reserved.
#               
# Released under the MIT license (see LICENSE.MIT for the terms)

SRC_URI += "file://016-busybox-inetd-file.patch"


PR .= ".3"

PACKAGES =+ "${PN}-inetd ${PN}-binary"
RDEPENDS_${PN} += "${PN}-binary"
FILES_${PN}-inetd = "${sysconfdir}/init.d/inetd"
RDEPENDS_${PN}-inetd += "netbase"
RRECOMMENDS_busybox += "libgcc"
RRECOMMENDS_busybox-static += "libgcc"
FILES_${PN}-httpd = "${sysconfdir}/init.d/httpd.busybox /srv/www"

# So RPM knows this has /bin/sh
RPROVIDES = "/bin/sh"

# We store just the busybox binary in busybox-binary.
FILES_${PN}-binary = "${base_bindir}/busybox"

do_install() {
	base_do_install

        oe_runmake busybox.links
        if [ "${prefix}" != "/usr" ]; then
                sed "s:^/usr/:${prefix}/:" busybox.links > busybox.links.new
                mv busybox.links.new busybox.links
        fi
        if [ "${base_sbindir}" != "/sbin" ]; then
                sed "s:^/sbin/:${base_sbindir}/:" busybox.links > busybox.links.new
                mv busybox.links.new busybox.links
        fi

        # fix link conflicts with util-linux-ng 2.17
        sed  -i "s:^.\+/getopt:${bindir}/getopt:" busybox.links
        sed  -i "s:^.\+/rtcwake:${sbindir}/rtcwake:" busybox.links

        install -d ${D}${sysconfdir}/init.d

        if ! grep -q "CONFIG_FEATURE_INDIVIDUAL=y" ${WORKDIR}/defconfig; then
                # Install /bin/busybox, and the /bin/sh link so the postinst script
                # can run. Let update-alternatives handle the rest.
                install -d ${D}${base_bindir}
                if grep -q "CONFIG_FEATURE_SUID=y" ${WORKDIR}/defconfig; then
                        install -m 4755 ${S}/busybox ${D}${base_bindir}
                else
                        install -m 0755 ${S}/busybox ${D}${base_bindir}
                fi
                ln -sf busybox ${D}${base_bindir}/sh
        else
                install -d ${D}${base_bindir} ${D}${base_sbindir}
                install -d ${D}${libdir} ${D}${bindir} ${D}${sbindir}
                cat busybox.links | while read FILE; do
                        NAME=`basename "$FILE"`
                        install -m 0755 "0_lib/$NAME" "${D}$FILE.${BPN}"
                done
                # add suid bit where needed
                for i in `grep -E "APPLET.*_BB_SUID_((MAYBE|REQUIRE))" include/applets.h | grep -v _BB_SUID_DROP | cut -f 3 -d '(' | cut -f 1 -d ','`; do
                        find ${D} -name $i.${BPN} -exec chmod a+s {} \;
                done
                install -m 0755 0_lib/libbusybox.so.${PV} ${D}${libdir}/libbusybox.so.${PV}
                ln -sf sh.${BPN} ${D}${base_bindir}/sh
                ln -sf ln.${BPN} ${D}${base_bindir}/ln
                ln -sf test.${BPN} ${D}${bindir}/test
                if [ -f ${D}/linuxrc.${BPN} ]; then
                        mv ${D}/linuxrc.${BPN} ${D}/linuxrc
                fi
        fi

        if grep -q "CONFIG_SYSLOGD=y" ${WORKDIR}/defconfig; then
                install -m 644 ${WORKDIR}/syslog.conf ${D}${sysconfdir}/syslog.conf.${BPN}
        fi
        if grep "CONFIG_CROND=y" ${WORKDIR}/defconfig; then
                install -m 0755 ${WORKDIR}/busybox-cron ${D}${sysconfdir}/init.d/
        fi
        if grep "CONFIG_HTTPD=y" ${WORKDIR}/defconfig; then
                install -m 0755 ${WORKDIR}/busybox-httpd ${D}${sysconfdir}/init.d/httpd.busybox
                install -d ${D}/srv/www
        fi
        if grep "CONFIG_MDEV=y" ${WORKDIR}/defconfig; then
               install -m 0755 ${WORKDIR}/mdev ${D}${sysconfdir}/init.d/mdev
               if grep "CONFIG_FEATURE_MDEV_CONF=y" ${WORKDIR}/defconfig; then
                       install -m 644 ${WORKDIR}/mdev.conf ${D}${sysconfdir}/mdev.conf
               fi
        fi
        install -m 0644 ${S}/busybox.links ${D}${sysconfdir}

	install -m 4755 ${S}/busybox_unstripped ${D}${base_bindir}/busybox

	if [ -e ${D}${sysconfdir}/default/mountall ] ; then
		mv ${D}${sysconfdir}/default/mountall ${D}${sysconfdir}/default/mountall.${PN}
	fi

	# Let update-alternatives handle /bin/sh.  Otherwise we can't remove
	# busybox without killing /bin/sh.  But this means that
	# update-alternatives has to succeed on the host.
	rm -f ${D}${base_bindir}/sh
}

FILES_${PN}-mountall = "${sysconfdir}/default/mountall.${PN}"


pkg_postinst_${PN} () {
	# If we are not making an image we create links for the utilities that doesn't exist
	# so the update-alternatives script will get the utilities it needs
	# (update-alternatives have no problem replacing links later anyway)
	test -n 2> /dev/null || alias test='busybox test'
	if test "x$D" = "x"; then while read link; do if test ! -h "$link"; then case "$link" in /*/*/*) to="../../bin/busybox";; /bin/*) to="busybox";; /*/*) to="../bin/busybox";; /*) to="/bin/busybox";; esac; busybox ln -s $to $link; fi; done </etc/busybox.links; fi
	
	# This adds the links, remember that this has to work when building an image too, hence the $D
	while read link; do case "$link" in /*/*/*) to="../../bin/busybox";; /bin/*) to="busybox";; /*/*) to="../bin/busybox";; /*) to="/bin/busybox";; esac; bn=`basename $link`; update-alternatives --install $link $bn $to 50 || true; done <$D/etc/busybox.links
}

pkg_postinst_${PN}-mountall_append () {
	update-alternatives --install ${sysconfdir}/default/mountall mountall mountall.${PN} 100
}                                                                              

pkg_prerm_${PN}-mountall_append () {
	update-alternatives --remove  mountall mountall.${PN}
}

pkg_postinst_${PN}-syslog () {
	update-alternatives --install ${sysconfdir}/syslog.conf syslog.conf syslog.conf.${PN} 50
}

pkg_prerm_${PN}-syslog () {
        # remove syslog
        if test "x$D" = "x"; then
                if test "$1" = "upgrade" -o "$1" = "remove"; then
                        /etc/init.d/sysklogd stop
                fi
        fi
        update-alternatives --remove syslog.conf syslog.conf.${PN}
}

pkg_postinst_${PN}-httpd () {
        update-alternatives --install ${sysconfdir}/init.d/httpd httpd.init httpd.${PN} 100
}

pkg_prerm_${PN}-httpd () {
        if test "x$D" = "x"; then
                if test "$1" = "upgrade" -o "$1" = "remove"; then
                        /etc/init.d/httpd stop
                fi
        fi

        update-alternatives --remove httpd.init httpd.${PN}
}
