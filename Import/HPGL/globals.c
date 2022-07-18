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
#include "hpgl.h"

struct CmdStruct
    Commands[] = {
        { "   ",},              /* null placeholder */
        { "AA", CmdAA },        /* Arc Absolute */
        { "AC", CmdNOP },       /* Anchor Corner */
        { "AP", CmdNOP },       /* Advance Page */
        { "AR", CmdAR },        /* Arc Relative */
        { "AT", CmdAT },        /* Absolute arc, Three-point */
        { "BL", CmdBL, 1 },     /* Buffer Label */
        { "CF", CmdCF },        /* Character Fill mode */
        { "CI", CmdCI },        /* CIrcle */
        { "DF", CmdDF },        /* DeFault values */
        { "DI", CmdDI },        /* absolute DIrection */
        { "DR", CmdDR },        /* Direction Relative */
        { "DT", CmdDT, 1 },     /* Define Terminator */
        { "DV", CmdNOP },       /* Define Variable text path */
        { "EA", CmdEA },        /* Edge rectangle Absolute */
        { "EP", CmdEP },        /* Edge Polygon */
        { "ER", CmdER },        /* Edge rectangle Relative */
        { "EW", CmdEW },        /* Edge Wedge */
        { "FP", CmdFP },        /* Fill Polygon */
        { "FT", CmdFT },        /* Fill Type */
        { "IN", CmdIN },        /* INitialize */
        { "IP", CmdIP },        /* Initialize P1 and p2 */
        { "IR", CmdIR },        /* Input Relative p1p2 */
        { "IW", CmdIW },        /* Input Window */
        { "LA", CmdLA },        /* Line Attributes */
        { "LB", CmdLB, 1 },     /* LaBel */
        { "LO", CmdNOP },       /* Label Origin */
        { "LT", CmdLT },        /* Line Type */
        { "PA", CmdPA },        /* Plot Absolute */
        { "PB", CmdPB },        /* Print Buffered label */
        { "PC", CmdPC },        /* Pen Color */
        { "PD", CmdPD },        /* Pen Down */
        { "PE", CmdPE, 1 },     /* Polygon Encoded */
        { "PG", CmdNOP },       /* advance full PaGe */
        { "PM", CmdPM },        /* Polygon Mode */
        { "PR", CmdPR },        /* Plot Relative */
        { "PT", CmdPT },        /* Plot Tick */
        { "PW", CmdPW },        /* Pen width */
        { "PU", CmdPU },        /* Pen Up */
        { "RA", CmdRA },        /* fill Rectangle Absolute */
        { "RO", CmdRO },        /* ROtate coordinates */
        { "RP", CmdNOP },       /* RePlot */
        { "RR", CmdRR },        /* fill Rectangle Relative */
        { "RT", CmdRT },        /* Relative arc, Three-point */
        { "SC", CmdSC },        /* SCale user coordinates */
        { "SI", CmdSI },        /* absolute character SIze */
        { "SM", CmdSM, 1 },     /* Symbol Mode */
        { "SP", CmdSP },        /* Select Pen */
        { "SR", CmdSR },        /* character Size Relative */
        { "TL", CmdTL },        /* Tick Length */
        { "UL", CmdNOP },       /* User-defined Line type */
        { "WG", CmdWG },        /* fill WedGe */
        { "WU", CmdNOP },       /* pen Width Unit selection */
        { "XT", CmdXT },        /* X Tick Size */
        { "YT", CmdYT },        /* Y Tick Size */
        { "", },                /* null placeholder */
    };

unsigned char
    *ParmTypes;
union ParmVal
    *ParmVals;
int 
    NumParms = 0,
    MaxParms = 0,
    CurrCommand;
FILE
    *InFile;

/* TBD: We have '\n' defined as a terminator... */
unsigned char
    CharClass[256] = {
/*0*/   0,      0,      0,      C_ETX|C_TRM,0,  0,      0,      0,
/*8*/   0,      C_SPC,  C_ETX|C_TRM,    0,      0,      C_TRM,  0,      0,
/*16*/  0,      0,      0,      0,      0,      0,      0,      0,
/*24*/  0,      0,      0,      0,      0,      0,      0,      0,
/*32*/  C_SPC,  0,      0,      0,      0,      0,      0,      0,
/*40*/  0,      0,      0,      C_NUM,  C_SEP,  C_NUM,  C_NUM,  0,
/*48*/  C_NUM,  C_NUM,  C_NUM,  C_NUM,  C_NUM,  C_NUM,  C_NUM,  C_NUM,
/*56*/  C_NUM,  C_NUM,  0,      C_TRM,  0,      0,      0,      0,
/*64*/  0,      C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,
/*72*/  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,
/*80*/  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,
/*88*/  C_ALF,  C_ALF,  C_ALF,  0,      0,      0,      0,      0,
/*96*/  0,      C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,
/*104*/ C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,
/*112*/ C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,  C_ALF,
/*120*/ C_ALF,  C_ALF,  C_ALF,  0,      0,      0,      0,      0,
/*128*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*136*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*144*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*152*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*160*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*168*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*176*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*184*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*192*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*200*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*208*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*216*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*224*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*232*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*240*/ 0,      0,      0,      0,      0,      0,      0,      0,
/*248*/ 0,      0,      0,      0,      0,      0,      0,      0,
    };

float
    PenWeights[256],
    PaperWidth = 8500, PaperHeight = 11000,
    PaperX1 = 0, PaperY1 = 0,
    PaperX2 = 8500, PaperY2 = 11000,
    UX1 = 0, UY1 = 0,
    UX2 = 8500, UY2 = 11000,
    P1X = 0, P1Y = 0,
    P2X = 8500, P2Y = 11000,
    FillSpace = 1.0,
    FillAngle = 0.0,
    SinText = 0.0, CosText = 1.0,
    TextWidth = 0.5, TextHeight = 1.0,
    CurrX, CurrY,
    *Line,
    *Poly;
unsigned char
    PenMap[256] = {
        1, 0, 2, 3, 4, 5, 6, 7,
    };
int
    ScaleMode = 0,      /* Default not scaled */
    SymbolMode = 0,     /* Not in symbol mode */
    PenState = 0,       /* Default up */
    FillType = 1,       /* Solid */
    LineType = 256,     /* Solid */
    LineJoin = 1,       /* Mitered */
    TextFill = 0,       /* Solid fill */
    TextBorder = -1,    /* No border */
    Rotate = 0,
    CurrPen = 1,
    RelMode = 0,        /* Default absolute */
    PolyMode = 0,       /* Default lines only */
    NumLine = 0,
    MaxLine = 0,
    NumPoly = 0,
    MaxPoly = 0;

/*** EOF globals.c ***/
