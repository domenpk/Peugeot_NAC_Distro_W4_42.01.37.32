SUMMARY = "Extremely Fast Compression algorithm"

DESCRIPTION = "LZ4 is a very fast lossless compression algorithm, providing compression speed at 400 MB/s per core, scalable with multi-cores CPU. It also features an extremely fast decoder, with speed in multiple GB/s per core, typically reaching RAM speed limits on multi-core systems." 

LICENSE = "BSD"

PV = "131"
PR="r1"

SRC_URI = "git://github.com/Cyan4973/lz4.git;protocol=git;tag=r${PV}"

S = "${WORKDIR}/git"

inherit autotools pkgconfig

EXTRA_OEMAKE = "PREFIX=${prefix} DESTDIR=${D} LIBDIR=${libdir} INCLUDEDIR=${includedir}"

do_install() {
	oe_runmake install
}

BBCLASSEXTEND += "native"
