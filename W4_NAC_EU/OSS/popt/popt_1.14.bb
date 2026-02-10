require popt.inc
PR = "r5"

inherit autotools_stage gettext

EXTRA_OECONF += " --disable-static"

SRC_URI = "\
  http://rpm5.org/files/popt/popt-${PV}.tar.gz \
"
