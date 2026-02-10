# Copyright (c) 2013 Mentor Graphics, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".15"

DEPENDS += "libcap2-native"

SRC_URI += "file://fix-makenames-build-on-old-sys.patch"

S = "${WORKDIR}/libcap-${PV}"


BUILD_CFLAGS += "-I${S}/libcap/include"
CFLAGS += "-I${S}/libcap/include"
LDFLAGS =+ "-L../libcap"

EXTRA_OECONF += " --disable-static"

PACKAGE_ARCH = "${MACHINE_ARCH}"

do_stage() {
	install -d ${STAGING_INCDIR}/sys
	install -m 0644 libcap/include/sys/capability.h ${STAGING_INCDIR}/sys/
	oe_libinstall -s -C libcap libcap ${STAGING_LIBDIR}
}


# As the static disabling does not work.
# Make it brute force
do_install_append() {
	rm ${D}/lib/*.a
}

