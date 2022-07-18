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
#include "globals.h"

char
    *StdColorNames[16] = {
        "Black", "White",
        "Red", "Yellow",
        "Green", "Cyan",
        "Blue", "Magenta",
        "12% Grey", "25% Grey",
        "37% Grey", "50% Grey",
        "67% Grey", "75% Grey",
        "87% Grey", "100% CMYK",
    };
unsigned char
    StdColorMap[STATIC_RGB][4] = {
        { 0x00, 0x00, 0x00, 0xFF },     /* Black */
        { 0x00, 0x00, 0x00, 0x00 },     /* White */
        { 0x00, 0xFF, 0xFF, 0x00 },     /* Red */
        { 0x00, 0x00, 0xFF, 0x00 },     /* Yellow */
        { 0xFF, 0x00, 0xFF, 0x00 },     /* Green */
        { 0xFF, 0x00, 0x00, 0x00 },     /* Cyan */
        { 0xFF, 0xFF, 0x00, 0x00 },     /* Blue */
        { 0x00, 0xFF, 0x00, 0x00 },     /* Magenta */
        { 0x00, 0x00, 0x00, 0x20 },     /* 12.5 grey */
        { 0x00, 0x00, 0x00, 0x40 },     /* 25 grey */
        { 0x00, 0x00, 0x00, 0x60 },     /* 37.5 grey */
        { 0x00, 0x00, 0x00, 0x80 },     /* 50 grey */
        { 0x00, 0x00, 0x00, 0xA0 },     /* 67.5 grey */
        { 0x00, 0x00, 0x00, 0xC0 },     /* 75 grey */
        { 0x00, 0x00, 0x00, 0xE0 },     /* 87.5 grey */
        { 0xFF, 0xFF, 0xFF, 0xFF },     /* 100% CMYK */
    };

