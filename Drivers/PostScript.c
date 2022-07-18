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
#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/dosextens.h>
#include <workbench/workbench.h>
#include <dos/var.h>
#include "all_protos.h"

#undef NULL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp
#include <time.h>
#include "driver.h"
#include "request.h"
#include "image.h"

#define G_FMT   "%-8.6g"

char
    Version[] = "$VER: PostScript 3.25 (18.4.95)",
    TRUESTR[] = "TRUE";
int
    Bounds[2],
    EdgeSize[] = { 0, 0, 2, 2, 4 },
    EdgeArray[][4] = { {0}, {0}, {3,1}, {1,1}, {3,1,1,1} };

struct FontCache {
    struct FontCache
        *Next;
    int
        ID, Flag;
    float
        Width, Height;
    char
        *FontPath,
        *FontName;
};

struct FontCache
    *Cache,
    *Last;


#define INDICATOR       0xFFFFFFFF
#define IND_SPLINE      0x0001
#define IND_MOVETO      0x0002

#define HEAD_INDEX      0
#define BOUNDS_INDEX    1
#define TITLE_INDEX     2
#define DATE_INDEX      4
#define PAGES_INDEX     5
#define DOC_COMPS_INDEX 6
#define DOC_FONTS_USED  7

#define PAGE_PARMS_INDEX        1

#define PAGE_INDEX      0
#define SCREEN_INDEX    2
#define COMP_INDEX      4

#define COPIES_INDEX    0
#define ENDCOMP_INDEX   2

char
    *CMYKNames[] = { "Cyan", "Magenta", "Yellow", "Black" },
    *Prologue[] = {
        "%!PS-Adobe-2.0 EPSF-2.0",
        "%%%%BoundingBox: %d %d %d %d\n",
        "%%%%Title: %s\n",
        "%%Creator: ProVector",
        "%%%%CreationDate: %s",
        "%%%%Pages: %d\n",
        "%%%%DocumentProcessColors:%s%s%s%s\n",
        "%%EndComments",
        "%%BeginProlog",
        "%%BeginProcSet: PV_Def",
        "64 dict begin",

        "/SV save def",

        "/EV 256 array def",

        "EV 0 [",
/*000*/ "/.notdef"      "/.notdef"      "/.notdef"      "/.notdef",
        "/.notdef"      "/.notdef"      "/.notdef"      "/.notdef",
/*010*/ "/.notdef"      "/.notdef"      "/.notdef"      "/.notdef",
        "/.notdef"      "/.notdef"      "/.notdef"      "/.notdef",
/*020*/ "/.notdef"      "/.notdef"      "/.notdef"      "/.notdef",
        "/.notdef"      "/.notdef"      "/.notdef"      "/.notdef",
/*030*/ "/breve"        "/caron"        "/circumflex"   "/dotaccent",
        "/hungarumlaut" "/ogonek"       "/ring"         "/tilde",
        "] putinterval",

        "EV 32 [",
/*040*/ "/space"        "/exclam"       "/quotedbl"     "/numbersign",
        "/dollar"       "/percent"      "/ampersand"    "/quoteright",
/*050*/ "/parenleft"    "/parenright"   "/asterisk"     "/plus",
        "/comma"        "/hyphen"       "/period"       "/slash",
/*060*/ "/zero"         "/one"          "/two"          "/three",
        "/four"         "/five"         "/six"          "/seven",
/*070*/ "/eight"        "/nine"         "/colon"        "/semicolon",
        "/less"         "/equal"        "/greater"      "/question",
        "] putinterval",

        "EV 64 [",
/*100*/ "/at"           "/A"            "/B"            "/C",
        "/D"            "/E"            "/F"            "/G",
/*110*/ "/H"            "/I"            "/J"            "/K",
        "/L"            "/M"            "/N"            "/O",
/*120*/ "/P"            "/Q"            "/R"            "/S",
        "/T"            "/U"            "/V"            "/W",
/*130*/ "/X"            "/Y"            "/Z"            "/bracketleft",
        "/backslash"    "/bracketright" "/asciicircum"  "/underscore",
        "] putinterval",

        "EV 96 [",
/*140*/ "/quoteleft"    "/a"            "/b"            "/c",
        "/d"            "/e"            "/f"            "/g",
/*150*/ "/h"            "/i"            "/j"            "/k",
        "/l"            "/m"            "/n"            "/o",
/*160*/ "/p"            "/q"            "/r"            "/s",
        "/t"            "/u"            "/v"            "/w",
/*170*/ "/x"            "/y"            "/z"            "/braceleft",
        "/bar"          "/braceright"   "/asciitilde"   "/.notdef",
        "] putinterval",

        "EV 128 [",
/*200*/ "/bullet"       "/dagger"       "/daggerdbl"    "/ellipsis",
        "/emdash"       "/endash"       "/florin"       "/fraction",
/*210*/ "/guilsinglleft" "/guilsinglright" "/minus"     "/perthousand",
        "/quotedblbase" "/quotedblleft" "/quotedblright" "/quoteleft",
/*220*/ "/quoteright"   "/quotesinglbase" "/trademark"  "/fi",
        "/fl"           "/Lslash"       "/OE"           "/Scaron",
/*230*/ "/Ydieresis"    "/Zcaron"       "/dotlessi"     "/lslash",
        "/oe"           "/scaron"       "/zcaron"       "/.notdef",
        "] putinterval",

        "EV 160 [",
/*240*/ "/space"        "/exclamdown"   "/cent"         "/sterling",
        "/currency"     "/yen"          "/florin"       "/section",
/*250*/ "/dieresis"     "/copyright"    "/ordfeminine"  "/guillemotleft",
        "/logicalnot"   "/hyphen"       "/registered"   "/macron",
/*260*/ "/degree"       "/plusminus"    "/twosuperior"  "/threesuperior",
        "/acute"        "/mu"           "/paragraph"    "/periodcentered",
/*270*/ "/cedilla"      "/onesuperior"  "/ordmasculine" "/guillemotright",
        "/onequarter"   "/onehalf"      "/threequarters" "/questiondown",
        "] putinterval",

        "EV 192 [",
/*300*/ "/Agrave"       "/Aacute"       "/Acircumflex"  "/Atilde",
        "/Adieresis"    "/Aring"        "/AE"           "/Ccedilla",
/*310*/ "/Egrave"       "/Eacute"       "/Ecircumflex"  "/Edieresis",
        "/Igrave"       "/Iacute"       "/Icircumflex"  "/Idieresis",
/*320*/ "/Eth"          "/Ntilde"       "/Ograve"       "/Oacute",
        "/Ocircumflex"  "/Otilde"       "/Odieresis"    "/multiply",
/*330*/ "/Oslash"       "/Ugrave"       "/Uacute"       "/Ucircumflex",
        "/Udieresis"    "/Yacute"       "/Thorn"        "/germandbls",
        "] putinterval",

        "EV 224 [",
/*340*/ "/agrave"       "/aacute"       "/acircumflex"  "/atilde",
        "/adieresis"    "/aring"        "/ae"           "/ccedilla",
/*350*/ "/egrave"       "/eacute"       "/ecircumflex"  "/edieresis",
        "/igrave"       "/iacute"       "/icircumflex"  "/idieresis",
/*360*/ "/eth"          "/ntilde"       "/ograve"       "/oacute",
        "/ocircumflex"  "/otilde"       "/odieresis"    "/divide",
/*370*/ "/oslash"       "/ugrave"       "/uacute"       "/ucircumflex",
        "/udieresis"    "/yacute"       "/thorn"        "/ydieresis",
        "] putinterval",

        "/DF {  findfont dup length dict begin",
        "               {1 index /FID ne {def} {pop pop} ifelse} forall",
        "               /Encoding EV def",
        "               currentdict",
        "       end definefont pop } bind def",
        "/SF { exch findfont exch makefont setfont } bind def",
        "/CH { show } bind def",
        "/CL { eoclip } bind def",
        "/CP { closepath } bind def",
        "/CT { curveto } bind def",
        "/FI { eofill } bind def",
        "/LJ { setlinejoin } bind def",
        "/LT { lineto } bind def",
        "/LW { setlinewidth } bind def",
        "/MT { moveto } bind def",
        "/NL [ ] def",
        "/NN { newpath } bind def",
        "/GR { grestore } bind def",
        "/GS { gsave } bind def",
        "/BI {",
        "    /_Y2 exch def /_X2 exch def /_Y1 exch def /_X1 exch def",
        "    {",
        "       _X2 _Y1 translate 270 rotate _Y1 _Y2 sub _X1 _X2 sub scale",
        "    } {",
        "       _X1 _Y2 translate _X2 _X1 sub _Y1 _Y2 sub scale",
        "    } ifelse",
        "} bind def",
        "/RX {currentfile IS readhexstring pop} bind def",
        "/BWI {",
        "       /_h exch def /_w exch def",
        "       /IS _w 7 add 8 idiv string def",
        "       _w _h 1 [ _w 0 0 _h neg 0 _h ] /RX load image",
        "} bind def",
        "/GSI {",
        "       /_h exch def /_w exch def",
        "       /IS _w string def",
        "       _w _h 8 [ _w 0 0 _h neg 0 _h ] /RX load image",
        "} bind def",
        "/RGBI { ",
        "       /_h exch def /_w exch def",
        "       /IS _w 3 mul string def",
        "       _w _h 8 [ _w 0 0 _h neg 0 _h ] /RX load false 3 colorimage",
        "} bind def",
        "/setcmykcolor where",
        "{ pop } {",
        "       /addsub {add dup 1.0 gt {pop 1.0} if neg 1.0 add} bind def",
        "       /setcmykcolor {",
        "               /kk exch def /yy exch def /mm exch def /cc exch def",
        "               cc kk addsub mm kk addsub yy kk addsub setrgbcolor",
        "       } bind def",
        "} ifelse",
        "/SS { {180 mul cos exch 180 mul cos add 2 div} setscreen } bind def",
        "/SC { setcmykcolor } bind def",
        "/SG { setgray } bind def",
        "/SD { 0 setdash } bind def",
        "/SJ { setlinejoin } bind def",
        "/LC { setlinecap } bind def",
        "/ST { stroke } bind def",
        "/SW { setlinewidth } bind def",

        "%%EndProcSet: PV_Def",
        "%%EndProlog",
        "%%BeginSetup",
        0
    },
    *BeginPict[] = {
        "statusdict begin statusdict /setpage known",
        "       { %d %d 1 setpage } if end\n",
        "%%EndSetup",
        0,
    },
    *BeginPage[] = {
        "%%%%Page: %d %d\n",
        "%%BeginPageSetup\n",
        "%g %g SS\n",
        "%%EndPageSetup\n",
        "%%%%BeginProcessColor: %s\n",
        0
    },
    *EndPage[] = {
        "/#copies %d def\n",
        "showpage",
        "%%EndProcessColor",
        0
    },
    *Epilogue[] = {
        "%%Trailer",
        "SV restore",
        "end",
        0
    };
