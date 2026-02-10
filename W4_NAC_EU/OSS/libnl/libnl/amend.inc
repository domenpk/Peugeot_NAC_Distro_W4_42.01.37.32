# Copyright (c) 2013 Mentor Graphics, Inc.  All rights reserved.
#

PR .= ".2"

EXTRA_OECONF += " --disable-static"

do_install_append() {
    # make wpa-supplicant happy
    # TODO: when moving to oe-core fix at wpa-supplicant
    # (e.g src/drivers/drivers.mak)
    cd ${D}${includedir}
    ln -sf libnl3/netlink netlink
    cd ${D}${libdir}
    ln -sf libnl-3.so.200 libnl.so
    ln -sf libnl-3.so.200 libnl.so.3
    ln -sf libnl-genl-3.so.200 libnl-genl.so
    ln -sf libnl-genl-3.so.200 libnl-genl.so.3
}
