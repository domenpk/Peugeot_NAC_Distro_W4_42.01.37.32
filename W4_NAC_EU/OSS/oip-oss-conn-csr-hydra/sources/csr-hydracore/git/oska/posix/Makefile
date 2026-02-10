#############################################################################
#
# Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
#
# All Rights Reserved.
#
#############################################################################
CONFIG ?= debug

CC := $(CROSS_COMPILE)gcc
AR := $(CROSS_COMPILE)ar
ifeq (${CC},gcc)
BLD := $(BLDTYPE)
endif

prefix ?= /usr/local

CPPFLAGS := -Iinclude -I../include
CFLAGS  := -g -O2 -Wall -Werror $(BLD) $(EXTRA_CFLAGS)
LDFLAGS := -g

libs := liboska.a

liboska_sources := \
	../lib/list.c \
	../lib/refcount.c \
	event.c \
	mq.c \
	thread.c \
	time.c \
	timer.c \
	trace.c

BUILDDIR := _builds/$(CONFIG)/posix

liboska_objs := $(liboska_sources:%.c=$(BUILDDIR)/%.o)
liboska_deps := $(liboska_objs:.o=.d)

$(BUILDDIR)/%.o: %.c
	@test -e $(dir $@) || mkdir -p $(dir $@)
	@$(CC) $(CPPFLAGS) -M  -MF $(@:.o=.d) -MT "$@ $(@:.o=.d)" $<
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

all: $(libs)

liboska.a: $(liboska_objs)
	$(AR) r $@ $^

install:
	install	-m 0644 -D liboska.a \
		$(DESTDIR)$(prefix)/lib/liboska.a
	install -m 0644 -D include/oska/all.h \
		$(DESTDIR)$(prefix)/include/oska/all.h
	install -m 0644 -D include/oska/alloc.h \
		$(DESTDIR)$(prefix)/include/oska/alloc.h
	install -m 0644 -D include/oska/event.h \
		$(DESTDIR)$(prefix)/include/oska/event.h
	install -m 0644 -D include/oska/mq.h \
		$(DESTDIR)$(prefix)/include/oska/mq.h
	install -m 0644 -D include/oska/mutex.h \
		$(DESTDIR)$(prefix)/include/oska/mutex.h
	install -m 0644 -D include/oska/spinlock.h \
		$(DESTDIR)$(prefix)/include/oska/spinlock.h
	install -m 0644 -D include/oska/thread.h \
		$(DESTDIR)$(prefix)/include/oska/thread.h
	install -m 0644 -D include/oska/time.h \
		$(DESTDIR)$(prefix)/include/oska/time.h
	install -m 0644 -D include/oska/timer.h \
		$(DESTDIR)$(prefix)/include/oska/timer.h
	install -m 0644 -D include/oska/trace.h \
		$(DESTDIR)$(prefix)/include/oska/trace.h
	install -m 0644 -D include/oska/types.h \
		$(DESTDIR)$(prefix)/include/oska/types.h
	install -m 0644 -D include/oska/util.h \
		$(DESTDIR)$(prefix)/include/oska/util.h
	install -m 0644 -D include/oska/list.h \
		$(DESTDIR)$(prefix)/include/oska/list.h
	install -m 0644 -D include/oska/refcount.h \
		$(DESTDIR)$(prefix)/include/oska/refcount.h

clean:
	rm -rf _builds/$(CONFIG)
	rm -f $(libs)

-include $(liboska_deps)
