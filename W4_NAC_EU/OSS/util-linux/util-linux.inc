SUMMARY = "A suite of basic system administration utilities"
DESCRIPTION = "Util-linux includes a suite of basic system administration utilities \
commonly found on most Linux systems.  Some of the more important utilities include \
disk partitioning, kernel message management, filesystem creation, and system login."

PR .= ".4"

SECTION = "base"

LICENSE = "GPL-2.0 & LGPL-2.1 & BSD"

LIC_FILES_CHKSUM = "file://README.licensing;md5=1715f5ee3e01203ca1e1e0b9ee65918c \
                    file://COPYING;md5=b234ee4d69f5fce4486a80fdaf4a4263 \
                    file://Documentation/licenses/COPYING.GPLv2;md5=b234ee4d69f5fce4486a80fdaf4a4263 \
                    file://Documentation/licenses/COPYING.LGPLv2.1;md5=4fbd65380cdd255951079008b364516c \
                    file://Documentation/licenses/COPYING.BSD-3;md5=58dcd8452651fc8b07d1f65ce07ca8af \
                    file://Documentation/licenses/COPYING.UCB;md5=263860f8968d8bafa5392cab74285262 \
                    file://libuuid/COPYING;md5=b442ffb762cf8d3e9df1b99e0bb4af70 \
                    file://libmount/COPYING;md5=fb93f01d4361069c5616327705373b16 \
                    file://libblkid/COPYING;md5=fb93f01d4361069c5616327705373b16"

#gtk-doc is not enabled as it requires xmlto which requires util-linux
inherit autotools gettext pkgconfig
DEPENDS = "zlib ncurses"
DEPENDS_append_class-native = " lzo-native"
DEPENDS_append_class-nativesdk = " lzo-native"

SRC_URI = "${KERNELORG_MIRROR}/pub/linux/utils/util-linux/v${MAJOR_VERSION}/util-linux-${PV}.tar.xz \
           "

PACKAGES =+ "util-linux-agetty util-linux-fdisk util-linux-cfdisk util-linux-sfdisk \
             util-linux-swaponoff util-linux-losetup util-linux-umount \
             util-linux-mount util-linux-readprofile util-linux-uuidd \
             util-linux-uuidgen util-linux-lscpu util-linux-fsck util-linux-blkid \
             util-linux-mkfs util-linux-mcookie util-linux-lsblk \
             util-linux-mkfs.cramfs util-linux-fsck.cramfs util-linux-fstrim \
             util-linux-partx util-linux-mountpoint \
             util-linux-findfs util-linux-getopt util-linux-sulogin util-linux-prlimit \
             util-linux-wipefs util-linux-eject\
            "
PACKAGES =+ "util-linux-mountall"

PACKAGES_DYNAMIC = "^lib.*"

SHARED_EXTRA_OECONF = "--disable-use-tty-group \
                       --disable-makeinstall-chown \
                       --enable-kill --enable-last --enable-mesg --enable-partx \
                       --enable-raw --enable-reset --disable-login \
                       --disable-vipw --disable-newgrp --disable-chfn-chsh \
                       --enable-write --enable-mount \
                       --enable-libuuid --enable-libblkid --enable-fsck \
                       --disable-minix --disable-bfs --without-udev \
                       --disable-widechar --without-tinfo --without-ncursesw --with-ncurses \
                       --without-python --disable-pylibmount --disable-static \
		       --without-systemd --without-readline \
                       usrsbin_execdir=${sbindir} \
"

EXTRA_OECONF = "${SHARED_EXTRA_OECONF} --libdir=${libdir}"

PROVIDES =+ "libblkid e2fsprogs-libs"

FILES_${PN} = "${bindir} ${sbindir} ${base_bindir} ${base_sbindir}"
FILES_${PN}-doc += "${datadir}/getopt/getopt-*.*"

##
## base_sbindir = /sbin
## sbindir = /usr/sbin
## base_bindir = /bin
## bindir = /usr/bin
##

