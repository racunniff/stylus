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
#include <stdio.h>
#include <math.h>

#ifndef M_PI
#       define  M_PI    3.141592653589
#endif

/* Character classes */
#define C_ETX   0x01
#define C_TRM   0x02
#define C_SEP   0x04
#define C_SPC   0x08
#define C_NUM   0x10
#define C_ALF   0x20

/* Commands */
struct CmdStruct {
    char
        CmdName[4];
    int
        (*Interp)( void ),
        TakesString;
};

/* Parameter types */
#define PT_NULL         0
#define PT_INT          1
#define PT_FLOAT        2

union ParmVal {
    int         IVal;
    float       FVal;
};

/* Polygon defs */

#define IND     0xFFFFFFFF
#define CURVETO 1
#define MOVETO  2

/* Global variables */
extern struct CmdStruct
    Commands[];         /* Supported commands */
extern int
    CurrCommand,        /* Current command we're working on */
    NumParms,           /* Number of parameters to the current command */
    MaxParms;           /* Number of parameters allocated */
extern unsigned char
    CharClass[],        /* Class for each ASCII char */
    *ParmTypes;         /* Type of each parameter to the current command */
extern union ParmVal
    *ParmVals;          /* Value for each parameter to the current command */
extern FILE
    *InFile;            /* Current intput file (default: stdin) */
extern unsigned char
    PenMap[];           /* Maps pen indexes to PV indexes */
extern int
    ScaleMode,          /* 0 or 1 */
    SymbolMode,         /* 0 or character to be plotted */
    PenState,           /* 0 or 1 */
    FillType,           /* Current fill type */
    LineType,           /* Current linetype */
    LineJoin,           /* Current line join */
    Rotate,             /* Rotate mode */
    TextFill, TextBorder,       /* Text styles */
    CurrPen,            /* 0 through N */
    RelMode,            /* 0 or 1 */
    PolyMode,           /* 0, 1, or 2 */
    NumLine,            /* # of points in current line */
    MaxLine,            /* # of points allocated */
    NumPoly,            /* # of points in current polygon */
    MaxPoly;            /* # of points allocated */
extern float
    PenWeights[],       /* Weight of pens */
    PaperWidth, PaperHeight,    /* Paper size */
    PaperX1, PaperY1,   /* Paper lower-left corner */
    PaperX2, PaperY2,   /* Paper upper-right corner */
    UX1, UY1, UX2, UY2, /* Scaled user-coordinates */
    P1X, P1Y, P2X, P2Y, /* P1 and P2 */
    FillSpace,          /* Fill parameters */
    FillAngle,          /* Fill parameters */
    SinText, CosText,   /* Text direction */
    TextWidth, TextHeight,      /* Text size */
    CurrX, CurrY,       /* Current point */
    *Line,              /* Current polyline */
    *Poly;              /* Current polygon */

/* Function prototypes */

/* circle.c */
extern int Circle3( float, float, float, float, float, float,
                                float *, float *, float * );

/* interp.c */
extern int CmdNOP( void );
extern int CmdAA( void );
extern int CmdAR( void );
extern int CmdAT( void );
extern int CmdBL( void );
extern int CmdCF( void );
extern int CmdCI( void );
extern int CmdDF( void );
extern int CmdDI( void );
extern int CmdDR( void );
extern int CmdEA( void );
extern int CmdEP( void );
extern int CmdER( void );
extern int CmdEW( void );
extern int CmdDT( void );
extern int CmdFP( void );
extern int CmdFT( void );
extern int CmdIN( void );
extern int CmdIP( void );
extern int CmdIR( void );
extern int CmdIW( void );
extern int CmdLA( void );
extern int CmdLB( void );
extern int CmdLT( void );
extern int CmdPA( void );
extern int CmdPB( void );
extern int CmdPC( void );
extern int CmdPD( void );
extern int CmdPE( void );
extern int CmdPT( void );
extern int CmdPM( void );
extern int CmdPR( void );
extern int CmdPU( void );
extern int CmdPW( void );
extern int CmdRA( void );
extern int CmdRO( void );
extern int CmdRR( void );
extern int CmdRT( void );
extern int CmdSC( void );
extern int CmdSI( void );
extern int CmdSM( void );
extern int CmdSR( void );
extern int CmdSP( void );
extern int CmdTL( void );
extern int CmdWG( void );
extern int CmdXT( void );
extern int CmdYT( void );

/* parse.c */
extern int ParseCommand( void );

/* poly.c */
extern int AddMoveto( void );
extern int AddPoint( float X, float Y );

/* xlate.c */
extern int AddColor( int r, int g, int b );
extern int EmitPoly( float *Points, int Size, int Closed );
extern int EmitLabel( char *Label );
extern void InitImport( int, char ** );
extern void TermImport( void );

/*** EOF hpgl.h ***/
