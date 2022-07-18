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
        *       font.h - header file for font file management.          *
        *                                                               *
        *       History:                                                *
        *                                                               *
        *       12/17/87        Version 1.0     Ross Cunniff            *
        *                                                               *
        \***************************************************************/

typedef struct {
    char
        FontName[256];          /* The name of this font                */
    float
        FontWidth,              /* The average width of this font       */
        FontTop,                /* Top line of the font                 */
        FontBot;                /* Bottom line of the font              */
    long
        FontID,                 /* Used for downloading                 */
        IsType1,                /* Was it a Type 1 font?                */
        StdEncoding;            /* Standard encoding in effect?         */
} FontHeader;


typedef struct {
    short
        NumPoints;              /* The number of move/draws             */
    float
        Width,                  /* Width of the individual char         */
        *Points;                /* The actual data                      */
} FontData;


typedef struct {
    FontHeader
        Desc;                   /* The description of this font         */
    FontData
        Data[ 224 ];            /* ASCII characters 32 - 256, inclusive */
} Font;

/*** EOF font.h ***/
