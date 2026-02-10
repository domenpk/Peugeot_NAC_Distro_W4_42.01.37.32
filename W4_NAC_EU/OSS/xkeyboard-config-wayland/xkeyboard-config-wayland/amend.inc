# Copyright (c) 2010,2011 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".5"
DEPENDS += "intltool-native"

EXPORT_ADK = 0

do_install_append() {
	# The install gets this wrong, fix it up.
	rm ${D}/${datadir}/X11/xkb/xkbcomp
	ln -s ${bindir}/xkbcomp ${D}/${datadir}/X11/xkb/xkbcomp
}
