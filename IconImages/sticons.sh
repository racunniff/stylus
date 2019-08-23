#!/bin/sh
I=.
O=.
pngcrop $I/StylusTracerIcons.png $O/StylusTracerPointer.png    0   0 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerMarqRect.png   0  32 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerMarqEll.png   32  32 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerMarqPoly.png  64  32 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerMarqLass.png  96  32 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerMarqWand.png 128  32 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerPencil.png     0  64 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerLine.png      32  64 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerSpot.png       0  96 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerFlood.png      0 128 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerRect.png       0 160 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerEll.png       32 160 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerPoly.png      64 160 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerFree.png      96 160 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerColor.png      0 192 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerDropper.png    0 224 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerMagPlus.png    0 256 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerMagMinus.png   0 288 32 32
pngcrop $I/StylusTracerIcons.png $O/StylusTracerHand.png       0 320 32 32

# Not StylusTracer icons
pngcrop $I/StylusTracerIcons.png $O/Nudge.png                 64  64 32 32
pngcrop $I/StylusTracerIcons.png $O/Brush.png                 32  96 32 32
pngcrop $I/StylusTracerIcons.png $O/Eraser.png                64  96 32 32
pngcrop $I/StylusTracerIcons.png $O/Pen.png                    0 352 32 32
