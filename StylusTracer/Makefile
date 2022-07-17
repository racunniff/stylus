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

O=Obj/
OFILES=	$(O)ai.o $(O)amimain.o $(O)average.o $(O)bilevel.o $(O)bits.o \
	$(O)channels.o $(O)colorwheel.o \
	$(O)command.o  $(O)convolve.o $(O)copyright.o $(O)curvefit.o \
	$(O)display.o $(O)dr2d.o $(O)esmooth.o $(O)extract.o $(O)fatline.o \
	$(O)flood.o $(O)gif.o $(O)globals.o $(O)gsmooth.o $(O)ibits.o \
	$(O)icons.o $(O)ilbm.o $(O)ilbmwrite.o  $(O)interface.o \
	$(O)centerline.o $(O)linefit.o $(O)main.o $(O)map.o $(O)medcut.o \
	$(O)median.o $(O)menus.o $(O)minmax.o $(O)paint.o $(O)polysmooth.o \
	$(O)preview.o \
	$(O)request.o $(O)rexx.o $(O)rle.o $(O)scale.o $(O)scanline.o \
	$(O)screenmodes.o $(O)shadedepth.o $(O)tagfile.o $(O)thin.o \
	$(O)thinner.o $(O)tiff.o $(O)tiff_fax.o $(O)tiff_lzw.o $(O)trace.o \
	$(O)xform.o $(O)halftone.o $(O)linetrace.o $(O)nalloc.o $(O)savebmp.o
DFILES=	$(O)average.o $(O)bilevel.o $(O)bits.o \
	$(O)channels.o $(O)colorwheel.o \
	$(O)commdemo.o  $(O)convolve.o $(O)copydemo.o $(O)curvefit.o \
	$(O)display.o $(O)esmooth.o $(O)extract.o $(O)fatline.o \
	$(O)flood.o $(O)globals.o $(O)gsmooth.o $(O)ibits.o \
	$(O)icons.o $(O)ilbm.o $(O)demoface.o \
	$(O)centerline.o $(O)linefit.o $(O)main.o $(O)map.o $(O)medcut.o \
	$(O)median.o $(O)menus.o $(O)minmax.o $(O)paint.o $(O)polysmooth.o \
	$(O)preview.o \
	$(O)request.o $(O)rexx.o $(O)rle.o $(O)scale.o $(O)scanline.o \
	$(O)screenmodes.o $(O)shadedepth.o $(O)tagfile.o $(O)thin.o \
	$(O)thinner.o $(O)trace.o $(O)xform.o $(O)halftone.o \
	$(O)linetrace.o $(O)nalloc.o

#HFILES=image.h command.h system.h globals.h
HFILES=image.h command.h globals.h proto.h system.h trace.h
#CFLAGS=-c -O -W1,-ff -DFFP -IInclude3:
#CFLAGS_NOOPT=-c -W1,-ff -DFFP -IInclude3:
CC=m68k-amigaos-gcc -m68020 -m68881 -noixemul -lm
LINK=m68k-amigaos-gcc -s -m68020 -m68881 -noixemul -lm
OUT=-o
CFLAGS=-c -DF881 -DNO_AREXX -I../Include
#CFLAGS=opt math=ffp idir=Include3: def=FFP
#CFLAGS_NOOPT=math=ffp idir=Include3: def=FFP
AS=m68k-amigaos-as

StylusTracer:	$(OFILES)
	$(LINK) -o StylusTracer $(OFILES) -lm

all:	StylusTracer	StylusTracerDEMO ilbm2c

clean:
	rm -f $(OFILES)

StylusTracerDEMO:	$(DFILES)
	$(LINK) -o StylusTracerDEMO $(DFILES) -lm

ilbm2c:	$(O)readilbm.o $(O)bits.o $(O)ibits.o
	$(LINK) -o ilbm2c $(O)readilbm.o $(O)bits.o $(O)ibits.o

$(O)ai.o:	ai.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)ai.o ai.c

$(O)amimain.o:	amimain.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)amimain.o amimain.c

$(O)average.o:	average.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)average.o average.c

$(O)bilevel.o:	bilevel.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)bilevel.o bilevel.c

$(O)bits.o:		bits.s
	$(AS) -o $(O)bits.o bits.s

$(O)centerline.o:	centerline.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)centerline.o centerline.c

$(O)channels.o:	channels.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)channels.o channels.c

$(O)colorwheel.o:	colorwheel.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)colorwheel.o colorwheel.c

$(O)command.o:	command.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)command.o command.c

