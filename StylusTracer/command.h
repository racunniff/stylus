/*
 * Copyright (c) 2022 Ross Cunniff
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
/* Channel control */
#define CMD_HELP                0       /* Help */
#define CMD_LOAD                1       /* Load Filename */
#define CMD_QUIT                2       /* Quit */
#define CMD_CLOSE               3       /* Close */
#define CMD_SAVE                4       /* Save Filename */
#define CMD_CREATE              5       /* Create w h t */
#define CMD_UNDO                6       /* Undo */
#define CMD_SAVEBMP             7       /* Save BMP */

/* Smoothing */
#define CMD_AVGSMOOTH           100     /* AvgSmooth n w h */
#define CMD_MEDSMOOTH           101     /* MedSmooth n w h */
#define CMD_GRADSMOOTH          102     /* GradSmooth n */
#define CMD_REGSMOOTH           103     /* RegSmooth n */
#define CMD_MINSMOOTH           104     /* MinSmooth n w h */
#define CMD_MAXSMOOTH           105     /* MaxSmooth n w h */
#define CMD_BLUR                106     /* Blur rad */

/* Sharpening */
#define CMD_SHARPEN             200     /* Sharpen n */

/* Scaling/cropping */
#define CMD_EXPAND              300     /* Expand xmag ymag */
#define CMD_SHRINK              301     /* Shrink xdiv ydiv */
#define CMD_CROP                302     /* Crop x y w h */
#define CMD_SCALE               303     /* Scale w h */
#define CMD_XFORM               304     /* XForm w h m1 m2 m3 m4 m5 m6 */
#define CMD_ASPECT              305     /* Aspect XDPI YDPI */

/* Misc image processing */
#define CMD_THIN                400     /* Thin */
#define CMD_EDGES               401     /* Edges */
#define CMD_INVERT              402     /* Invert */
#define CMD_STRIP               403     /* Strip n */
#define CMD_CUSTOM              404     /* Custom n w h c[1,1] c[1,2] ... c[w,h] */
#define CMD_REGGROW             405     /* RegGrow Dist */
#define CMD_REMOVEISOLATED      406     /* RemoveIsolated */
#define CMD_FINDPEAKS           407     /* FindPeaks */
#define CMD_FINDVALLEYS         408     /* FindValleys */
#define CMD_DEPTHFROMSHADE      409     /* DepthFromShade NIter Lx Ly */

/* Image conversion */
#define CMD_CVTBILEVEL          500     /* CvtBilevel op n (op is <=,=,etc.) */
#define CMD_CVTGREY             501     /* CvtGrey */
#define CMD_CVTTRUE             502     /* CvtTrue */
#define CMD_CVTINDEXED          503     /* CvtIndexed n */
#define CMD_CVTYBR              504     /* CvtYBR */

/* Display */
#define CMD_SHOWGREY            600     /* ShowGrey */
#define CMD_SHOWCOLOR           601     /* ShowColor */

/* Tracing */
#define CMD_OUTLINE             700     /* Outline */

/* Preferences */
#define CMD_ENABLE              800     /* Enable re ge be */
#define CMD_BACKGROUND          801     /* Background n */
#define CMD_TRACEOPTS           802     /* TraceOpts Line Curve Break */

/* Point manipulations */
#define CMD_CONTRAST            900     /* Contrast n */
#define CMD_BRIGHTNESS          901     /* Brightness n */
#define CMD_GAMMA               902     /* Gamma n */

/* Rexx stuff */
#define CMD_DEFINE              1000    /* Define Str Cmd */
#define CMD_UNDEF               1001    /* UnDef Str */
#define CMD_GETROW              1002    /* GetRow Chan Row; Addr = Result */
#define CMD_PUTROW              1003    /* PutRow Chan Row */
#define CMD_IMAGETYPE           1004    /* ImageType; Type = Result */
#define CMD_IMAGEWIDTH          1005    /* ImageWidth; Width = Result */
#define CMD_IMAGEHEIGHT         1006    /* ImageWidth; Height = Result */
#define CMD_IMAGECMAP           1007    /* ImageCmap; Addr = Result */
#define CMD_IMAGECMAPSIZE       1008    /* ImageCmapSize; CmapSize = Result */

/* Painting commands */
#define CMD_PAINTCOLOR          1100    /* PaintColor Col0 [Col1 Col2] */
#define CMD_BRUSH               1101    /* Brush Size */
#define CMD_FLOOD_DELTA         1102    /* FloodDelta Pct */
#define CMD_LINE                1103    /* Line X1 Y1 X2 Y2 */
#define CMD_RECT                1104    /* Rect X1 Y1 X2 Y2 */
#define CMD_FLOOD               1105    /* Flood X1 Y1 X2 Y2 */


/* Halftoning commands */
#define CMD_HALFFS              2000    /* HalfFS */
#define CMD_HALF19              2001    /* Half19 */
#define CMD_HALF33              2002    /* Half33 */
#define CMD_HALF129             2003    /* Half129 */

/*** EOF command.h ***/
