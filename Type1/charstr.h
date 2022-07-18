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
/* Charstring opcode definitions */
#define OP_U0                   0
#define OP_HSTEM                1       /* y dy hstem */
#define OP_U2                   2
#define OP_VSTEM                3       /* x dx vstem */
#define OP_VMOVETO              4       /* dy vmoveto */
#define OP_RLINETO              5       /* dx dy rlineto */
#define OP_HLINETO              6       /* dx hlineto */
#define OP_VLINETO              7       /* dy vlineto */
#define OP_RRCURVETO            8       /* dx1 dy1 dx2 dy2 dx3 dy3 rrcurveto */
#define OP_CLOSEPATH            9       /* closepath */
#define OP_CALLSUBR             10      /* # callsubr */
#define OP_RETURN               11      /* return */
#define OP_ESCAPE               12      /* args escape cmd */
#define OP_HSBW                 13      /* sbx wx hsbw */
#define OP_ENDCHAR              14      /* endchar */
#define OP_U15                  15
#define OP_U16                  16
#define OP_U17                  17
#define OP_U18                  18
#define OP_U19                  19
#define OP_U20                  20
#define OP_RMOVETO              21      /* dx dy rmoveto */
#define OP_HMOVETO              22      /* dx hmoveto */
#define OP_U23                  23
#define OP_U24                  24
#define OP_U25                  25
#define OP_U26                  26
#define OP_U27                  27
#define OP_U28                  28
#define OP_U29                  29
#define OP_VHCURVETO            30      /* dy1 dx2 dy2 dx3 vhcurveto */
#define OP_HVCURVETO            31      /* dx1 dx2 dy2 dy3 hvcurveto */

/* OP_ESCAPE prefixed */
#define ESC_DOTSECTION          0       /* dotsection */
#define ESC_VSTEM3              1       /* x0 dx0 x1 dx1 x2 dx2 vstem3 */
#define ESC_HSTEM3              2       /* y0 dy0 y1 dy1 y2 dy2 hstem3 */
#define ESC_U3                  3
#define ESC_U4                  4
#define ESC_U5                  5
#define ESC_SEAC                6       /* asb adx ady bchar achar seac */
#define ESC_SBW                 7       /* sbx sby wx wy sbw */
#define ESC_U8                  8
#define ESC_U9                  9
#define ESC_U10                 10
#define ESC_U11                 11
#define ESC_DIV                 12      /* num1 num2 div quot */
#define ESC_13                  13
#define ESC_14                  13
#define ESC_15                  13
#define ESC_CALLOTHERSUBR       16      /* arg1 ... argn n # callothersubr */
#define ESC_POP                 17      /* pop */
#define ESC_18                  18
#define ESC_19                  19
#define ESC_20                  20
#define ESC_21                  21
#define ESC_22                  22
#define ESC_23                  23
#define ESC_24                  24
#define ESC_25                  25
#define ESC_26                  26
#define ESC_27                  27
#define ESC_28                  28
#define ESC_29                  29
#define ESC_30                  30
#define ESC_31                  31
#define ESC_32                  32
#define ESC_SETCURRENTPOINT     33      /* x y setcurrentpoint */
