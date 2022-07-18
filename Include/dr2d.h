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
typedef long    IEEE;


#define FORM    0x464F524D      /* All drawings are a FORM */

struct FORMstruct {
    long        ID;
    long        Size;           /* Total size of the file       */
};


#define DR2D    0x44523244      /* ID of 2D drawing */


#define DRHD    0x44524844      /* Drawing header */

struct DRHDstruct {
    IEEE        p_xmin, p_ymin, /* Minimum and maximum */
                p_xmax, p_ymax; /*   coordinates of the drawing area */
};

#define CMAP    0x434D4150      /* Color map */
#define CMYK    (('C'<<24)|('M'<<16)|('Y'<<8)|'K')


/* Color name table */
#define CNAM    (('C'<<24)|('N'<<16)|('A'<<8)|'M')
struct CNAMstruct {
    unsigned short cmin, cmax;  /* Minimum and maximum def'd in this chunk */
};


/* Trapping table */
#define TRAP    (('T'<<24)|('R'<<16)|('A'<<8)|'P')

#define PPRF    0x50505246      /* Page preferences */
/* Array of characters */

/* Units need to go in here, as does whether it was created with
   floating point or integer */

#define FONS    0x464F4E53      /* Font table entry */

struct FONSstruct {
    unsigned char       FontID;
    unsigned char       Pad1;
    unsigned char       Proportional;
    unsigned char       Serif;
    /* char     Name[Size-4]; */
};


#define DASH    0x44415348

struct DASHstruct {
    unsigned short      DashID;
    unsigned short      NumDashes;
    /* IEEE     Dashes[NumDashes]; */
};


#define FILL    0x46494C4C      /* Line fill pattern table */

struct FILLstruct {
    unsigned short      FillID;
};


#define GRAD    ((('G')<<24)|(('R')<<16)|(('A')<<8)|'D')
struct GRADstruct {
    unsigned short
        FillID;
    unsigned char
        GradType,
        GradInterp,
        NumColors,
        Pad0;
    IEEE
        GradX,
        GradY,
        GradAngle;
    /* unsigned short GradColors[NumColors]; */
};

#define LAYR    0x4C415952

#define LAYR_ACTIVE     0x01
#define LAYR_DISPLAYED  0x02

struct LAYRstruct {
    unsigned short      LayerID;                /* For lookup with ATTR struct */
    char                LayerName[16];          /* Null terminated and padded */
    unsigned char       Flags;
    unsigned char       Pad0;
};

#define ATTR    0x41545452

/* Various fill types */
#define FT_NONE         0       /* No fill                      */
#define FT_COLOR        1       /* Fill with color from palette */
#define FT_OBJECTS      2       /* Fill with tiled objects      */
#define FT_GRADIENT     3       /* Fill with gradient           */

/* Join types */
#define JT_NONE         0       /* No join */
#define JT_MITER        1       /* Mitered join */
#define JT_BEVEL        2       /* Beveled join */
#define JT_ROUND        3       /* Round join */

#define CT_NONE         0x00    /* No cap */
#define CT_SQUARE       0x04    /* Square cap */
#define CT_ROUND        0x08    /* Round cap */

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

#define BBOX    0x42424F58

struct BBOXstruct {
    IEEE        XMin, YMin,
                XMax, YMax;
};


#define CPLY    0x43504C59      /* Closed polygon */
#define OPLY    0x4F504C59      /* Open polygon, i.e. line segments */

struct POLYstruct {
    short       NumPoints;
    /*IEEE      PolyPoints[1];*/ /* See note 2 */
};

#define DR2D_IND        0xFFFFFFFF
#define DR2D_SPLINE     0x00000001
#define DR2D_MOVETO     0x00000002


#define GRUP    0x47525550      /* Group */

struct GRUPstruct {
    short       NumObjs;
};


#define OMSK    0x4F4D534B      /* Object MaSK */

struct OMSKstruct {
    short       NumPoints;
    short       NumObjs;
    /* IEEE     PolyPoints[1];*/        /* See note 2 */
};

#define XTRN    0x5854524E      /* Externally controlled group */

/* Flags for application callbacks */
#define X_CLONE         0x0001  /* 'appl clone obj dx dy' */
#define X_MOVE          0x0002  /* 'appl move obj dx dy' */
#define X_ROTATE        0x0004  /* 'appl rotate obj cx cy angle' */
#define X_RESIZE        0x0008  /* 'appl size obj cx cy sx sy' */
#define X_CHANGE        0x0010  /* 'appl change obj et ev ft fv ew jt fn' */
#define X_DELETE        0x0020  /* 'appl delete obj' */
#define X_CUT           0x0040  /* 'appl cut obj' */
#define X_COPY          0x0080  /* 'appl copy obj' */
#define X_UNGROUP       0x0100  /* 'appl ungroup obj' */
#define X_SKEW          0x0200  /* 'appl skew obj px py sx sy' */
#define X_MIRROR        0x0400  /* 'appl mirror obj px py sx sy' */
#define X_OTHER         0x0800  /* 'appl other obj' */

struct XTRNstruct {
    short       ApplCallBacks;          /* See definitions above */
    short       ApplNameLength;         /* Should ALWAYS be padded */
    /*char      ApplName[ApplNameLength];*/
};


#define TPTH    0x54505448      /* A text string along a path */

struct TPTHstruct {
    short       WhichFont;              /* Which font to use */
    IEEE        CharW, CharH;           /* W/H if an individual char */
    short       NumChars;               /* Number of chars in the string */
    short       NumPoints;              /* Number of points in the path */
    /* char     TextChars[NumChars]; */ /* PAD TO EVEN #! */
    /* IEEE     Path[2*NumPoints]; */   /* The path on which the text lies */
};

#define STXT    0x53545854      /* A text string */

struct STXTstruct {
    short       WhichFont;      /* Index into font table */
    IEEE        CharW, CharH,   /* W/H of an individual char    */
                BaseX, BaseY,   /* Start of baseline */
                Rotation;       /* Angle of text (in radians) */
    short       NumChars;
    /*char      TextChars[1];*/
};

#define VBM     0x56424D20      /* Virtual BitMap */

struct VBMstruct {
    IEEE                XPos, YPos,             /* Virtual coords */
                        XSize, YSize,           /* Virtual size */
                        Rotation;               /* Ignored */
    unsigned short      PathLen;                /* Length of path, in chars */
    /*char              Path[];                    Directory/file path */
};

/*** EOF dr2d.h ***/
