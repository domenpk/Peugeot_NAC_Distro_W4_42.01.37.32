# Copyright (c) 2009 MontaVista Software, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".4"

do_configure_prepend () {
    export ac_cv_path_SED="${ac_cv_path_SED=sed}"

    # Updating ltmain.m4sh doesn't necessarily force ltmain.sh to be
    # rebuilt.  According to the makefile, the following does.
    touch libltdl/config/ltmain.in
}

do_install_append() {
	rm ${D}${libdir}/*.a -rf
}

