HDRS=request.h
O=Obj/
OBJS=$(O)main.o $(O)nalloc.o $(O)request.o $(O)rexx.o

CC=m68k-amigaos-gcc
CFLAGS=-O2 -I../Include

RexxRequest:	$(OBJS)
	$(CC) -o $@ $^ -noixemul

.PHONY: clean
clean:
	rm -f $(O)*.o RexxRequest

.PHONY: touch
touch:
	touch $(O)*.o

$(O)main.o		: main.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)nalloc.o	: nalloc.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)request.o	: request.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)rexx.o		: rexx.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<
