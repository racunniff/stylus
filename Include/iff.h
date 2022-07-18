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
        *               iff.h                                           *
        *       AUTHOR:                                                 *
        *               Ross Cunniff                                    *
        *       HISTORY:                                                *
        *               8/2/87 - created by RAC                         *
        *       DESCRIPTION:                                            *
        *               This header file contains data type def's       *
        *               for IFF files.                                  *
        *                                                               *
        \***************************************************************/

#include <stdint.h>

/* Generic chunk IDs */
#define FORM_ID "FORM"
#define BODY_ID "BODY"

/* ILBM-related IDs */
#define ILBM_ID "ILBM"                  /* InterLeaved BitMap           */
#define CAMG_ID "CAMG"                  /* Commodore AMiGa              */
#define CMAP_ID "CMAP"                  /* Color MAP                    */
#define CRNG_ID "CRNG"                  /* Color RaNGe                  */
#define BMHD_ID "BMHD"                  /* BitMap HeaDer                */
#define GRAB_ID "GRAB"                  /* Plane grab                   */

/* 8SVX IDs */
#define VOIC_ID "8SVX"                  /* 8SVX header                  */
#define VHDR_ID "VHDR"                  /* Voice header                 */
#define NAME_ID "NAME"                  /* Name of sample               */
#define AUTH_ID "AUTH"                  /* Author of sample             */
#define ANNO_ID "ANNO"                  /* Annotation                   */
#define ATAK_ID "ATAK"                  /* Attack envelope              */
#define RLSE_ID "RLSE"                  /* Release envelope             */

/* The structure of an IFF header */
typedef struct {
    char CH_ID[ 4 ];                    /* The ID string                */
    int32_t CH_Size;                    /* The size of the chunk        */
} ChunkHdr;

/* The structure of the BitMapHeaDer chunk */
typedef struct {
    uint16_t BM_Width, BM_Height;       /* The size of the bitmap       */
    int16_t BM_XPos, BM_YPos;           /* The position of the bitmap   */
    uint8_t BM_Depth;                   /* The number of bitplanes      */
    uint8_t BM_Mask;                    /* Where the planes are to show */
    uint8_t BM_Compression;             /* The compression type         */
    uint8_t BM_PadByte;                 /* Just padding, not used       */
    uint16_t BM_Trans;                  /* ???                          */
    uint8_t BM_XAspect, BM_YAspect;     /* The aspect ratio             */
    int16_t BM_PageWidth, BM_PageHeight; /* The size of the screen      */
} BMHD_Chunk;

/* Possible compression modes for BM_Compression */
#define BM_NONE         0               /* No compression               */
#define BM_RUNLENGTH    1               /* Electronic Arts run-length   */

/* The structure of a GRAB chunk */
typedef struct {
    uint16_t GRAB_X, GRAB_Y;            /* Where the hotspot is         */
} GRAB_Chunk;

/* The structure of a Commodore-Amiga chunk */
typedef struct {
    uint32_t CA_Modes;                  /* Display modes                */
} CAMG_Chunk;

/* The structure of a Color Range chunk */
typedef struct {
    int16_t CR_Pad1;                    /* Pad word                     */
    int16_t CR_Rate;                    /* Rate of cycling              */
    int16_t CR_Active;                  /* Cycling on/off               */
    uint8_t CR_Low, CR_High;            /* Low color, high color        */
} CRange_Chunk;

/* The structure of the 8-bit sampled sound chunk header */
typedef struct {
    uint32_t V8_OneShotHiSamples;
    uint32_t V8_RepeatHiSamples;
    uint32_t V8_SamplesPerHiCycle;
    uint16_t V8_SamplesPerSec;
    uint8_t V8_CtOctave;
    uint8_t V8_Compression;
    uint32_t V8_Volume;
} Voice8_Header;

/* Possible values for V8_Compression */
#define V8_NONE                         /* No compression               */
#define V8_FIB_DELTA                    /* Fibonacci-Delta encoding     */

/*** EOF iff.h ***/
