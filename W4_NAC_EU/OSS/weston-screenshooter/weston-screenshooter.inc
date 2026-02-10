inherit autotools pkgconfig

DESCRIPTION = "weston-screenshooter"
HOMEPAGE    = "http://wayland.freedesktop.org"
AUTHOR      = "freedesktop.org"
MAINTAINER  = "freedesktop.org"
LICENSE     = "MIT"
INC_PR      = "r1"

PACKAGES = "${PN} ${PN}-dev"

DEPENDS += "wayland virtual/egl cairo libpng virtual/wayland-ivi virtual/wayland-screenshooter"

do_move_sources(){
   cp ${WORKDIR}/git/autogen.sh ${WORKDIR}/configure.ac ${WORKDIR}/Makefile.am ${S}
   mkdir -p ${S}/protocol
   cp ${WORKDIR}/git/protocol/screenshooter.xml ${S}/protocol/
   sed -i -e 's#\.\.\/config.h#\.\.\/clients\/config.h#g' ${S}/../shared/os-compatibility.h 
}

addtask move_sources after do_unpack before do_patch