FILES_util-linux-agetty = "${base_sbindir}/agetty.${PN}"
FILES_util-linux-fdisk = "${sbindir}/fdisk.${PN}"
FILES_util-linux-fstrim = "${sbindir}/fstrim"
FILES_util-linux-wipefs = "${sbindir}/wipefs"
FILES_util-linux-cfdisk = "${base_sbindir}/cfdisk"
FILES_util-linux-sfdisk = "${sbindir}/sfdisk"
FILES_util-linux-swaponoff = "${base_sbindir}/swapon.${PN} ${base_sbindir}/swapoff.${PN}"
FILES_util-linux-losetup = "${base_sbindir}/losetup.${PN}"
FILES_util-linux-mount = "${base_bindir}/mount.${PN}"
FILES_util-linux-mcookie = "${bindir}/mcookie"
FILES_util-linux-umount = "${base_bindir}/umount.${PN}"
FILES_util-linux-readprofile = "${sbindir}/readprofile.${PN}"
FILES_util-linux-uuidgen = "${bindir}/uuidgen"
FILES_util-linux-uuidd = "${sbindir}/uuidd"
FILES_util-linux-partx = "${sbindir}/partx"
FILES_util-linux-findfs = "${sbindir}/findfs"
FILES_util-linux-getopt = "${base_bindir}/getopt.${PN}"
FILES_util-linux-prlimit = "${bindir}/prlimit"
FILES_util-linux-eject = "${bindir}/eject"

FILES_util-linux-lsblk = "${bindir}/lsblk"
FILES_util-linux-lscpu = "${bindir}/lscpu"

FILES_util-linux-fsck = "${sbindir}/fsck.${PN}"
FILES_util-linux-mkfs = "${sbindir}/mkfs"

FILES_util-linux-fsck.cramfs = "${sbindir}/fsck.cramfs.${PN}"
FILES_util-linux-mkfs.cramfs = "${sbindir}/mkfs.cramfs"

FILES_util-linux-sulogin = "${sbindir}/sulogin*"
FILES_util-linux-mountpoint = "${base_bindir}/mountpoint.${PN}"
FILES_${PN}-mountall = "${sysconfdir}/default/mountall.${PN}"

# Util-linux' blkid replaces the e2fsprogs one
FILES_util-linux-blkid = "${base_sbindir}/blkid*"
RCONFLICTS_util-linux-blkid = "e2fsprogs-blkid"
RREPLACES_util-linux-blkid = "e2fsprogs-blkid"

#RREPLACES_util-linux-ng-blkid = "e2fsprogs-blkid"
RREPLACES_${PN}-mountall = "busybox-mountall"

RRECOMMENDS_${PN} = "${PN}-mount ${PN}-readprofile"
RDEPENDS_${PN} = "${PN}-mountall ${PN}-umount ${PN}-swaponoff ${PN}-losetup ${PN}-fsck ${PN}-blkid "

RRECOMMENDS_${PN}_class-native = ""
RRECOMMENDS_${PN}_class-nativesdk = ""
RDEPENDS_${PN}_class-native = ""
RDEPENDS_${PN}_class-nativesdk = ""

do_compile () {
	set -e
	oe_runmake ARCH=${TARGET_ARCH} CPU= CPUOPT= 'OPT=${CFLAGS}'
}

