/*
 * Equation of a circle:
 *	X*X + Y*Y + A*X + B*Y + C = 0
 *
 * Given this equation, CX = -A/2, CY = -B/2, and R = sqrt(A*A+B*B-4*C)/2
 *
 * Given points (X1,Y1), (X2,Y2), and (X3,Y3), we get a system
 * of three equations in three unknowns:
 *
 *	A*X1 + B*Y1 + C = -X1*X1 - Y1*Y1	(1)
 *	A*X2 + B*Y2 + C = -X2*X2 - Y2*Y2	(2)
 *	A*X3 + B*Y3 + C = -X3*X3 - Y3*Y3	(3)
 *
 * Solving (1) for C:
 *
 *	C = -A*X1 - B*Y1 - X1*X1 - Y1*Y1	(4)
 *
 * Substite (4) into (2) and (3):
 *
 *	A*X2 + B*Y2 - A*X1 - B*Y1 - X1*X1 - Y1*Y1 = -X2*X2 - Y2*Y2	(5)
 *	A*X3 + B*Y3 - A*X1 - B*Y1 - X1*X1 - Y1*Y1 = -X3*X3 - Y3*Y3	(6)
 *
 * Simplifying,
 *
 *	A*(X2-X1) + B*(Y2-Y1) = X1*X1 + Y1*Y1 - X2*X2 - Y2*Y2		(7)
 *	A*(X3-X1) + B*(Y3-Y1) = X1*X1 + Y1*Y1 - X3*X3 - Y3*Y3		(8)
 *
 * Solving (7) for A:
 *
 *	A = (X1*X1 + Y1*Y1 - X2*X2 - Y2*Y2 - B*(Y2-Y1)) / (X2-X1)	(9)
 *
 * Substituting (9) into (8):
 *
 *	(X1*X1 + Y1*Y1 - X2*X2 - Y2*Y2 - B*(Y2-Y1))*(X3-X1)/(X2-X1) +
 *			B*(Y3-Y1) = X1*X1 + Y1*Y1 - X3*X3 - Y3*Y3	(10)
 *
 * Simplifying:
 *
 *	(X1*X1 + Y1*Y1 - X2*X2 - Y2*Y2 - B*(Y2-Y1))*(X3-X1) +
 *			B*(Y3-Y1)*(X2-X1) =
 *			(X1*X1 + Y1*Y1 - X3*X3 - Y3*Y3)*(X2-X1)
 *
 *	(X1*X1 + Y1*Y1 - X2*X2 - Y2*Y2)*(X3-X1) +
 *			B*((Y3-Y1)*(X2-X1) - (Y2-Y1)*(X3-X1)) =
 *			(X1*X1 + Y1*Y1 - X3*X3 -Y3*Y3)*(X2-X1)		(11)
 *
 * Solving for B:
 *
 *	B = ((X1*X1 + Y1*Y1 - X3*X3 - Y3*Y3)*(X2-X1) -
 *			(X1*X1 + Y1*Y1 - X2*X2 -Y2*Y2)*(X3-X1)) /
 *			((Y3-Y1)*(X2-X1) - (Y2-Y1)*(X3-X1))		(12)
 *
 * Final solution back substitues (12) into (9), and then (9) and (12) into
 * (4).
 *
 * WARNING: All of this works ONLY if (X1,Y1), (X2,Y2), and (X3,Y3) are
 * NOT collinear or coincident.
 */

#include <math.h>

int Circle3( float X1, float Y1, float X2, float Y2, float X3, float Y3,
			float *CX, float *CY, float *R )
{
    float
	A, B, C, det,
	X12, Y12, X22, Y22, X32, Y32,
	DX31, DY31, DX21, DY21;

    X12 = X1*X1;	Y12 = Y1*Y1;
    X22 = X2*X2;	Y22 = Y2*Y2;
    X32 = X3*X3;	Y32 = Y3*Y3;

    DX31 = X3 - X1;	DY31 = Y3 - Y1;
    DX21 = X2 - X1;	DY21 = Y2 - Y1;

    if( DX21 == 0.0 ) {
	if( (DY21 == 0.0) || (DX31 == 0.0) )	return 0;
	B = (X12 + Y12 - X22 - Y22) / DY21;
	A = (X12 + Y12 - X32 - Y32 - B*DY31) / DX31;
    }
    else {
	det = (DY31*DX21 - DY21*DX31);
	if( det == 0.0 )	return 0;

	B = ((X12 + Y12 - X32 - Y32)*DX21 - (X12 + Y12 - X22 - Y22)*DX31) / det;
	A = (X12 + Y12 - X22 - Y22 - B*DY21) / DX21;
    }
    C = -A*X1 - B*Y1 - X12 - Y12;
    det = A*A + B*B - 4*C;
    if( det < 0 )	return 0;

    *CX = -A/2;
    *CY = -B/2;
    *R = sqrt(det)/2;
    return 1;
}
