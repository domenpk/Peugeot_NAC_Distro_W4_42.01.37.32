require busybox.inc
PR = "r3"

SRC_URI = "http://www.busybox.net/downloads/busybox-${PV}.tar.bz2;name=tarball \
           file://udhcpscript.patch \
           file://udhcpc-fix-nfsroot.patch \
           file://B921600.patch \
           file://get_header_tar.patch \
           file://busybox-appletlib-dependency.patch \
	       file://001-busybox-find-touchscreen.patch \
	       file://002-busybox-cron.patch \
	       file://003-busybox-httpd-file.patch \
	       file://004-busybox-udhcpd-file.patch \
           file://005-busybox-udhcpc-file.patch \
           file://006-busybox-default-script-file.patch \
           file://007-busybox-simple-script-file.patch \
           file://008-busybox-hwclock-file.patch \
           file://009-busybox-mount-script-file.patch \
           file://010-busybox-syslog-script-file.patch \
           file://011-busybox-busybox-syslog-conf-file.patch \
           file://012-busybox-mdev-script-file.patch \
           file://013-busybox-mdev-conf-script-file.patch \
           file://014-busybox-umount-busybox-script-file.patch \
           file://015-busybox-defconfig-file.patch \
	   file://017-busybox-disbale-udhcp-defconfig-file.patch \
	       file://license_correction.patch;apply=yes \
	file://0001-CSP_WZ-27468-busybox-add-patch-source-information.patch"


EXTRA_OEMAKE += "V=1 ARCH=${TARGET_ARCH} CROSS_COMPILE=${TARGET_PREFIX} SKIP_STRIP=y"

SRC_URI[md5sum] = "795394f83903b5eec6567d51eebb417e"
SRC_URI[sha256sum] = "cd5be0912ec856110ae12c76c3ec9cd5cba1df45b5a9da2b095b8284d1481303"
