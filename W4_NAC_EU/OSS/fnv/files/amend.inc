# Copyright (c) 2011 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".4"
DESCRIPTION="Fowler-Noll-Vo hash function"

SRC_URI += "file://fix-shared-object-parallel-make.patch \
	    file://soname_missing.patch \
	    file://001-correct-fpic-to-make.patch \
   	   "

