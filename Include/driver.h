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
/*      A device driver is invoked from ProVector as a CLI process
 *      as follows:
 *
 *              DRIVER arg
 *
 *      arg is the ASCII representation of the address of a
 *      Properties structure.  The driver must perform whatever
 *      initialization of a Driver structure it needs; then it
 *      should pass the address of that structure to the function
 *      whose address is in the Properties.  Here is a sketch:
 *
 *      #include "driver.h"
 *
 *      int main( argc, argv )
 *      int argc;
 *      char *argv[];
 *      {
 *          Properties Prop;
 *          Driver Driv;
 *
 *          Props = (Properties)atoi( argv[1] );
 *          Driver = DriverDefinedInitializationFunction( Props );
 *          (*Props->DisplayAll)( Driv );
 *          DriverDefinedTerminationFunctino( Driv );
 *      }
 */

#ifndef PT_STANDARD
        /* Page types */
#       define  PT_STANDARD     0
#       define  PT_LEGAL        1
#       define  PT_B4           2
#       define  PT_B5           3
#       define  PT_CUSTOM       4
#       define  PT_A3           5
#       define  PT_A4           6
#       define  PT_A5           7
#endif

#ifndef U_INCH
        /* Unit types */
#       define  U_INCH          0
#       define  U_CM            1
#       define  U_PICA          2
#endif

#define PV_VERSION      302             /* Copy from Copyright.c */

/* Structure passed to driver as first argument */
typedef struct _prp *Properties;

#ifndef TRAP_MUL
#       define  TRAP_MUL        1000
#endif

struct _prp {
    long
        Version,                        /* Version of this structure */
        O_XMIN, O_YMIN,
        O_XMAX, O_YMAX;                 /* Bounding box of objects being plotted */
    unsigned char
        PageType, PageUnits, Portrait;  /* Page parameters */
    float
        PaperWidth, PaperHeight;        /* Width and height of page */
    unsigned char
        *ColorMap;                      /* Color map (CMYK) */
    int
        NumColor;                       /* Number of colors in color table */
    struct Screen
        *PV_Screen;                     /* Screen for requestors, etc */
    char
        *DocName;                       /* Name of the document */
    void
        (*DisplayAll)();                /* Routine to call with Driver */
    unsigned short
        *Trapping;                      /* Trapping amounts per color */
};


/* Flags for driver capabilities... */
#define DC_SPLINES      0x0001  /* Can rasterize splines... */
#define DC_FLOATS       0x0002  /* Can rasterize floats... */
#define DC_WEIGHTS      0x0004  /* Can rasterize weights... */
#define DC_COLORS       0x0008  /* Can rasterize direct CMYK... */
#define DC_CLIPS        0x0010  /* Can clip to a path... */
#define DC_NESTCLIP     0x0020  /* Can nest clipping paths... */
#define DC_RASTERS      0x0040  /* Can draw rasters... */
#define DC_INTERACTIVE  0x0080  /* Interactive driver... */
#define DC_MULTIPAGE    0x0100  /* Multiple pages... */
#define DC_LANDSCAPE    0x0200  /* Landscape, swap X, Y order... */
#define DC_FINAL        0x0400  /* Not draft quality... */
#define DC_TEXT         0x0800  /* Can do text... */

/* Structure passed from driver to display routine */
typedef struct _drv *Driver;

struct _drv {
    /* Routines necessary for general purpose rasterizing... */
    void
        (*Polygon)(     Driver D, void *Poly, int NumVerts              ),
        (*Line)(        Driver D, int X1, int Y1, int X2, int Y2        ),
        (*Polyline)(    Driver D, void *Poly, int NumVerts, int Closed  ),
        (*DefFont)(     Driver D, char *Name, char *Path, int ID, int Flag ),
        (*DrawChar)(    Driver D, int Char, int ID, void *CharProps     ),
        (*DefRast)(     Driver D, char *FileName, int ID                ),
        (*Raster)(      Driver D, int ID, void *Place                   ),
        (*SetLineType)( Driver D, int Typ, int Val, int Wgt, int Join   ),
        (*SetPolyType)( Driver D, int Typ, int Val, int LCol            ),
        (*ClipToPath)(  Driver D, void *Poly, int NumVerts              ),
        (*EndClip)(     Driver D                                        ),
        (*NewTile)(     Driver D, int LastX                             ),
        (*NewPage)(     Driver D                                        ),
        (*Abort)(       Driver D                                        );
    int
        X_DPI, Y_DPI,           /* Resolution of device, Dots Per Inch */
        CurrXPos, CurrYPos,     /* Upper-left corner of active drawing area */
        CurrXSize, CurrYSize,   /* Size of current drawing area (pixels) */
        RemXSize, RemYSize,     /* Size of remainder portion */
        NumHoriz, NumVert;      /* Number of passes DisplayAll should do */
    short
        NumPasses,              /* Number of full passes (Default 1) */
        GradQuality,            /* 0 to 255 */
        DeviceCaps;             /* DC_*, above */
    unsigned short
        LPad, RPad, TPad, BPad; /* Padding */
    void
        *DriverData;            /* Driver-specific stuff */

    /* Routines for PV interactive use only... */
    void
        (*Rectangle)(   Driver D, int X1, int Y1, int X2, int Y2        ),
        (*Bitmap)(      Driver D, int X, int Y, int W, int H,
                                int CX1, int CY1, int CX2, int CY2,
                                unsigned short *Bits,
                                int BW, int BH,
                                char *BP                        ),
        (*EndObj)(      Driver D        );
};

/* NOTE: The total size of the graphics device is:
 *
 *              NumHoriz * CurrXSize + RemXSize         horizontal pixels
 *      by      NumVert * CurrYSize + RemYSize          vertical pixels
 *
 * DisplayAll loops through the panes as follows:
 *      for( y = 0; y < NumVert; y++ ) {
 *          for( x = 0; x < NumHoriz; x++ ) {
 *              DisplayObjects();
 *              AdvancePaper();
 *          }
 *          if( RemXSize > 0 ) {
 *              DisplayObjects();
 *              AdvancePaper();
 *          }
 *      }
 *
 *      if( RemYSize > 0 ) {
 *          for( x = 0; x < NumHoriz; x++ ) {
 *              DisplayObjects();
 *              AdvancePaper();
 *          }
 *          if( RemXSize > 0 ) {
 *              DisplayObjects();
 *              AdvancePaper();
 *          }
 *      }
 */

/*** EOF driver.h ***/
