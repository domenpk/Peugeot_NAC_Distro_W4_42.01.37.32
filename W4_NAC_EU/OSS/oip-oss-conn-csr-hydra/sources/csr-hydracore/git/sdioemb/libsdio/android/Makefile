###########################################################################
#
# Copyright (c) 2013-2015 Qualcomm Technologies International, Ltd.
#
# All Rights Reserved.
#
###########################################################################/
# This is a makefile for SDIOEmb called by Hostbuild system. We can't call Main MakeFile
# as it doesn't support Hostbuild Flags which is necessary to PASS CORSS_COMPILE
# settings for Android

include $(TOP_COMMON_HOSTTOOLS)/Makefile.path

#
# This is the file that we are trying to make.
#
DEF_LIB = libsdio.a

ifeq ($(HOSTBUILD),)
HOSTBUILD = SdioLib/lib
endif

# Header files

EXTRA_INCLUDE = -I../ \
	-I../../include \
	-I$(TOP_OSKA)/posix/include \
	-I$(TOP_OSKA)/include
#
# These are the object files
#
DEF_OBJS = libsdio.o \
	../libsdio_async.o \
	../libsdio_csr.o

all:: library

include $(TOP_HOSTBUILD)/make/Makefile.$(HOSTBUILD_OS)