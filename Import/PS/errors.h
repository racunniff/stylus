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
    Errors {
        E_SUCCESS,
        E_INTERNAL,
        E_DICTFULL,
        E_DICTSTACKOVERFLOW,
        E_DICTSTACKUNDERFLOW,
        E_EXECSTACKOVERFLOW,
        E_INTERRUPT,
        E_INVALIDACCESS,
        E_INVALIDEXIT,
        E_INVALIDFILEACCESS,
        E_INVALIDFONT,
        E_INVALIDRESTORE,
        E_IOERROR,
        E_LIMITCHECK,
        E_NOCURRENTPOINT,
        E_RANGECHECK,
        E_STACKOVERFLOW,
        E_STACKUNDERFLOW,
        E_SYNTAXERROR,
        E_TIMEOUT,
        E_TYPECHECK,
        E_UNDEFINED,
        E_UNDEFINEDFILENAME,
        E_UNDEFINEDRESULT,
        E_UNMATCHEDMARK,
        E_UNREGISTERED,
        E_VMERROR
    };

extern char
    *ErrNames[];

/*** EOF errors.h ***/
