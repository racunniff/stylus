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
#include "globals.h"
#include "dr2d.h"

/*#define	D_SQUARED*/

typedef float fixnum;
#define	ITOF(a)		((float)a)
#define	DTOF(a)		(a)
#define	FMUL(a,b)	((a)*(b))
#define	FDIV(a,b)	((a)/(b))
#define	FTOD(a)		(a)
#define	i_atan2		atan2

extern jmp_buf
    ErrorLoc;

static fixnum
    *Res,
    MIN_SIZE,
    MIN_2,
    FUZZ;
static int
    NumRes,
    ResAlloc;

/* Forward declarations */
static void
    InitialGuess(	fixnum, fixnum,
			fixnum, fixnum,
			fixnum, fixnum,
			fixnum, fixnum,
			fixnum *, fixnum *,
			fixnum *, fixnum *	);
static int
    Correct(	fixnum *, fixnum *, int, int,
		fixnum, fixnum,
		fixnum, fixnum, int * );

static fixnum
    Mypot( fixnum, fixnum, fixnum, fixnum );
static void
    FitBez( fixnum *, int );
static int
    CheckLine( fixnum *, int, fixnum );

static void AddInd( void )
{
    fixnum
	*Temp;

    if( NumRes >= ResAlloc ) {
	if( ResAlloc ) {
	    ResAlloc *= 2;
	    Temp = nalloc( ResAlloc * 2 * sizeof(fixnum) );
	    if( Temp ) {
		memcpy( Temp, Res, 2*NumRes*sizeof(fixnum) );
		nfree( Res );
	    }
	    Res = Temp;
	}
	else {
	    ResAlloc = 16;
	    Res = nalloc( ResAlloc * 2 * sizeof(FLOAT) );
	}
    }

    if( Res ) {
	((long *)Res)[2*NumRes] = DR2D_IND;
	((long *)Res)[2*NumRes+1] = DR2D_SPLINE;
	NumRes++;
    }
    else {
	Error( "AddInd: no mem", "OK" );
	longjmp( ErrorLoc, 1 );
    }
}


static void AddOnePt( fixnum X, fixnum Y )
{
    fixnum
	*Temp;

    if( NumRes >= ResAlloc ) {
	if( ResAlloc ) {
	    ResAlloc *= 2;
	    Temp = nalloc( ResAlloc * 2 * sizeof(fixnum) );
	    if( Temp ) {
		memcpy( Temp, Res, 2*NumRes*sizeof(fixnum) );
		nfree( Res );
	    }
	    Res = Temp;
	}
	else {
	    ResAlloc = 16;
	    Res = nalloc( ResAlloc * 2 * sizeof(FLOAT) );
	}
    }

    if( Res ) {
	if( !NumRes || (Res[2*NumRes-2] != X) || (Res[2*NumRes-1] != Y) ) {
	    Res[2*NumRes] = X;
	    Res[2*NumRes+1] = Y;
	    NumRes++;
	}
    }
    else {
	Error( "AddOnePt: no mem", "OK" );
	longjmp( ErrorLoc, 1 );
    }
}


