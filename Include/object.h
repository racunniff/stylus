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
/* Object types */
#define O_GROUP         0               /* Group object                 */
#define O_TEXT          1               /* Text object                  */
#define O_MASK          2               /* Mask object                  */
#define O_CMAP          3               /* Only present in file         */
#define O_O_BEZ         4               /* Open path                    */
#define O_C_BEZ         5               /* Closed path                  */
#define O_BITMAP        6               /* Bitmap                       */
#define O_EXTERNAL      7               /* Externally-controlled object */
#define O_TEXTPATH      8               /* Text on a path               */

/* Edge types */
#define E_NONE          0               /* No edge                      */
#define E_SOLID         1               /* Solid line                   */
#define E_DASH          2               /* Dashed line                  */
#define E_DOT           3               /* Dotted line                  */
#define E_FANCY         4               /* Dot-dash-dot                 */

/* Fill types */
#define F_CMYK          -1              /* Absolute CMYK fill...        */
#define F_NONE          0               /* No fill                      */
#define F_COLOR         1               /* Solid color fill             */
#define F_PATTERN       2               /* Pattern fill                 */
#define F_GRADIENT      3               /* Graduated fill               */
#define CMYK_TO_I(c,m,y,k)      (((c)<<24)|((m)<<16)|((y)<<8)|(k))

/* Join types */
#define J_NONE          0x00
#define J_MITER         0x01
#define J_BEVEL         0x02
#define J_ROUND         0x03
#define J_MASK          0x03

/* Cap types */
#define C_NONE          0x00
#define C_SQUARE        0x04
#define C_ROUND         0x08
#define C_MASK          0x0C

/* Mask to pass to ChangeObjs() to select what to change... */
#define CH_KIND         0x0001
#define CH_ESTYLE       0x0002
#define CH_ECOLOR       0x0004
#define CH_EJOIN        0x0008
#define CH_FSTYLE       0x0010
#define CH_FCOLOR       0x0020
#define CH_WEIGHT       0x0040
#define CH_FONT         0x0080
#define CH_ECAP         0x0100
#define CH_ALL          0xFFFF

typedef struct {
    unsigned char
        OH_Kind,                        /* Kind of object, one of O_* */
        OH_EStyle,                      /* Style of edge, one of E_* */
        OH_EJoin,                       /* Style of join, one of J_* */
        OH_FStyle;                      /* Style of fill, one of F_* */
    unsigned short
        OH_EColor,                      /* 0 to 255 */
        OH_FColor,                      /* 0 to 255 */
        OH_Size,                        /* Number of points in object   */
        OH_Layer;                       /* Which layer it is in */
    float
        OH_Weight;                      /* Line weight */
} ObjectHeader;


#define DL_OUTLINE      0               /* Just render the outlines */
#define DL_RESIDENT     1               /* It's resident in the printer */
#define DL_TYPE1        2               /* It needs to be downloaded */
#define DL_OFNT         3               /* It CAN'T be downloaded... */

#define FL_NONSTD       0x0001          /* Nonstandard encoding */

/* Structure of a font in a project */
typedef struct _pfont {
    struct _pfont
        *NextFont;                      /* Next in a linked list */
    char
        *FontName,                      /* Name of the font */
        *FontPath;                      /* How to load it */
    int
        Download,                       /* From DL_*, above */
        Flag;                           /* From FL_*, above */
    long
        FontID,                         /* Which font this is */
        NumUses;                        /* How much it's used */
    Font
        *FontData;                      /* The actual outlines */
} *ProjFont;


#define T_XMax  T_Bounds[6]
#define T_YMax  T_Bounds[7]

typedef struct {
    ProjFont
        T_Font;                         /* The font in the project      */
    float
        T_XPos, T_YPos,                 /* Position of text             */
        T_XSize, T_YSize,               /* Size of text                 */
        T_Bounds[8],                    /* Bounding box                 */
        T_Rot;                          /* Angle of rotation of text    */
    char
        *T_String;
} ObjText;


typedef struct {
    ProjFont
        T_Font;                         /* The font in the project      */
    float
        T_XSize, T_YSize,               /* Size of text                 */
        *T_Path;                        /* Path on which to draw        */
    int
        T_NumPath;                      /* Size of path                 */
    char
        *T_String;
} ObjTextPath;

