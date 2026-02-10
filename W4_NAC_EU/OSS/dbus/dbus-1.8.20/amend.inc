# Copyright (c) 2010 Mentor Graphics, INC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".5"

DEPENDS_virtclass-native += "glib-2.0-native"

EXTRA_OECONF += " --with-systemdsystemunitdir=${systemd_unitdir}/system/"

EXTRA_OECONF_virtclass-native += " --with-system-socket=/var/run/dbus/system_bus_socket"

DEBIAN_NOAUTONAME_${PN}-lib = "1"
DEBIAN_NOAUTONAME_${PN} = "1"

SRC_URI += "file://0001-CSP_WZ-23626-dbus-1.8.20-Create-libdbus_gpl-1.so-and.patch "

pkg_postinst_dbus () {
        if [ -z "$D" ] && [ -e /etc/init.d/populate-volatile.sh ] ; then
                /etc/init.d/populate-volatile.sh update
        fi
        
        chown messagebus:messagebus $D${localstatedir}/lib/dbus
        chown root:messagebus $D${libexecdir}/dbus-daemon-launch-helper
}
