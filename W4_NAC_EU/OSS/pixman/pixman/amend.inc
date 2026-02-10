# Copyright (c) 2009 MontaVista Software, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

EXTRA_OECONF += " ${@base_conditional("TARGET_THUMB","thumb2","--disable-arm","",d)}"
PR .= ".1"
