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
AMIOBJS=$(D)amidriver.o \
	$(D)amimain.o \
	$(D)bitmap.o \
	$(D)bits.o \
	$(D)clipboard.o \
	$(D)closewin.o \
	$(D)colorlist.o \
	$(D)dither.o \
	$(D)event.o  \
	$(D)gadget.o \
	$(D)globals.o \
	$(D)help.o \
	$(D)ibits.o \
	$(D)import.o \
	$(D)machdep.o \
	$(D)menus.o \
	$(D)nalloc.o \
	$(D)output.o \
	$(D)preferences.o \
	$(D)project.o \
	$(D)readilbm.o \
	$(D)request.o \
	$(D)rexxfuncs.o \
	$(D)rulers.o \
	$(D)status.o \
	$(D)textedit.o

# Interface/*.c
INTOBJS=$(D)command.o \
	$(D)control.o \
	$(D)echo.o \
	$(D)editpoly.o \
	$(D)effect.o \
	$(D)fillreq.o \
	$(D)main.o

# Object/*.c
OBJOBJS=$(D)align.o \
	$(D)blend.o \
	$(D)convert.o \
	$(D)copyright.o \
	$(D)curvefit.o \
	$(D)damage.o \
	$(D)default.o \
	$(D)fontmgr.o \
	$(D)gad_tab.o \
	$(D)layers.o \
	$(D)magnet.o \
	$(D)objclip.o \
	$(D)objcmd.o \
	$(D)objdisp.o \
	$(D)objread.o \
	$(D)objrouts.o \
	$(D)objundo.o \
	$(D)objwrite.o \
	$(D)select.o \
	$(D)zoom.o

# Viewport/*.c
VPOBJS=	$(D)arc.o \
	$(D)clip.o \
	$(D)fatline.o \
	$(D)fontdsp.o \
	$(D)spline.o \
	$(D)viewport.o

# Type1/*.c
T1OBJS=	$(D)charstr.o \
	$(D)parser.o \
	$(D)type1io.o \
	$(D)lexer.o \
	$(D)type1.o \
	$(D)xlate.o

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

OPTO=-O2
CC=m68k-amigaos-gcc
AS=m68k-amigaos-as
LINK=m68k-amigaos-gcc
CFLAGS=-IInclude -IBitmaps -IP96 $(FPD) $(FPF) $(OPTO)
FPF=-m68040 -m68881
D=O/F8/
U=O/UX/
LFLAGS=$(FPF) -noixemul -lm

.PHONY: all
all:    ProVector st imp exp rx

