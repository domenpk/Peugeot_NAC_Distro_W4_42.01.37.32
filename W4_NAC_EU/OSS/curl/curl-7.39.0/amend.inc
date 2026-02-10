# Copyright (c) 2010 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".5"
DEPENDS += "openssl"

EXTRA_OECONF += "--disable-ldap  --disable-ldaps --without-gnutls --with-ssl"
SRC_URI += "file://0001-Return-SSL-error-details-7.39.0.patch \
            file://CVE-2016-5421.patch"

