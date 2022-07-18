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
/* Support for TIFF class B, G, P, and R files */
/* Ross Cunniff, Stylus, Inc., March 25, 1992 */

#define USE_STDIO

#ifdef USE_STDIO
#       include <stdio.h>
        typedef FILE *FD;
#       define  OPEN(f)         fopen((f),"r")
#       define  FCLOSE(fd)      fclose(fd)
#       define  ISBAD(fd)       (!(fd))
#       define  SEEK(fd,p)      (fseek((fd),(p),0) >= 0)
#       define  TELL(fd)        ftell((fd))
#       define  READ(fd,b,n)    (fread((b),(n),1,(fd))==1)
#       define  GETC(fd,c)      (((c) = getc(fd)) >= 0)
#       define  BADFILE         0
#else
#       include <sys/types.h>
#       include <sys/fcntl.h>
        typedef long FD;
#       define  OPEN(f)         open((f),O_RDONLY)
#       define  FCLOSE(fd)      close(fd)
#       define  ISBAD(fd)       ((fd) < 0)
#       define  SEEK(fd,p)      (lseek((fd),(p),0) >= 0)
#       define  TELL(fd)        (lseek((fd),0,1))
#       define  READ(fd,b,n)    (read((fd),(b),(n))==(n))
        /* TBD: VERY VERY inefficient */
#       define  GETC(fd,c)      (read((fd),sizeof(c)-1+(char *)&(c),1)==1)
#       define  BADFILE         -1
#endif

/* The version number of a TIFF file */
/* This is constant; that means that the magic number for a TIFF file is */
/* one of 0x4D4D002A or 0x49492A00 */
#define TIFF_VERSION            42

/* Tiff tags I'm interested in */
#define TIFF_BITSPERSAMPLE      258
#define TIFF_COLORMAP           320
#define TIFF_COMPRESSION        259
#define         TIFF_COMP_NONE          1
#define         TIFF_COMP_FAX1D         2
#define         TIFF_COMP_FAX3          3       /* Not supported */
#define         TIFF_COMP_FAX4          4       /* Not supported */
#define         TIFF_COMP_LZW           5
#define         TIFF_COMP_NEXT          32766   /* Not supported? */
#define         TIFF_COMP_FAX1DW        32771   /* Not supported? */
#define         TIFF_COMP_RLE           32773
#define         TIFF_COMP_THUNDER       32809   /* Not supported? */
#define         TIFF_COMP_PICIO         32900   /* Not supported? */
#define         TIFF_COMP_SGI           32901   /* Not supported? */
#define TIFF_PREDICTOR          317
#define         TIFF_PRED_NONE          1       /* No predictor */
#define         TIFF_PRED_DIFF          2       /* Horizontal differencing */
#define TIFF_IMAGELENGTH        257
#define TIFF_IMAGEWIDTH         256
#define TIFF_PHOTOMETRIC        262
#define         TIFF_PHOTO_WB           0
#define         TIFF_PHOTO_BW           1
#define         TIFF_PHOTO_RGB          2
#define         TIFF_PHOTO_CMAP         3
#define TIFF_PLANARCONFIG       284
#define         TIFF_PLANE_CONTIG       1
#define         TIFF_PLANE_SEP          2
#define TIFF_UNITS              296
#define         TIFF_UNIT_NONE          1
#define         TIFF_UNIT_INCH          2
#define         TIFF_UNIT_CM            3
#define TIFF_ROWSPERSTRIP       278
#define TIFF_SAMPLESPERPIXEL    277
#define TIFF_STRIPBYTECOUNTS    279
#define TIFF_STRIPOFFSETS       273
#define TIFF_XRESOLUTION        282
#define TIFF_YRESOLUTION        283
#define TIFF_ORIENTATION        274
#define         TIFF_ORIENT_UL          1
#define         TIFF_ORIENT_UR          2
#define         TIFF_ORIENT_BL          3
#define         TIFF_ORIENT_BR          4
#define         TIFF_ORIENT_LU          5
#define         TIFF_ORIENT_RU          6
#define         TIFF_ORIENT_LB          7
#define         TIFF_ORIENT_RB          8

/* TIFF types */
#define TIFF_BYTE       1
#define TIFF_ASCII      2
#define TIFF_SHORT      3
#define TIFF_LONG       4
#define TIFF_RATIONAL   5

/* Structure storing all of the interesting info in the first directory */
struct TIFFdir {
    unsigned short
        Debugging,              /* Are we debugging this TIFF? */
        NeedSwab,               /* Do we need to swab fields? */
        Compression,            /* One of TIFF_COMP_* */
        BitsPerSamp[4],         /* 1 through 8 */
        SampPerPix,             /* 1 for B, G, and C; 3 for R */
        Photometric,            /* One of TIFF_PHOTO_* */
        PlanarConfig,           /* One of TIFF_PLANE_* */
        NumStrips,              /* Calculated from Height and RowsPerStrip */
        Units,                  /* One of TIFF_UNIT_* */
        Orientation,            /* One of TIFF_ORIENT_* */
        NumColor,               /* Size of the colormaps */
        Predictor;              /* LZW predictor */
    long
        Width, Height,          /* Size of the image */
        RowsPerStrip,
        XRes[2], YRes[2];       /* Resolution */
    unsigned short
        *Red, *Green, *Blue;    /* Colormap */
    long
        *StripOffs,             /* List of file seeks */
        *StripCounts;           /* Size of each strip */
    FD
        File;                   /* I/O unit */
};

struct TIFFdirent {
    unsigned short
        Tag, Type;
    long
        Count, Offset;
};

/* TIFF functions */
extern int TIFF_UnSep(struct TIFFdir *,unsigned char *,int,long,void *,int);
extern int TIFF_UnContig(struct TIFFdir *,unsigned char *,long,int,Image *,int);
extern int TIFF_SepLZW( int, struct TIFFdir *, Image * );
extern int TIFF_ContLZW( struct TIFFdir *Tiff, Image *Img );
extern int TIFF_SepFax( int, struct TIFFdir *, Image * );
extern int TIFF_ContFax( struct TIFFdir *Tiff, Image *Img );

/*** EOF tiff.h ***/