.PHONE: dist
dist: all
	rm -rf Dist
	cp -r DistSrc Dist
	cp ProVector Dist
	cp StylusTracer/StylusTracer Dist
	cp Drivers/AI_EPS Dist/PV_Drivers
	cp Drivers/HPGL Dist/PV_Drivers
	cp Drivers/HPGL_Tile Dist/PV_Drivers
	cp Drivers/ILBM24 Dist/PV_Drivers
	cp Drivers/ILBM Dist/PV_Drivers
	cp Drivers/PostScript Dist/PV_Drivers
	cp Drivers/Preferences Dist/PV_Drivers
	cp Help/*.guide Dist/PV_Help
	cp Import/HPGL/HPGLImport Dist/PV_Import
	cp Import/PS/PSImport Dist/PV_Import
	cp RexxRequest/RexxRequest Dist

.PHONY: st
st:
	(cd StylusTracer; $(MAKE) StylusTracer)

.PHONY: rx
rx:
	(cd RexxRequest; $(MAKE) RexxRequest)

.PHONY: imp
imp:
	(cd Import/HPGL; $(MAKE) HPGLImport)
	(cd Import/PS; $(MAKE) PSImport)

.PHONY: exp
exp:
	(cd Drivers; $(MAKE) all)

.PHONY: DEBUG
DEBUG:
	$(MAKE) "D=O/DEBUG/" "FPD=-DFIXPT" "OPTO=-g" ProVector.DEBUG

.PHONY: touch
touch:
	touch $(D)*.o
	touch $(U)*.o
	(cd StylusTracer; $(MAKE) touch)
	(cd Drivers; $(MAKE) touch)
	(cd Import/HPGL; $(MAKE) touch)
	(cd Import/PS; $(MAKE) touch)
	(cd RexxRequest; $(MAKE) touch)

.PHONY: clean
clean:
	rm -f $(D)*.o
	rm -f $(U)*.o
	rm -f ProVector ilbm2c
	(cd StylusTracer; $(MAKE) clean)
	(cd Drivers; $(MAKE) clean)
	(cd Import/HPGL; $(MAKE) clean)
	(cd Import/PS; $(MAKE) clean)
	(cd RexxRequest; $(MAKE) clean)

ProVector:	$(OBJS)
	$(LINK) -s -o $@ $^ $(LFLAGS)

ProVector.DEBUG:	$(OBJS)
	$(LINK) -g -o $@ $^  $(LFLAGS)

########################################################################
# Machine-specific objects

$(D)amidriver.o:	$(MACH)amidriver.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)amimain.o:	$(MACH)amimain.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)bitmap.o:		$(MACH)bitmap.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)bits.o:		$(MACH)bits.s
	$(AS) -o $@ $<

$(D)clipboard.o:	$(MACH)clipboard.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)closewin.o:		$(MACH)closewin.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)colorlist.o:	$(MACH)colorlist.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)dither.o:		$(MACH)dither.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)event.o:		$(MACH)event.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)gadget.o:		$(MACH)gadget.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)globals.o:		$(MACH)globals.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)help.o:		$(MACH)help.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)ibits.o:		$(MACH)ibits.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)import.o:		$(MACH)import.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)machdep.o:		$(MACH)machdep.c	$(HDRS) Bitmaps/about.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)menus.o:		$(MACH)menus.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)nalloc.o:		$(MACH)nalloc.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)output.o:		$(MACH)output.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)preferences.o:	$(MACH)preferences.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)project.o:		$(MACH)project.c	$(HDRS) Bitmaps/info1.h Bitmaps/info2.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)readilbm.o:		$(MACH)readilbm.c	$(HDRS) Include/iff.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)request.o:		$(MACH)request.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)rexxfuncs.o:	$(MACH)rexxfuncs.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)rulers.o:		$(MACH)rulers.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)status.o:		$(MACH)status.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)textedit.o:		$(MACH)textedit.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

########################################################################
# Interface/*

$(D)command.o:		Interface/command.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)control.o:		Interface/control.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)echo.o:		Interface/echo.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)editpoly.o:		Interface/editpoly.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)effect.o:		Interface/effect.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)fillreq.o:		Interface/fillreq.c	$(HDRS) \
                        Bitmaps/caps.h Bitmaps/colorwheel.h Bitmaps/dashes.h \
                       Bitmaps/joins.h Bitmaps/monowheel.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)main.o:		Interface/main.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

########################################################################
# Object/*

$(D)align.o:		Object/align.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)blend.o:		Object/blend.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)copyright.o:	Object/copyright.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)convert.o:		Object/convert.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)curvefit.o:		Object/curvefit.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)damage.o:		Object/damage.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)default.o:		Object/default.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)fontmgr.o:		Object/fontmgr.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)gad_tab.o:		Object/gad_tab.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)layers.o:		Object/layers.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)magnet.o:		Object/magnet.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)objclip.o:		Object/objclip.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)objcmd.o:		Object/objcmd.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)objdisp.o:		Object/objdisp.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)objread.o:		Object/objread.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)objrouts.o:		Object/objrouts.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)objundo.o:		Object/objundo.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)objwrite.o:	Object/objwrite.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)select.o:		Object/select.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)zoom.o:		Object/zoom.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

########################################################################
# Viewport/*

$(D)arc.o:		Viewport/arc.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)charstr.o:		Type1/charstr.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)clip.o:		Viewport/clip.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)fatline.o:		Viewport/fatline.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)fixmath.o:		Viewport/fixmath.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)fontdsp.o:		Viewport/fontdsp.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)spline.o:		Viewport/spline.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)viewport.o:		Viewport/viewport.c	$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

########################################################################
# Type1/*

$(D)lexer.o:		Type1/lexer.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)parser.o:		Type1/parser.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)type1.o:		Type1/type1.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)type1io.o:		Type1/type1io.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(D)xlate.o:		Type1/xlate.c		$(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

########################################################################
# Bitmap generation - NOTE: NOT cross-compiled!

ilbm2c:	$(U)readilbm.o $(U)bits.o $(U)ibits.o
	cc -o ilbm2c $(U)readilbm.o $(U)bits.o $(U)ibits.o

$(U)bits.o:	Amiga/bits.c
	cc -c Amiga/bits.c -o $(U)bits.o

$(U)ibits.o:	Amiga/ibits.c
	cc -c Amiga/ibits.c -o $(U)ibits.o

$(U)readilbm.o: Amiga/readilbm.c
	cc -c Amiga/readilbm.c -o $(U)readilbm.o -DILBM_TO_C -IInclude -Wno-format-extra-args -DSTYLUS_LITTLE_ENDIAN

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


### EOF Makefile ###
