HDRS=request.h
OBJS=_main.o main.o nalloc.o request.o rexx.o

CC=sc
CFLAGS=opt

RexxRequest:	$(OBJS)
	slink with rx.with

_main.o		: _main.c

main.o		: main.c	$(HDRS)

nalloc.o	: nalloc.c

request.o	: request.c	$(HDRS)

rexx.o		: rexx.c	$(HDRS)
