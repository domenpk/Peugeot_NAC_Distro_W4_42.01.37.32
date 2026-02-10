################################################################################
# Manually-generated file. You are allowed to edit!
################################################################################
DESCRIPTION = "Profile Manager"
SUMMARY = "ProfileManagerADKbased library"
SECTION = "base"
LICENSE = "MPLv2"
MAINTAINER = "Continental"
PV = "4.1.0"
PR = "r1"
SRC_URI = "${CONTI_GIT_SERVER}/user-management/genivi/profile-manager;${CONTI_GIT_PARAMS}branch=master_continental"
SRCREV="19c391da84f04d4413cbfc06f6a4301e438d4a7b"
S = "${WORKDIR}/git/ProfileManager"

do_configure_prepend() {
    [ -f Makefile ] && oe_runmake distclean
}

# Use this path for the configuration file
CONFIGFILE = "/etc/usrmgmtpers/prfmgr/profile_manager_cfg"

inherit autotools pkgconfig

# Apply the line below to tell the ProfileManager the name and the location  of the configuration file (the path has to exist on the target)
EXTRA_OEMAKE = "'CXXFLAGS=${CXXFLAGS} -DPRF_MGR_CONFIG_FILE=\"${CONFIGFILE}\"'"

EXTRA_OECONF += "--disable-static"

# Enable only for generation of Test binary
#EXTRA_OECONF += "--enable-gbt"

FILES_${PN} += "${libdir}/*.so*"

