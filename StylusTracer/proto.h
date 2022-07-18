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
/* amimain.c */
int AmigaMain( int argc, char ***pArgv );

/* average.c */
int Average( void *, void *, int, int, int, int );

/* bits.s */
void Bits0( void *, void *, int );
void Bits1( void *, void *, int );
void Bits2( void *, void *, int );
void Bits3( void *, void *, int );
void Bits4( void *, void *, int );
void Bits5( void *, void *, int );
void Bits6( void *, void *, int );
void Bits7( void *, void *, int );

/* bilevel.c */
int BilevIsolated( void *, void *, int, int );
int BilevCrop( void *, int, int, int, int, void *, int, int );
int BilevThin( void *, void *, int, int, int );

/* centerline.c */
void
    DoCenterline( struct PolyHole *, struct PolyHole * );

/* channels.c */
void
    *CreateChannel( int Width, int Height ),
    DestroyChannel( void *Chan );
unsigned char
    *GetRow( void *Chan, int Row );
void
    PutRow( void *Chan, int Row );
int
    RequestRows( void *Chan, int NumRows );
void
    ReleaseRows( void *Chan );

/* colorwheel.c */
int
    GetRGB( int *R, int *G, int *B );

/* command.c */
int CloseImage( void );
int Parse( char *, long * );
int Interp( int, long * );

/* convolve.c */
int Convolve( void *, void *, int, int, int *, int, int, int, int );

/* curvefit.c */
int FitCurve( float *, float **, int, int );

/* fitcurve.c */
int FitCurve( float *, float **, int, int );

/* display.c */
int OpenDisplay( void );
int CloseDisplay( void );
void TermBrowse( void );
int InitBrowse( Image *, int );
struct IntuiMessage *Refresh( void );
int HandleKey( struct IntuiMessage * );
int ZoomIn( int, int );
int ZoomOut( void );
void GetIndexFill( int, unsigned short * );
void GetGreyFill( int, unsigned short * );
void GetRGBFill( int, int, int, unsigned short * );
void SetIndex( int, int, int, int );

/* esmooth.c */
int EdgeSmooth( void *, void *, int, int );

/* extract.c */
int Extract( Image *, char * );
int GetThin( int );
void AddPoint( int, int );
void BeginPoly( void );
void EndPoly( int );
void AddObject( struct Active * );
int ReadLine( struct Vertex ** );
int CountPoints( struct Vertex * );

/* fatline.c */
void FatLine( int, int, int, int );
void DrawRect( int, int, int, int );
void DrawPoly( short *, int );

/* flood.c */
int FloodSmooth( void *, void *, int, int, int );
int PaintFlood( int, int );
void DoArea( Image *, int, int );

/* gsmooth.c */
int GradSmooth( void *, void *, int, int );

/* halftone.c */
int DoHalftone( int, Image * );

/* ibits.c */
void IBits0( void *, void *, int );
void IBits1( void *, void *, int );
void IBits2( void *, void *, int );
void IBits3( void *, void *, int );
void IBits4( void *, void *, int );
void IBits5( void *, void *, int );
void IBits6( void *, void *, int );
void IBits7( void *, void *, int );

/* icons.c */
void DrawIcons( void );
int CheckIcons( struct IntuiMessage * );
void UpdateFill( void );
int IconHelp( int x, int y );

/* ilbmwrite.c */
int WriteILBM( Image *, char * );

/* interface.c */
int InitInterface( void );
void ParseTraceOpt( char * );
void ClearMenus( void );
void RestoreMenus( void );
void EnableMenus( int );
void SavePalette( void );
void RestorePalette( void );
void RexxLoop( void );
void EventLoop( void );
void UpdateImage( Image * );
int TermInterface( void );
int HandleMenu( long );
void NumToDo( char *, int, Image *, int );
int RowDone( void );
void AllDone( void );
void DoHelp( int );

/* linefit.c */
int FitLines( float *, int, float ** );

/* linetrace.c */
void LineTrace( int, int, int );

/* main.c */
int CalcBackground( void );
int Expand( void *, int, int, void *, int, int, int, int );
int Shrink( void *, int, int, void *, int, int, int, int );
int Crop( void *, int, int, int, int, void *, int, int );
int EdgeDetect( void *, void *, int, int, int );
int RemoveIsolated( void *, void *, int, int );
int OpenUndo( void );
int CopyUndo( void );
void CloseUndo( void );
void SaveUndo( int, int, int, int );
void DoUndo( void );

/* map.c */
int Contrast( void *, void *, int, int, int );
int Brightness( void *, void *, int, int, int );
int Gamma( void *, void *, int, int, char * );

/* medcut.c */
void *InitCutTrue( void *, void *, void *, int, int );
void *InitCutCmap( void *, int, int, unsigned char *, int );
int MedianCut( void *, unsigned char *, int * );
int MapCutCmap( void *, void *, int, int, unsigned char *, int,
                        unsigned char *, int );
int MapCutTrue( void *, void *, void *, void *, int, int,
                        unsigned char *, int );

/* median.c */
int Median( void *, void *, int, int, int, int );

/* menus.c */
struct Menu *CreateStrip( char * );
int AddMenu( struct Menu *, char * );
int AddItem( struct Menu *, int, char *, int );
int AddSubItem( struct Menu *, int, int, char *, int );
int AddDivider( struct Menu *, int );
void ChangeItem( struct Menu *, int, char *, char * );
int DeleteItem( struct Menu *, int, char * );
void ChangeStrip( struct Menu * );
void DeleteStrip( struct Menu * );
void EnableMenu( struct Menu *, int, int );
void EnableItem( struct Menu *, int, int, int );
void EnableSub( struct Menu *, int, int, int, int );

/* minmax.c */
int MinSmooth( void *, void *, int, int, int, int );
int MaxSmooth( void *, void *, int, int, int, int );

/* nalloc.c */
void *nalloc( long );
void nfree( void * );
void *nrealloc( void *, long );
void nexit( int );

/* paint.c */
int PaintCursor( int );
int GetPalette( void );
void GetFlood( void );
void PaintClick( int, int );
void PaintMove( int, int );
void PaintRelease( int, int );
void PaintRefresh( void );
void PaintCancel( int );
void ScreenScanline( int, int, int );
int PaintZoom( void );

/* polysmooth.c */
int PolySmooth( float *, int, int );

/* rexx.c */
void CallRexx( char * );
void InitRexx( void );
void CheckRexx( void );
void TermRexx( void );
void StartRexx( void );

/* rle.c */
int RLEncode( unsigned char *, unsigned char *, int );

/* savebmp.c */
void SaveBMP( Image *Img, char *FileName );

/* scale.c */
int Scale( void *, int, int, void *, int, int );

/* scanline.c */
void WriteScanLine( unsigned char *, int, int, int );

/* screenmodes.c */
unsigned long NameToID( char * );
int NameFromID( unsigned long, char * );
int GetResolution( void );
int FixScreen( void );


/* shadedepth.c */
int DepthFromShade( void *, int, int, int, float, float );

/* thinner.c */
int Thinner( void *, void *, int, int, int );

/* tagfile.c */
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

/* trace.c */
int GetVertextPoints( int );
void FreeObj( struct Active * );
struct Vertex *AllocVerts( int );
void FreeVerts( struct Vertex *, int );

/* xform.c */
int XForm( void *, int, int, void *, int, int, float * );

/*** EOF proto.h ***/