#define DPI     1500
Image
    *Images;
FILE
    *OutFile;
float
    PlotWidth, PlotHeight,
    OffsX = 0.0, OffsY = 0.0,
    Width = 8.5, Height = 11.0,
    AngleC = 15.0, AngleM = 75.0, AngleY = 0.0, AngleK = 45.0,
    FreqC = 50.0, FreqM = 50.0, FreqY = 50.0, FreqK = 50.0,
    PctBG = 100.0, PctUCR = 100.0,
    YFact;
int
    ProloguePut,
    CurrPage = 1,
    NumPages = 1,
    NumCopies = 1,
    CurrComponent = 0,
    DoCyan = 1, DoMagenta = 1, DoYellow = 1, DoBlack = 1,
    DoColor = 0,
    DoScale = 0,
    DoRotate = 0,
    DoMirror = 0,
    DoInvert = 0,
    DoProof = 0,
    GradQual = 50,
    DoPVPage = 0,
    EdgeType,   EdgeColor,
    EdgeWeight, EdgeJoin, EdgeCap,
    FillType,   FillColor;
unsigned char
    *CMap;
unsigned short
    *TrapTab;
Properties
    Prop;
long
    WindowPtr;
char
    **ToolType;
struct DiskObject
    *DiskObj;
struct Library
    *IconBase;

char
    EnvVar[512],
    *ProgName,
    WidthBuff[21],
    HeightBuff[21],
    LPIBuff[4][21],
    AngBuff[4][21],
    BGBuff[11],
    UCRBuff[11],
    FullName[401];
int
    GetReq = 1;
extern struct Screen
    *MyIntScr;
extern struct Window
    *MyIntWin;

#define CM_TO_INCH(X)   (X / 2.54)
#define PICA_TO_INCH(X) (X * 0.16608)

#define GAD_DEST        2
#define GAD_FILE        3
#define GAD_PAR         4
#define GAD_SER         5
#define GAD_OUTPUT      6
#define GAD_PROOF       7
#define GAD_GRADS       8

#define GAD_WIDTH       10
#define GAD_HEIGHT      11
#define GAD_SCALE       12
#define GAD_INVERT      13
#define GAD_ROT90       14
#define GAD_MIRROR      15
#define GAD_COPIES      16
#define GAD_PVPAGE      17

#define GAD_CYAN        19
#define GAD_MAGENTA     20
#define GAD_YELLOW      21
#define GAD_BLACK       22
#define GAD_LPI_C       23
#define GAD_LPI_M       24
#define GAD_LPI_Y       25
#define GAD_LPI_K       26
#define GAD_ANG_C       27
#define GAD_ANG_M       28
#define GAD_ANG_Y       29
#define GAD_ANG_K       30
#define GAD_BG          31
#define GAD_UCR         32

#define GAD_SAVE        36

#define NUM_GADS        38


void
    ReqToVars( ReqGadget * ),
    SaveSettings( void ),
    DownloadFont( char *FontName, char *FileName ),
    FileCB( int, ReqGadget *, int, int, int ),
    ParseOpt( char * ),
    PutPrologue( void ),
    PS_DefRast( Driver, char *, int ),
    PS_Raster( Driver, int, void * ),
    PS_DefFont( Driver, char *, char *, int, int ),
    PS_DrawChar( Driver, int, int, void * ),
    PS_Polygon( Driver, void *, int ),
    PS_PolyLine( Driver, void *, int, int ),
    PS_Line( Driver, int, int, int, int ),
    PS_SetLineType( Driver, int, int, int, int ),
    PS_SetPolyType( Driver, int, int, int ),
    PS_ClipToPath( Driver, void *, int ),
    PS_EndClip( Driver ),
    PS_NewTile( Driver, int ),
    PS_Null( void );

#define CT_MONO         0
#define CT_COLOR        1
#define CT_SEPARATE     2

char
    *OutVals[] = { "Black+White", "Color PS", "Separated", 0 };
