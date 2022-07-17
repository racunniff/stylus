# Copyright (c) 2022 Ross Cunniff
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.

DST=df0:
MACH=Amiga/

# Amiga/*.c
AMIOBJS=$(D)amidriver.o	$(D)bitmap.o	$(D)clipboard.o \
	$(D)closewin.o	$(D)colorlist.o	$(D)dither.o \
	$(BD)event.o 	$(D)gadget.o	$(BD)globals.o \
	$(D)help.o 	$(D)import.o	$(D)machdep.o \
	$(D)menus.o 	$(D)nalloc.o	$(BD)output.o \
	$(D)preferences.o $(D)project.o	$(D)readilbm.o \
	$(BD)request.o 	$(BD)rexxfuncs.o $(D)rulers.o \
	$(D)status.o 	$(D)textedit.o	$(D)bits.o \
	$(D)ibits.o     $(D)amimain.o
# $(D)_main.o

# Interface/*.c
INTOBJS=$(D)command.o	$(D)control.o	$(D)echo.o \
	$(D)editpoly.o	$(D)effect.o	$(D)fillreq.o \
	$(BD)main.o

# Object/*.c
OBJOBJS=$(D)align.o	$(D)blend.o	$(D)convert.o \
	$(BD)copyright.o $(D)curvefit.o	$(D)damage.o \
	$(D)default.o 	$(D)fontmgr.o	$(D)gad_tab.o \
	$(D)layers.o	$(D)magnet.o	$(BD)objclip.o \
	$(D)objcmd.o	$(D)objdisp.o	$(D)objread.o \
	$(D)objrouts.o 	$(D)objundo.o	$(BD)objwrite.o \
	$(D)select.o 	$(D)zoom.o

# Viewport/*.c
VPOBJS=	$(D)arc.o	$(D)clip.o	$(D)fatline.o \
	$(D)fixmath.o	$(D)fontdsp.o	$(D)spline.o \
	$(D)viewport.o

# Type1/*.c
T1OBJS=	$(D)charstr.o	$(D)parser.o	$(D)type1io.o \
	$(D)lexer.o	$(D)type1.o	$(D)xlate.o

OBJS=	$(AMIOBJS) $(INTOBJS) $(OBJOBJS) $(VPOBJS) $(T1OBJS)

HDRS=	Include/command.h \
	Include/driver.h \
	Include/pvmath.h \
	Include/font.h \
	Include/globals.h \
	Include/iff.h \
	Include/import.h \
	Include/machdep.h \
	Include/object.h \
	Include/ofnt.h \
	Include/preferences.h \
	Include/request.h \
	Include/screen.h \
	Include/viewport.h \
	Include/vp_list.h
# Include/rexxfuncs.h

OUT=-o
OPTO=-O2
CC=m68k-amigaos-gcc -c
AS=m68k-amigaos-as
LINK=m68k-amigaos-gcc
CFLAGS_NOFPF=-IInclude -IViewport -ITextfield/Include $(FPD) $(OPTO)
CFLAGS_NOOPT=-IInclude -IViewport -ITextfield/Include $(FPD) $(FPF)
CFLAGS=-IInclude -IViewport -ITextfield/Include -IBitmaps $(FPD) $(FPF) $(OPTO)
LFLAGS=$(FPF) -noixemul -lm

FIXPT:
	$(MAKE) "BD=O/FX/" "D=O/FX/" "FPD=def=FIXPT" "FPF=utillib" ProVector
DEMO:
	$(MAKE) "BD=O/DM/" "D=O/FX/" "FPD=def=FIXPT def=DEMO_COPY" "FPF=utillib" ProVectorDemo
FFP:
	$(MAKE) "BD=O/FF/" "D=O/FF/" "FPD=def=FFP" "FPF=math=ffp" ProVector.FFP
F881:
	$(MAKE) "BD=O/F8/" "D=O/F8/" "FPD=-DF881" "FPF=-m68040 -m68881" ProVector.881
