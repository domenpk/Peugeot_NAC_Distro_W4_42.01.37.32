# Copyright (c) 2012 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".4"

DEPENDS = "autoconf-native automake-native libtool-native lzma"

PROVIDES += "modules-init-tools"

ALTERNATIVE_NAME = "kmod_git"
ALTERNATIVE_PATH = "${sbindir}/kmod_git.${PN}"

pkg_postinst_${PN} () {
for f in sbin/insmod sbin/modprobe sbin/rmmod sbin/modinfo; do
bn=`basename $f`
   update-alternatives --install /$f $bn /bin/kmod 70
done
update-alternatives --install /bin/lsmod bin-lsmod /bin/kmod 70
update-alternatives --install /sbin/lsmod lsmod /bin/kmod 70
}

