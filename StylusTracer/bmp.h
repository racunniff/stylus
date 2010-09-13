struct BMFileHeader {
    unsigned short
	ID;			/* Always "BM" */
    unsigned long
	FileSize;		/* Size of entire file */
    unsigned short
	Reserved1,		/* Always 0 */
	Reserved2;		/* Always 0 */
    unsigned long
	BitOffset;		/* Offset to beginning of bitmap */
};

struct BMInfoHeader {
    unsigned long
	StructSize,		/* Size of this structure */
	ImageWidth,		/* Width of image */
	ImageHeight;		/* Height of image */
    unsigned short
	ImagePlanes,		/* Number of planes (usually 1...) */
	BitsPerPixel;		/* 1, 4, 8, or 24 */
    unsigned long
	Compression,		/* Set to 0 for now... */
	ImageSize,		/* Total size of the bitmap, bytes */
	XPPM, YPPM,		/* Pixels Per Meter */
	ColorsUsed,		/* Size of colormap */
	ImportantColors;	/* Number of important colors (?)... */
};