ReqGadget
    GList[] = {
/*0 */  {  40,  10, 540, 164, 0, "PostScript® v3.0" },

/*1 */  {  12,   1, 156, 12, G_LABEL, "Destination" },
/*2 */  {  12,  12, 260, 12, G_STRING, 0, 0, 0, 401, FullName },
/*3 */  {  16,  28,  64, 12, G_BUTTON|C_RELEASE, "File...", FileCB },
/*4 */  { 108,  28,  64, 12, G_BUTTON|C_RELEASE, "PAR:", FileCB },
/*5 */  { 208,  28,  64, 12, G_BUTTON|C_RELEASE, "SER:", FileCB },
/*6 */  {  72,  44, 116, 12, G_CYCLE|C_RELEASE, "Output:", FileCB,
                                                0, 0, OutVals },
/*7 */  {  12,  60, 116, 12, G_TOGGLE, "Proof" },
/*8 */  { 208,  60,  64, 12, G_INTEGER, "Grad Qual", 0, 0, 5 },

/*9*/   { 344,   1, 156, 12, G_LABEL, "Paper size:" },
/*10*/  { 344,  12,  68, 12, G_STRING, "W:", 0, 0, 20, WidthBuff },
/*11*/  { 444,  12,  68, 12, G_STRING, "H:", 0, 0, 20, HeightBuff },
/*12*/  { 344,  28,  26, 11, G_TOGGLE, "Scale" },
/*13*/  { 444,  28,  26, 11, G_TOGGLE, "Neg." },
/*14*/  { 344,  44,  26, 11, G_TOGGLE, "Rotate" },
/*15*/  { 444,  44,  26, 11, G_TOGGLE, "Mirror" },
/*16*/  { 344,  60,  64, 12, G_INTEGER, "Copies:", 0, 1 },
/*17*/  { 444,  60,  64, 12, G_TOGGLE|C_RELEASE, "PV Page", FileCB },

/*18*/  {  16,  83, 156, 12, G_LABEL, "Separation options" },
/*19*/  {  16,  99,  26, 11, G_TOGGLE, "Cyan" },
/*20*/  { 108,  99,  26, 11, G_TOGGLE, "Magenta" },
/*21*/  { 220,  99,  26, 11, G_TOGGLE, "Yellow" },
/*22*/  { 332,  99,  26, 11, G_TOGGLE, "Black" },
/*23*/  {  16, 115,  52, 12, G_STRING|L_RIGHT, "LPI", 0, 0, 20, LPIBuff[0] },
/*24*/  { 108, 115,  52, 12, G_STRING|L_RIGHT, "LPI", 0, 0, 20, LPIBuff[1] },
/*25*/  { 220, 115,  52, 12, G_STRING|L_RIGHT, "LPI", 0, 0, 20, LPIBuff[2] },
/*26*/  { 332, 115,  52, 12, G_STRING|L_RIGHT, "LPI", 0, 0, 20, LPIBuff[3] },
/*27*/  {  16, 127,  52, 12, G_STRING|L_RIGHT, "\260", 0, 0, 20, AngBuff[0] },
/*28*/  { 108, 127,  52, 12, G_STRING|L_RIGHT, "\260", 0, 0, 20, AngBuff[1] },
/*29*/  { 220, 127,  52, 12, G_STRING|L_RIGHT, "\260", 0, 0, 20, AngBuff[2] },
/*30*/  { 332, 127,  52, 12, G_STRING|L_RIGHT, "\260", 0, 0, 20, AngBuff[3] },
/*31*/  { 468,  99,  36, 16, G_STRING, "BG", 0, 0, 10, BGBuff },
/*32*/  { 508, 103,   8,  8, G_LABEL, "%" },
/*33*/  { 468, 127,  36, 16, G_STRING, "UCR", 0, 0, 10, UCRBuff },
/*34*/  { 508, 131,   8,  8, G_LABEL, "%" },

/*34*/  {  16, 147,  64, 12, G_BUTTON|M_OK, "OK" },
/*35*/  { 220, 147,  64, 12, G_BUTTON|C_RELEASE, "Save", FileCB },
/*36*/  { 440, 147,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
    };


#define YN(y)           (DoMirror?(YFact-(y)):(y))
#define YT(y)           (DoMirror?(y):(YFact-(y)))
#define SC(n)           (72.0 * n / (float)DPI)
#define XY(x,y)         OffsX+(DoRotate?SC(YN(y)):SC(x)), \
                        OffsY+(DoRotate?SC(x):SC(YT(y)))
#define XYI(x,y) \
        (int)(OffsX+(DoRotate?SC(YN(y)):SC(x))), \
        (int)(OffsY+(DoRotate?SC(x):SC(YT(y))))


#define TRUNC(s)        {char *_t=strchr((s),' ');if(_t)*_t=0;}


char *MyGetenv( char *Name )
{
    static char
        Result[512];
    int
        Len;

    Len = GetVar( Name, Result, 511, LV_VAR | GVF_GLOBAL_ONLY );
    if( Len < 0 )       return 0;

    Result[511] = 0;
    return Result;
}

void MyPutenv( char *Name )
{
    char
        *EQPos;

    EQPos = strchr( Name, '=' );
    if( !EQPos )        return;

    *EQPos = 0;
    (void)SetVar( Name, EQPos+1, strlen(EQPos+1), LV_VAR | GVF_GLOBAL_ONLY );
}


int main( int argc, char **argv )
{
#if 0
    Image
        *Curr, *Next;
#endif
    int
        tac;
    char
        *s,
        **tav;
    int
        i, OK;
    struct Process
        *MyProcess;
    APTR
        OldWin;
    static struct _drv
        Driv = {
            PS_Polygon,
            PS_Line,
            PS_PolyLine,
            PS_DefFont,
            PS_DrawChar,
            PS_DefRast,
            PS_Raster,
            PS_SetLineType,
            PS_SetPolyType,
            PS_ClipToPath,
            PS_EndClip,
            PS_NewTile,
            0,                  /* NewPage */
            0,                  /* Abort */
            72, 72, 0, 0,       /* [XY]DPI, Curr[XY]Pos */
            0, 0,               /* Curr[XY]Size */
            0, 0, 1, 1,         /* Rem[XY]Size, Num[HV] */
            0,                  /* NumPasses */
            16,                 /* GradQuality */
            DC_SPLINES | DC_FLOATS | DC_WEIGHTS | DC_COLORS |
                DC_CLIPS | DC_NESTCLIP | DC_FINAL | DC_RASTERS | DC_TEXT
        };

    if( !argc ) {
        exit( 1 );
    }

    ProgName = argv[0];

    for( tac = argc-1, tav = argv+1; tac; tac--, tav++ ) {
        ParseOpt( *tav );
    }

    if( !Prop ) exit( 1 );
    if( Prop->Version != PV_VERSION ) {
        exit( 1 );
    }

    PlotWidth = Prop->PaperWidth;
    PlotHeight = Prop->PaperHeight;
    switch( Prop->PageUnits ) {
    case U_CM :
        PlotWidth = CM_TO_INCH(PlotWidth);
        PlotHeight = CM_TO_INCH(PlotHeight);
        break;
    case U_PICA :
        PlotWidth = PICA_TO_INCH(PlotWidth);
        PlotHeight = PICA_TO_INCH(PlotHeight);
        break;
    }

    /* Get .info file stuff */
    IconBase = (struct Library *)OpenLibrary( "icon.library", 33L );
    if( IconBase ) {
        DiskObj = GetDiskObject( ProgName );
        if( DiskObj ) {
            for(        ToolType = (char **) DiskObj->do_ToolTypes;
                        ToolType && *ToolType;
                        ToolType++ )
            {
                ParseOpt( *ToolType );
            }
            FreeDiskObject( DiskObj );
        }
        CloseLibrary( IconBase );
    }

    /* We need to do it twice here.  Sigh.  */
    for( tac = argc-1, tav = argv+1; tac; tac--, tav++ ) {
        ParseOpt( *tav );
    }

    MyIntScr = Prop->PV_Screen;

    if( GetReq ) {
        if( !InitRequest() ) {
            exit( 1 );
        }

        s = MyGetenv( "PV/PSExportPath" );
        if( s ) {
            (void)strcpy( FullName, s );
        }

        if( DoRotate )  GList[GAD_ROT90].Flags |= S_SELECTED;
        if( DoScale )   GList[GAD_SCALE].Flags |= S_SELECTED;
        if( DoMirror )  GList[GAD_MIRROR].Flags |= S_SELECTED;
        if( DoInvert )  GList[GAD_INVERT].Flags |= S_SELECTED;
        if( DoProof )   GList[GAD_PROOF].Flags |= S_SELECTED;
                        GList[GAD_GRADS].IVal = GradQual;
        if( DoCyan )    GList[GAD_CYAN].Flags |= S_SELECTED;
        if( DoMagenta ) GList[GAD_MAGENTA].Flags |= S_SELECTED;
        if( DoYellow )  GList[GAD_YELLOW].Flags |= S_SELECTED;
        if( DoBlack )   GList[GAD_BLACK].Flags |= S_SELECTED;
        GList[GAD_COPIES].IVal = NumCopies;
        (void)sprintf( LPIBuff[0], G_FMT, FreqC );      TRUNC(LPIBuff[0]);
        (void)sprintf( LPIBuff[1], G_FMT, FreqM );      TRUNC(LPIBuff[1]);
        (void)sprintf( LPIBuff[2], G_FMT, FreqY );      TRUNC(LPIBuff[2]);
        (void)sprintf( LPIBuff[3], G_FMT, FreqK );      TRUNC(LPIBuff[3]);
        (void)sprintf( AngBuff[0], G_FMT, AngleC );     TRUNC(AngBuff[0]);
        (void)sprintf( AngBuff[1], G_FMT, AngleM );     TRUNC(AngBuff[1]);
        (void)sprintf( AngBuff[2], G_FMT, AngleY );     TRUNC(AngBuff[2]);
        (void)sprintf( AngBuff[3], G_FMT, AngleK );     TRUNC(AngBuff[3]);
        (void)sprintf( BGBuff, G_FMT, PctBG );          TRUNC(BGBuff);
        (void)sprintf( UCRBuff, G_FMT, PctUCR );        TRUNC(UCRBuff);
        GList[GAD_OUTPUT].IVal = DoColor;

        if( DoColor == CT_SEPARATE ) {
            GList[GAD_CYAN].Flags &= ~S_DISABLED;
            GList[GAD_MAGENTA].Flags &= ~S_DISABLED;
            GList[GAD_YELLOW].Flags &= ~S_DISABLED;
            GList[GAD_BLACK].Flags &= ~S_DISABLED;
        }
        else {
            GList[GAD_CYAN].Flags |= S_DISABLED;
            GList[GAD_MAGENTA].Flags |= S_DISABLED;
            GList[GAD_YELLOW].Flags |= S_DISABLED;
            GList[GAD_BLACK].Flags |= S_DISABLED;
        }

        if( DoPVPage ) {
            GList[GAD_PVPAGE].Flags |= S_SELECTED;
            GList[GAD_WIDTH].Flags |= S_DISABLED;
            GList[GAD_HEIGHT].Flags |= S_DISABLED;
            (void)sprintf( WidthBuff, G_FMT, PlotWidth );   TRUNC(WidthBuff);
            (void)sprintf( HeightBuff, G_FMT, PlotHeight ); TRUNC(HeightBuff);
        }
        else {
            (void)sprintf( WidthBuff, G_FMT, Width );   TRUNC(WidthBuff);
            (void)sprintf( HeightBuff, G_FMT, Height ); TRUNC(HeightBuff);
        }

        OK = GetRequest( GList, NUM_GADS );
        TermRequest();
        if( OK <= 0 ) {
            return 1;
        }

        ReqToVars( GList );
    }

    if( DoColor == CT_SEPARATE ) {
        NumPages = DoCyan + DoMagenta + DoYellow + DoBlack;
        if( !NumPages ) {
            Error( "Must specify at least 1 plate", "OK" );
            exit( 1 );
        }
        Driv.NumPasses = NumPages;
        if( DoCyan )            CurrComponent = 0;
        else if( DoMagenta )    CurrComponent = 1;
        else if( DoYellow )     CurrComponent = 2;
        else                    CurrComponent = 3;
    }

    /* Get the file name */
    MyProcess = (struct Process *)FindTask( 0 );
    OldWin = MyProcess->pr_WindowPtr;
    MyProcess->pr_WindowPtr = (APTR)WindowPtr;

    /* Open it */
    (void)sprintf( EnvVar, "PV/PSExportPath=%s", FullName );
    MyPutenv( EnvVar );

    OutFile = fopen( FullName, "w" );
    if( !OutFile ) {
        MyProcess->pr_WindowPtr = OldWin;
        return 1;
    }

    CMap = Prop->ColorMap;
    TrapTab = Prop->Trapping;

    /* Set up the bounds */
    if( !DoScale && !DoPVPage ) {
        if( DoRotate ) {
            OffsX = (Width - PlotHeight) * 36.0;
            OffsY = (Height - PlotWidth) * 36.0;
        }
        else {
            OffsX = (Width - PlotWidth) * 36.0;
            OffsY = (Height - PlotHeight) * 36.0;
        }
        Width = PlotWidth;
        Height = PlotHeight;
    }

    Driv.CurrXSize = DPI*Width; Driv.CurrYSize = DPI*Height;
    YFact = DPI*Height;

    if( DoProof ) {
        /* No gradients or clips or rasters */
        Driv.DeviceCaps &= ~(DC_RASTERS|DC_CLIPS|DC_FINAL);
    }
    Driv.GradQuality = (255*GradQual + 50) / 100;

    /* Display everything */
    (*Prop->DisplayAll)( &Driv );

    /* All done! */

#if 0
    /* Free all of the images */
    for( Curr = Images; Curr; Curr = Next ) {
        if( Curr->Data0 )       DestroyChannel( Curr->Data0 );
        if( Curr->Data1 )       DestroyChannel( Curr->Data1 );
        if( Curr->Data2 )       DestroyChannel( Curr->Data2 );
        for( Next = Curr->Next; Next; Next = Next->Next ) {
            if( Next->Data0 == Curr->Data0 ) {
                Next->Data0 = Next->Data1 = Next->Data2 = 0;
            }
        }
        Next = Curr->Next;
    }
#endif

    for( i = 0; Epilogue[i]; i++ ) {
        fputs( Epilogue[i], OutFile );
        putc( '\n', OutFile );
    }
    if( (stricmp(FullName,"PAR:")==0 ) || (stricmp(FullName,"SER:")==0 ) ) {
        fputs( "\004", OutFile );
    }
    fclose( OutFile );
    MyProcess->pr_WindowPtr = OldWin;
}


void ReqToVars( ReqGadget *GList )
{
    NumCopies   = GList[GAD_COPIES].IVal;
    DoPVPage    = (GList[GAD_PVPAGE].Flags & S_SELECTED) ? 1 : 0;
    DoRotate    = (GList[GAD_ROT90].Flags & S_SELECTED) ? 1 : 0;
    DoScale     = (GList[GAD_SCALE].Flags & S_SELECTED) ? 1 : 0;
    DoMirror    = (GList[GAD_MIRROR].Flags & S_SELECTED) ? 1 : 0;
    DoInvert    = (GList[GAD_INVERT].Flags & S_SELECTED) ? 1 : 0;
    DoProof     = (GList[GAD_PROOF].Flags & S_SELECTED) ? 1 : 0;
    GradQual    = GList[GAD_GRADS].IVal;
    DoColor     = GList[GAD_OUTPUT].IVal;
    DoCyan      = (GList[GAD_CYAN].Flags & S_SELECTED) ? 1 : 0;
    DoMagenta   = (GList[GAD_MAGENTA].Flags & S_SELECTED) ? 1 : 0;
    DoYellow    = (GList[GAD_YELLOW].Flags & S_SELECTED) ? 1 : 0;
    DoBlack     = (GList[GAD_BLACK].Flags & S_SELECTED) ? 1 : 0;
    Width       = atof( WidthBuff );
    Height      = atof( HeightBuff );
    FreqC       = atof( LPIBuff[0] );
    FreqM       = atof( LPIBuff[1] );
    FreqY       = atof( LPIBuff[2] );
    FreqK       = atof( LPIBuff[3] );
    AngleC      = atof( AngBuff[0] );
    AngleM      = atof( AngBuff[1] );
    AngleY      = atof( AngBuff[2] );
    AngleK      = atof( AngBuff[3] );
    PctBG       = atof( BGBuff );
    PctUCR      = atof( UCRBuff );
}


#define MAX_PPRF        128

int
    NumToolTypes;
char
    *ToolTypeArr[MAX_PPRF+1];

static void AddToolType( char *ToolType )
{
    if( NumToolTypes >= MAX_PPRF ) {
        return;
    }

    ToolTypeArr[NumToolTypes] = malloc( strlen( ToolType ) + 1 );
    (void)strcpy( ToolTypeArr[NumToolTypes], ToolType );
    NumToolTypes++;
}


void SaveSettings( void )
{
    static char
        *TF[] = { "FALSE", "TRUE" },
        *CT[] = { "GREY", "COLOR", "SEPARATE" },
        CurrType[MAX_PPRF];
    int
        i;
    char
        **SaveTools;
    struct DiskObject
        *DiskObj;

    (void)sprintf( CurrType, "WIDTH=%g", Width );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "HEIGHT=%g", Height );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "PVPAGE=%s", TF[DoPVPage] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "COLOR=%s", CT[DoColor] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "ROT90=%s", TF[DoRotate] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "SCALE=%s", TF[DoScale] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "MIRROR=%s", TF[DoMirror] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "INVERT=%s", TF[DoInvert] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "PROOF=%d", DoProof );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "GRADQUAL=%d", GradQual );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "DOCYAN=%s", TF[DoCyan] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "DOMAGENTA=%s", TF[DoMagenta] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "DOYELLOW=%s", TF[DoYellow] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "DOBLACK=%s", TF[DoBlack] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "CYANANGLE=%g", AngleC );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "MAGENTAANGLE=%g", AngleM );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "YELLOWANGLE=%g", AngleY );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "BLACKANGLE=%g", AngleK );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "CYANFREQ=%g", FreqC );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "MAGENTAFREQ=%g", FreqM );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "YELLOWFREQ=%g", FreqY );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "BLACKFREQ=%g", FreqK );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "BG=%g", PctBG );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "UCR=%g", PctUCR );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "COPIES=%d", NumCopies );
    AddToolType( CurrType );


    ToolTypeArr[NumToolTypes] = 0;

    DiskObj = GetDiskObject( ProgName );
    if( DiskObj ) {
        SaveTools = (char **) DiskObj->do_ToolTypes;
        DiskObj->do_ToolTypes = (STRPTR *) ToolTypeArr;

        (void)PutDiskObject( ProgName, DiskObj );

        DiskObj->do_ToolTypes = (STRPTR *) SaveTools;
        FreeDiskObject( DiskObj );
    }
    else {
        DiskObj = GetDefDiskObject( WBTOOL );
        if( DiskObj ) {
            SaveTools = (char **) DiskObj->do_ToolTypes;
            DiskObj->do_ToolTypes = (STRPTR *) ToolTypeArr;

            (void)PutDiskObject( ProgName, DiskObj );

            /* TBD: AutoDocs are unclear on whether you should FreeDiskObj
             * these guys.  I'll be safe for now, and not do it.
             */
            DiskObj->do_ToolTypes = (STRPTR *) SaveTools;
        }
    }

    /* Free them all up! */
    for( i = 0; i < NumToolTypes; i++ ) {
        if( ToolTypeArr[i] ) {
            free( ToolTypeArr[i] );
            ToolTypeArr[i] = 0;
        }
    }
    NumToolTypes = 0;
}


