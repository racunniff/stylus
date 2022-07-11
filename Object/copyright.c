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
#define	VERSION	"3.2"
#define	VVERS	"5.00"
#define	VERDATE	"(10.07.22)"	/* (D.M.Y) */
#define	COPYRIGHT "Copyright \251 1989-2022 by FKA Stylus, Inc."

#ifdef DEMO_COPY
#	define	DEMOSTR	" (DEMO)"
#else
#	define	DEMOSTR	""
#endif

#ifdef FIXPT
#  ifdef F020
#	define	PROGNAME	"ProVector_020"
#  else
#	define	PROGNAME	"ProVector"
#  endif
#else
#  ifdef FFP
#	define	PROGNAME	"ProVector_FFP"
#  endif
#  ifdef F881
#	define	PROGNAME	"ProVector_881"
#  endif
#endif

char
    WhatString[] = "$VER: " PROGNAME DEMOSTR " " VVERS " " VERDATE,
    Copyright[] = PROGNAME DEMOSTR " " VERSION " " COPYRIGHT;
