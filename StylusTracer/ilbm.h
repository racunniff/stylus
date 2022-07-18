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

        /***************************************************************\
        *                                                               *
        *       FILE:                                                   *
        *               ilbm.h                                          *
        *       AUTHOR:                                                 *
        *               Ross Cunniff                                    *
        *       HISTORY:                                                *
        *               2/23/92 - Modified to use longs instead of      *
        *                         of char strings for chunk IDs         *
        *               8/2/87 - created by RAC                         *
        *       DESCRIPTION:                                            *
        *               This header file contains data type def's       *
        *               for ILBM files.                                 *
        *                                                               *
        \***************************************************************/

typedef unsigned long ULONG;
typedef long LONG;
typedef unsigned short UWORD;
typedef short WORD;
typedef unsigned char UBYTE;

#ifndef MAKE_ID
    typedef char BYTE;
    #define     MAKE_ID(a,b,c,d)        ((((long)a)<<24)|(((long)b)<<16)|((c)<<8)|(d))
#endif

/* Generic chunk IDs */
#define FORM_ID MAKE_ID('F','O','R','M')
#define BODY_ID MAKE_ID('B','O','D','Y')

/* ILBM-related IDs */
#define ILBM_ID MAKE_ID('I','L','B','M')        /* InterLeaved BitMap   */
#define CAMG_ID MAKE_ID('C','A','M','G')        /* Commodore AMiGa      */
#define CMAP_ID MAKE_ID('C','M','A','P')        /* Color MAP            */
#define BMHD_ID MAKE_ID('B','M','H','D')        /* BitMap HeaDer        */
#define CLUT_ID MAKE_ID('C','L','U','T')        /* Color Look-Up Table  */
#define DPI_ID  MAKE_ID('D','P','I',' ')        /* Dots Per Inch        */

/* The structure of an IFF header */
typedef struct {
    ULONG CH_ID;                        /* The ID string                */
    ULONG CH_Size;                      /* The size of the chunk        */
} ChunkHdr;

/* The structure of the BitMapHeaDer chunk */
typedef struct {
    UWORD BM_Width, BM_Height;          /* The size of the bitmap       */
    WORD BM_XPos, BM_YPos;              /* The position of the bitmap   */
    UBYTE BM_Depth;                     /* The number of bitplanes      */
    UBYTE BM_Mask;                      /* Where the planes are to show */
    UBYTE BM_Compression;               /* The compression type         */
    UBYTE BM_PadByte;                   /* Just padding, not used       */
    UWORD BM_Trans;                     /* The transparent color        */
    UBYTE BM_XAspect, BM_YAspect;       /* The aspect ratio             */
    WORD BM_PageWidth, BM_PageHeight;   /* The size of the screen       */
} BMHD_Chunk;

/* Possible values for BM_Mask */
#define BM_MSK_NONE     0
#define BM_MSK_HASMASK  1
#define BM_MSK_TRANS    2
#define BM_MSK_LASSO    3

/* Possible compression modes for BM_Compression */
#define BM_NONE         0               /* No compression               */
#define BM_RUNLENGTH    1               /* Electronic Arts run-length   */

/* The structure of a CLUT chunk */
#define CLUT_MONO                       0
#define CLUT_RED                        1
#define CLUT_GREEN                      2
#define CLUT_BLUE                       3
#define CLUT_HUE                        4
#define CLUT_SAT                        5

typedef struct {
    ULONG Type;                         /* One of CLUT_*, above         */
    ULONG Reserved;                     /* Always 0L                    */
    UBYTE LUT[256];                     /* Modifiers                    */
} CLUT_Chunk;

/* The structure of a Commodore-Amiga chunk */
typedef struct {
    ULONG CA_Modes;                     /* Display modes                */
} CAMG_Chunk;

/* The structure of a DPI chunk */
typedef struct {
    USHORT      XDPI, YDPI;             /* Resolution of image          */
} DPI_Chunk;

/* Modes OR'd into the CA_Modes field */
#define HIRES                   0x8000
#define LACE                    0x0004
#define EXTRA_HALFBRITE         0x0080
#define HAM                     0x0800


/*** EOF ilbm.h ***/
