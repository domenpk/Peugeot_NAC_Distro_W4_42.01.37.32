# Copyright (c) 2011-2012 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

# fix for pango issue.
# MR = 46859
PR .= ".8"
EXTRA_OECONF += "--enable-ft --enable-fc --disable-static --disable-glitz"

DEPENDS = "pixman libpng fontconfig glib-2.0 pixman libpng"
