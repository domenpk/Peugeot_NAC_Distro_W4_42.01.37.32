DESCRIPTION = "GNU C Library"
HOMEPAGE = "http://www.gnu.org/software/libc/libc.html"
SECTION = "libs"
PRIORITY = "required"
LICENSE = "GPLv2 & LGPLv2.1"
PR .= ".1"
# nptl needs unwind support in gcc, which can't be built without glibc.
DEPENDS = "virtual/${TARGET_PREFIX}gcc-intermediate linux-libc-headers"
#this leads to circular deps, so lets not add it yet
#RDEPENDS_ldd += " bash"
PROVIDES = "virtual/libc virtual/${TARGET_PREFIX}libc-for-gcc"
PROVIDES += "virtual/libintl virtual/libiconv"

inherit autotools

LEAD_SONAME = "libc.so"

GLIBC_EXTRA_OECONF ?= ""
INHIBIT_DEFAULT_DEPS = "1"

ARM_INSTRUCTION_SET = "arm"

PACKAGES = "glibc catchsegv sln nscd ldd localedef glibc-utils glibc-dev glibc-doc glibc-locale libsegfault glibc-extra-nss glibc-thread-db glibc-pcprofile"
EXTRA_OECONF_append_arm += " --target=${TARGET_SYS}-gnueabi --host=${HOST_SYS}-gnueabi"

def get_mv_toolchain_revision(bb, d):
	from subprocess import Popen,PIPE
	import re,sys
	path = d.getVar("PATH",1)
	cc = d.getVar("CC",1)
	gccpipe=Popen("%s --version" % (cc) ,shell=True, env={"PATH":path}, stdin=PIPE, stdout=PIPE,stderr=PIPE)
	gccout = gccpipe.communicate()
	revision = "custom"
	if gccout[0] != "":
        	getversion = re.compile(".*\(MontaVista Linux Sourcery G\\+\\+ (.*)\) .*", re.MULTILINE)
	       	revisions = getversion.findall(gccout[0])
	        if revisions:
			revision = revisions[0]		
	return revision

MV_REVISION="${@get_mv_toolchain_revision(bb, d)}"
def get_if_hard_fpu(bb, d):
    cflags = bb.data.getVar('TARGET_CC_ARCH', d, 1)
    res = cflags.find("hard")
    if(res == -1):
             return 0
    else:
             return 1

