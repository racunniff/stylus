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
	*								*
	*	fixmath.c - routines for doing trigonometry without	*
	*	using floating point.  The routines are:		*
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
	*			ranges from -FIXNUM_INF to FIXNUM_INF.	*
	*			Note that this result has been		*
	*			multiplied by MFACT.			*
	*			Returns -FIXNUM_INF or FIXNUM_INF on	*
	*			error.					*
	*			Accurate to 1 part in MFACT.		*
	*								*
	*		i_asin( value ) - returns the arcsine of	*
	*			value, in the range -90 to 90.		*
	*			Note that value should be multiplied	*
	*			by MFACT before passing it to i_asin().	*
	*			This is so i_asin(isin(angle)) == angle	*
	*			iff -90 <= angle <= 90.			*
	*			Returns FIXNUM_INF on error.		*
	*			Accurate to 1 part in 90.		*
	*								*
	*		i_acos( value ) - returns the arccosine of	*
	*			value, in the range 0 to 180.		*
	*			Note that value should be multiplied	*
	*			by MFACT before passing it to i_acos().	*
	*			This is so i_acos(icos(angle)) == angle	*
	*			iff 0 <= angle <= 180.			*
	*			Returns FIXNUM_INF on error.		*
	*			Accurate to 1 part in 90.		*
	*								*
	*		i_atan( value ) - returns the arctangent	*
	*			of value, in the range -90 to 90.	*
	*			Note that value should be		*
	*			multiplied by MFACT before passing	*
	*			it to i_atan().  This is so that	*
	*			i_atan( itan( angle ) ) == angle,	*
	*			iff -90 <= angle <= 90.			*
	*			Accurate to 1 part in 90.		*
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
	*			Returns FIXNUM_INF on error.		*
	*			Accurate to 1 part in 90.		*
	*								*
	*	Note that this code assumes 32-bit arithmetic.		*
	*								*
	*	Author:							*
	*		Ross Cunniff					*
	*		December 8, 1987				*
	*								*
	*								*
	\***************************************************************/

#ifdef FIXPT
#include "fixmath.h"		/* to get the definition of FIXNUM_INF	*/
#define FIXNUM_ERROR	1	/* 1 to check for overflow, 0 otherwise	*/

#include "table.h"		/* Get the sin and tan tables		*/

fixnum isin( fixnum a )
{
    register int
	angle;

    angle = FTOI( a );

    /* Normalize angle to 0-359 */
    while( angle < 0 )		angle += 360;
    angle = angle % 360;

    /* Look up the sin in the table */
    if( angle <= 90 ) {
	return sin_array[ angle ];
    }
    else if( angle <= 180 ) {
	return sin_array[ 180 - angle ];
    }
    else if( angle <= 270 ) {
	return -sin_array[ angle - 180 ];
    }
    else {
	return -sin_array[ 360 - angle ];
    }
}


fixnum icos( fixnum a )
{
    register fixnum
	angle;

    angle = FTOI( a );

    /* cos(x) = sin(x+90) */
    angle += 90;

    /* Normalize angle to 0-359 */
    while( angle < 0 )		angle += 360;
    angle = angle % 360;

    /* Look up the sin in the table */
    if( angle <= 90 ) {
	return sin_array[ angle ];
    }
    else if( angle <= 180 ) {
	return sin_array[ 180 - angle ];
    }
    else if( angle <= 270 ) {
	return -sin_array[ angle - 180 ];
    }
    else {
	return -sin_array[ 360 - angle ];
    }
}


fixnum itan( fixnum a )
{
    register fixnum
	angle;

    angle = FTOI( a );

    /* Normalize angle to -90..90 */
    while( angle < -90 )	angle += 180;
    while( angle > 90 )		angle -= 180;

    if( angle < 0 ) {
	return -tan_array[ -angle ];
    }
    else {
	return tan_array[ angle ];
    }
}


