################################################################################
#
# Copyright (C) 2014 Continental Automotive GmbH
#
# Alle Rechte vorbehalten. All Rights Reserved.
# The reproduction, transmission or use of this document or its contents is
# not permitted without express written authority.
# Offenders will be liable for damages. All rights, including rights created
# by patent grant or registration of a utility model or design, are reserved.
#
# Manually-generated file. You are allowed to edit!
#
################################################################################
SUMMARY = "cortex-tool is a crash report generator for embedded Linux systems."
DESCRIPTION = "cortex-tool is a crash report generator for embedded Linux systems.\
It uses the linux core dump to gather the information."
AUTHOR = "Tristan Lelong"
HOMEPAGE = "https://code.google.com/p/cortex-tool/"
LICENSE = "GPLv2"
MAINTAINER = "Continental"
SECTION = "base"
PV = "0.1+git${SRCPV}"
PR = "r11"

BUILDROOT = "${BUILDROOT_CPI_OSS}"

LIC_FILES_CHKSUM = "file://gpl-2.0.txt;md5=b234ee4d69f5fce4486a80fdaf4a4263"

SRC_URI = "${CONTI_GIT_SERVER}/log-and-trace/opensource/cortex-tool;${CONTI_GIT_PARAMS}branch=master \
            file://0001-Fixed-crash-wile-reading-multithreaded-cores.patch \
            file://0002-Ensure-libopcode-is-not-used-in-the-build-process.patch \
            file://0003-Add-additional-options.patch \
            file://0004-Fix-mapfile-reading.patch \
            file://0005-Fix-endless-loop-during-elf-read.patch \
            file://0006-Fix-exception-in-cortex-when-core-file-is-truncated.patch \
            file://0007-Revert-previous-commit-and-fix-exception-in-subrouti.patch \
            file://0008-Fix-the-compiler-warnings-for-new-toolchain.patch \
            file://0009-Adaptations-needed-for-new-toolchain-to-fix.patch \
            file://0010-Avoid-the-dereferencing-of-dangling-pointer.patch \
           "
SRCREV = "c3127d4559954f19a66f7f91c837e0fdd2a65f70"

S = "${WORKDIR}/git"

DEPENDS += ""

inherit autotools harden-security-autotools

