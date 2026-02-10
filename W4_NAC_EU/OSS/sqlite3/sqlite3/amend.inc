# Copyright (c) 2011 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".6"

DEPENDS += "icu icu-native"

EXTRA_OECONF = "--disable-tcl --enable-shared --enable-threadsafe --disable-static"

SRC_URI += "file://add_icu_plugin_lib.diff;apply=yes \
            file://add_compiler_flags.patch;apply=yes"
