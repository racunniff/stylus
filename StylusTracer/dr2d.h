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
typedef float   IEEE;

#define ID_DR2D 0x44523244      /* ID of 2D drawing */

#define ID_DRHD 0x44524844      /* Drawing header */

struct DRHDstruct {
    IEEE        p_xmin, p_ymin, /* Minimum and maximum */
                p_xmax, p_ymax; /*   coordinates of the drawing area */
};

#ifndef ID_CMAP
    #define ID_CMAP     0x434D4150      /* Color map */
#endif

#define ID_LAYR 0x4C415952

#define LAYR_ACTIVE     0x01
#define LAYR_DISPLAYED  0x02

struct LAYRstruct {
    unsigned short      LayerID;                /* For lookup with ATTR struct */
    char                LayerName[16];          /* Null terminated and padded */
    unsigned char       Flags;
    unsigned char       Pad0;
};

#define ID_DASH 0x44415348

struct DASHstruct {
    unsigned short      DashID;
    unsigned short      NumDashes;
    /* IEEE     Dashes[NumDashes]; */
};


#define ID_ATTR 0x41545452

/* Various fill types */
#define FT_NONE         0       /* No fill                      */
#define FT_COLOR        1       /* Fill with color from palette */
#define FT_OBJECTS      2

/* Join types */
#define JT_NONE         0       /* No join */
#define JT_MITER        1       /* Mitered join */
#define JT_BEVEL        2       /* Beveled join */
#define JT_ROUND        3       /* Round join */

struct ATTRstruct {
    unsigned char       FillType;       /* One of FT_*, above   */
    unsigned char       JoinType;       /* One of JT_*, above   */
    unsigned char       EdgePattern;    /* Lookup into edge pat */
    unsigned char       ArrowHeads;     /* Ignored              */
    unsigned short      FillValue;      /* See note 3           */
    unsigned short      EdgeValue;      /* Edge color index     */
    unsigned short      WhichLayer;     /* Which layer it's in  */
    IEEE                EdgeThick;      /* Line width           */
};

#define ID_CPLY 0x43504C59      /* Closed polygon */
#define ID_OPLY 0x4F504C59      /* Open polygon, i.e. line segments */

struct POLYstruct {
    short       NumPoints;
    /*IEEE      PolyPoints[1];*/ /* See note 2 */
};

#define DR2D_IND        0xFFFFFFFF
#define DR2D_SPLINE     0x00000001
#define DR2D_MOVETO     0x00000002

/*** EOF dr2d.h ***/
