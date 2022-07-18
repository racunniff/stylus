#define IMG_BILEVEL     0       /* Bi-level image; 0 = black, 1 = white */
#define IMG_CMAP        1       /* Lookup in 256-element color table */
#define IMG_MONO        2       /* Monochrome image; 0 = black, 255 = white */
#define IMG_RGB         3       /* Direct 24-bit color */
#define IMG_UNDEF       255     /* Undefined image type */

typedef struct _img {
    unsigned short
        Width, Height,          /* Size of image */
        XDPI, YDPI,             /* Aspect ratio of image */
        CmapSize;               /* For IMG_CMAP only */
    unsigned char
        ImageType,              /* One of IMG_*, above */
        *ColorMap;              /* For IMG_CMAP only */
    char
        *ImageName;             /* Name of an image */
    int
        ImageID;                /* ID number of an image */
    void
        *Data0,                 /* Red, Cb, Hue, Indexes, or Greyscale */
        *Data1,                 /* Green or Cb or Sat */
        *Data2;                 /* Blue or Cr or Lum */
    struct _img
        *Next;                  /* Next image in a list */
} Image;

/* Input handlers for reading images */
typedef struct {
    void
        *(*OpenImage)( char *, Image * );
    long
        (*ReadImage)( void *, Image * );
    void
        (*CloseImage)( void * );
} InputHandler;

extern InputHandler
    ILBMhandler;

#define RGB_TO_I(r,g,b) ((77L*(long)r + 150L*(long)g + 28L*(long)b) / 255L)

#define GETBIT(r,i)     ((r[i/8] & (0x80>>(i%8)))?1:0)
#define SETBIT(r,i)     r[i/8] |= 0x80>>(i%8)
#define CLRBIT(r,i)     r[i/8] &= ~(0x80>>(i%8))

extern void
    *CreateChannel( int, int ),
    DestroyChannel( void * ),
    ReleaseRows( void * ),
    PutRow( void *, int );
extern int
    RequestRows( void *, int );
unsigned char
    *GetRow( void *, int );

void *OpenTagFile( char *, char * );
long EnterTag( void *, long );
long TagBytesLeft( void * );
long CurrTagOf( void * );
int PutTagByte( void *, int );
int WriteTagData( void *, char *, int );
int RewriteTagData( void *Handle, char *Data, int NumBytes );
int GetTagByte( void * );
int ReadTagData( void *, char *, int );
int ExitTag( void * );
int PopTag( void * );
int CloseTagFile( void * );

/*** EOF image.h ***/
