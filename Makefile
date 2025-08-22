
CC?=gcc
AS=$(CC)
WARN=-Wall -W -Wstrict-prototypes -Wmissing-prototypes
CFLAGS= -O2 -fomit-frame-pointer $(WARN) -I. -DDEBUG_LOGGING
LDFLAGS=-s 
#-Wl,-stack,16k
LIBS= -lgem

CLOBJS = \
	cl.o \
	scsi.o \
	dd.o \
	debug.o 

OBJS = \
	about.o \
	util.o \
	window.o \
	main.o \
	scsi.o \
	dd.o \
	adaptrsc.o \
	popup.o \
	debug.o \
	malloc.o \
	$(empty)

all: wifi_da.acc wifi_da.tos wifi_da.prg

$(OBJS): util.h wi-fi.h wifi_da.h

$(CLOBJS): wi-fi.h

wifi_da.prg: wifi_da.acc
	cp $< $@

wifi_da.acc: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)

wifi_da.tos: $(CLOBJS)
	$(CC) $(CFLAGS) -o $@ $(CLOBJS)

clean distclean::
	$(RM) *.o *.acc *.prg *.pdb *.app *.tos *.ttp *.gtp purec/*.o socklib/*.o