void ParseOpt( char *s )
{
    if( strnicmp( s, "FILE=", 5 ) == 0 ) {
        strncpy( FullName, s + 5, 400 );
    }
    else if( strnicmp( s, "WIDTH=", 6 ) == 0 ) {
        Width = atof( s + 6 );
    }
    else if( strnicmp( s, "HEIGHT=", 7 ) == 0 ) {
        Height = atof( s + 7 );
    }
    else if( strnicmp( s, "COLOR=", 6 ) == 0 ) {
        if( stricmp( s+6, "GREY" ) == 0 ) {
            DoColor = CT_MONO;
        }
        else if( stricmp( s+6, "COLOR" ) == 0 ) {
            DoColor = CT_COLOR;
        }
        else if( stricmp( s+6, "SEPARATE" ) == 0 ) {
            DoColor = CT_SEPARATE;
        }
    }
    else if( strnicmp( s, "ROT90=", 6 ) == 0 ) {
        DoRotate = stricmp( s + 6, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "SCALE=", 6 ) == 0 ) {
        DoScale = stricmp( s + 6, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "MIRROR=", 7 ) == 0 ) {
        DoMirror = stricmp( s + 7, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "INVERT=", 7 ) == 0 ) {
        DoInvert = stricmp( s + 7, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "PROOF=", 6 ) == 0 ) {
        DoProof = atoi( s + 6 );
    }
    else if( strnicmp( s, "GRADQUAL=", 9 ) == 0 ) {
        GradQual = atoi( s + 9 );
    }
    else if( strnicmp( s, "PROP=", 5 ) == 0 ) {
        Prop = (Properties)atoi( s + 5 );
    }
    else if( strnicmp( s, "DOCYAN=", 7 ) == 0 ) {
        DoCyan = stricmp( s+7, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "DOMAGENTA=", 10 ) == 0 ) {
        DoMagenta = stricmp( s+10, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "DOYELLOW=", 9 ) == 0 ) {
        DoYellow = stricmp( s+9, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "DOBLACK=", 8 ) == 0 ) {
        DoBlack = stricmp( s+8, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "CYANANGLE=", 10 ) == 0 ) {
        AngleC = atof( s+10 );
    }
    else if( strnicmp( s, "MAGENTAANGLE=", 13 ) == 0 ) {
        AngleM = atof( s+13 );
    }
    else if( strnicmp( s, "YELLOWANGLE=", 12 ) == 0 ) {
        AngleY = atof( s+12 );
    }
    else if( strnicmp( s, "BLACKANGLE=", 11 ) == 0 ) {
        AngleK = atof( s+11 );
    }
    else if( strnicmp( s, "CYANFREQ=", 9 ) == 0 ) {
        FreqC = atof( s+9 );
    }
    else if( strnicmp( s, "MAGENTAFREQ=", 12 ) == 0 ) {
        FreqM = atof( s+12 );
    }
    else if( strnicmp( s, "YELLOWFREQ=", 11 ) == 0 ) {
        FreqY = atof( s+11 );
    }
    else if( strnicmp( s, "BLACKFREQ=", 10 ) == 0 ) {
        FreqK = atof( s+10 );
    }
    else if( strnicmp( s, "BG=", 3 ) == 0 ) {
        PctBG = atof( s+3 );
    }
    else if( strnicmp( s, "UCR=", 4 ) == 0 ) {
        PctUCR = atof( s+4 );
    }
    else if( strnicmp( s, "COPIES=", 7 ) == 0 ) {
        NumCopies = atoi( s + 7 );
    }
    else if( strnicmp( s, "PVPAGE=", 7 ) == 0 ) {
        DoPVPage = stricmp( s+7, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "WIN=", 4 ) == 0 ) {
        WindowPtr = atoi( s + 4 );
    }
    else if( strnicmp( s, "ASKUSER=", 8 ) == 0 ) {
        GetReq = stricmp( s + 8, TRUESTR ) == 0;
    }
}