$(O)commdemo.o:	command.c	$(HFILES)
	$(CC) -DDEMO_COPY $(CFLAGS) $(OUT)$(O)commdemo.o command.c

$(O)convolve.o:	convolve.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)convolve.o convolve.c

$(O)copyright.o:	copyright.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)copyright.o copyright.c

$(O)copydemo.o:	copyright.c	$(HFILES)
	$(CC) -DDEMO_COPY $(CFLAGS) $(OUT)$(O)copydemo.o copyright.c

$(O)curvefit.o:	curvefit.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)curvefit.o curvefit.c

$(O)display.o:	display.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)display.o display.c

$(O)dr2d.o:		dr2d.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)dr2d.o dr2d.c

$(O)esmooth.o:	esmooth.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)esmooth.o esmooth.c

$(O)extract.o:	extract.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)extract.o extract.c

$(O)fatline.o:	fatline.c $(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)fatline.o fatline.c

$(O)fit.o:	fit.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)fit.o fit.c

$(O)flood.o:	flood.c $(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)flood.o flood.c

$(O)gif.o:	gif.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)gif.o gif.c

$(O)globals.o:	globals.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)globals.o globals.c

$(O)gsmooth.o:	gsmooth.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)gsmooth.o gsmooth.c

$(O)halftone.o:	halftone.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)halftone.o halftone.c

$(O)ibits.o:	ibits.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)ibits.o ibits.c

$(O)icons.o:	icons.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)icons.o icons.c

$(O)ilbm.o:		ilbm.c		$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)ilbm.o ilbm.c

$(O)ilbmwrite.o:	ilbmwrite.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)ilbmwrite.o ilbmwrite.c

$(O)interface.o:	interface.c	$(HFILES)  about.h
	$(CC) $(CFLAGS) $(OUT)$(O)interface.o interface.c

$(O)demoface.o:	interface.c	$(HFILES)
	$(CC) -DDEMO_COPY $(CFLAGS) $(OUT)$(O)demoface.o interface.c

$(O)linetrace.o:	linetrace.c $(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)linetrace.o linetrace.c

$(O)linefit.o:	linefit.c $(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)linefit.o linefit.c

$(O)main.o:	main.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)main.o main.c

$(O)map.o:	map.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)map.o map.c

$(O)medcut.o: medcut.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)medcut.o medcut.c

$(O)median.o: median.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)median.o median.c

$(O)menus.o: menus.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)menus.o menus.c

$(O)minmax.o: minmax.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)minmax.o minmax.c

$(O)nalloc.o: nalloc.c
	$(CC) $(CFLAGS) $(OUT)$(O)nalloc.o nalloc.c

$(O)paint.o:	paint.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)paint.o paint.c

$(O)polysmooth.o:	polysmooth.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)polysmooth.o polysmooth.c

$(O)preview.o:	preview.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)preview.o preview.c

$(O)readilbm.o: ../Amiga/readilbm.c
	$(CC) $(CFLAGS) $(OUT)$(O)readilbm.o ../Amiga/readilbm.c -DILBM_TO_C

$(O)request.o: request.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)request.o request.c

$(O)rexx.o:	rexx.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)rexx.o rexx.c

$(O)rle.o:	rle.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)rle.o rle.c

$(O)savebmp.o:	savebmp.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)savebmp.o savebmp.c

$(O)scale.o:	scale.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)scale.o scale.c

$(O)scanline.o:	scanline.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)scanline.o scanline.c

$(O)screenmodes.o:	screenmodes.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)screenmodes.o screenmodes.c

$(O)shadedepth.o:	shadedepth.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)shadedepth.o shadedepth.c

$(O)tagfile.o:	tagfile.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)tagfile.o tagfile.c

$(O)thin.o:		thin.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)thin.o thin.c

$(O)thinner.o:	thinner.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)thinner.o thinner.c

$(O)tiff.o:	tiff.c		tiff.h	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)tiff.o tiff.c

$(O)tiff_fax.o:	tiff_fax.c	tiff.h	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)tiff_fax.o tiff_fax.c

$(O)tiff_lzw.o:	tiff_lzw.c	tiff.h	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)tiff_lzw.o tiff_lzw.c

$(O)trace.o: trace.c $(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)trace.o trace.c

$(O)ybr.o:	ybr.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)ybr.o ybr.c

$(O)xform.o:	xform.c	$(HFILES)
	$(CC) $(CFLAGS) $(OUT)$(O)xform.o xform.c

about.h:	../Bitmaps/stabout.h
	cp ../Bitmaps/stabout.h about.h