static float
    StdBounds[] = { (0.00), (0.00),     (1.00), (1.00), },
    StdPoly0[]  = { (0.00), (0.00),     (0.00), (0.00), },
    StdPoly1[]  = { (0.50), (0.00),     (0.50), (1.00), },
    StdPoly2[]  = { (0.00), (0.50),     (1.00), (0.50), },
    StdPoly3A[] = { (0.50), (0.00),     (0.50), (1.00), },
    StdPoly3B[] = { (0.00), (0.50),     (1.00), (0.50), },
    StdPoly4[]  = { (0.00), (0.00),     (1.00), (1.00), },
    StdPoly5[]  = { (0.00), (1.00),     (1.00), (0.00), },
    StdPoly6A[] = { (0.00), (0.00),     (1.00), (1.00), },
    StdPoly6B[] = { (0.00), (1.00),     (1.00), (0.00), },
    StdPoly7A[] = { (0.00), (0.00),     (0.30), (0.30), },
    StdPoly7B[] = { (0.00), (0.30),     (0.30), (0.00), },
    StdPoly7C[] = { (0.50), (0.50),     (0.80), (0.80), },
    StdPoly7D[] = { (0.50), (0.80),     (0.80), (0.50), },
    StdPoly8A[] = { (0.15), (0.00),     (0.15), (0.30), },
    StdPoly8B[] = { (0.00), (0.15),     (0.30), (0.15), },
    StdPoly8C[] = { (0.65), (0.50),     (0.65), (0.80), },
    StdPoly8D[] = { (0.50), (0.65),     (0.80), (0.65), },
    StdPoly9A[] = { (0.00), (0.00),     (0.17), (0.17), },
    StdPoly9B[] = { (0.17), (0.00),     (0.17), (0.17), },
    StdPoly9C[] = { (0.33), (0.00),     (0.17), (0.17), },
    StdPoly9D[] = { (0.00), (0.17),     (0.33), (0.17), },
    StdPoly9E[] = { (0.50), (0.50),     (0.67), (0.67), },
    StdPoly9F[] = { (0.67), (0.50),     (0.67), (0.67), },
    StdPoly9G[] = { (0.83), (0.50),     (0.67), (0.67), },
    StdPoly9H[] = { (0.50), (0.67),     (0.83), (0.67), },
    StdPolyAA[] = { (0.25), (0.00),     (0.50), (0.25),
                    (0.25), (0.50),     (0.00), (0.25),
                    (0.25), (0.00), },
    StdPolyAB[] = { (0.75), (0.50),     (1.00), (0.75),
                    (0.75), (1.00),     (0.50), (0.75),
                    (0.75), (0.50), },
    StdPolyBA[] = { (0.00), (0.10),     (0.50), (0.10), },
    StdPolyBB[] = { (0.00), (0.25),     (0.50), (0.25), },
    StdPolyBC[] = { (0.00), (0.40),     (0.50), (0.40), },
    StdPolyBD[] = { (0.60), (0.00),     (0.60), (0.50), },
    StdPolyBE[] = { (0.75), (0.00),     (0.75), (0.50), },
    StdPolyBF[] = { (0.90), (0.00),     (0.90), (0.50), },
    StdPolyBG[] = { (0.10), (0.50),     (0.10), (1.00), },
    StdPolyBH[] = { (0.25), (0.50),     (0.25), (1.00), },
    StdPolyBI[] = { (0.40), (0.50),     (0.40), (1.00), },
    StdPolyBJ[] = { (0.50), (0.60),     (1.00), (0.60), },
    StdPolyBK[] = { (0.50), (0.75),     (1.00), (0.75), },
    StdPolyBL[] = { (0.50), (0.90),     (1.00), (0.90), },
    StdPolyCA[] = { (0.00), (0.00),     (1.00), (0.00), },
    StdPolyCB[] = { (0.00), (0.50),     (1.00), (0.50), },
    StdPolyCC[] = { (0.50), (0.00),     (0.50), (0.50), },
    StdPolyCD[] = { (0.00), (0.50),     (0.00), (1.00), },
    StdPolyDA[] = { (0.00), (0.00),     (0.00), (0.30),
                    (0.30), (0.30),     (0.30), (0.00),
                    (0.00), (0.00), },
    StdPolyDB[] = { (0.50), (0.50),     (0.50), (0.80),
                    (0.80), (0.80),     (0.80), (0.50),
                    (0.50), (0.50), },
    StdPolyEA[] = { (0.16666667), (0.00000000),
                    (0.83333333), (0.00000000),
                    (0.50000000), (0.33333333),
                    (0.16666667), (0.00000000), },
    StdPolyEB[] = { (0.00000000), (0.50000000),
                    (0.33333333), (0.50000000),
                    (0.00000000), (0.83333333), },
    StdPolyEC[] = { (0.66666667), (0.50000000),
                    (1.00000000), (0.50000000), },
    StdPolyED[] = { (0.66666667), (0.50000000),
                    (1.00000000), (0.83333333), },
    StdPolyFA[] = { (0.00000000), (0.00000000),
                    (0.33333333), (0.00000000),
                    (0.50000000), (0.50000000),
                    (0.33333333), (1.00000000), },
    StdPolyFB[] = { (0.50000000), (0.50000000),
                    (0.83333333), (0.50000000),
                    (1.00000000), (0.00000000), },
    StdPolyFC[] = { (0.83333333), (0.50000000),
                    (1.00000000), (1.00000000), };

/* Static polygon */
#define HPOLY(f,p,n)    {p,n,{O_O_BEZ,E_NONE,0,0,0,0,sizeof(f)/8,0.},{f},\
                                0.,0.,1.,1.}
#define SPOLY(f,p,n)    {p,n,{O_O_BEZ,E_SOLID,0,0,0,0,sizeof(f)/8,0.},{f},\
                                0.,0.,1.,1.}
/* Static group */
#define SGRUP(i,l)      {0,0,{O_GROUP,0,0,0,0,0,i,0.},{(float *)(l)},\
                                0.,0.,1.,1.}