fixnum i_asin( fixnum value )
{
    register fixnum
	low, high, t;

#if FIXNUM_ERROR
    if( (value < -MFACT) || (value > MFACT) ) {
	return FIXNUM_INF;
    }
#endif

    if( value < 0 ) {
	value = -value;
	low = 0;	high = 90;
	while( 1 ) {
	    if( sin_array[ low ] == value )	return ITOF(-low);
	    if( sin_array[ high ]== value )	return ITOF(-high);
	    if( low >= high - 1 )		return ITOF(-low);

	    t = (low + high) >> 1;
	    if( sin_array[ t ] == value )	return ITOF(-t);
	    else if( sin_array[ t ] < value )	low = t;
	    else				high = t;
	}
    }
    else {
	low = 0;	high = 90;
	while( 1 ) {
	    if( sin_array[ low ] == value )	return ITOF(low);
	    if( sin_array[ high ]== value )	return ITOF(high);
	    if( low >= high - 1 )		return ITOF(low);

	    t = (low + high) >> 1;
	    if( sin_array[ t ] == value )	return ITOF(t);
	    else if( sin_array[ t ] < value )	low = t;
	    else				high = t;
	}
    }
}


fixnum i_acos( fixnum value )
{
    register fixnum
	low, high, t;

    /* acos( x ) = 90 - asin( x ) */

#if FIXNUM_ERROR
    if( (value < -MFACT) || (value > MFACT) ) {
	return FIXNUM_INF;
    }
#endif

    if( value < 0 ) {
	value = -value;
	low = 0;	high = 90;
	while( 1 ) {
	    if( sin_array[ low ] == value )	return ITOF(90 + low);
	    if( sin_array[ high ]== value )	return ITOF(90 + high);
	    if( low >= high - 1 )		return ITOF(90 + low);

	    t = (low + high) >> 1;
	    if( sin_array[ t ] == value )	return ITOF(90 + t);
	    else if( sin_array[ t ] < value )	low = t;
	    else				high = t;
	}
    }
    else {
	low = 0;	high = 90;
	while( 1 ) {
	    if( sin_array[ low ] == value )	return ITOF(90 - low);
	    if( sin_array[ high ]== value )	return ITOF(90 - high);
	    if( low >= high - 1 )		return ITOF(90 - low);

	    t = (low + high) >> 1;
	    if( sin_array[ t ] == value )	return ITOF(90 - t);
	    else if( sin_array[ t ] < value )	low = t;
	    else				high = t;
	}
    }
}


fixnum i_atan( fixnum value )
{
    register fixnum
	low, high, t;

    if( value < 0 ) {
	value = -value;
	low = 0;	high = 90;
	while( 1 ) {
	    if( tan_array[ low ] == value )	return ITOF(-low);
	    if( tan_array[ high ]== value )	return ITOF(-high);
	    if( low >= high - 1 )		return ITOF(-low);

	    t = (low + high) >> 1;
	    if( tan_array[ t ] == value )	return ITOF(-t);
	    else if( tan_array[ t ] < value )	low = t;
	    else				high = t;
	}
    }
    else {
	low = 0;	high = 90;
	while( 1 ) {
	    if( tan_array[ low ] == value )	return ITOF(low);
	    if( tan_array[ high ]== value )	return ITOF(high);
	    if( low >= high - 1 )		return ITOF(low);

	    t = (low + high) >> 1;
	    if( tan_array[ t ] == value )	return ITOF(t);
	    else if( tan_array[ t ] < value )	low = t;
	    else				high = t;
	}
    }
}


fixnum i_atan2( fixnum y, fixnum x )
{
    if( x == 0 ) {
	if( y < 0 )	return ITOF(-90);
	else		return ITOF(90);
    }
#if FIXNUM_ERROR
    else if( (y < -(FIXNUM_INF / MFACT)) || (y > (FIXNUM_INF / MFACT)) ) {
	register fixnum
	    t;
	
	/* Be a *LOT* less accurate, but don't overflow */
	t = y / x;
	if( (t < -(FIXNUM_INF / MFACT)) || (t > (FIXNUM_INF / MFACT)) ) {
	    return FIXNUM_INF;
	}
	else if( x < 0 ) {
	    return FADD( ITOF(180), i_atan( ITOF( t ) ) );
	}
	else {
	    return i_atan( ITOF( t ) );
	}
    }
#endif
    else if( x < 0 ) {
	return FADD( ITOF(180), i_atan( FDIV( y, x ) ) );
    }
    else {
	return i_atan( FDIV( y, x ) );
    }
}
#else
int
    __NotUsedInteger;
#endif

/*** EOF fixmath.c ***/
