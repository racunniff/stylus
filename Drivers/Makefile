CC=m68k-amigaos-gcc
AS=m68k-amigaos-as
O=O/
OPTO=-O2
OPTG=
FFP=-m68040 -m68881
CFLAGS=$(OPTO) $(OPTG) $(FFP) -I../Include
LINK=m68k-amigaos-gcc
LIBS=$(FFP) -noixemul -lm

IOBJ=$(O)channels.o $(O)ReadILBM.o $(O)bits.o $(O)tagfile.o

PROGS=AI_EPS HPGL HPGL_Tile ILBM ILBM24 LWOB PostScript Preferences

.PHONY: all
all: $(PROGS)

.PHONY: clean
clean:
	rm -f $(PROGS) $(O)*.o

.PHONY: touch
touch:
	$(O)*.o

AI_EPS:	$(O)AI_EPS.o $(O)request.o
	$(LINK) -o $@ $^ $(LIBS)

HPGL:	$(O)hpgl.o $(O)request.o
	$(LINK) -o $@ $^ $(LIBS)

HPGL_Tile:	$(O)HPGL_Tile.o $(O)request.o
	$(LINK) -o $@ $^ $(LIBS)

ILBM:	$(O)ILBM.o $(O)ibits.o $(O)request.o $(IOBJ)
	$(LINK) -o $@ $^ $(LIBS)

ILBM24:	$(O)ILBM24.o $(O)bits.o $(O)ibits.o $(O)request.o $(IOBJ)
	$(LINK) -o $@ $^ $(LIBS)

LWOB:	$(O)LWOB.o $(O)request.o $(O)tagfile.o
	$(LINK) -o $@ $^ $(LIBS)

PostScript:	$(O)PostScript.o $(O)request.o $(IOBJ)
	$(LINK) -o $@ $^ $(LIBS)

Preferences:	$(O)Preferences.o $(O)ibits.o request.o $(IOBJ)
	$(LINK) -o $@ $^ $(LIBS)


$(O)AI_EPS.o:	AI_EPS.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)bits.o:	bits.s
	$(AS) -o $@ $<

$(O)channels.o:	channels.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)hpgl.o:	hpgl.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)HPGL_Tile.o:	HPGL_Tile.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)ibits.o:	ibits.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)ILBM.o:	ILBM.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)ILBM24.o:	ILBM24.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)LWOB.o:	LWOB.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)Preferences.o:	Preferences.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)PostScript.o: PostScript.c
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)ReadILBM.o:	ReadILBM.c	image.h
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)request.o:	request.c	request.h
	$(CC) -c $(CFLAGS) -o $@ $<

$(O)tagfile.o:	tagfile.c
	$(CC) -c $(CFLAGS) -o $@ $<

### EOF Makefile ###
