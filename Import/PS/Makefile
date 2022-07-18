OPTG=
OPTO=-O2
WITH=PSImport.with
FFP=-m68040 -m68881
CC=m68k-amigaos-gcc -c
LD=m68k-amigaos-gcc
CFLAGS=$(OPTO) $(OPTG) $(FFP) -I../../Include
CFLAGS_NOOPT=$(OPTG) $(FFP)
OUT=-o 
LIBS=-noixemul -lm
HDRS=errors.h globals.h opcodes.h streams.h vars.h graphics.h
O=O/
OBJS=	$(O)dict.o $(O)exec.o $(O)init.o $(O)lexer.o $(O)main.o \
	$(O)names.o $(O)opcodes.o $(O)streams.o \
	$(O)vars.o $(O)util.o $(O)matrix.o $(O)graphics.o \
	$(O)import.o $(O)fonts.o \
	$(O)opfont.o $(O)opmatrix.o $(O)opstyle.o $(O)oppath.o \
	$(O)opmisc.o $(O)optype.o \
	$(O)opdict.o $(O)opmath.o $(O)oparith.o $(O)opstack.o \
	$(O)opbool.o $(O)opflow.o \
	$(O)opfile.o $(O)request.o $(O)copyright.o
SRCS=dict.c exec.c init.c lexer.c main.c names.c opcodes.c streams.c \
	vars.c util.c matrix.c graphics.c import.c fonts.c \
	opfont.c opmatrix.c opstyle.c oppath.c opmisc.c optype.c \
	opdict.c opmath.c oparith.c opstack.c opbool.c opflow.c \
	opfile.c request.c copyright.c

PSImport:	$(OBJS)
	$(LD) -o PSImport $(OBJS) $(LIBS)

.PHONY: clean
clean:
	rm -f $(O)*.o PSImport

.PHONY: touch
touch:
	touch $(O)*.o

$(O)copyright.o:	copyright.c
	$(CC) $(CFLAGS) $(OUT)$(O)copyright.o copyright.c

$(O)dict.o:	dict.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)dict.o dict.c

$(O)exec.o:	exec.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)exec.o exec.c

$(O)fonts.o:	fonts.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)fonts.o fonts.c

$(O)graphics.o:	graphics.c	$(HDRS)
	$(CC) $(CFLAGS_NOOPT) $(OUT)$(O)graphics.o graphics.c

$(O)init.o:	init.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)init.o init.c

$(O)import.o:	import.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)import.o import.c

$(O)lexer.o:	lexer.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)lexer.o lexer.c

$(O)main.o:	main.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)main.o main.c

$(O)matrix.o:	matrix.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)matrix.o matrix.c

$(O)names.o:	names.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)names.o names.c

$(O)opcodes.o:	opcodes.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opcodes.o opcodes.c

$(O)opfile.o:	opfile.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opfile.o opfile.c

$(O)opfont.o:	opfont.c	$(HDRS)
	$(CC) $(CFLAGS_NOOPT) $(OUT)$(O)opfont.o opfont.c

$(O)opmatrix.o:	opmatrix.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opmatrix.o opmatrix.c

$(O)opstyle.o:	opstyle.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opstyle.o opstyle.c

$(O)oppath.o:	oppath.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)oppath.o oppath.c

$(O)opmisc.o:	opmisc.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opmisc.o opmisc.c

$(O)optype.o:	optype.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)optype.o optype.c

$(O)opdict.o:	opdict.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opdict.o opdict.c

$(O)opmath.o:	opmath.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opmath.o opmath.c

$(O)oparith.o:	oparith.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)oparith.o oparith.c

$(O)opstack.o:	opstack.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opstack.o opstack.c

$(O)opbool.o:	opbool.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opbool.o opbool.c

$(O)opflow.o:	opflow.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)opflow.o opflow.c

$(O)request.o:	request.c
	$(CC) $(CFLAGS) $(OUT)$(O)request.o request.c

$(O)streams.o:	streams.c	$(HDRS)
	$(CC) $(CFLAGS_NOOPT) $(OUT)$(O)streams.o streams.c

$(O)util.o:	util.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)util.o util.c

$(O)vars.o:	vars.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(O)vars.o vars.c
