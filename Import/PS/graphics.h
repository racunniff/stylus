#define	MAXPATH	1550
#define	MAXDASH	11

#define	P_MOVETO	1
#define	P_LINETO	2
#define	P_CURVETO	3
#define	P_CLOSEPATH	4

typedef struct {
    float
	CTM[6],			/* Current transformation matrix */
	ICTM[6],		/* Inverse of current transformation matrix */
	X, Y,			/* Current point */
	CC, CM, CY, CK,		/* Current color */
	LineWidth,		/* Width of a line */
	*Path,			/* Current path */
	Dash[MAXDASH];		/* Current dash pattern */
    char
	*Indicators;		/* List of moveto/lineto/curveto/closepath */
    short
	PathBot,		/* Where to reset path beginning */
	NumPath,		/* Number of path components */
	MaxPath;		/* Max # of path components */
    SegPtr
	CurrFont;		/* From setfont */
    unsigned char
	ICTM_Valid,		/* Is the ICTM valid? */
	NumDash,		/* Number of elements in the dash pattern */
	LineJoin,		/* Line join type */
	PathMod,		/* Was the path modified since the last fill?*/
	Clipped;		/* Are we clipped to a non-square path? */
} GState;
