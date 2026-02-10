# Copyright (C) 2014 Continental Automotive Systems, Inc.
# -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ([2.65])
AC_INIT([ProfileManagement], [1.0], [ursula.hartwich@continental-corporation.com])

AC_CONFIG_MACRO_DIR([m4])

# check if the source folder is correct
AC_CONFIG_SRCDIR([src/CommonApiProfileManagerIntf.cpp])
AC_CONFIG_SRCDIR([src/CommonApiProfileManagerStub.cpp])
AC_CONFIG_SRCDIR([src/ProfileManagerLogic.cpp])
AC_CONFIG_SRCDIR([src/ProfileManagerMain.cpp])

# files to generate via autotools (.am or .in source files)
AC_CONFIG_FILES([
	Makefile
	cfg/libProfileManagerADKbased.pc
])

# automake initialisation
AM_INIT_AUTOMAKE([-Wall -Werror foreign subdir-objects])
m4_ifdef([AM_PROG_AR], [AM_PROG_AR])

LT_INIT

# Checks for programs.
AC_PROG_CXX
AC_PROG_CPP
AC_PROG_CC
AC_PROG_INSTALL

# Argument handling Default values
AC_ARG_ENABLE([gbt],
            [AS_HELP_STRING([--enable-gbt],
                [turn on ATP module test executable build @<:@default: no@:>@])],
            [case "${enableval}" in
              yes) gbt=true ;;
              no)  gbt=false ;;
              *) AC_MSG_ERROR(bad value ${enableval} for --enable-gbt) ;;
             esac],
             [gbt=false])
#AC_ARG_ENABLE([gbt],
#    AS_HELP_STRING([--enable-gbt], [turn on build of bullseye test executable]),
#    [],[enable_gbt=no])
AM_CONDITIONAL([ENABLE_GBT],[test "x${gbt}" = "xtrue" ])

# Checks for pkg-config packages
PKG_PROG_PKG_CONFIG
  
AC_OUTPUT
