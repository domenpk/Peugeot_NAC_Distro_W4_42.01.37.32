# Copyright (c) 2009 MontaVista Software, Inc.  All rights reserved.
#

DPR = "3"

include quota.inc

PR .= ".1"

DEPENDS += "gettext-native e2fsprogs"

EXTRA_OECONF += "ac_cv_lib_wrap_main=no"
