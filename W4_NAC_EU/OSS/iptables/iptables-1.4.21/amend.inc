# Copyright (c) 2010 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".1"

PACKAGE_ARCH = "${MACHINE_ARCH}"

EXTRA_OECONF = "--with-kernel=${STAGING_KERNEL_DIR} \
                --with-kbuild=${STAGING_KERNEL_DIR} \
                --with-ksource=${STAGING_KERNEL_DIR} \
                ${@base_contains('DISTRO_FEATURES', 'ipv6', '', '--disable-ipv6', d)}"

