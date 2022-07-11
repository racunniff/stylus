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
#ifndef	PVMATH_H_INCLUDED
#	define	PVMATH_H_INCLUDED	1

	/***************************************************************\
	*								*
	*	pvmath.h - definitions for routines that do		*
	*	fixed point arithmetic.  The routines are:		*
	*								*
	*		isin( angle ) - returns the sine of angle.	*
	*			Angle is in degrees; the result		*
	*			ranges from -MFACT to MFACT.		*
	*			Accurate to 1 part in MFACT.		*
	*								*
	*		icos( angle ) - returns the cosine of angle.	*
	*			Angle is in degrees; the result		*
	*			ranges from -MFACT to MFACT.		*
	*			Accurate to 1 part in MFACT.		*
	*								*
	*		itan( angle ) - returns the tangent of angle.	*
	*			Angle is in degrees; the result		*
	*			ranges from -ITRIG_INF to ITRIG_INF.	*
	*			Note that this result has been		*
	*			multiplied by MFACT.			*
	*			Returns -ITRIG_INF or ITRIG_INF on	*
	*			error.					*
	*			Accurate to 1 part in MFACT.		*
	*								*
	*		i_asin( value ) - returns the arcsine of	*
	*			value, in the range -90 to 90.		*
	*			Note that value should be multiplied	*
	*			by MFACT before passing it to i_asin().	*
	*			This is so i_asin(isin(angle)) == angle	*
	*			iff -90 <= angle <= 90.			*
	*			Accurate to 1 part in 90.		*
	*			Returns ITRIG_INF on error.		*
	*								*
	*		i_acos( value ) - returns the arccosine of	*
	*			value, in the range 0 to 180.		*
	*			Note that value should be multiplied	*
	*			by MFACT before passing it to i_acos().	*
	*			This is so i_acos(icos(angle)) == angle	*
	*			iff 0 <= angle <= 180.			*
	*			Accurate to 1 part in 90.		*
	*			Returns ITRIG_INF on error.		*
	*								*
	*		i_atan( value ) - returns the arctangent	*
	*			of value, in the range -90 to 90.	*
	*			Note that value should be		*
	*			multiplied by MFACT before passing	*
	*			it to i_atan().  This is so that	*
	*			i_atan( itan( angle ) ) == angle,	*
	*			iff -90 <= angle <= 90.			*
	*			Accurate to 1 part in 90.		*
	*			Returns ITRIG_INF on error.		*
	*								*
	*		i_atan2( y, x ) - returns the arctangent of	*
	*			y/x in the range -90 to 270, using	*
	*			the signs of both arguments to		*
	*			determine the quadrant of the return	*
	*			value.  y and x should not be		*
	*			multiplied by MFACT, since this		*
	*			multiplication will occur on both	*
	*			the numerator and denominator and	*
	*			will get cancelled out anyway.		*
	*			Accurate to 1 part in 90.		*
	*			Returns ITRIG_INF on error.		*
	*								*
	*	Author:							*
	*		Ross Cunniff					*
	*		December 8, 1987				*
	*								*
	*								*
	\***************************************************************/

#if 0 //def F881
#	include <m68881.h>
#endif

/* The following is the typedef for the values and angles.  It should
   be long for best accuracy. */

typedef float fixnum;	/* until it goes away... */
typedef float PVFLOAT;	/* until it too goes away... */

#define FLOAT_INF	1.0e38
#define DTOR(x)		((3.141592653589/180.0)*(x))
#define RTOD(x)		((180.0/3.141592653589)*(x))
#define isin(x)		sin(DTOR(x))
#define icos(x)		cos(DTOR(x))
#define itan(x)		tan(DTOR(x))
#define i_asin(x)	RTOD(asin(DTOR(x)))
#define i_acos(x)	RTOD(acos(DTOR(x)))
#define i_atan(x)	RTOD(atan(DTOR(x)))
#define i_atan2(x,y)	RTOD(atan2(x,y))

/* The following are some macros for fixed-point math */
/* Keep these until they're fully purged */
#define		ITOF(n)		((float)(n))
#define		FTOI(n)		((int)((n) + (((n) < 0) ? -0.5 : 0.5)))
#define		DTOF(n)		(n)
#define		FTOD(n)		(n)
#define		FADD(a,b)	((a) + (b))
#define		FSUB(a,b)	((a) - (b))
#define		FMUL(a,b)	((a) * (b))
#define		FDIV(a,b)	((a) / (b))
#define		FABS(a)		(((a) < 0.0)?-(a):(a))

#define FSIGN(a)		(((a) < 0.0) ? -1 : 1)

#endif /* PVMATH_H_INCLUDED */

/*** EOF pvmath.h ***/
