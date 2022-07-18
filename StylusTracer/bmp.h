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
struct BMFileHeader {
    unsigned short
        ID;                     /* Always "BM" */
    unsigned long
        FileSize;               /* Size of entire file */
    unsigned short
        Reserved1,              /* Always 0 */
        Reserved2;              /* Always 0 */
    unsigned long
        BitOffset;              /* Offset to beginning of bitmap */
};

struct BMInfoHeader {
    unsigned long
        StructSize,             /* Size of this structure */
        ImageWidth,             /* Width of image */
        ImageHeight;            /* Height of image */
    unsigned short
        ImagePlanes,            /* Number of planes (usually 1...) */
        BitsPerPixel;           /* 1, 4, 8, or 24 */
    unsigned long
        Compression,            /* Set to 0 for now... */
        ImageSize,              /* Total size of the bitmap, bytes */
        XPPM, YPPM,             /* Pixels Per Meter */
        ColorsUsed,             /* Size of colormap */
        ImportantColors;        /* Number of important colors (?)... */
};