DEBUG:
	$(MAKE) "BD=O/DEBUG/" "D=O/DEBUG/" "FPD=-DFIXPT" "OPTO=-g" ProVector.DEBUG

touch:	touchFIXPT touchFFP touchDEMO

touchFIXPT:
	touch O/FX/*
touchFFP:
	touch O/FF/*
touchDEMO:
	touch O/DM/*
touchF881:
	touch O/F8/*
touchDEBUG:
	touch O/DEBUG/*

all:
	make FIXPT
	make FFP
	make F881
	make DEMO

ProVector:	$(OBJS)
	$(LINK) -s -o ProVector $(OBJS) $(LFLAGS)
ProVectorDemo:	$(OBJS)
	$(LINK) -s -o ProVectorDemo $(OBJS) $(LFLAGS)
ProVector.FFP:	$(OBJS)
	$(LINK) -s -o ProVector.FFP $(OBJS) $(LFLAGS)
ProVector.881:	$(OBJS)
	$(LINK) -s -o ProVector.881 $(OBJS) $(LFLAGS)
ProVector.DEBUG:	$(OBJS)
	$(LINK) -g -o ProVector.881 $(OBJS) $(LFLAGS)

backup:
	zoo a $(DST)PVSource.zoo Object/*
	zoo a $(DST)PVSource.zoo Interface/*
	zoo a $(DST)PVSource.zoo Amiga/*
	zoo a $(DST)PVSource.zoo Viewport/*
	zoo a $(DST)PVSource.zoo Hershey/*
	zoo a $(DST)PVSource.zoo Include/*
	zoo a $(DST)PVSource.zoo O/*.with
	zoo a $(DST)PVSource.zoo Makefile
	zoo a $(DST)PVDrivers.zoo Drivers/*.c
	zoo a $(DST)PVDrivers.zoo Drivers/Makefile

$(D)_main.o:		$(MACH)_main.c		$(HDRS)
	$(CC) $(CFLAGS_NOFPF) $(OUT)$(D)_main.o $(MACH)_main.c

$(D)nalloc.o:		$(MACH)nalloc.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)nalloc.o $(MACH)nalloc.c

$(BD)copyright.o:	Object/copyright.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)copyright.o Object/copyright.c

$(D)align.o:		Object/align.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)align.o Object/align.c

$(D)blend.o:		Object/blend.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)blend.o Object/blend.c

$(D)amidriver.o:	$(MACH)amidriver.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)amidriver.o $(MACH)amidriver.c

$(D)amimain.o:	$(MACH)amimain.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)amimain.o $(MACH)amimain.c

$(D)bitmap.o:		$(MACH)bitmap.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)bitmap.o $(MACH)bitmap.c

$(D)bits.o:		$(MACH)bits.s
	$(AS) $(OUT)$(D)bits.o $(MACH)bits.s

$(D)clipboard.o:	$(MACH)clipboard.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)clipboard.o $(MACH)clipboard.c

$(D)closewin.o:		$(MACH)closewin.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)closewin.o $(MACH)closewin.c

$(D)colorlist.o:	$(MACH)colorlist.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)colorlist.o $(MACH)colorlist.c

$(D)command.o:		Interface/command.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)command.o Interface/command.c

$(D)control.o:		Interface/control.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)control.o Interface/control.c

$(D)convert.o:		Object/convert.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)convert.o Object/convert.c

$(D)curvefit.o:		Object/curvefit.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)curvefit.o Object/curvefit.c

$(D)damage.o:		Object/damage.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)damage.o Object/damage.c

$(D)default.o:		Object/default.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)default.o Object/default.c

$(D)dither.o:		$(MACH)dither.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)dither.o $(OPTO) $(MACH)dither.c

$(D)echo.o:		Interface/echo.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)echo.o Interface/echo.c

$(D)readilbm.o:		$(MACH)readilbm.c	$(HDRS) Include/iff.h
	$(CC) $(CFLAGS) $(OUT)$(D)readilbm.o $(MACH)readilbm.c

$(D)editpoly.o:		Interface/editpoly.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)editpoly.o Interface/editpoly.c

$(BD)event.o:		$(MACH)event.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)event.o $(MACH)event.c

$(D)effect.o:		Interface/effect.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)effect.o Interface/effect.c

$(D)fillreq.o:		Interface/fillreq.c	$(HDRS) Bitmaps/caps.h Bitmaps/colorwheel.h Bitmaps/dashes.h Bitmaps/joins.h Bitmaps/monowheel.h
	$(CC) $(CFLAGS) $(OUT)$(D)fillreq.o Interface/fillreq.c

$(D)gad_tab.o:		Object/gad_tab.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)gad_tab.o Object/gad_tab.c

$(D)gadget.o:		$(MACH)gadget.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)gadget.o $(MACH)gadget.c

$(BD)globals.o:		$(MACH)globals.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)globals.o $(MACH)globals.c

$(D)fontmgr.o:		Object/fontmgr.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)fontmgr.o Object/fontmgr.c

$(D)help.o:		$(MACH)help.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)help.o $(MACH)help.c

$(D)ibits.o:		$(MACH)ibits.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)ibits.o $(MACH)ibits.c

$(D)import.o:		$(MACH)import.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)import.o $(MACH)import.c

# SAS 6.51 optimization bug causes various ugly things with layers.c
$(D)layers.o:		Object/layers.c		$(HDRS)
	$(CC) $(CFLAGS_NOOPT) $(OUT)$(D)layers.o Object/layers.c

$(D)machdep.o:		$(MACH)machdep.c	$(HDRS) Bitmaps/about.h
	$(CC) $(CFLAGS) $(OUT)$(D)machdep.o $(MACH)machdep.c

$(D)magnet.o:		Object/magnet.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)magnet.o Object/magnet.c

$(BD)main.o:		Interface/main.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)main.o Interface/main.c

$(D)menus.o:		$(MACH)menus.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)menus.o $(MACH)menus.c

$(BD)objclip.o:		Object/objclip.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)objclip.o Object/objclip.c

$(D)objcmd.o:		Object/objcmd.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)objcmd.o Object/objcmd.c

#Used to crash LC!
$(D)objdisp.o:		Object/objdisp.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)objdisp.o Object/objdisp.c

$(D)objread.o:		Object/objread.c	$(HDRS)
	$(CC) $(CFLAGS_NOOPT) $(OUT)$(D)objread.o Object/objread.c

$(BD)objwrite.o:	Object/objwrite.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)objwrite.o Object/objwrite.c

$(D)objrouts.o:		Object/objrouts.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)objrouts.o Object/objrouts.c

$(D)objundo.o:		Object/objundo.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)objundo.o Object/objundo.c

$(BD)output.o:		$(MACH)output.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)output.o $(MACH)output.c

$(D)preferences.o:	$(MACH)preferences.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)preferences.o $(MACH)preferences.c

$(D)project.o:		$(MACH)project.c	$(HDRS) Bitmaps/info1.h Bitmaps/info2.h
	$(CC) $(CFLAGS) $(OUT)$(D)project.o $(MACH)project.c

$(BD)request.o:		$(MACH)request.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)request.o $(MACH)request.c

$(BD)rexxfuncs.o:	$(MACH)rexxfuncs.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(BD)rexxfuncs.o $(MACH)rexxfuncs.c

$(D)rulers.o:		$(MACH)rulers.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)rulers.o $(MACH)rulers.c

$(D)select.o:		Object/select.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)select.o Object/select.c

# Try noopt to get around F020 guru
$(D)status.o:		$(MACH)status.c		$(HDRS)
	$(CC) $(CFLAGS_NOOPT) $(OUT)$(D)status.o $(MACH)status.c

$(D)textedit.o:		$(MACH)textedit.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)textedit.o $(MACH)textedit.c

$(D)zoom.o:		Object/zoom.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)zoom.o Object/zoom.c

$(D)fontdsp.o:		Viewport/fontdsp.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)fontdsp.o Viewport/fontdsp.c

$(D)arc.o:		Viewport/arc.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)arc.o Viewport/arc.c

$(D)clip.o:		Viewport/clip.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)clip.o Viewport/clip.c

$(D)fixmath.o:		Viewport/fixmath.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)fixmath.o Viewport/fixmath.c

$(D)spline.o:		Viewport/spline.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)spline.o Viewport/spline.c

$(D)viewport.o:		Viewport/viewport.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)viewport.o Viewport/viewport.c

$(D)fatline.o:		Viewport/fatline.c	$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)fatline.o Viewport/fatline.c

$(D)charstr.o:		Type1/charstr.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)charstr.o Type1/charstr.c

$(D)parser.o:		Type1/parser.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)parser.o Type1/parser.c

$(D)type1io.o:		Type1/type1io.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)type1io.o Type1/type1io.c

$(D)lexer.o:		Type1/lexer.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)lexer.o Type1/lexer.c

$(D)type1.o:		Type1/type1.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)type1.o Type1/type1.c

$(D)xlate.o:		Type1/xlate.c		$(HDRS)
	$(CC) $(CFLAGS) $(OUT)$(D)xlate.o Type1/xlate.c

# Bitmap generation

ilbm2c:	O/UX/readilbm.o O/UX/bits.o O/UX/ibits.o
	cc -o ilbm2c O/UX/readilbm.o O/UX/bits.o O/UX/ibits.o

O/UX/bits.o:	Amiga/bits.c
	cc -c Amiga/bits.c -o O/UX/bits.o

O/UX/ibits.o:	Amiga/ibits.c
	cc -c Amiga/ibits.c -o O/UX/ibits.o

O/UX/readilbm.o: Amiga/readilbm.c
	cc -c Amiga/readilbm.c -o O/UX/readilbm.o -DILBM_TO_C -IInclude -Wno-format-extra-args -DSTYLUS_LITTLE_ENDIAN

Bitmaps/about.h:	Bitmaps/Images/about.ilbm ilbm2c
	./ilbm2c $< $@ -name about -crop 368 180

Bitmaps/caps.h:		Bitmaps/Images/Caps.ILBM ilbm2c
	./ilbm2c $< $@ -name CapBM -crop 368 180

Bitmaps/colorwheel.h:	Bitmaps/Images/ColorWheel.ILBM ilbm2c
	./ilbm2c $< $@ -name ColorWheel -crop 81 81

Bitmaps/dashes.h:	Bitmaps/Images/Dashes.ILBM ilbm2c
	./ilbm2c $< $@ -name DashBM -crop 64 70

Bitmaps/icon1.h:	Bitmaps/Images/icon1.dat.ilbm ilbm2c
	./ilbm2c $< $@ -name icon1 -crop 62 130

Bitmaps/icon2.h:	Bitmaps/Images/icon2.dat.ilbm ilbm2c
	./ilbm2c $< $@ -name icon2 -crop 62 222

Bitmaps/info1.h:	Bitmaps/Images/dr2d.icon1.ilbm ilbm2c
	./ilbm2c $< $@ -name icon_normal -crop 48 48

Bitmaps/info2.h:	Bitmaps/Images/dr2d.icon2.ilbm ilbm2c
	./ilbm2c $< $@ -name icon_hilite -crop 48 48

Bitmaps/joins.h:	Bitmaps/Images/Joins.ILBM ilbm2c
	./ilbm2c $< $@ -name JoinBM -crop 54 72

Bitmaps/monowheel.h:	Bitmaps/Images/MonoWheel.ILBM ilbm2c
	./ilbm2c $< $@ -name MonoWheel -crop 81 81

Bitmaps/stabout.h:	Bitmaps/Images/StAbout.ILBM ilbm2c
	./ilbm2c $< $@ -name about -crop 214 180

clean:
	delete $(D)#?.o
	delete ProVector#?

### EOF Makefile ###
