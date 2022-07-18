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
#define MAXPATH 1550
#define MAXDASH 11

#define P_MOVETO        1
#define P_LINETO        2
#define P_CURVETO       3
#define P_CLOSEPATH     4

typedef struct {
    float
        CTM[6],                 /* Current transformation matrix */
        ICTM[6],                /* Inverse of current transformation matrix */
        X, Y,                   /* Current point */
        CC, CM, CY, CK,         /* Current color */
        LineWidth,              /* Width of a line */
        *Path,                  /* Current path */
        Dash[MAXDASH];          /* Current dash pattern */
    char
        *Indicators;            /* List of moveto/lineto/curveto/closepath */
    short
        PathBot,                /* Where to reset path beginning */
        NumPath,                /* Number of path components */
        MaxPath;                /* Max # of path components */
    SegPtr
        CurrFont;               /* From setfont */
    unsigned char
        ICTM_Valid,             /* Is the ICTM valid? */
        NumDash,                /* Number of elements in the dash pattern */
        LineJoin,               /* Line join type */
        PathMod,                /* Was the path modified since the last fill?*/
        Clipped;                /* Are we clipped to a non-square path? */
} GState;
