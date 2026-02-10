# Copyright (c) 2010 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".3"

DEPENDS_append_pn-ncurses = " ncurses-native-${PV}"
EXTRA_OECONF += "--without-gpm \
                 --program-prefix= \
                 --with-libtool=${LIBTOOL}"

TERMINFO[unexport] = "1"

SRC_URI_pn-ncurses-native= "${GNU_MIRROR}/ncurses/ncurses-${PV}.tar.gz \
           file://use_ldflags.patch \
	   file://ncurses-tic.diff "

do_configure () {
    autotools_base_do_configure
}