void FileCB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    static char
        *FullName,
        OutDir[320],
        OutName[81];

    switch( Which ) {
    case GAD_OUTPUT :
        if( GList[GAD_OUTPUT].IVal == CT_SEPARATE ) {
            GList[GAD_CYAN].Flags &= ~S_DISABLED;
            GList[GAD_MAGENTA].Flags &= ~S_DISABLED;
            GList[GAD_YELLOW].Flags &= ~S_DISABLED;
            GList[GAD_BLACK].Flags &= ~S_DISABLED;
        }
        else {
            GList[GAD_CYAN].Flags |= S_DISABLED;
            GList[GAD_MAGENTA].Flags |= S_DISABLED;
            GList[GAD_YELLOW].Flags |= S_DISABLED;
            GList[GAD_BLACK].Flags |= S_DISABLED;
        }
        ModifyGad( GList, GAD_CYAN );
        ModifyGad( GList, GAD_MAGENTA );
        ModifyGad( GList, GAD_YELLOW );
        ModifyGad( GList, GAD_BLACK );
        break;

    case GAD_PAR :
        strcpy( GList[GAD_DEST].PVal, "Par:" );
        ModifyGad( GList, GAD_DEST );
        break;

    case GAD_SER :
        strcpy( GList[GAD_DEST].PVal, "Ser:" );
        ModifyGad( GList, GAD_DEST );
        break;

    case GAD_FILE :
        MyIntWin = GetGadWin( GList );
        if( GetFileName( OutDir, OutName, "Save EPSF:" ) ) {
            FullName = GList[GAD_DEST].PVal;
            strcpy( FullName, OutDir );
            if( *FullName && (FullName[strlen(FullName)-1] != ':') &&
                             (FullName[strlen(FullName)-1] != '/') )
            {
                strcat( FullName, "/" );
            }
            strcat( FullName, OutName );
        }
        else {
            return;
        }
        ModifyGad( GList, GAD_DEST );
        break;

    case GAD_SAVE :
        ReqToVars( GList );
        SaveSettings();
        break;

    case GAD_PVPAGE :
        if( GList[GAD_PVPAGE].Flags & S_SELECTED ) {
            (void)sprintf( WidthBuff, G_FMT, PlotWidth );   TRUNC(WidthBuff);
            (void)sprintf( HeightBuff, G_FMT, PlotHeight ); TRUNC(HeightBuff);
            GList[GAD_WIDTH].Flags |= S_DISABLED;
            GList[GAD_HEIGHT].Flags |= S_DISABLED;
        }
        else {
            (void)sprintf( WidthBuff, G_FMT, Width );   TRUNC(WidthBuff);
            (void)sprintf( HeightBuff, G_FMT, Height ); TRUNC(HeightBuff);
            GList[GAD_WIDTH].Flags &= ~S_DISABLED;
            GList[GAD_HEIGHT].Flags &= ~S_DISABLED;
        }
        ModifyGad( GList, GAD_WIDTH );
        ModifyGad( GList, GAD_HEIGHT );
        break;
    }

}


void CopyXY( int X, int Y, int *RX, int *RY )
{
    *RX = X;    *RY = Y;
}


void PutPrologue( void )
{
    long
        tm;
    int
        i, t,
        MX, MY,
        LX, LY,
        UX, UY;
    struct FontCache
        *Needed, *Supplied,
        *Curr;

    ProloguePut = 1;

    if( DoRotate ) {
        MX = 0.5 + 72*Height;
        MY = 0.5 + 72*Width;
    }
    else {
        MX = 0.5 + 72*Width;
        MY = 0.5 + 72*Height;
    }

    for( i = 0; Prologue[i]; i++ ) {
        switch( i ) {
        case HEAD_INDEX :
            fputs( Prologue[i], OutFile );
            putc( '\n', OutFile );
            break;
        case PAGES_INDEX :
            fprintf( OutFile, Prologue[i], NumPages );
            break;
        case BOUNDS_INDEX :
            CopyXY( XYI(Prop->O_XMIN, Prop->O_YMIN), &LX, &LY );
            CopyXY( XYI(Prop->O_XMAX, Prop->O_YMAX), &UX, &UY );
            if( UX < LX )       { t = UX; UX = LX; LX = t; }
            if( UY < LY )       { t = UY; UY = LY; LY = t; }
            UX++;       UY++;
            if( LX < 0 )        LX = 0;
            if( LX > MX )       LX = MX;
            if( LY < 0 )        LY = 0;
            if( LY > MY )       LY = MY;
            fprintf( OutFile, Prologue[i], LX, LY, UX, UY );
            break;
        case TITLE_INDEX :
            if( Prop->DocName && *Prop->DocName ) {
                fprintf( OutFile, Prologue[i], Prop->DocName );
            }
            break;
        case DATE_INDEX :
            time(&tm);
            fprintf( OutFile, Prologue[i], ctime(&tm) );
            break;
        case DOC_COMPS_INDEX :
            if( DoColor == CT_SEPARATE ) {
                fprintf( OutFile, Prologue[i],
                                DoCyan ? " Cyan" : "",
                                DoMagenta ? " Magenta" : "",
                                DoYellow ? " Yellow" : "",
                                DoBlack ? " Black" : "" );
            }
            break;
        case DOC_FONTS_USED :
            if( Cache ) {
                fprintf( OutFile, "%%%%DocumentFonts: %s\n", Cache->FontName );
                if( Cache->FontPath ) {
                    Needed = 0;
                    Supplied = Cache;
                }
                else {
                    Needed = Cache;
                    Supplied = 0;
                }
                for( Curr = Cache->Next; Curr; Curr = Curr->Next ) {
                    fprintf( OutFile, "%%%%+%s\n", Curr->FontName );
                    if( Curr->FontPath ) {
                        if( !Supplied ) Supplied = Curr;
                    }
                    else {
                        if( !Needed )   Needed = Curr;
                    }
                }
                if( Needed ) {
                    fprintf( OutFile, "%%%%DocumentNeededFonts: %s\n",
                                        Needed->FontName );
                    for( Curr = Needed->Next; Curr; Curr = Curr->Next ) {
                        if( !Curr->FontPath ) {
                            fprintf( OutFile, "%%%%+%s\n", Curr->FontName );
                        }
                    }
                }
                if( Supplied ) {
                    fprintf( OutFile, "%%%%DocumentSuppliedFonts: %s\n",
                                        Supplied->FontName );
                    for( Curr = Needed->Next; Curr; Curr = Curr->Next ) {
                        if( Curr->FontPath ) {
                            fprintf( OutFile, "%%%%+%s\n", Curr->FontName );
                        }
                    }
                }

            }
            fputs( Prologue[i], OutFile );
            putc( '\n', OutFile );
            break;
        default :
            fputs( Prologue[i], OutFile );
            putc( '\n', OutFile );
            break;
        }
    }

    Bounds[0] = OffsX+MX;
    Bounds[1] = OffsY+MY;

    /* Define all of the fonts */
    for( Curr = Cache; Curr; Curr = Curr->Next ) {
        if( Curr->FontPath ) {
            DownloadFont( Curr->FontName, Curr->FontPath );
        }
        else {
            fprintf( OutFile, "%%%%IncludeFont: %s\n", Curr->FontName );
        }
    }
    for( Curr = Cache; Curr; Curr = Curr->Next ) {
        if( !(Curr->Flag & 1) ) {
            fprintf( OutFile, "/FID_%d /%s DF\n", Curr->ID, Curr->FontName );
        }
    }

    for( i = 0; BeginPict[i]; i++ ) {
        switch( i ) {
        case PAGE_PARMS_INDEX :
            fprintf( OutFile, BeginPict[i], MX, MY );
            break;
        default :
            fputs( BeginPict[i], OutFile ); putc( '\n', OutFile );
            break;
        }
    }

    for( i = 0; BeginPage[i]; i++ ) {
        switch( i ) {
        case PAGE_INDEX :
            fprintf( OutFile, BeginPage[i], CurrPage, CurrPage );
            break;
        case SCREEN_INDEX :
            if( DoColor == CT_SEPARATE ) {
                switch( CurrComponent ) {
                case 0 :
                    fprintf( OutFile, BeginPage[i], FreqC, AngleC );
                    break;
                case 1 :
                    fprintf( OutFile, BeginPage[i], FreqM, AngleM );
                    break;
                case 2 :
                    fprintf( OutFile, BeginPage[i], FreqY, AngleY );
                    break;
                case 3 :
                    fprintf( OutFile, BeginPage[i], FreqK, AngleK );
                    break;
                }
            }
            break;
        case COMP_INDEX :
            if( DoColor == CT_SEPARATE ) {
                fprintf( OutFile, BeginPage[i], CMYKNames[CurrComponent] );
            }
            break;
        default :
            fputs( BeginPage[i], OutFile );
            break;
        }
    }

    fprintf( OutFile, "NN %d %d MT\n", (int)OffsX, (int)OffsY );
    fprintf( OutFile, "%d %d LT\n", (int)OffsX, Bounds[1] );
    fprintf( OutFile, "%d %d LT\n", Bounds[0], Bounds[1] );
    fprintf( OutFile, "%d %d LT\n", Bounds[0], (int)OffsY );
    fprintf( OutFile, "%d %d LT\n", (int)OffsX, (int)OffsY );
    if( DoInvert ) {
        fprintf( OutFile, "GS 0 SG FI GR\n" );
    }
    fprintf( OutFile, "CL NN\n" );

    fflush( OutFile );
}


