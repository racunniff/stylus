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
#define IMG_BILEVEL     0       /* Bi-level image; 0 = black, 1 = white */
#define IMG_CMAP        1       /* Lookup in 256-element color table */
#define IMG_MONO        2       /* Monochrome image; 0 = black, 255 = white */
#define IMG_RGB         3       /* Direct 24-bit color */
/*#define       IMG_YBR         4*/     /* Y Cb Cr color */
#define IMG_UNDEF       255     /* Undefined image type */

#define BG_CUSTOM       0       /* Background is custom color */
#define BG_DARKEST      1       /* Background is darkest color */
#define BG_BRIGHTEST    2       /* Background is brightest color */
#define BG_MOST         3       /* Background is most color */
#define BG_NONE         4       /* No background color... */

#define IS_CONT(t)      ((t) >= IMG_MONO)
#define IS_TRUE(t)      ((t) >= IMG_RGB)

typedef struct {
    unsigned short
        Width, Height,          /* Size of image */
        XDPI, YDPI,             /* Aspect ratio of image */
        CmapSize;               /* For IMG_CMAP only */
    unsigned char
        ImageType,              /* One of IMG_*, above */
        BGType,                 /* One of BG_*, above */
        Enable0, Enable1, Enable2, /* Whether each channel is enabled */
        Background,             /* Background color index */
        Background1, Background2, /* Background for RGB images */
        Modified,               /* Has it been changed? */
        *ColorMap;              /* For IMG_CMAP only */
    void
        *Data0,                 /* Red, Cb, Hue, Indexes, or Greyscale */
        *Data1,                 /* Green or Cb or Sat */
        *Data2;                 /* Blue or Cr or Lum */
} Image;

/* Input handlers for reading images */
typedef struct {
    void
        *(*OpenImage)( char *, Image * );
    long
        (*ReadImage)( void *, Image * );
    void
        (*CloseImage)( void * );
} InputHandler;

#define RGB_TO_I(r,g,b) ((77L*(long)r + 150L*(long)g + 28L*(long)b) / 255L)

#define GETBIT(r,i)     ((r[i/8] & (0x80>>(i%8)))?1:0)
#define SETBIT(r,i)     r[i/8] |= 0x80>>(i%8)
#define CLRBIT(r,i)     r[i/8] &= ~(0x80>>(i%8))


/*** EOF image.h ***/
