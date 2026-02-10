# Copyright (c) 2013 Mentor Graphics, Inc.  All rights reserved.
#

PR .= ".2"


do_install_append() {
	# As the static disabling does not work.
	# Make it brute force
        rm ${D}${libdir}/*.a -rf

	#libexslt library is not required, as per the Customer requirement
        rm ${D}${libdir}/libexslt.so* -rf
}

CFLAGS += "-I${STAGING_INCDIR}/libxml2"
CPPFLAGS += "-I${STAGING_INCDIR}/libxml2"

EXTRA_OECONF += " --enable-static=no"