do_install () {
    # with ccache the timestamps on compiled files may
    # end up earlier than on their inputs, this allows
    # for the resultant compilation in the install step.
    oe_runmake ARCH=${TARGET_ARCH} CPU= CPUOPT= \
        'OPT=${CFLAGS}' 'CC=${CC}' 'LD=${LD}' \
        'LDFLAGS=${LDFLAGS}' 'DESTDIR=${D}' install

    mkdir -p ${D}${base_bindir}
    mkdir -p ${D}${base_sbindir}

    sbinprogs="ctrlaltdel cfdisk vipw vigr blockdev"
    sbinprogs_a="agetty hwclock swapoff swapon losetup blkid mkswap pivot_root switch_root"
    usrsbinprogs_a="fdisk fsck fsck.cramfs readprofile sulogin sulogin "
    binprogs_a="dmesg getopt kill more mount mountpoint mountpoint umount "
    usrbinprogs_a="chrt hexdump last lastb logger mesg renice setsid reset wall "

    if [ "${base_sbindir}" != "${sbindir}" ]; then
        mkdir -p ${D}${base_sbindir}
        for p in $sbinprogs $sbinprogs_a; do
            if [ -f "${D}${sbindir}/$p" ]; then
                mv "${D}${sbindir}/$p" "${D}${base_sbindir}/$p"
            fi
        done
    fi

    if [ "${base_bindir}" != "${bindir}" ]; then
        mkdir -p ${D}${base_bindir}
        for p in $binprogs_a; do
            if [ -f "${D}${bindir}/$p" ]; then
                mv "${D}${bindir}/$p" "${D}${base_bindir}/$p"
            fi
        done
    fi

    for p in $usrbinprogs_a; do
        if [ -f "${D}${bindir}/$p" ]; then
            mv "${D}${bindir}/$p" "${D}${bindir}/$p.${PN}"
        fi
    done

    for p in $usrsbinprogs_a; do
        if [ -f "${D}${sbindir}/$p" ]; then
            mv "${D}${sbindir}/$p" "${D}${sbindir}/$p.${PN}"
        fi
    done

    for p in $binprogs_a; do
        if [ -f "${D}${base_bindir}/$p" ]; then
            mv "${D}${base_bindir}/$p" "${D}${base_bindir}/$p.${PN}"
        fi
    done

    for p in $sbinprogs_a; do
        if [ -f "${D}${base_sbindir}/$p" ]; then
            mv "${D}${base_sbindir}/$p" "${D}${base_sbindir}/$p.${PN}"
        fi
    done

    install -d ${D}${sysconfdir}/default/
    echo 'MOUNTALL="-t nonfs,nosmbfs,noncpfs"' > ${D}${sysconfdir}/default/mountall.${PN}

    rm -f ${D}${bindir}/chkdupexe
}

# reset and nologin causes a conflict with ncurses-native and shadow-native
do_install_append_class-native () {
	rm -f ${D}${bindir}/reset
	rm -f ${D}${base_sbindir}/nologin
}

python populate_packages_prepend () {
	ulinxng_libdir = bb.data.expand('${libdir}', d)
	ulinxng_libdir_dbg = bb.data.expand('${libdir}/.debug', d)
	do_split_packages(d, ulinxng_libdir, '^lib(.*)\.so$', 'lib%s-dev', 'util-linux %s development package', extra_depends='${PN}-dev', allow_links=True)
	do_split_packages(d, ulinxng_libdir, '^lib(.*)\.la$', 'lib%s-dev', 'util-linux %s development package', extra_depends='${PN}-dev')
	do_split_packages(d, ulinxng_libdir, '^lib(.*)\.a$', 'lib%s-dev', 'util-linux %s development package', extra_depends='${PN}-dev')
	do_split_packages(d, ulinxng_libdir, '^lib(.*)\.so\.*', 'lib%s', 'util-linux %s library', extra_depends='', allow_links=True)
}

pkg_postinst_${PN} () {
    ALTERNATIVES="chrt hexdump last lastb logger mesg renice setsid wall reset"
    BASE_ALTERNATIVES="dmesg kill more"
    SBIN_ALTERNATIVES=""
    BASE_SBIN_ALTERNATIVES="mkswap hwclock pivot_root switch_root"

    for alt in $ALTERNATIVES; do
	    update-alternatives --install ${bindir}/$alt $alt $alt.${PN} 100
    done
    for alt in $BASE_ALTERNATIVES; do
	    update-alternatives --install ${base_bindir}/$alt $alt $alt.${PN} 100
    done
    for alt in $SBIN_ALTERNATIVES; do
	    update-alternatives --install ${sbindir}/$alt $alt $alt.${PN} 100
    done

    for alt in $BASE_SBIN_ALTERNATIVES; do
	    update-alternatives --install ${base_sbindir}/$alt $alt $alt.${PN} 100
    done
}

