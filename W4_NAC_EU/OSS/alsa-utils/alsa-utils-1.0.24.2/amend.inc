# Copyright (c) 2011-2012 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".2"

EXTRA_OECONF += "--with-curses=ncurses"
SRC_URI += "file://Add_option_for_interactive_mode_in_aplay.patch"
