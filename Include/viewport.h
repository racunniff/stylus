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
        *       viewport.h - types and constants for the viewport       *
        *       package.                                                *
        *                                                               *
        *       History:                                                *
        *                                                               *
        *       12/22/87        Version 1.0     Ross Cunniff            *
        *                                                               *
        \***************************************************************/

#ifndef INT_TYPES_DEFINED
        /* Basic integer types */
        typedef char    int8;
        typedef short   int16;
        typedef long    int32;

#       define INT_TYPES_DEFINED        1

#endif

/* Indicator for vp_bez */
#define         F_IND   0xFFFFFFFFL
#define IND_SPLINE      0x0001
#define IND_MOVETO      0x0002

/* Convenience macros for playing with indicator points... */
#define GET_IND(p,i)    (((long *)(p))[2*(i)] == F_IND)
#define GET_FLG(p,i)     ((long *)(p))[2*(i)+1]
#define SET_IND(p,i)    (((long *)(p))[2*(i)] = F_IND)
#define SET_FLG(p,i,f)  (((long *)(p))[2*(i)+1] = (f))
#define ADD_FLG(p,i,f)  (((long *)(p))[2*(i)+1] |= (f))
#define CLR_FLG(p,i,f)  (((long *)(p))[2*(i)+1] &= ~(f))

/*** EOF viewport.h ***/