void PS_DefFont( Driver D, char *FontName, char *FontPath, int ID, int Flag )
{
    struct FontCache
        *New;

    New = malloc( sizeof(struct FontCache) );
    if( !New )  return;
    if( FontPath ) {
        New->FontPath = malloc( strlen( FontPath ) + 1 );
        if( !New->FontPath )    return;
        (void)strcpy( New->FontPath, FontPath );
    }
    else {
        New->FontPath = 0;
    }
    New->FontName = malloc( strlen( FontName ) + 1 );
    if( !New->FontName )        return;
    (void)strcpy( New->FontName, FontName );

    New->Next = Cache;
    Cache = New;
    New->ID = ID;
    New->Flag = Flag;
}

int PutColor( int c, int m, int y, int k )
{
    int
        g,
        Result;

    switch( DoColor ) {
    case CT_MONO :
        c += k; if( c > 255 ) c = 255; if( c < 0 ) c = 0;
        m += k; if( m > 255 ) m = 255; if( m < 0 ) m = 0;
        y += k; if( y > 255 ) y = 255; if( y < 0 ) y = 0;
        c = 255 - c; m = 255 - m; y = 255 - y; k = 0;
        g = RGB_TO_I( c, m, y );

        if( DoInvert )  g = 255 - g;
        fprintf( OutFile, "%g SG ", g / 255.0 );
        return 0;

    case CT_COLOR :
        if( DoInvert ) {
            c += k; if( c > 255 ) c = 255; if( c < 0 ) c = 0;
            m += k; if( m > 255 ) m = 255; if( m < 0 ) m = 0;
            y += k; if( y > 255 ) y = 255; if( y < 0 ) y = 0;
            c = 255 - c; m = 255 - m; y = 255 - y; k = 0;
        }
        fprintf( OutFile, "%g %g %g %g SC ", c/255., m/255., y/255., k/255. );
        return 0;

    case CT_SEPARATE :
        switch( CurrComponent ) {
        case 0 : g = c; break;
        case 1 : g = m; break;
        case 2 : g = y; break;
        case 3 : g = k; break;
        }

        Result = g != 0;

        if( !DoInvert ) g = 255 - g;
        fprintf( OutFile, "%g SG ", g / 255.0 );
        return Result;
    }
}


void PS_DrawChar( Driver D, int ch, int ID, void *Parms )
{
    float
        W, H,
        *FParms;
    int
        c, m, y, k;
    struct FontCache
        *Curr;

    if( !ProloguePut )  PutPrologue();

    FParms = Parms;

    W = SC( (FParms[4] - FParms[2]) );
    H = SC( (FParms[5] - FParms[3]) );

    if( !Last || (Last->ID != ID) ) {
        for( Curr = Cache; Curr; Curr = Curr->Next ) {
            if( Curr->ID == ID )        break;
        }
        if( !Curr )     return;
        Last = Curr;
        Last->Width = Last->Height = 1e38;
    }

    if( (Last->Width != W) || (Last->Height != H) ) {
        if( DoRotate ) {
            if( Last->Flag & 1 ) {
                fprintf( OutFile, "/%s [0 %g %g 0 0 0] SF\n",
                        Last->FontName, H, DoMirror ? W : -W );
            }
            else {
                fprintf( OutFile, "/FID_%d [0 %g %g 0 0 0] SF\n",
                        Last->ID, H, DoMirror ? W : -W );
            }
        }
        else {
            if( Last->Flag & 1 ) {
                fprintf( OutFile, "/%s [%g 0 0 %g 0 0] SF\n",
                        Last->FontName, W, DoMirror ? -H : H );
            }
            else {
                fprintf( OutFile, "/FID_%d [%g 0 0 %g 0 0] SF\n",
                        Last->ID, W, DoMirror ? -H : H );
            }
        }
        Last->Width = W;        Last->Height = H;
    }

    c = CMap[4*FillColor  ];
    m = CMap[4*FillColor+1];
    y = CMap[4*FillColor+2];
    k = CMap[4*FillColor+3];
    (void)PutColor( c, m, y, k );
    fprintf( OutFile, "%g %g MT <%02X> CH\n", XY(FParms[0],FParms[1]), ch );
}

void PS_Polygon( Driver D, void *Poly, int NumVerts )
{
}


#define min3(a,b,c)     ((a<b?a:b)<c?(a<b?a:b):c)

void RGBtoCMYK( int R, int G, int B, int *C, int *M, int *Y, int *K )
{
    int
        ic, im, iy, ik,
        UCR;

    ic = 255 - R;
    im = 255 - G;
    iy = 255 - B;
    ik = min3(ic,im,iy);

    UCR = PctUCR*ik/100.0 + 0.5;
    ic -= UCR; if( ic < 0 ) ic = 0; if( ic > 255 ) ic = 255;
    im -= UCR; if( im < 0 ) im = 0; if( im > 255 ) im = 255;
    iy -= UCR; if( iy < 0 ) iy = 0; if( iy > 255 ) iy = 255;
    ik = PctBG*ik/100.0 + 0.5;
    if( ik < 0 ) ik = 0; if( ik > 255 ) ik = 255;

    if( DoInvert ) {
        *C = ic; *M = im; *Y = iy; *K = ik;
    }
    else {
        *C = 255 - ic; *M = 255 - im; *Y = 255 - iy; *K = 255 - ik;
    }
}

void CMYKtoRGB( int C, int M, int Y, int K, int *R, int *G, int *B )
{
    C += K; M += K; Y += K;
    if( C > 255 )       C = 255;
    if( M > 255 )       M = 255;
    if( Y > 255 )       Y = 255;

    *R = 255 - C;
    *G = 255 - M;
    *B = 255 - Y;
}


void PrintEdge( void )
{
    float
        tw, ew;
    int
        i,
        c, m, y, k;

    if( EdgeType ) {
        ew = SC(EdgeWeight);
        if( EdgeType == 1 ) {
            fprintf( OutFile, "NL SD\n" );
        }
        else {
            tw = ew;
            if( tw < 1.5 )      tw = 1.5;
            fprintf( OutFile, "[ " );
            for( i = 0; i < EdgeSize[EdgeType]; i++ ) {
                fprintf( OutFile, "%g ", EdgeArray[EdgeType][i]*tw );
            }
            fprintf( OutFile, "] SD\n" );
        }
        c = CMap[4*EdgeColor];
        m = CMap[4*EdgeColor+1];
        y = CMap[4*EdgeColor+2];
        k = CMap[4*EdgeColor+3];
        if( PutColor( c, m, y, k ) ) {
            ew += TrapTab[4*EdgeColor+CurrComponent] / 500.0;
        }
        fprintf( OutFile, "%d LC %d SJ %g SW ST\n",
                        EdgeCap, EdgeJoin, ew );
    }
}


void PrintPoints( float *Points, int NumVerts, int Close )
{
    int
        NextMove,
        i;

    fprintf( OutFile, "NN\n" );
    NextMove = 1;
    for( i = 0; i < NumVerts; i++ ) {
        if( ((long *)Points)[2*i] == INDICATOR ) {
            if( ((long *)Points)[2*i+1] & IND_MOVETO ) {
                NextMove = 1;
            }
            if( ((long *)Points)[2*i+1] & IND_SPLINE ) {
                if(  NextMove ) {
                    fprintf( OutFile, "%s%g %g MT\n", (Close && i) ? "CP " : "",
                                XY(Points[2*i+2], Points[2*i+3]) );
                    NextMove = 0;
                }
                else if( (i < 1) || (((long *)Points)[2*i-2] == INDICATOR) ||
                        (Points[2*i-2] != Points[2*i+2]) ||
                        (Points[2*i-1] != Points[2*i+3]) )
                {
                    fprintf( OutFile, "%g %g LT\n",
                                        XY(Points[2*i+2], Points[2*i+3]) );
                }
                fprintf( OutFile, "%g %g ", XY(Points[2*i+4], Points[2*i+5]) );
                fprintf( OutFile, "%g %g ", XY(Points[2*i+6], Points[2*i+7]) );
                fprintf( OutFile, "%g %g CT\n", XY(Points[2*i+8], Points[2*i+9]) );
                i += 4;
            }
        }
        else if( NextMove ) {
            fprintf( OutFile, "%s%g %g MT\n", (Close && i) ? "CP " : "",
                        XY(Points[2*i], Points[2*i+1]) );
            NextMove = 0;
        }
        else if( (i < 1) || (((long *)Points)[2*i-2] == INDICATOR) ||
                (Points[2*i-2] != Points[2*i  ]) ||
                (Points[2*i-1] != Points[2*i+1]) )
        {
            fprintf( OutFile, "%g %g LT\n", XY(Points[2*i], Points[2*i+1]) );
        }
    }
    if( Close && NumVerts ) {
        fprintf( OutFile, "CP\n" );
    }
}


