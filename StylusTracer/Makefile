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
OFILES= $(O)ai.o \
	$(O)amimain.o \
	$(O)average.o \
	$(O)bilevel.o \
	$(O)bits.o \
	$(O)centerline.o \
	$(O)channels.o \
	$(O)colorwheel.o \
	$(O)command.o \
	$(O)convolve.o \
	$(O)copyright.o \
	$(O)curvefit.o \
	$(O)display.o \
	$(O)dr2d.o \
	$(O)esmooth.o \
	$(O)extract.o \
	$(O)fatline.o \
	$(O)flood.o \
	$(O)gif.o \
	$(O)globals.o \
	$(O)gsmooth.o \
	$(O)halftone.o \
	$(O)ibits.o \
	$(O)icons.o \
	$(O)ilbm.o \
	$(O)ilbmwrite.o \
	$(O)interface.o \
	$(O)linefit.o \
	$(O)linetrace.o \
	$(O)main.o \
	$(O)map.o \
	$(O)medcut.o \
	$(O)median.o \
	$(O)menus.o \
	$(O)minmax.o \
	$(O)nalloc.o \
	$(O)paint.o \
	$(O)polysmooth.o \
	$(O)preview.o \
	$(O)request.o \
	$(O)rexx.o \
	$(O)rle.o \
	$(O)savebmp.o \
	$(O)scanline.o \
	$(O)scale.o \
	$(O)screenmodes.o \
	$(O)shadedepth.o \
	$(O)tagfile.o \
	$(O)thin.o \
	$(O)thinner.o \
	$(O)tiff.o \
	$(O)tiff_fax.o \
	$(O)tiff_lzw.o \
	$(O)trace.o \
	$(O)xform.o

HFILES=command.h globals.h image.h interface.h proto.h request.h system.h trace.h

OPTO=-O2
OPTG=
ARCH=-m68040 -m68881
CC=m68k-amigaos-gcc
LINK=m68k-amigaos-gcc -s
LIBS=$(ARCH) -noixemul -lm
CFLAGS=$(OPTO) $(OPTG) $(ARCH) -I../Include -I../P96
AS=m68k-amigaos-as

.PHONY: all
all: StylusTracer

StylusTracer: $(OFILES)
	$(LINK) -o StylusTracer $(OFILES) $(LIBS)

.PHONY: clean
clean:
	rm -f $(O)*.o StylusTracer

.PHONY: touch
touch:
	touch $(O)*.o

$(O)ai.o: ai.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)amimain.o: amimain.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)average.o: average.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)bilevel.o: bilevel.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)bits.o: bits.s
	$(AS) -o $@ $<

$(O)centerline.o: centerline.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)channels.o: channels.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)colorwheel.o: colorwheel.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)command.o: command.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)convolve.o: convolve.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)copyright.o: copyright.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)curvefit.o: curvefit.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)display.o: display.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)dr2d.o: dr2d.c $(HFILES) dr2d.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)esmooth.o: esmooth.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)extract.o: extract.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)fatline.o: fatline.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)fit.o: fit.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)flood.o: flood.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)gif.o: gif.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)globals.o: globals.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)gsmooth.o: gsmooth.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)halftone.o: halftone.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)ibits.o: ibits.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)icons.o: icons.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)ilbm.o: ilbm.c $(HFILES) ilbm.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)ilbmwrite.o: ilbmwrite.c $(HFILES) ilbm.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)interface.o: interface.c $(HFILES) about.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)linetrace.o: linetrace.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)linefit.o: linefit.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)main.o: main.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)map.o: map.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)medcut.o: medcut.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)median.o: median.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)menus.o: menus.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)minmax.o: minmax.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)nalloc.o: nalloc.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)paint.o: paint.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)polysmooth.o: polysmooth.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)preview.o: preview.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)readilbm.o: ../Amiga/readilbm.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)request.o: request.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)rexx.o: rexx.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)rle.o: rle.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)savebmp.o: savebmp.c $(HFILES) bmp.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)scale.o: scale.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)scanline.o: scanline.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)screenmodes.o: screenmodes.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)shadedepth.o: shadedepth.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)tagfile.o: tagfile.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)thin.o: thin.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)thinner.o: thinner.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)tiff.o: tiff.c $(HFILES) tiff.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)tiff_fax.o: tiff_fax.c $(HFILES) tiff.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)tiff_lzw.o: tiff_lzw.c $(HFILES) tiff.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)trace.o: trace.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)xform.o: xform.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

$(O)ybr.o: ybr.c $(HFILES)
	$(CC) $(CFLAGS) -c -o $@ $<

about.h: ../Bitmaps/stabout.h
	cp ../Bitmaps/stabout.h about.h