typedef struct {
    float
        XPos, YPos,                     /* Where to put it */
        XSize, YSize,                   /* How big it is */
        Rotation;                       /* How far to rotate it */
    int
        ID;                             /* Index into raster table */
} ObjBitmap;


#define         EXT_CLONE               0x0001
#define         EXT_MOVE                0x0002
#define         EXT_ROTATE              0x0004
#define         EXT_SIZE                0x0008
#define         EXT_CHANGE              0x0010
#define         EXT_DELETE              0x0020
#define         EXT_CUT                 0x0040
#define         EXT_COPY                0x0080
#define         EXT_UNGROUP             0x0100
#define         EXT_SKEW                0x0200
#define         EXT_MIRROR              0x0400
#define         EXT_OTHER               0x0800

typedef struct {
    long
        Flags;                          /* When to do callback          */
    char
        *CallBack;                      /* Function to call             */
    struct _ol
        *Object;                        /* Object to do                 */
} ObjExtern;


typedef struct {
    float
        *Path;                          /* Path to clip to */
    struct _ol
        *Contents;                      /* Contents clipped */
} ObjMask;

typedef union {
    float
        *O_Points;                      /* Points for line, poly, etc.  */
    struct _ol
        *O_Objs;                        /* List for groups              */
    ObjText
        *O_Text;                        /* Text for text objects        */
    ObjTextPath
        *O_TextPath;                    /* TextPath for TextPath objs   */
    ObjExtern
        *O_Extern;                      /* Object/callback for externs  */
    ObjBitmap
        *O_Bits;                        /* Text for bitmap object       */
    ObjMask
        *O_Mask;                        /* Mask object */
} ObjectPtr;                            /* Structure of a pointer       */


typedef struct _ol {
    struct _ol
        *OL_Prev,                       /* Previous object in list      */
        *OL_Next;                       /* Next object in list          */
    ObjectHeader
        OL_Header;                      /* The object stuff             */
    ObjectPtr
        OL_Data;                        /* Will contain 2*OH_Size elts. */
    float
        OL_XMin, OL_YMin,               /* Minimum point of object      */
        OL_XMax, OL_YMax;               /* Maximum point of object      */
} *ObjectList;


typedef struct _sl {
    struct _sl
        *SL_Prev,                       /* The previous selected obj.   */
        *SL_Next;                       /* The next selected obj.       */
    ObjectList
        SL_Object;                      /* The object selected          */
} *SelectList;


/* Structure for U_UNGROUP and U_REGROUP */
typedef struct _ug {
    short       OldLayer;               /* Old layer the object was in  */
    ObjectList  OldPrev;                /* Previous object              */
} UndoGroup;

/* Undo actions */
#define U_NOP           0               /* Do nothing                   */
#define U_DELETE        1               /* Delete the last addition(s)  */
#define U_REPLACE       2               /* Replace the list             */
#define U_UNDELETE      3               /* Un-delete the list           */
#define U_MULTIPLE      4               /* Grouping construct           */
#define U_UNGROUP       5               /* Ungroup this object          */
#define U_REGROUP       6               /* Regroup these objects        */
#define U_REPOSITION    7               /* Reposition an object         */
#define U_RELAYER       8               /* Relayer an object            */
#define U_UNEXTERN      9               /* Un-externalize an object     */
#define U_REEXTERN      10              /* Recreate an extern object    */

typedef struct _ul {
    short
        UndoAction;                     /* One of U_*, above            */
    void
        *Obj1, *Obj2;                   /* Up to two parameters         */
    struct _ul
        *Next;                          /* Next in the linked list      */
} *UndoList;

/* Structure of a gradient */
#define G_CONIC         0
#define G_LINEAR        1
#define G_RADIAL        2
#define G_SHAPE         3

/* Interpolation types */
#define I_LINEAR        0
#define I_ACCEL         1
#define I_DECEL         2
#define I_SINE          3
#define I_ARCSINE       4

typedef struct {
    float
        GradParms[3];           /* Typically centx, centy, angle */
    unsigned char
        GradType,               /* One of G_*, above */
        GradInterp,             /* One of I_*, above */
        NumColors,              /* Typically 2 */
        Pad0;                   /* Always 0 */
    unsigned short
        GradColors[1];          /* List of color indexes */
} GradFill;

/*** EOF object.h ***/