void PS_PolyLine( Driver D, void *Poly, int NumVerts, int Close )
{
    int
        c, m, y, k,
        DoTrap;
    float
        ew;

    if( !ProloguePut )  PutPrologue();

    PrintPoints( (float *)Poly, NumVerts, Close );

    if( Close ) {
        if( FillType == 1 ) {   /* Color fill */
            c = CMap[4*FillColor];
            m = CMap[4*FillColor+1];
            y = CMap[4*FillColor+2];
            k = CMap[4*FillColor+3];
            DoTrap = PutColor( c, m, y, k );
            fputs( (EdgeType || DoTrap) ? "GS FI GR\n" : "FI\n", OutFile );
            ew = TrapTab[4*FillColor+CurrComponent] / 500.0;
            if( DoTrap && (ew > 0.0) ) {
                fprintf( OutFile, "NL SD 0 SJ %g SW ST\n", ew );
            }
        }
        else if( FillType == -1 ) {
            c =  FillColor >> 24  & 0xFF;
            m = (FillColor >> 16) & 0xFF;
            y = (FillColor >> 8)  & 0xFF;
            k =  FillColor        & 0xFF;
            (void)PutColor( c, m, y, k );
            fputs( EdgeType ? "GS FI GR\n" : "FI\n", OutFile );
        }
    }
    PrintEdge();
    fflush( OutFile );
}


void PS_ClipToPath( Driver D, void *Poly, int NumVerts )
{
    if( !ProloguePut )  PutPrologue();

    PrintPoints( (float *)Poly, NumVerts, 1 );
    fprintf( OutFile, "GS CL NN\n" );

    fflush( OutFile );
}

void PS_NewTile( Driver D, int LastX )
{
    int
        i;

    for( i = 0; EndPage[i]; i++ ) {
        switch( i ) {
        case COPIES_INDEX :
            fprintf( OutFile, EndPage[i], NumCopies );
            break;
        case ENDCOMP_INDEX :
            if( DoColor == CT_SEPARATE ) {
                fputs( EndPage[i], OutFile );
                putc( '\n', OutFile );
            }
            break;
        default :
            fputs( EndPage[i], OutFile );
            putc( '\n', OutFile );
            break;
        }
    }

    CurrPage++;

    switch( CurrComponent ) {
    case 0 :
        if( DoMagenta )         CurrComponent = 1;
        else if( DoYellow )     CurrComponent = 2;
        else                    CurrComponent = 3;
        break;
    case 1 :
        if( DoYellow )          CurrComponent = 2;
        else                    CurrComponent = 3;
        break;
    case 2 :
                                CurrComponent = 3;
        break;
    case 3 :
        break;
    }

    if( CurrPage <= NumPages ) {
        for( i = 0; BeginPage[i]; i++ ) {
            switch( i ) {
            case PAGE_INDEX :
                fprintf( OutFile, BeginPage[i], CurrPage, CurrPage );
                break;
            case SCREEN_INDEX :
                if( DoColor == CT_SEPARATE ) {
                    switch( CurrComponent ) {
                    case 0 :
                        fprintf( OutFile, BeginPage[i], FreqC, AngleC );
                        break;
                    case 1 :
                        fprintf( OutFile, BeginPage[i], FreqM, AngleM );
                        break;
                    case 2 :
                        fprintf( OutFile, BeginPage[i], FreqY, AngleY );
                        break;
                    case 3 :
                        fprintf( OutFile, BeginPage[i], FreqK, AngleK );
                        break;
                    }
                }
                break;
            case COMP_INDEX :
                if( DoColor == CT_SEPARATE ) {
                    fprintf( OutFile, BeginPage[i], CMYKNames[CurrComponent] );
                }
                break;
            default :
                fputs( BeginPage[i], OutFile );
                break;
            }
        }

        if( DoInvert ) {
            fprintf( OutFile, "NN %d %d MT\n", (int)OffsX, (int)OffsY );
            fprintf( OutFile, "%d %d LT\n", (int)OffsX, Bounds[1] );
            fprintf( OutFile, "%d %d LT\n", Bounds[0], Bounds[1] );
            fprintf( OutFile, "%d %d LT\n", Bounds[0], (int)OffsY );
            fprintf( OutFile, "%d %d LT\n", (int)OffsX, (int)OffsY );
            fprintf( OutFile, "0 SG FI\n" );
        }
    }

}

void PS_EndClip( Driver D )
{
    fprintf( OutFile, "GR NN\n" );
    fflush( OutFile );
}


void PS_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
    if( !ProloguePut )  PutPrologue();

    fprintf( OutFile, "NN %g %g MT %g %g LT\n", XY(X1,Y1), XY(X2,Y2) );
    PrintEdge();
    fflush( OutFile );
}


void PS_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
    EdgeType = Typ;     EdgeColor = Val;
    EdgeWeight = Wgt;
    switch( Join & 3 ) {
    case 1 :    EdgeJoin = 0;   break;
    case 2 :    EdgeJoin = 2;   break;
    case 3 :    EdgeJoin = 1;   break;
    default :   EdgeJoin = 0;   break;
    }
    switch( Join & 0x0C ) {
    case 0x00 : EdgeCap = 0;    break;
    case 0x04 : EdgeCap = 2;    break;
    case 0x08 : EdgeCap = 1;    break;
    }
}


void PS_SetPolyType( Driver D, int Typ, int Val, int FCol )
{
    if( Typ == -1 ) {
        FillType = -1;
    }
    else {
        FillType = Typ == 1;
    }
    FillColor = Val;
}


void PS_Null()
{
}

void PS_DefRast( Driver D, char *FileName, int ID )
{
    Image
        *Curr, *New;
    void
        *Handle;
    unsigned char
        *Red, *Green, *Blue;
    int
        i, j, w,
        r, g, b;

    New = malloc( sizeof(Image) );
    if( !New ) {
        return;
    }

    for( Curr = Images; Curr; Curr = Curr->Next ) {
        if( stricmp( Curr->ImageName, FileName ) == 0 ) {
            *New = *Curr;
            New->ImageID = ID;
            New->Next = Images;
            Images = New;
            return;
        }
    }

    Handle = ILBMhandler.OpenImage( FileName, New );
    if( !Handle ) {
        free( New );
        return;
    }

    if( !ILBMhandler.ReadImage( Handle, New ) ) {
        free( New );
        return;
    }

    ILBMhandler.CloseImage( Handle );

    New->ImageName = malloc( strlen(FileName) + 1 );
    if( !New->ImageName ) {
        free( New );
        return;
    }
    strcpy( New->ImageName, FileName );
    New->ImageID = ID;

    switch( New->ImageType ) {
    case IMG_CMAP :
        if( DoInvert && (DoColor != CT_SEPARATE) ) {
            for( i = 0; i < New->CmapSize; i++ ) {
                New->ColorMap[3*i  ] ^= 0xFF;
                New->ColorMap[3*i+1] ^= 0xFF;
                New->ColorMap[3*i+2] ^= 0xFF;
            }
        }

        if( DoColor != CT_MONO )        break;

        for( i = 0; i < New->CmapSize; i++ ) {
            r = New->ColorMap[3*i  ];
            g = New->ColorMap[3*i+1];
            b = New->ColorMap[3*i+2];
            New->ColorMap[i] = RGB_TO_I(r,g,b);
        }

        for( i = 0; i < New->Height; i++ ) {
            Red = GetRow( New->Data0, i );
            if( !Red )  break;
            for( j = 0; j < New->Width; j++ ) {
                g = Red[j];
                Red[j] = New->ColorMap[g];
            }
            PutRow( New->Data0, i );
        }
        New->Data1 = New->Data2 = 0;
        New->ImageType = IMG_MONO;
        break;
    case IMG_RGB :
        if( DoColor != CT_MONO ) {
            if( DoInvert && (DoColor != CT_SEPARATE) ) {
                for( i = 0; i < New->Height; i++ ) {
                    Red = GetRow( New->Data0, i );
                    Green = GetRow( New->Data1, i );
                    Blue = GetRow( New->Data2, i );
                    if( !Red || !Green || !Blue )       break;
                    for( j = 0; j < New->Width; j++ ) {
                        Red[j] ^= 0xFF;
                        Green[j] ^= 0xFF;
                        Blue[j] ^= 0xFF;
                    }
                    PutRow( New->Data0, i );
                    PutRow( New->Data1, i );
                    PutRow( New->Data2, i );
                }
            }
            break;
        }

        for( i = 0; i < New->Height; i++ ) {
            Red = GetRow( New->Data0, i );
            Green = GetRow( New->Data1, i );
            Blue = GetRow( New->Data2, i );
            if( !Red || !Green || !Blue )       break;
            for( j = 0; j < New->Width; j++ ) {
                r = Red[j];
                g = Green[j];
                b = Blue[j];
                Red[j] = RGB_TO_I(r,g,b);
                if( DoInvert )  Red[j] ^= 0xFF;
            }
            PutRow( New->Data0, i );
        }
        DestroyChannel( New->Data1 );
        DestroyChannel( New->Data2 );
        New->Data1 = New->Data2 = 0;
        New->ImageType = IMG_MONO;
        break;
    case IMG_BILEVEL :
        New->Data1 = New->Data2 = 0;
        if( !DoInvert || (DoColor == CT_SEPARATE) )     break;

        w = (New->Width + 7) / 8;
        for( i = 0; i < New->Height; i++ ) {
            Red = GetRow( New->Data0, i );
            if( !Red )  break;
            for( j = 0; j < w; j++ ) {
                Red[j] ^= 0xFF;
            }
            PutRow( New->Data0, i );
        }
        break;
    case IMG_MONO :
        New->Data1 = New->Data2 = 0;
        if( !DoInvert || (DoColor == CT_SEPARATE) )     break;

        for( i = 0; i < New->Height; i++ ) {
            Red = GetRow( New->Data0, i );
            if( !Red )  break;
            for( j = 0; j < New->Width; j++ ) {
                Red[j] ^= 0xFF;
            }
            PutRow( New->Data0, i );
        }
        break;
    default :
        New->Data1 = New->Data2 = 0;
        break;
    }

    New->Next = Images;
    Images = New;
}

