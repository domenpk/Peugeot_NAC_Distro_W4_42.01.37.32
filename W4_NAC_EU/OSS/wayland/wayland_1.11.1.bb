require wayland-${PV}-srcrev.inc
require wayland.inc

PR = "${INC_PR}.2"

EXTRA_OECONF += "--with-host-scanner --disable-documentation"

SRC_URI += " \
   file://0001-server-log-error-on-send-due-to-full-socket.patch \
   file://0002-server-log-reason-for-destroying-client-connection.patch \
   file://0003-server-extend-debug-logging-with-client-info.patch \
   file://0004-client-add-environment-variable-for-filtering-additi.patch \
   file://0005-client-extend-seat-filtering-to-allow-list-of-seat-n.patch \
"