int FitCurve( fixnum *Poly, fixnum **DPoints, int N, int Closed )
{
    fixnum
	Break, Ang, PrevAng, CurrAng;
    int
	i, p0;

    MIN_SIZE = CurveFit;
    MIN_2 = FMUL(CurveFit,CurveFit);
    FUZZ = CurveFit / 2;
    if( FUZZ == ITOF(0) ) {
	return -1;
    }

    NumRes = ResAlloc = 0;
    Res = 0;
    CurrAng = i_atan2( Poly[3]-Poly[1], Poly[2]-Poly[0] );
    Break = ITOF(BreakAngle);
    for( i = 2, p0 = 0; i < N; i++ ) {
	PrevAng = CurrAng;
	CurrAng = i_atan2( Poly[2*i+1]-Poly[2*i-1], Poly[2*i]-Poly[2*i-2] );
	Ang = CurrAng - PrevAng;
	if( Ang > ITOF(180) ) {
	    Ang = ITOF(360) - Ang;
	}
	else if( Ang < ITOF(-180) ) {
	    Ang = ITOF(360) + Ang;
	}
	if( Ang < 0 )	Ang = -Ang;
	if( Ang >= Break ) {
	    if( ((i - p0) > 2) && !CheckLine( Poly + 2*p0, i-p0, LineFit ) ) {
		/* Try to fit beziers to it */
		FitBez( Poly + 2*p0, i-p0 );
	    }
	    else {
		/* Just add a point */
		if( !NumRes ) {
		    AddOnePt( Poly[0], Poly[1] );
		}
		AddOnePt( Poly[2*i-2], Poly[2*i-1] );
	    }
	    p0 = i - 1;
	}
    }

    if( ((N - p0) > 2) && !CheckLine( Poly + 2*p0, N-p0, LineFit ) ) {
	FitBez( Poly + 2*p0, N-p0 );
    }
    else {
	if( !NumRes ) {
	    AddOnePt( Poly[0], Poly[1] );
	}
	AddOnePt( Poly[2*N-2], Poly[2*N-1] );
    }
    *DPoints = Res;
    return NumRes;
}


static void GetParam(	fixnum *Poly, int start, int end,
			fixnum *Where, fixnum t,
			fixnum *tx, fixnum *ty )
{
    int
	i;
    fixnum
	x0, y0, x1, y1,
	d, x;

    d = Where[end] - Where[start];
    t = FMUL(t,d);
    for( i = start; i <= end; i++ ) {
	x = Where[i] - Where[start];
	if( x >= t )	break;
    }
    if( i == start ) {
	*tx = Poly[2*start];
	*ty = Poly[2*start+1];
    }
    else if( i > end ) {
	*tx = Poly[2*end];
	*ty = Poly[2*end+1];
    }
    else if( x <= t ) {
	*tx = Poly[2*i];
	*ty = Poly[2*i+1];
    }
    else {
	x0 = Poly[2*i-2];
	y0 = Poly[2*i-1];
	x1 = Poly[2*i  ];
	y1 = Poly[2*i+1];
	x = Where[i-1] - Where[start];
	d = Where[i] - Where[start];
	x = FDIV(t-x,d-x);
	*tx = FMUL(x0,ITOF(1)-x) + FMUL(x1,x);
	*ty = FMUL(y0,ITOF(1)-x) + FMUL(y1,x);
    }
}


static void FitBez( fixnum *Poly, int N )
{
    fixnum
	c2x, c2y, c3x, c3y,
	d2x, d2y, d3x, d3y,
	clen,
	*Where;
    int
	p0, p100,
	i, maxpt;

    Where = nalloc( N * sizeof(fixnum) );
    if( !Where ) {
	Error( "FitBez: no mem", "OK" );
	longjmp( ErrorLoc, 1 );
    }

    for( i = 0, clen = 0; i < (N-1); i++ ) {
	Where[i] = clen;
	clen += Mypot(	Poly[2*i],	Poly[2*i+1],
			Poly[2*i+2],	Poly[2*i+3] );
    }
    Where[N-1] = clen;

    p0 = 0;		p100 = N - 1;

    while( p0 < (N - 1) ) {
	/* See if there are too few points to contemplate... */
	switch( p100 - p0 ) {
	case 1 :
	    AddOnePt( Poly[2*p0], Poly[2*p0+1] );
	    /* FALLTHROUGH */
	case 0 :
	    p0 = p100;	p100 = N - 1;
	    continue;

	default :
	    GetParam( Poly, p0, p100, Where, DTOF(0.3333), &d2x, &d2y );
	    GetParam( Poly, p0, p100, Where, DTOF(0.6667), &d3x, &d3y );

	    InitialGuess(	Poly[2*p0],	Poly[2*p0+1],
				d2x, d2y, d3x, d3y,
				Poly[2*p100],	Poly[2*p100+1],
				&c2x, &c2y, &c3x, &c3y );
	    break;
	}

	if( Correct( Poly, Where, p0, p100, c2x, c2y, c3x, c3y, &maxpt ) ) {
	    /* This guess is close enough */
	    AddInd();
	    AddOnePt( Poly[2*p0], Poly[2*p0+1] );
	    AddOnePt( c2x, c2y );
	    AddOnePt( c3x, c3y );
	    AddOnePt( Poly[2*p100], Poly[2*p100+1] );
	    p0 = p100;	p100 = N - 1;
	}
	else {
	    /* Not good enough; subdivide and try again */
	    p100 = maxpt;
	}
    }

    AddOnePt( Poly[2*N-2], Poly[2*N-1] );
    nfree( Where );
}


