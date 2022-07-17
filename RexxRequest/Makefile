HDRS=request.h
OBJS=Obj/main.o Obj/nalloc.o Obj/request.o Obj/rexx.o

CC=m68k-amigaos-gcc
CFLAGS=-O2 -I../Include

RexxRequest:	$(OBJS)
	$(CC) -o $@ $^ -noixemul

Obj/main.o		: main.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

Obj/nalloc.o	: nalloc.c
	$(CC) $(CFLAGS) -c -o $@ $<

Obj/request.o	: request.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

Obj/rexx.o		: rexx.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<
