HFILES=hpgl.h
O=O/
OFILES=$(O)circle.o $(O)globals.o $(O)interp.o $(O)main.o \
	$(O)parse.o $(O)poly.o $(O)request.o $(O)xlate.o
CC=m68k-amigaos-gcc -c
LD=m68k-amigaos-gcc
LIBS=-noixemul -lm
CFLAGS=$(OPTO) $(OPTG) $(FFP) -I../../Include
OUT=-o

HPGLImport:	$(OFILES)
	$(LD) -o HPGLImport $(OFILES) $(LIBS)

.PHONY: clean
clean:
	rm -f $(O)*.o HPGLImport

.PHONY: touch
touch:
	touch $(O)*.o

$(O)circle.o:	circle.c
	$(CC) $(CFLAGS) $(OUT)$(O)circle.o circle.c

$(O)globals.o:	globals.c $(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)globals.o globals.c

$(O)interp.o:	interp.c $(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)interp.o interp.c

$(O)main.o:	main.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)main.o main.c

$(O)parse.o:	parse.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)parse.o parse.c

$(O)poly.o:		poly.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)poly.o poly.c

$(O)request.o:	request.c $(HFILES) request.h
	$(CC) $(CFLAGS) $(OUT)$(O)request.o request.c

$(O)xlate.o:	xlate.c $(HFILES) request.h import.h
	$(CC) $(CFLAGS) $(OUT)$(O)xlate.o xlate.c
