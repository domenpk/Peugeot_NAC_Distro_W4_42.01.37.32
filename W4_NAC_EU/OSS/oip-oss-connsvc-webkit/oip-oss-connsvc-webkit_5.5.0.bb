#############################################################################
## BitBake %name:  oip-oss-connsvc-webkit_5.5.0.bb %
## %version:      12 %
## %date_created:  Tue Apr 23 11:03:57 2019 %
## -------------------------------------------------------------------------
## Author  : uidn3516
## Company : Continental Automotive
## Created : 2013-02-27
## -------------------------------------------------------------------------
## func    : Copy headers and libraries of open-source WebKit
##
## Copyright:
## Copyright (C) 2012 Continental Automotive GmbH
## Alle Rechte vorbehalten. All Rights Reserved.
## The reproduction, transmission or use of this document or its contents is
## not permitted without express written authority.
## Offenders will be liable for damages. All rights, including rights created
## by patent grant or registration of a utility model or design, are reserved.
##
################################################################################
#############################################################################
DEPENDS = "glib-2.0"
# Add runtime dependency
RDEPENDS_${PN} = "libxslt"
DESCRIPTION = "Recipe for QtWebkit headers and libs usage"
HOMEPAGE = "http://qt.digia.com/"
AUTHOR = "Digia Plc."
MAINTAINER = "Digia Plc."
SECTION = "webkit"
PRIORITY = "optional"
LICENSE = "LGPL-2.1"
PV = "5.5.0"
PR = "r0"
BB_STRICT_CHECKSUM = 1
BRW_BUILDROOT = ${BUILDROOT}
BUILDROOT = ${BUILDROOT_PI_OSS}
PROVIDES = "webkit"

MVPREMIRRORS = "http://.*/.* file:////${BUILDROOT}/OSS_CONNSVC/Browser/WebKit/${PV}/"

LIC_FILES_CHKSUM =  "file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/LICENSE.GPLv2;md5=05832301944453ec79e40ba3c3cfceec\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/LICENSE.LGPLv21;md5=58a180e1cf84c756c29f782b3a485c29\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/LICENSE.LGPLv3;md5=c4fe8c6de4eef597feec6e90ed62e962\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/JavaScriptCore/icu/LICENSE;md5=367c4feabb30645621461edaa03b23e2\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/ThirdParty/ANGLE/LICENSE;md5=10305d79487367a5e938772c27246ac1\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/ThirdParty/ANGLE/src/third_party/compiler/LICENSE;md5=0353c43961ee447c6432ea5c16485528\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/ThirdParty/ANGLE/src/third_party/murmurhash/LICENSE;md5=4364b0fe48ff1582f5b0ef1163db6465\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/ThirdParty/leveldb/LICENSE;md5=92d1b128950b11ba8495b64938fc164d\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebCore/icu/LICENSE;md5=367c4feabb30645621461edaa03b23e2\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebCore/inspector/front-end/ace/LICENSE.txt;md5=794d11c5219c59c9efa2487c2b4066b2\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebCore/inspector/front-end/cm/LICENSE;md5=eb655aa6d550e753ff03ca3231872545\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebCore/LICENSE-APPLE;md5=4646f90082c40bcf298c285f8bab0b12\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebCore/LICENSE-LGPL-2;md5=36357ffde2b64ae177b2494445b79d21\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebCore/LICENSE-LGPL-2.1;md5=a778a33ef338abbaf8b8a7c36b6eec80\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebInspectorUI/APPLE_IMAGES_LICENSE.rtf;md5=44134ae40a5212fdb399924b7431c474\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebInspectorUI/UserInterface/External/CodeMirror/LICENSE;md5=484390b3b150dea935e23c7dc73b3d90\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WebKit/LICENSE;md5=4646f90082c40bcf298c285f8bab0b12\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WTF/icu/LICENSE;md5=367c4feabb30645621461edaa03b23e2\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Source/WTF/wtf/dtoa/LICENSE;md5=1ea35644f0ec0d9767897115667e901f\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Tools/iExploder/iexploder-1.3.2/LICENSE.txt;md5=c76abe2ec997339a38fa83b30391fe10\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Tools/iExploder/iexploder-1.7.2/LICENSE.txt;md5=3b83ef96387f14655fc854ddc3c6bd57\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Tools/mangleme/LICENSE;md5=fbc093901857fcd118f065f900982c24\
                     file:////${WORKDIR}/qtwebkit-opensource-src-${PV}/Tools/TestResultServer/static-dashboards/LICENSE.dygraph.txt;md5=a61d9bd855c33e9f91025e06b78519f4"


