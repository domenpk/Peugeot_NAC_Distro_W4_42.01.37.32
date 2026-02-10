# Copyright (c) 2011-2012 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

require ../files/amend.inc

do_install_prepend () {
  cp ${WORKDIR}/busybox-syslog ${WORKDIR}/syslog.conf
}

PR .= ".4"

SRC_URI += "file://busybox-1.13.2-ifdown.patch \
            file://busybox-fix-paths.patch \
	     file://0001-lzop-add-overflow-check.patch \
	   "

