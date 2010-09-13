typedef struct {
    char
	*PathName;		/* Where it's found in the filesystem */
    int
	RefCount,		/* How many references to it */
	XDPI, YDPI,		/* Resolution of image */
	Width, Height;		/* Size of the raster */
    unsigned char
	*Bits;			/* 1-bit-per-pixel dithered representation */
} RasterEntry;


extern RasterEntry
    *RasterCache;		/* Array of rasters */
extern int
    RasterCacheAlloc,		/* Allocated size of raster cache array */
    RasterCacheSize;		/* Number of slots used in array */