pkg_prerm_${PN} () {
	update-alternatives --remove pivot_root pivot_root.${PN}

	for i in dmesg kill more hwclock mkswap sln mkfs.minix fsck.minix hecdump last logger mesg renice wall vipw vigr chfn newgrp chsh login reset; do
		update-alternatives --remove $i $i.${PN}
	done
}

pkg_postinst_util-linux-losetup () {
	update-alternatives --install ${base_sbindir}/losetup losetup losetup.${PN} 100
}

pkg_prerm_util-linux-losetup () {
	update-alternatives --remove losetup losetup.${PN}
}

pkg_postinst_util-linux-swaponoff () {
	update-alternatives --install ${base_sbindir}/swapoff swapoff swapon.${PN} 100
	update-alternatives --install ${base_sbindir}/swapon swapon swapon.${PN} 100
}

pkg_prerm_util-linux-swaponoff () {
	update-alternatives --remove swapoff swapon.${PN}
	update-alternatives --remove swapon swapon.${PN}
}

pkg_postinst_util-linux-readprofile() {
	update-alternatives --install ${sbindir}/readprofile readprofile readprofile.${PN} 100
}

pkg_prerm_util-linux-readprofile () {
	update-alternatives --remove readprofile readprofile.${PN} 100
}

pkg_postinst_util-linux-mountall () {
        update-alternatives --install ${sysconfdir}/default/mountall default_mountall mountall.${PN} 100
}
pkg_prerm_util-linux-mountall () {
        update-alternatives --remove default_mountall mountall.${PN}
}

pkg_postinst_util-linux-fsck () {
	update-alternatives --install ${base_sbindir}/fsck fsck fsck.${PN} 100
}

pkg_prerm_util-linux-fsck () {
	update-alternatives --remove fsck fsck.${PN}
}

pkg_postinst_util-linux-blkid () {
	update-alternatives --install ${base_sbindir}/blkid blkid blkid.${PN} 100
}

pkg_prerm_util-linux-blkid () {
	update-alternatives --remove blkid blkid.${PN}
}

pkg_postinst_util-linux-fdisk () {
	update-alternatives --install ${sbindir}/fdisk fdisk fdisk.${PN} 100
}

pkg_prerm_util-linux-fdisk () {
	update-alternatives --remove fdisk fdisk.${PN}
}

pkg_postinst_util-linux-agetty () {
	update-alternatives --install ${base_sbindir}/agetty getty agetty.${PN} 100
}

pkg_prerm_util-linux-agetty () {
	update-alternatives --remove getty agetty.${PN}
}

pkg_postinst_util-linux-mount () {
	update-alternatives --install ${base_bindir}/mount mount mount.${PN} 100
}

pkg_prerm_util-linux-mount () {
	update-alternatives --remove mount mount.${PN}
}

pkg_postinst_util-linux-umount () {
	update-alternatives --install ${base_bindir}/umount umount umount.${PN} 100
}

pkg_prerm_util-linux-umount () {
	update-alternatives --remove umount umount.${PN}
}

pkg_postinst_util-linux-getopt () {
	update-alternatives --install ${base_bindir}/getopt getopt getopt.${PN} 100
}

pkg_prerm_util-linux-getopt () {
	update-alternatives --remove getopt getopt.${PN}
}

pkg_postinst_util-linux-sulogin () {
	update-alternatives --install ${base_sbindir}/sulogin sulogin sulogin.${PN} 100
}

pkg_prerm_util-linux-sulogin () {
	update-alternatives --remove sulogin sulogin.${PN}
}

pkg_postinst_util-linux-mountpoint () {
	update-alternatives --install ${base_bindir}/mountpoint mountpoint mountpoint.${PN} 100
}

pkg_prerm_util-linux-mountpoint () {
	update-alternatives --remove mountpoint mountpoint.${PN}
}

BBCLASSEXTEND = "native"
