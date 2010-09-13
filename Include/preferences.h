typedef struct {
    unsigned long
	ScreenMode;	/* From screen mode requester */
    unsigned short
	Width, Height,	/* Also from screen mode requester */
	Depth,		/* Depth, in bitplanes */
	Overscan,	/* Overscanned type of screen */
	Shades;		/* Colors per gun */
    unsigned char
	AutoScroll,	/* Should we autoscroll? */
	Dither,		/* Dither the colors? */
	Mono,		/* Monochrome screen? */
	UseWB,		/* Use the workbench screen? */
	Toolbox,	/* Is the toolbox open?  */
	Status,		/* Open the status window? */
	Coords,		/* Open the coordinate window? */
	FreehandTol,	/* Closeness the freehand tool uses */
	CurveFlat,	/* Flatness of curves, pixels */
	NumLines,	/* Number of steps, within that flatness */
	MagnetStr,	/* Strength of the magnet */
	UndoDepth,	/* Depth of the undo stack */
	WYSIWYG,	/* What You See Is What You Get? */
	ScaleLines,	/* Scale Line weights? */
	SelectNew;	/* Select newly created objects? */
    unsigned short
	BreakAngle;	/* Angle at which to break freehand objs */
} PrefStruct;

/*** EOF preferences.h ***/
