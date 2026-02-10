SUMMARY = "mosquitto"
VERSION = "1.2.2"

LICENSE = "BSD"

DESCRIPTION = "Mosquitto is an open source (BSD licensed) message broker that implements the \
MQ Telemetry Transport protocol version 3.1. MQTT provides a lightweight \
method of carrying out messaging using a publish/subscribe model. This makes \
it suitable for "machine to machine" messaging such as with low power sensors \
or mobile devices such as phones, embedded computers or micro-controllers \
like the Arduino."

HOMEPAGE = "http://mosquitto.org/"

SRC_URI = "http://mosquitto.org/files/source/${PN}-${PV}.tar.gz \
file://mosquitto-service.patch \
"
PR = "r7"

DEPENDS = "openssl"

SRC_URI[md5sum] = "fcf329dc409660efb2ebbe980867d476"
SRC_URI[sha256sum] = "45888a10fa619d9d52260df41d61edd25f99d518ce4da0c2a52e66d2d4e63d85"

inherit autotools

inherit systemd

inherit useradd

S = "${WORKDIR}/mosquitto-${PV}"

PACKAGES =+ "mosquitto-systemd"
PACKAGES =+ "mosquitto-doc"


SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE_${PN}-systemd = "mosquitto.service"


FILES_${PN} += "usr/lib/libmosquitto.so"
FILES_${PN} += "usr/lib/libmosquittopp.so"


USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM_${PN} = "-r mosquitto"
USERADD_PARAM_${PN} = "--system --home /var/lib/${PN} -s /sbin/nologin -G ${PN} ${PN}"

do_stage () {

        install -m 0644 ${S}/src/mosquitto_plugin.h ${STAGING_INCDIR}
        install -m 0644 ${S}/lib/cpp/mosquittopp.h  ${STAGING_INCDIR}
        install -m 0644 ${S}/lib/mosquitto.h        ${STAGING_INCDIR}
        install -m 0644 ${S}/lib/*.so.* ${STAGING_LIBDIR}
        install -m 0644 ${S}/lib/cpp/*.so.* ${STAGING_LIBDIR}
        ln -sf libmosquitto.so.1  ${STAGING_LIBDIR}/libmosquitto.so
        ln -sf libmosquittopp.so.1 ${STAGING_LIBDIR}/libmosquittopp.so

}


do_install() {
        install -d ${D}/usr/lib
        install -d ${D}/usr/bin
        install -d ${D}/usr/sbin
        install -d ${D}/usr/include
        install -d ${D}/usr/share
        install -d ${D}/usr/share/doc
        install -d ${D}/usr/share/doc/${PN}
        install -d ${D}/usr/lib/systemd/system/
        install -d ${D}/etc/${PN}

        install ${S}/*.example ${D}/usr/share/doc/${PN}
        install ${S}/readme.txt ${D}/usr/share/doc/${PN}
        install ${S}/LICENSE.txt ${D}/usr/share/doc/${PN}
        install ${S}/lib/cpp/*.so.* ${D}/usr/lib/
        install ${S}/lib/*.so.* ${D}/usr/lib/
        install ${S}/src/mosquitto ${D}/usr/sbin/
        install ${S}/client/mosquitto_sub ${D}/usr/bin/
        install ${S}/client/mosquitto_pub ${D}/usr/bin/
        install ${S}/src/mosquitto_passwd ${D}/usr/bin/
        install ${S}/service/upstart/mosquitto.service ${D}/usr/lib/systemd/system/mosquitto.service
        install ${S}/src/mosquitto_plugin.h  ${D}/usr/include/
        install ${S}/lib/mosquitto.h  ${D}/usr/include/
        install ${S}/lib/cpp/mosquittopp.h  ${D}/usr/include/
        ln -sf libmosquitto.so.1  ${D}/usr/lib/libmosquitto.so
        ln -sf libmosquittopp.so.1 ${D}/usr/lib/libmosquittopp.so
}


