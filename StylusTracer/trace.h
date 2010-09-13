	/***************************************************************\
	*								*
	*	trace.h - header file for autotracer trace.c		*
	*	The main entry points in trace.c are:			*
	*								*
	*		GetVertexPoints( NY ) - trace the bitmap	*
	*		FreeObj( Obj ) - frees an Active structure	*
	*		AllocVerts( N ) - allocates N contiguous	*
	*			Vertex structures			*
	*		FreeVerts( L, N ) - frees next N Vertex structs	*
	*			in a linked list			*
	*								*
	*	To use GetVertexPoints, the following functions must	*
	*	be provided:						*
	*								*
	*		ReadLine( Verts ) - allocates an array		*
	*			of Vertex structs and initializes	*
	*			the fields with the next line from	*
	*			the image.				*
	*		AddObject( Obj ) - called when GetVertexPoints	*
	*			detects a completed object.  This	*
	*			routine should chase down the HolePtr	*
	*			field of the Active struct.		*
	*								*
	\***************************************************************/

struct Vertex {
    short
	X, Y;				/* Position of the vertex */
    struct Vertex
	*Next;				/* Next vertex in polygon */
};

struct Active {
    struct Active
	*Next,				/* Next active object in list */
	*HolePtr, *LastHole,		/* List of holes in object */
	*Forward, *Back;		/* Pointers for split objects */
    struct Vertex
	*Start;				/* First point in object */
    short
	MinX, MinY,			/* Upper left bounding box */
	MaxX, MaxY;			/* Lower right bounding box */
};

/* Routines provided by the user of trace.c */
extern int
    ReadLine( struct Vertex ** );	/* Reads next scanline */
extern void
    AddObject( struct Active * );	/* Adds an object to the display */

/* Routines found in trace.c */
extern int
    GetVertexPoints( int );
extern struct Vertex
    *AllocVerts( int );			/* Allocate some vertexes */
extern void
    FreeObj( struct Active * ),		/* Free an object */
    FreeVerts( struct Vertex *, int );	/* Free some vertexes */

/*** EOF trace.h ***/
