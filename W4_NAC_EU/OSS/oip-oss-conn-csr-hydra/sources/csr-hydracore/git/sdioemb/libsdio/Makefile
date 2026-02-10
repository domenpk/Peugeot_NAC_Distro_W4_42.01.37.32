#############################################################################
#
# Copyright (c) 2007-2015 Qualcomm Technologies International, Ltd.
#
# All Rights Reserved.
#
#############################################################################
CC := $(CROSS_COMPILE)gcc
AR := $(CROSS_COMPILE)ar

# Normally OSKADIR will be passed in from the build script. This
# provides a default for when make is executed on libsdio alone.
OSKADIR ?= ../../../oska/main

CPPFLAGS := -I../include -I$(OSKADIR)/posix/include -I$(OSKADIR)/include
CFLAGS  := -Wall -g -O2 -Werror
LDFLAGS := -g
LDLIBS  := -L. -lsdio -lpthread

libsdio_sources := \
	libsdio.c \
	libsdio_async.c \
	libsdio_csr.c

%.a: %.o
	$(AR) r $@ $^

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ -c $<

%.d: %.c
	@$(CC) $(CPPFLAGS) -M  -MF $@ -MT "$(@:.d=.o) $@" $<

all: libsdio.a

libsdio.a: $(libsdio_sources:.c=.o)

install:
	install	-m 0644 -D libsdio.a \
		$(DESTDIR)$(prefix)/lib/libsdio.a
	install -m 0644 -D ../include/sdioemb/sdio.h \
		$(DESTDIR)$(prefix)/include/sdioemb/sdio.h
	install -m 0644 -D ../include/sdioemb/sdio_cis.h \
		$(DESTDIR)$(prefix)/include/sdioemb/sdio_cis.h
	install -m 0644 -D ../include/sdioemb/sdio_csr.h \
		$(DESTDIR)$(prefix)/include/sdioemb/sdio_csr.h
	install -m 0644 -D ../include/sdioemb/libsdio.h \
		$(DESTDIR)$(prefix)/include/sdioemb/libsdio.h
	install -m 0644 -D ../include/csr_sdio.h \
		$(DESTDIR)$(prefix)/include/csr_sdio.h
	install -m 0644 -D ../include/csr_result.h \
		$(DESTDIR)$(prefix)/include/csr_result.h
	install -m 0644 -D ../include/csr_types.h \
		$(DESTDIR)$(prefix)/include/csr_types.h

clean:
	rm -f libsdio.a $(libsdio_sources:.c=.o) $(libsdio_sources:.c=.d)

-include $(libsdio_sources:.c=.d)
