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
#ifndef PVMATH_H_INCLUDED
#       define  PVMATH_H_INCLUDED       1

#define FLOAT_INF       1.0e38
#define PV_SQRT_2       1.41421356
#define DTOR(x)         ((3.141592653589/180.0)*(x))
#define RTOD(x)         ((180.0/3.141592653589)*(x))
#define isin(x)         sin(DTOR(x))
#define icos(x)         cos(DTOR(x))
#define itan(x)         tan(DTOR(x))
#define i_asin(x)       RTOD(asin(DTOR(x)))
#define i_acos(x)       RTOD(acos(DTOR(x)))
#define i_atan(x)       RTOD(atan(DTOR(x)))
#define i_atan2(x,y)    RTOD(atan2(x,y))

#define FSIGN(a)                (((a) < 0.0) ? -1 : 1)

#endif /* PVMATH_H_INCLUDED */

/*** EOF pvmath.h ***/
