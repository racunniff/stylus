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
enum
    Opcodes {
        /* Stack operators */
        OP_POP = 1,
        OP_EXCH,
        OP_DUP,
        OP_COPY,
        OP_INDEX,
        OP_ROLL,
        OP_CLEAR,
        OP_COUNT,
        OP_MARK,
        OP_CLEARTOMARK,
        OP_COUNTTOMARK,

        /* Math operators */
        OP_ADD,
        OP_DIV,
        OP_IDIV,
        OP_MOD,
        OP_MUL,
        OP_SUB,
        OP_ABS,
        OP_NEG,
        OP_CEILING,
        OP_FLOOR,
        OP_ROUND,
        OP_TRUNCATE,
        OP_SQRT,
        OP_ATAN,
        OP_COS,
        OP_SIN,
        OP_EXP,
        OP_LN,
        OP_LOG,
        OP_RAND,
        OP_SRAND,
        OP_RRAND,

        /* Array operators */
        OP_ARRAY,
        OP_ENDMARK,
        OP_LENGTH,
        OP_GET,
        OP_PUT,
        OP_GETINTERVAL,
        OP_PUTINTERVAL,
        OP_ALOAD,
        OP_ASTORE,
        OP_FORALL,

        /* Dictionary operators */
        OP_DICT,
        OP_MAXLENGTH,
        OP_BEGIN,
        OP_END,
        OP_DEF,
        OP_LOAD,
        OP_STORE,
        OP_KNOWN,
        OP_WHERE,
        /* TBD: Are dictionary names variables or operators? */
        OP_CURRENTDICT,
        OP_COUNTDICTSTACK,
        OP_DICTSTACK,

        /* String operators */
        OP_STRING,
        OP_ANCHORSEARCH,
        OP_SEARCH,
        OP_TOKEN,

        /* Relational, boolean, and bitwise operators */
        OP_EQ,
        OP_NE,
        OP_GE,
        OP_GT,
        OP_LE,
        OP_LT,
        OP_AND,
        OP_NOT,
        OP_OR,
        OP_XOR,
        /* TBD: Are true and false operators or variables? */
        OP_BITSHIFT,

        /* Control operators */
        OP_EXEC,
        OP_EEXEC,
        OP_IF,
        OP_IFELSE,
        OP_FOR,
        OP_REPEAT,
        OP_LOOP,
        OP_EXIT,
        OP_STOP,
        OP_STOPPED,
        OP_COUNTEXECSTACK,
        OP_EXECSTACK,
        OP_QUIT,
        OP_START,

        /* Type, attribute, and conversion operators */
        OP_TYPE,
        OP_CVLIT,
        OP_CVX,
        OP_XCHECK,
        OP_EXECUTEONLY,
        OP_NOACCESS,
        OP_READONLY,
        OP_RCHECK,
        OP_WCHECK,
        OP_CVI,
        OP_CVN,
        OP_CVR,
        OP_CVRS,
        OP_CVS,

        /* File operators */
        OP_FILE,
        OP_CLOSEFILE,
        OP_READ,
        OP_WRITE,
        OP_READHEXSTRING,
        OP_WRITEHEXSTRING,
        OP_READSTRING,
        OP_WRITESTRING,
        OP_READLINE,
        OP_BYTESAVAILABLE,
        OP_FLUSH,
        OP_FLUSHFILE,
        OP_RESETFILE,
        OP_STATUS,
        OP_RUN,
        OP_CURRENTFILE,
        OP_PRINT,
        OP_EQUALS,
        OP_STACK,
        OP_EQUALSEQUALS,
        OP_PSTACK,
        OP_PROMPT,
        OP_ECHO,

        /* Virtual memory operators */
        OP_SAVE,
        OP_RESTORE,
        OP_VMSTATUS,

        /* Misc operators */
        OP_BIND,
        /* TBD: Is NULL a procedure or a variable? */
        OP_USERTIME,
        OP_VERSION,

        /* Graphics operators */
        OP_GSAVE,
        OP_GRESTORE,
        OP_GRESTOREALL,
        OP_INITGRAPHICS,
        OP_SETLINEWIDTH,
        OP_CURRENTLINEWIDTH,
        OP_SETLINECAP,
        OP_CURRENTLINECAP,
        OP_SETLINEJOIN,
        OP_CURRENTLINEJOIN,
        OP_SETMITERLIMIT,
        OP_CURRENTMITERLIMIT,
        OP_SETDASH,
        OP_CURRENTDASH,
        OP_SETFLAT,
        OP_CURRENTFLAT,
        OP_SETGRAY,
        OP_CURRENTGRAY,
        OP_SETHSBCOLOR,
        OP_CURRENTHSBCOLOR,
        OP_SETRGBCOLOR,
        OP_CURRENTRGBCOLOR,
        OP_SETSCREEN,
        OP_CURRENTSCREEN,
        OP_SETTRANSFER,
        OP_CURRENTTRANSFER,

        /* Coordinate system and matrix operators */
        OP_MATRIX,
        OP_INITMATRIX,
        OP_IDENTMATRIX,
        OP_DEFAULTMATRIX,
        OP_CURRENTMATRIX,
        OP_SETMATRIX,
        OP_TRANSLATE,
        OP_SCALE,
        OP_ROTATE,
        OP_CONCAT,
        OP_CONCATMATRIX,
        OP_TRANSFORM,
        OP_DTRANSFORM,
        OP_ITRANSFORM,
        OP_IDTRANSFORM,
        OP_INVERTMATRIX,

        /* Path construction  operators */
        OP_NEWPATH,
        OP_CURRENTPOINT,
        OP_MOVETO,
        OP_RMOVETO,
        OP_LINETO,
        OP_RLINETO,
        OP_ARC,
        OP_ARCN,
        OP_ARCTO,
        OP_CURVETO,
        OP_RCURVETO,
        OP_CLOSEPATH,
        OP_FLATTENPATH,
        OP_REVERSEPATH,
        OP_STROKEPATH,
        OP_CHARPATH,
        OP_CLIPPATH,
        OP_PATHBBOX,
        OP_PATHFORALL,
        OP_INITCLIP,
        OP_CLIP,
        OP_EOCLIP,

        /* Painting operators */
        OP_ERASEPAGE,
        OP_FILL,
        OP_EOFILL,
        OP_STROKE,
        OP_IMAGE,
        OP_IMAGEMASK,

        /* Device setup and output operators */
        OP_SHOWPAGE,
        OP_COPYPAGE,
        OP_BANDDEVICE,
        OP_FRAMEDEVICE,
        OP_NULLDEVICE,
        OP_RENDERBANDS,

        /* Character and font operators */
        OP_DEFINEFONT,
        OP_FINDFONT,
        OP_SCALEFONT,
        OP_MAKEFONT,
        OP_SETFONT,
        OP_CURRENTFONT,
        OP_SHOW,
        OP_ASHOW,
        OP_WIDTHSHOW,
        OP_AWIDTHSHOW,
        OP_KSHOW,
        OP_STRINGWIDTH,
        /* TBD: Are FontDirectory and StandardEncoding procedures or vars? */

        /* Font cache operators */
        OP_CACHESTATUS,
        OP_SETCACHEDEVICE,
        OP_SETCHARWIDTH,
        OP_SETCACHELIMIT,

        /* Color PostScript operators */
        OP_COLORIMAGE,
        OP_SETCOLORSCREEN,
        OP_CURRENTCOLORSCREEN,
        OP_SETCOLORTRANSFER,
        OP_CURRENTCOLORTRANSFER,
        OP_SETBLACKGENERATION,
        OP_CURRENTBLACKGENERATION,
        OP_SETUNDERCOLORREMOVAL,
        OP_CURRENTUNDERCOLORREMOVAL,
        OP_SETCMYKCOLOR,
        OP_CURRENTCMYKCOLOR,

        /* Place holder */
        OP_END_OP
    };

extern struct _op {
    char
        *OpName;
    int
        (*OpRout)( int Op );
    int
        NumArgs;
} OpTable[];

/*** EOF opcodes.h ***/
