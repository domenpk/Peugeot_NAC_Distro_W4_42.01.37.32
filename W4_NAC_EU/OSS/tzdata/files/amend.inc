# Copyright (c) 2012 MontaVista Software, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .=".3"
LICENSE="PublicDomain"

do_install_append () {
    rm -f ${D}${datadir}/zoneinfo/${WORKDIR}/zone.tab
    rm -f ${D}${datadir}/zoneinfo/${WORKDIR}/iso3166.tab
    cp -pP "${WORKDIR}/zone.tab" ${D}${datadir}/zoneinfo
    cp -pP "${WORKDIR}/iso3166.tab" ${D}${datadir}/zoneinfo
}

