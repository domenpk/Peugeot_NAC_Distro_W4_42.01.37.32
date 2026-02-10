require dhcp4.inc

PR = "r4"

SRC_URI += "file://fixincludes.patch;apply=yes \
            file://dhcp-${PV}-dhclient-dbus.patch;apply=yes \
	    file://dhcp-${PV}-fix_getopt_conflict.patch;apply=yes \
	    file://dhcp-4.0.2-P1-failover_protocol_fix.patch;apply=yes \
	    "

SRC_URI[md5sum] = "f7abcdd00526c0ce5d060b84550af356"
SRC_URI[sha256sum] = "8b9b37a720c2fa3054ec92b6e417cdb1751fe22ed0b7ab7a544a911daee06c05"

