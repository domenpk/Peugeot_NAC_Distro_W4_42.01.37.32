require ntp.inc

PR = "r5"

SRC_URI = "http://www.eecis.udel.edu/~ntp/ntp_spool/ntp4/ntp-4.2/${P}.tar.gz \
	file://tickadj.c.patch \
	file://ipv6only-workaround.patch \
	file://libelf_removed_from_dependency.patch \
	file://ntpd.patch \
	file://ntp.conf.patch \
	file://ntpdate.patch"


# ntp originally includes tickadj. It's split off for inclusion in small firmware images on platforms
# with wonky clocks (e.g. OpenSlug)
RDEPENDS_${PN} = "${PN}-tickadj"
FILES_${PN}-bin = "${bindir}/ntp-wait ${bindir}/ntpdc ${bindir}/ntpq ${bindir}/ntptime ${bindir}/ntptrace"
FILES_${PN} = "${bindir}/ntpd ${sysconfdir}/ntp.conf"
FILES_${PN}-tickadj = "${bindir}/tickadj"
FILES_ntp-utils = "${bindir}/*"
FILES_ntpdate = "${bindir}/ntpdate ${sysconfdir}/network/if-up.d/ntpdate"

do_install_append() {
	install -m 644 ${WORKDIR}/${P}/patch/ntpd ${WORKDIR}/
	install -m 644 ${WORKDIR}/${P}/patch/ntp.conf ${WORKDIR}/
	install -m 644 ${WORKDIR}/${P}/patch/ntpdate ${WORKDIR}/
	install -m 644 ${WORKDIR}/${P}/patch/ntpdate.service ${WORKDIR}/
	install -m 644 ${WORKDIR}/${P}/patch/ntpd.service ${WORKDIR}/
	install -d ${D}/${sysconfdir}/init.d
	install -m 644 ${WORKDIR}/ntp.conf ${D}/${sysconfdir}
	install -d ${D}/${sysconfdir}/network/if-up.d
	install -m 755 ${WORKDIR}/ntpdate ${D}/${sysconfdir}/network/if-up.d
}

pkg_postinst_ntpdate() {
if test "x$D" != "x"; then
	exit 1
else
	if ! grep -q -s ntpdate /etc/cron/crontabs/root; then
		echo "adding crontab"
		test -d /etc/cron/crontabs || mkdir -p /etc/cron/crontabs
		echo "30 * * * *    /usr/bin/ntpdate -s -u pool.ntp.org" >> /etc/cron/crontabs/root
	fi
fi
}