void PS_Raster( Driver D, int ID, void *Place )
{
    Image
        *Curr;
    unsigned char
        *R0, *R1, *R2;
    int
        i, j,
        w, h,
        r, g, b,
        c, m, y, k,
        n;
    float
        *FPlace;

    if( !ProloguePut )  PutPrologue();

    for( Curr = Images; Curr; Curr = Curr->Next ) {
        if( Curr->ImageID == ID )       break;
    }
    if( !Curr ) return;

    w = Curr->Width; h = Curr->Height;
    FPlace = Place;

    fprintf( OutFile, "GS %s %g %g %g %g BI\n",
                DoRotate?"true":"false",
                XY(FPlace[0],FPlace[1]), XY(FPlace[2],FPlace[3]) );

    switch( Curr->ImageType ) {
    case IMG_BILEVEL :
        if( DoColor == CT_SEPARATE ) {
            fprintf( OutFile, "%d %d GSI\n", w, h );
        }
        else {
            fprintf( OutFile, "%d %d BWI\n", w, h );
        }
        n = 0;
        if( DoColor != CT_SEPARATE )    w = (w + 7) / 8;
        for( i = 0; i < h; i++ ) {
            R0 = GetRow( Curr->Data0, i );
            if( !R0 )   return;
            if( DoColor == CT_SEPARATE ) {
                switch( CurrComponent ) {
                case 0 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = GETBIT(R0,j)?255:0;
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", c );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 1 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = GETBIT(R0,j)?255:0;
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", m );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 2 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = GETBIT(R0,j)?255:0;
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", y );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 3 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = GETBIT(R0,j)?255:0;
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", k );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                }
            }
            else {
                for( j = 0; j < w; j++ ) {
                    fprintf( OutFile, "%02X", R0[j] );
                    n++;
                    if( (n % 35) == 0 ) putc( '\n', OutFile );
                }
            }
        }
        putc( '\n', OutFile );
        break;
    case IMG_MONO :
        fprintf( OutFile, "%d %d GSI\n", w, h );
        n = 0;
        for( i = 0; i < h; i++ ) {
            R0 = GetRow( Curr->Data0, i );
            if( !R0 )   return;
            if( DoColor == CT_SEPARATE ) {
                switch( CurrComponent ) {
                case 0 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = R0[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", c );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 1 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = R0[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", m );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 2 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = R0[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", y );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 3 :
                    for( j = 0; j < w; j++ ) {
                        r = g = b = R0[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", k );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                }
            }
            else {
                for( j = 0; j < w; j++ ) {
                    fprintf( OutFile, "%02X", R0[j] );
                    n++;
                    if( (n % 35) == 0 ) putc( '\n', OutFile );
                }
            }
        }
        putc( '\n', OutFile );
        break;
    case IMG_CMAP :
        if( DoColor == CT_SEPARATE ) {
            fprintf( OutFile, "%d %d GSI\n", w, h );
        }
        else {
            fprintf( OutFile, "%d %d RGBI\n", w, h );
        }
        n = 0;
        for( i = 0; i < h; i++ ) {
            R0 = GetRow( Curr->Data0, i );
            if( !R0 )   return;
            if( DoColor == CT_SEPARATE ) {
                switch( CurrComponent ) {
                case 0 :
                    for( j = 0; j < w; j++ ) {
                        b = R0[j];
                        r = Curr->ColorMap[3*b  ];
                        g = Curr->ColorMap[3*b+1];
                        b = Curr->ColorMap[3*b+2];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", c );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 1 :
                    for( j = 0; j < w; j++ ) {
                        b = R0[j];
                        r = Curr->ColorMap[3*b  ];
                        g = Curr->ColorMap[3*b+1];
                        b = Curr->ColorMap[3*b+2];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", m );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 2 :
                    for( j = 0; j < w; j++ ) {
                        b = R0[j];
                        r = Curr->ColorMap[3*b  ];
                        g = Curr->ColorMap[3*b+1];
                        b = Curr->ColorMap[3*b+2];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", y );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 3 :
                    for( j = 0; j < w; j++ ) {
                        b = R0[j];
                        r = Curr->ColorMap[3*b  ];
                        g = Curr->ColorMap[3*b+1];
                        b = Curr->ColorMap[3*b+2];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", k );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                }
            }
            else {
                for( j = 0; j < w; j++ ) {
                    b = R0[j];
                    r = Curr->ColorMap[3*b  ];
                    g = Curr->ColorMap[3*b+1];
                    b = Curr->ColorMap[3*b+2];
                    fprintf( OutFile, "%02X%02X%02X", r, g, b );
                    n++;
                    if( (n % 10) == 0 ) putc( '\n', OutFile );
                }
            }
        }
        putc( '\n', OutFile );
        break;
    case IMG_RGB :
        if( DoColor == CT_SEPARATE ) {
            fprintf( OutFile, "%d %d GSI\n", w, h );
        }
        else {
            fprintf( OutFile, "%d %d RGBI\n", w, h );
        }
        n = 0;
        for( i = 0; i < h; i++ ) {
            R0 = GetRow( Curr->Data0, i );
            R1 = GetRow( Curr->Data1, i );
            R2 = GetRow( Curr->Data2, i );
            if( !R0 || !R1 || !R2 )     return;
            if( DoColor == CT_SEPARATE ) {
                switch( CurrComponent ) {
                case 0 :
                    for( j = 0; j < w; j++ ) {
                        r = R0[j]; g = R1[j]; b = R2[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", c );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 1 :
                    for( j = 0; j < w; j++ ) {
                        r = R0[j]; g = R1[j]; b = R2[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", m );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 2 :
                    for( j = 0; j < w; j++ ) {
                        r = R0[j]; g = R1[j]; b = R2[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", y );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                case 3 :
                    for( j = 0; j < w; j++ ) {
                        r = R0[j]; g = R1[j]; b = R2[j];
                        RGBtoCMYK( r, g, b, &c, &m, &y, &k );
                        fprintf( OutFile, "%02X", k );
                        n++;
                        if( (n % 35) == 0 )     putc( '\n', OutFile );
                    }
                    break;
                }
            }
            else {
                for( j = 0; j < w; j++ ) {
                    r = R0[j]; g = R1[j]; b = R2[j];
                    fprintf( OutFile, "%02X%02X%02X", r, g, b );
                    n++;
                    if( (n % 10) == 0 ) putc( '\n', OutFile );
                }
            }
        }
        putc( '\n', OutFile );
        break;
    }
    fputs( "GR\n", OutFile );
}


void DownloadFont( char *FontName, char *FileName )
{
    FILE
        *FontFile;
    static int
        Erred;
    int
        State,
        Done,
        ch, n;
    long
        Length;

    FontFile = fopen( FileName, "r" );
    if( !FontFile ) {
        if( !Erred ) {
            Error( "Font download failed; can't find all fonts", "OK" );
            Erred = 1;
        }
        return;
    }

    fprintf( OutFile, "%%%%BeginFont: %s\n", FontName );
    ch = getc( FontFile );
    if( ch == 0x80 ) {
        /* A PFB! */
        Done = 0;
        while( !Done ) {
            State = getc( FontFile );
            switch( State ) {
            case 1 :    /* Clear text */
                Length = getc( FontFile );
                Length |= getc( FontFile ) << 8;
                Length |= getc( FontFile ) << 16;
                Length |= getc( FontFile ) << 24;
                for( n = 0; n < Length; n++ ) {
                    ch = getc( FontFile );
                    if( ch == '\r' )    ch = '\n';
                    putc( ch, OutFile );
                }
                break;
            case 2 :    /* Binary hex */
                Length = getc( FontFile );
                Length |= getc( FontFile ) << 8;
                Length |= getc( FontFile ) << 16;
                Length |= getc( FontFile ) << 24;
                for( n = 0; n < Length; n++ ) {
                    ch = getc( FontFile );
                    fprintf( OutFile, "%02X", ch );
                    if( (n%35) == 34 )  putc( '\n', OutFile );
                }
                putc( '\n', OutFile );
                break;
            case 3 :    /* End-of-file */
                Done = 1;
                break;
            }
            if(!Done ) {
                ch = getc( FontFile );
                if( ch != 0x80 )        Done = 1;
            }
        }
    }
    else {
        while( ch != EOF ) {
            if( ch == '\r' )    ch = '\n';
            putc( ch, OutFile );
            ch = getc( FontFile );
        }
    }
    fclose( FontFile );
    fputs( "%%EndFont\n", OutFile );
}

/*** EOF postscript.c ***/
