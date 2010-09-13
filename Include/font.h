	/***************************************************************\
	*								*
	*	font.h - header file for font file management.		*
	*								*
	*	History:						*
	*								*
	*	12/17/87	Version 1.0	Ross Cunniff		*
	*								*
	\***************************************************************/

typedef struct {
    char
	FontName[256];		/* The name of this font		*/
    float
	FontWidth,		/* The average width of this font	*/
	FontTop,		/* Top line of the font			*/
	FontBot;		/* Bottom line of the font		*/
    long
	FontID,			/* Used for downloading			*/
	IsType1,		/* Was it a Type 1 font?		*/
	StdEncoding;		/* Standard encoding in effect?		*/
} FontHeader;


typedef struct {
    short
	NumPoints;		/* The number of move/draws		*/
    float
	Width,			/* Width of the individual char		*/
	*Points;		/* The actual data			*/
} FontData;


typedef struct {
    FontHeader
	Desc;			/* The description of this font		*/
    FontData
	Data[ 224 ];		/* ASCII characters 32 - 256, inclusive	*/
} Font;

/*** EOF font.h ***/