static void InitialGuess(	fixnum p1x, fixnum p1y,
				fixnum p2x, fixnum p2y,
				fixnum p3x, fixnum p3y,
				fixnum p4x, fixnum p4y,
				fixnum *c2x, fixnum *c2y,
				fixnum *c3x, fixnum *c3y )
{
    fixnum
	x1x, x1y, x2x, x2y;

    if( (p2x == p3x) && (p2y == p3y) ) {
	/* Calculate a quadratic */
	x1x = 2 * p2x - (p1x + p4x) / 2;
	x1y = 2 * p2y - (p1y + p4y) / 2;

	/* Convert it to a cubic */
	*c2x = (2*x1x + p1x) / 3;
	*c2y = (2*x1y + p1y) / 3;
	*c3x = (2*x1x + p4x) / 3;
	*c3y = (2*x1y + p4y) / 3;
    }
    else {
	/* Assume we are at 1/3 and 2/3 */
	x1x = 27*p3x - p1x - 8*p4x;		x1y = 27*p3y - p1y - 8*p4y;
	x2x = 27*p2x - 8*p1x - p4x;		x2y = 27*p2y - 8*p1y - p4y;

	*c2x = x2x / 9 - x1x / 18;		*c2y = x2y / 9 - x1y / 18;
	*c3x = x1x / 9 - x2x / 18;		*c3y = x1y / 9 - x2y / 18;
    }
}


