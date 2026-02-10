# Copyright (c) 2009,2010,2011 MontaVista Software, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".3"

SRC_URI += "file://reloc-hack.patch \
	   "

FORCE_LEGACY_STAGING="0"

#PSTAGING_DISABLED = "1"

do_compile_prepend () {
	touch config.h.in
	touch aclocal.m4
	touch Makefile.in
	touch configure
	touch Makefile
}