static struct _ol
    FillObjs[64] = {
        SPOLY(StdPoly0,0,0),                                    /* 0 */
        SPOLY(StdPoly1,0,0),
        SPOLY(StdPoly2,0,0),
        SGRUP(2,&FillObjs[4]),
                SPOLY(StdPoly3A,0,&FillObjs[5]),
                SPOLY(StdPoly3B,&FillObjs[4],0),                /* 5 */
        SPOLY(StdPoly4,0,0),
        SPOLY(StdPoly5,0,0),
        SGRUP(2,&FillObjs[9]),
                SPOLY(StdPoly6A,0,&FillObjs[10]),
                SPOLY(StdPoly6B,&FillObjs[9],0),                /* 10 */
        SGRUP(4,&FillObjs[12]),
                SPOLY(StdPoly7A,0,&FillObjs[13]),
                SPOLY(StdPoly7B,&FillObjs[12],&FillObjs[14]),
                SPOLY(StdPoly7C,&FillObjs[13],&FillObjs[15]),
                SPOLY(StdPoly7D,&FillObjs[14],0),               /* 15 */
        SGRUP(4,&FillObjs[17]),
                SPOLY(StdPoly8A,0,&FillObjs[18]),
                SPOLY(StdPoly8B,&FillObjs[17],&FillObjs[19]),
                SPOLY(StdPoly8C,&FillObjs[18],&FillObjs[20]),
                SPOLY(StdPoly8D,&FillObjs[19],0),               /* 20 */
        SGRUP(8,&FillObjs[22]),
                SPOLY(StdPoly9A,0,&FillObjs[23]),
                SPOLY(StdPoly9B,&FillObjs[22],&FillObjs[24]),
                SPOLY(StdPoly9C,&FillObjs[23],&FillObjs[25]),
                SPOLY(StdPoly9D,&FillObjs[24],&FillObjs[26]),   /* 25 */
                SPOLY(StdPoly9E,&FillObjs[25],&FillObjs[27]),
                SPOLY(StdPoly9F,&FillObjs[26],&FillObjs[28]),
                SPOLY(StdPoly9G,&FillObjs[27],&FillObjs[29]),
                SPOLY(StdPoly9H,&FillObjs[28],0),
        SGRUP(2,&FillObjs[31]),                                 /* 30 */
                SPOLY(StdPolyAA,0,&FillObjs[32]),
                SPOLY(StdPolyAB,&FillObjs[31],0),
        SGRUP(12,&FillObjs[34]),
                SPOLY(StdPolyBA,0,&FillObjs[35]),
                SPOLY(StdPolyBB,&FillObjs[34],&FillObjs[36]),   /* 35 */
                SPOLY(StdPolyBC,&FillObjs[35],&FillObjs[37]),
                SPOLY(StdPolyBD,&FillObjs[36],&FillObjs[38]),
                SPOLY(StdPolyBE,&FillObjs[37],&FillObjs[39]),
                SPOLY(StdPolyBF,&FillObjs[38],&FillObjs[40]),
                SPOLY(StdPolyBG,&FillObjs[39],&FillObjs[41]),   /* 40 */
                SPOLY(StdPolyBH,&FillObjs[40],&FillObjs[42]),
                SPOLY(StdPolyBI,&FillObjs[41],&FillObjs[43]),
                SPOLY(StdPolyBJ,&FillObjs[42],&FillObjs[44]),
                SPOLY(StdPolyBK,&FillObjs[43],&FillObjs[45]),
                SPOLY(StdPolyBL,&FillObjs[44],0),               /* 45 */
        SGRUP(4,&FillObjs[47]),
                SPOLY(StdPolyCA,0,&FillObjs[48]),
                SPOLY(StdPolyCB,&FillObjs[47],&FillObjs[49]),
                SPOLY(StdPolyCC,&FillObjs[48],&FillObjs[50]),
                SPOLY(StdPolyCD,&FillObjs[49],0),               /* 50 */
        SGRUP(4,&FillObjs[52]),
                SPOLY(StdPolyDA,0,&FillObjs[53]),
                SPOLY(StdPolyDB,&FillObjs[52],0),
        SGRUP(4,&FillObjs[55]),
                SPOLY(StdPolyEA,0,&FillObjs[56]),               /* 55 */
                SPOLY(StdPolyEB,&FillObjs[55],&FillObjs[57]),
                SPOLY(StdPolyEC,&FillObjs[56],&FillObjs[58]),
                SPOLY(StdPolyED,&FillObjs[57],0),
        SGRUP(3,&FillObjs[60]),
                SPOLY(StdPolyFA,0,&FillObjs[61]),               /* 60 */
                SPOLY(StdPolyFB,&FillObjs[60],&FillObjs[62]),
                SPOLY(StdPolyFC,&FillObjs[61],0),               /* 62 */
        SPOLY(StdBounds,0,0),                                   /* 63 */
    };

ObjectList
    StdLinePatts[NUM_PATT+1] = {
        &FillObjs[0],   &FillObjs[1],   &FillObjs[2],   &FillObjs[3],
        &FillObjs[6],   &FillObjs[7],   &FillObjs[8],   &FillObjs[11],
        &FillObjs[16],  &FillObjs[21],  &FillObjs[30],  &FillObjs[33],
        &FillObjs[46],  &FillObjs[51],  &FillObjs[54],  &FillObjs[59],
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        &FillObjs[63],
    };

/*** EOF default.c ***/