static int Correct(	fixnum *Poly, fixnum *Lengths,
			int p0, int p3,
			fixnum c2x, fixnum c2y,
			fixnum c3x, fixnum c3y,
			int *maxpt )
{
    int
	i, max;
    fixnum
	t0, t1, len, t,
	p00t_x, p00t_y, p0t1_x, p0t1_y,
	pt11_x, pt11_y, p0tt_x, p0tt_y,
	ptt1_x, ptt1_y,
	x, y,
	c1x, c1y, c4x, c4y,
	dist, maxdist;

    c1x = Poly[2*p0]; c1y = Poly[2*p0+1];
    c4x = Poly[2*p3]; c4y = Poly[2*p3+1];
    t0 = Lengths[p0]; len = Lengths[p3] - t0;
    max = 0; maxdist = ITOF(0);
    for( i = p0+1; i < p3; i++ ) {
	t = FDIV(Lengths[i]-t0,len);
	t1 = ITOF(1) - t;

	p00t_x = FMUL(t1,c1x) + FMUL(t,c2x);
	p00t_y = FMUL(t1,c1y) + FMUL(t,c2y);
	p0t1_x = FMUL(t1,c2x) + FMUL(t,c3x);
	p0t1_y = FMUL(t1,c2y) + FMUL(t,c3y);
	pt11_x = FMUL(t1,c3x) + FMUL(t,c4x);
	pt11_y = FMUL(t1,c3y) + FMUL(t,c4y);

	p0tt_x = FMUL(t1,p00t_x) + FMUL(t,p0t1_x);
	p0tt_y = FMUL(t1,p00t_y) + FMUL(t,p0t1_y);
	ptt1_x = FMUL(t1,p0t1_x) + FMUL(t,pt11_x);
	ptt1_y = FMUL(t1,p0t1_y) + FMUL(t,pt11_y);

	x = FMUL(t1,p0tt_x) + FMUL(t,ptt1_x);
	y = FMUL(t1,p0tt_y) + FMUL(t,ptt1_y);

	dist = Mypot( x, y, Poly[2*i], Poly[2*i+1] );

	if( dist > maxdist ) {
	    maxdist = dist;
	    max = i;
	}
    }

    *maxpt = max;

#ifdef D_SQUARED
    if( maxdist > MIN_2 )	return 0;
	maxdist = 2*MIN_2;
#else
    if( maxdist > MIN_SIZE )	return 0;
	maxdist = FMUL(DTOF(1.42),MIN_SIZE);
#endif

    /* Check centers */
    for( i = p0; i < p3; i++ ) {
	t = FDIV(Lengths[i]-t0,len);
	t += FDIV(Lengths[i+1]-t0,len);
	t /= 2;
	t1 = ITOF(1) - t;
	p00t_x = FMUL(t1,c1x) + FMUL(t,c2x);
	p00t_y = FMUL(t1,c1y) + FMUL(t,c2y);
	p0t1_x = FMUL(t1,c2x) + FMUL(t,c3x);
	p0t1_y = FMUL(t1,c2y) + FMUL(t,c3y);
	pt11_x = FMUL(t1,c3x) + FMUL(t,c4x);
	pt11_y = FMUL(t1,c3y) + FMUL(t,c4y);

	p0tt_x = FMUL(t1,p00t_x) + FMUL(t,p0t1_x);
	p0tt_y = FMUL(t1,p00t_y) + FMUL(t,p0t1_y);
	ptt1_x = FMUL(t1,p0t1_x) + FMUL(t,pt11_x);
	ptt1_y = FMUL(t1,p0t1_y) + FMUL(t,pt11_y);

	x = FMUL(t1,p0tt_x) + FMUL(t,ptt1_x);
	y = FMUL(t1,p0tt_y) + FMUL(t,ptt1_y);

	dist = Mypot( x, y,	(Poly[2*i  ]+Poly[2*i+2])/2,
				(Poly[2*i+1]+Poly[2*i+3])/2 );
	if( dist > maxdist )	return 0;
    }
    return 1;
}


static fixnum Mypot( fixnum x1, fixnum y1, fixnum x2, fixnum y2 )
{
#ifndef F881
    double
	sqrt( double );
#endif
    x2 -= x1;	y2 -= y1;

#ifdef D_SQUARED
    return FMUL(x2,x2) + FMUL(y2,y2);
#else
    return DTOF(sqrt( FTOD(x2)*FTOD(x2) + FTOD(y2)*FTOD(y2) ));
#endif
}


static int CheckLine( fixnum *Points, int N, fixnum Closeness )
{
    int
	i;
    double
	L0, L1, L2,
	X1, Y1, X2, Y2,
	Tol, Dist;
    double
	sqrt();

    if( N < 3 ) {
	return 1;
    }

    X1 = FTOD(Points[0]);	Y1 = FTOD(Points[1]);
    X2 = FTOD(Points[2*N-2]);	Y2 = FTOD(Points[2*N-1]);
    if( (X1 == X2) && (Y1 == Y2) )	return 0;

    /* Equation of line */
    L0 = Y2 - Y1;
    L1 = X1 - X2;
    L2 = X2*Y1 - X1*Y2;

    /* Tolerance of line fit */
    Tol = FTOD(Closeness) * sqrt( L0*L0 + L1*L1 );

    /* Check each point */
    /* TBD: Need to check to see whether point is past endpoints */
    for( i = 0; i < N; i++ ) {
	Dist = L0 * FTOD(Points[2*i]) + L1 * FTOD(Points[2*i+1]) + L2;
	if( Dist < 0 )	Dist = -Dist;
	if( Dist > Tol ) {
	    return 0;
	}
    }
    return 1;
}


/*** EOF curvefit.c ***/