SRC_URI = "http://download.qt-project.org/official_releases/qt/5.5/5.5.0/submodules/qtwebkit-opensource-src-${PV}.tar.gz \
           file:////${BUILDROOT}/OSS_CONNSVC/Browser/WebKit/${PV}/files/WebkitModifications.patch\
           file:////${BUILDROOT}/OSS_CONNSVC/Browser/WebKit/${PV}/include \
           file:////${BUILDROOT}/OSS_CONNSVC/Browser/WebKit/${PV}/Release/arm/lib"


SRC_URI[md5sum] = "ebda53a50fa2376530d55684856744f8"
SRC_URI[sha256sum]="d57f1a18f168cfac42fc5dfe87d29550ee498d34c39e31a737eeacbb37d5c42d"
SRC_URI[WebkitModifications.patch.md5sum] = "0635815243dbb3c612ab908639f0fc06"
SRC_URI[WebkitModifications.patch.sha256sum] = "e7f300cf662ba07101fbcc5a3d74b8f7296434a79ad64eeac48f1af92ab62101"

S = "${WORKDIR}"


CONN_BUILD_DIR=${S}
WEBKIT_INC_PATH="OIP_CONNSVC/Webkit"


# CDT build settings
CDT_CONFIGURATION ?= "Release"
BUILD_ARTIFACT = ""

EXTRA_OEMAKE = "'CC=${CC}'"

do_configure () {
  :
}

# build the sources code
do_compile () {
}

do_stage () {
        install -m 777 -d ${STAGING_INCDIR}/oip/private/${WEBKIT_INC_PATH}
        cp -r -f ${S}/include ${STAGING_INCDIR}/oip/private/${WEBKIT_INC_PATH}

        install -m 777 -s ${S}/lib/libQt5WebKit.so.${PV} ${STAGING_LIBDIR}
        install -m 777 -s ${S}/lib/libQt5WebKitWidgets.so.${PV} ${STAGING_LIBDIR}

        cd ${STAGING_LIBDIR}
        ln -sf libQt5WebKit.so.${PV} libQt5WebKit.so.5.5
        ln -sf libQt5WebKit.so.${PV} libQt5WebKit.so.5
        ln -sf libQt5WebKit.so.${PV} libQt5WebKit.so
        ln -sf libQt5WebKitWidgets.so.${PV} libQt5WebKitWidgets.so.5.5
        ln -sf libQt5WebKitWidgets.so.${PV} libQt5WebKitWidgets.so.5
        ln -sf libQt5WebKitWidgets.so.${PV} libQt5WebKitWidgets.so
}


do_install () {
        # install eveyrthing in DESTDIR

        install -d ${D}${libdir}
        install -m 777 -s ${S}/lib/libQt5WebKit.so.${PV} ${D}${libdir}
        install -m 777 -s ${S}/lib/libQt5WebKitWidgets.so.${PV} ${D}${libdir}
        cd ${D}${libdir}
        ln -sf libQt5WebKit.so.${PV} libQt5WebKit.so.5.5
        ln -sf libQt5WebKit.so.${PV} libQt5WebKit.so.5
        ln -sf libQt5WebKit.so.${PV} libQt5WebKit.so
        ln -sf libQt5WebKitWidgets.so.${PV} libQt5WebKitWidgets.so.5.5
        ln -sf libQt5WebKitWidgets.so.${PV} libQt5WebKitWidgets.so.5
        ln -sf libQt5WebKitWidgets.so.${PV} libQt5WebKitWidgets.so
}

FILES_${PN} = "${libdir}/*"


