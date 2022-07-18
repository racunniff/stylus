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
#define TY_NULL         0
#define TY_INT          1
#define TY_REAL         2
#define TY_BOOL         3
#define TY_NAME         4
#define TY_OP           5
#define TY_FILE         6
#define TY_MARK         7
#define TY_SAVE         8
#define TY_FONT         9
#define TY_ARRAY        10
#define TY_STRING       11
#define TY_DICT         12

/* Kludge to handle hex constants in TokenVar */
#define TY_HEX          13

#define ACC_LITERAL     0x80

#define ACC_MASK        0x03
#define ACC_UNLIMITED   0x03
#define ACC_READONLY    0x02
#define ACC_EXONLY      0x01
#define ACC_NONE        0x00

/* Attribute checking for types */
#define ATT_COMPOSITE   0x80
#define ATT_NUMERIC     0x40
#define ATT_STRING      0x20

extern unsigned char
    TypeAttrs[];

#define IS_COMPOSITE(t) (TypeAttrs[t] & ATT_COMPOSITE)
#define IS_NUMERIC(t)   (TypeAttrs[t] & ATT_NUMERIC)
#define IS_STRING(t)    (TypeAttrs[t] & ATT_STRING)

#define CAN_WRITE(a)    ((int)((a) & ACC_MASK) > ACC_READONLY)
#define CAN_READ(a)     ((int)((a) & ACC_MASK) > ACC_EXONLY)
#define CAN_EXEC(a)     ((int)((a) & ACC_MASK) > ACC_NONE)

typedef struct {
    unsigned short
        Seg,
        Offs;
} SegPtr;

typedef struct _var {
    unsigned char
        Type,                           /* One of TY_*, above */
        AccType;                        /* One of ACC_*, above */
    unsigned short
        NumElems;                       /* Number of elements in composite */
    union {
        long            IntVal;         /* TY_INT, TY_BOOL, TY_OP, TY_SAVE */
        float           FloatVal;       /* TY_REAL */
        char            *NameVal;       /* TY_NAME */
        void            *PtrVal;        /* TY_FILE, TY_FONT? */
        SegPtr          ArrVal;         /* TY_ARRAY, TY_DICT, TY_STRING */
    } Val;
} Var;  /* 8 bytes */


/*** EOF vars.h ***/
