AC_PREREQ([2.64])
AC_INIT([weston-screenshooter], [0.1])

AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIR([m4])
AM_INIT_AUTOMAKE([1.11 foreign dist-bzip2])

AM_SILENT_RULES([yes])

# Check for programs
AC_PROG_CC
AC_PROG_RANLIB

# Initialize libtool
LT_PREREQ([2.2])
LT_INIT()

PKG_PROG_PKG_CONFIG()

PKG_CHECK_MODULES(WAYLAND_CLIENT, [wayland-client])
PKG_CHECK_MODULES(WAYLAND_SCREENSHOOTER_CLIENT, [wayland-screenshooter-client])
PKG_CHECK_MODULES(CLIENT, [cairo >= 1.10.0 glib-2.0 gobject-2.0])
PKG_CHECK_MODULES(EGL, [egl], [], 
   AC_CHECK_LIB(wayland-client, wl_display_connect)
   AC_CHECK_LIB(EGL, eglGetDisplay, [], [AC_MSG_ERROR([failed to link to libEGL])]))

if test "x$GCC" = "xyes"; then
	GCC_CFLAGS="-Wall -g -Wstrict-prototypes -Wmissing-prototypes -fvisibility=hidden"
fi

AC_SUBST(GCC_CFLAGS)

AC_DEFINE([USE_CAIRO_GLESV2], [1], [Use the GLESv2 GL cairo backend])

WAYLAND_SCANNER_RULES(['$(top_srcdir)/protocol'])

AC_CONFIG_FILES([Makefile])

AC_OUTPUT
