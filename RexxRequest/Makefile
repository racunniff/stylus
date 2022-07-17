HDRS=request.h
OBJS=main.o nalloc.o request.o rexx.o

CC=m68k-amigaos-gcc
CFLAGS=-O2 -I../Include

RexxRequest:	$(OBJS)
	$(CC) -o $@ $^ 

main.o		: main.c	$(HDRS)

nalloc.o	: nalloc.c

request.o	: request.c	$(HDRS)

rexx.o		: rexx.c	$(HDRS)
