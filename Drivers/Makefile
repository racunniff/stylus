CC=sc
CFLAGS= code=far data=far idir=/Include
LINK=link lib=lib:scm.lib
IOBJ=channels.o ReadILBM.o bits.o tagfile.o

all:	PostScript AI_EPS hpgl hpgl_tile ilbm ilbm24 preferences lwob
	protect \#?.o rwd

PostScript:	PostScript.c request.o $(IOBJ)
	$(CC) $(CFLAGS) $(LINK) PostScript.c request.o $(IOBJ)
	delete PostScript.lnk

AI_EPS:	AI_EPS.c request.o
	$(CC) $(CFLAGS) $(LINK) AI_EPS.c request.o
	delete AI_EPS.lnk

hpgl:	hpgl.c request.o
	$(CC) $(CFLAGS) $(LINK) hpgl.c request.o
	delete hpgl.lnk

lwob:	lwob.c request.o tagfile.o
	$(CC) $(CFLAGS) $(LINK) lwob.c request.o tagfile.o
	delete lwob.lnk

hpgl_tile:	hpgl_tile.c request.o
	$(CC) $(CFLAGS) $(LINK) hpgl_tile.c request.o
	delete hpgl_tile.lnk

ilbm:	ilbm.o ibits.o request.o $(IOBJ)
	slink with ilbm.with nodebug

ilbm.o:	ilbm.c
	$(CC) $(CFLAGS) ilbm.c

ilbm24:	ilbm24.o bits.o ibits.o request.o $(IOBJ)
	slink with ilbm24.with nodebug

ilbm24.o:	ilbm24.c
	$(CC) $(CFLAGS) opt ilbm24.c

bits.o:	bits.s
	asm bits.s

ibits.o:	ibits.c
	$(CC) $(CFLAGS) $(OPT) ibits.c

channels.o:	channels.c
	$(CC) $(CFLAGS) $(OPT) channels.c

ReadILBM.o:	ReadILBM.c	image.h
	$(CC) $(CFLAGS) $(OPT) ReadILBM.c

preferences:	preferences.o ibits.o request.o $(IOBJ)
	slink with preferences.with nodebug

preferences.o:	preferences.c
	$(CC) $(CFLAGS) preferences.c

request.o:	request.c	request.h
	$(CC) $(CFLAGS) request.c

### EOF Makefile ###
