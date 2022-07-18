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
/* ProVector semaphoring routines */
#define RF_LOCK           1             /* Lock */
#define RF_UNLOCK         2             /* UnLock */

/* Object selection routines */
#define RF_OBJECT_AT    101             /* Obj = ObjectAt       X, Y */
#define RF_SELECT_OBJ   102             /* SelectObj            Obj */
#define RF_SELECTED     103             /* N = Selected         Obj */
#define RF_UNSELECT     104             /* UnSelect             Obj */
#define RF_SELECT_LIST  105             /* SelectList Var           */
#define RF_SEL_EXTENT   106             /* SelExtent Var            */

/* Object manipulation routines */
#define RF_DELETE       201             /* Delete       Obj */
#define RF_CLONE        202             /* Obj = Clone  Obj, DX, DY */

#define RF_SMOOTH_OBJ   203             /* Obj = SmoothObj Obj */
#define RF_UNSMOOTH_OBJ 204             /* Obj = UnSmoothObj Obj */
#define RF_MOVE         205             /* Move         Obj, DX, DY */
#define RF_CH_POINTS    206             /* ChangePoints Obj N Var */
#define RF_SIZE         207             /* Size         Obj,PX,PY,XS,YS */
#define RF_ROTATE       208             /* Rotate       Obj,PX,PY,Angle */
#define RF_CH_TYPE      209             /* ChangeType   Obj, N */
#define RF_CH_FILL_TYPE 210             /* ChangeFillType       Obj, N */
#define RF_CH_EDGE_TYPE 211             /* ChangeEdgeType       Obj, N */
#define RF_CH_FILL_VAL  212             /* ChangeFillVal        Obj, N */
#define RF_CH_EDGE_VAL  213             /* ChangeEdgeVal        Obj, N */
#define RF_CH_EDGE_WIDTH 214            /* ChangeEdgeWidth      Obj, N */
#define RF_CH_TEXT      215             /* ChangeText           Obj, S */
#define RF_CH_FONT      216             /* ChangeFont           Obj, S */
#define RF_CH_LINE_JOIN 217             /* ChangeLineJoin       Obj N */

#define RF_BREAK_OBJ    218             /* BreakObj             N Objs */
#define RF_JOIN_OBJS    219             /* Obj = JoinObjs       N Objs */
#define RF_RE_LAYER     220             /* ReLayer              Obj Layer */
#define RF_UNGROUP      221             /* UnGroup      Obj */
#define RF_GROUP        222             /* Obj = Group  Var */
#define RF_FRONT        223             /* Front        Obj */
#define RF_FORWARD      224             /* Forward      Obj */
#define RF_BACK         225             /* Back         Obj */
#define RF_BACKWARD     226             /* Backward     Obj */

#define RF_ALIGN        227             /* Align N Objs {UL|UR|LL|LR|CENT}
                                                        {RELATIVE|GRID}
                                                        {HORIZ|VERT|BOTH} */

#define RF_SKEW         228             /* Skew Obj PX PY SX SY */
#define RF_MIRROR       229             /* Mirror Obj PX PY SX SY */

/* Object utility routines */
#define RF_OBJ_TYPE     301             /* N = TypeOf   Obj */
#define RF_FILL_TYPE    302             /* N = FillType Obj */
#define RF_EDGE_TYPE    303             /* N = EdgeType Obj */
#define RF_FILL_VAL     304             /* N = FillVal Obj */
#define RF_EDGE_VAL     305             /* N = EdgeVal Obj */
#define RF_EDGE_WIDTH   306             /* N = EdgeWidth Obj */
#define RF_GET_POINTS   307             /* GetPoints Obj, Var */
#define RF_GET_TEXT     308             /* S = GetText Obj */
#define RF_GET_FONT     309             /* S = GetFont Obj */
#define RF_GROUP_OBJ    310             /* Obj = GroupObj Obj */
#define RF_FIRST_OBJ    311             /* Obj = FirstObj Layer */
#define RF_NEXT_OBJ     312             /* Obj = NextObj Obj */
#define RF_OBJ_EXTENT   313             /* ObjExtent Obj Var */
#define RF_LINE_JOIN    314             /* N = LineJoin Obj */
#define RF_LAYER_OF     315             /* Name = LayerOf Obj */
#define RF_GET_ATTRS    316             /* GetAttrs Obj Attrs */
#define RF_SET_ATTRS    317             /* SetAttrs Obj Attrs */
#define RF_GET_CURR_ATTRS       318     /* GetCurrAttrs Attrs */
#define RF_SET_CURR_ATTRS       319     /* SetCurrAttrs Attrs */
#define RF_CVT_PATHS    320             /* CvtToPath Obj */

/* Object creation routines */
#define RF_POLYGON      401             /* Obj = Polygon N Var */
#define RF_POLYLINE     402             /* Obj = PolyLine N Var */
#define RF_TEXT         403             /* Obj = Text Str,X,Y,XW,YW,Ang */
#define RF_ARC          404             /* Obj = Arc CX CY RX RY A1 A2 */
#define RF_REXX         405             /* Obj = Rexx Obj CallBackRout */
#define RF_BITMAP       406             /* Obj = Bitmap "Path" */
#define RF_TEXTPATH     407             /* Obj = TextPath Str,XW,YW,N,Points */
#define RF_MASK         408             /* Obj = Mask Var */

/* Project manipulation routines */
#define RF_NEW_PROJ     501             /* Proj = NewProj */
#define RF_OPEN         502             /* Proj = Open Name */
#define RF_CLOSE        503             /* Close Proj */
#define RF_SAVE         504             /* Save */
#define RF_SAVE_AS      505             /* SaveAs Name */
#define RF_FULL_PLOT    506             /* FullPlot Driver */
#define RF_PARTIAL_PLOT 507             /* PartialPlot Driver */
#define RF_CURR_PROJ    508             /* CurrProj Proj */
#define RF_GET_CURR_PROJ 509            /* GetCurrProj */
#define RF_FIRST_PROJ   510             /* Proj = FirstProj */
#define RF_NEXT_PROJ    511             /* Proj = NextProj Proj */
#define RF_PROJ_NAME    512             /* S = ProjName Proj */
#define RF_MOVE_PROJ    513             /* MoveProj Proj, X, Y */
#define RF_SIZE_PROJ    514             /* SizeProj Proj, X, Y */
#define RF_FRONT_PROJ   515             /* FrontProj Proj */
#define RF_BACK_PROJ    516             /* BackProj Proj */
#define RF_IMPORT       517             /* Import Driver Args... */
#define RF_IMPORT_DR2D  518             /* ImportDr2d Filename */

/* Layer functions */
#define RF_CURR_LAYER   601             /* CurrentLayer N */
#define RF_NEW_LAYER    602             /* CreateLayer N */
#define RF_DEL_LAYER    603             /* DeleteLayer N */
#define RF_SHOW_LAYER   604             /* ShowLayer N Bool */
#define RF_EDIT_LAYER   605             /* EditLayer N Bool */
#define RF_MERGE_LAYER  606             /* MergeLayer N M */
#define RF_CHANGE_LAYER 607             /* ChangeLayer N M */
#define RF_GET_LAYERS   608             /* N = GetLayers Var */
#define RF_LAYER_STATUS 609             /* N = LayerStatus Name */
#define RF_LAYER_FRONT  610             /* LayerToFront Name */
#define RF_LAYER_BACK   611             /* LayerToBack Name */
#define RF_LAYER_FORE   612             /* LayerForward Name */
#define RF_LAYER_BACKWARD 613           /* LayerBacward Name */

/* Clipboard functions */
#define RF_CUT_OBJS     701             /* CutObjects N Objs */
#define RF_COPY_OBJS    702             /* CopyObjects N Objs */
#define RF_PASTE_OBJS   703             /* PasteObjects */

/* Misc functions */
#define RF_GET_DATA     801             /* GetUserData Echo Min Max OKMacro CancelMacro */
#define RF_GET_INPUT    802             /* N = GetInputPoints Var */
#define RF_SET_GRID     803             /* SetGridSize Size */
#define RF_GET_GRID     804             /* Size = GetGridSize */
#define RF_GRID_SNAP    805             /* GridSnap Bool */
#define RF_GRID_DISP    806             /* GridDisplay Bool */
#define RF_SET_SCREEN   807             /* SetScreenFormat Var */
#define RF_GET_SCREEN   808             /* GetScreenFormat Var */
#define RF_SET_COLOR    809             /* SetScreenColor N RGB */
#define RF_GET_COLOR    810             /* GetScreenColor N RGB */
#define RF_SET_PAGE     811             /* SetPageSize Var */
#define RF_GET_PAGE     812             /* GetPageSize Var */
#define RF_SET_CURVE    813             /* SetCurveFit Fit */
#define RF_GET_CURVE    814             /* Fit = GetCurveFit */
#define RF_SET_MAG      815             /* SetMagStrength Strength */
#define RF_GET_MAG      816             /* Strength = GetMagStrength */
#define RF_SET_COORDS   817             /* SetCoords Bool */
#define RF_MOVE_COORDS  818             /* MoveCoords X Y */
#define RF_MAGNETIZE    819             /* Magnetize N Objs */
#define RF_TOOLBOX      820             /* Toolbox Bool */
#define RF_MOVE_TOOLS   821             /* MoveTools DX DY */
#define RF_WORKBENCH    822             /* WorkBench Bool */
#define RF_STATUS       823             /* Status Bool */
#define RF_MOVE_STAT    824             /* MoveStatus X Y */
#define RF_SETVIEW      825             /* SetView Var */
#define RF_GETVIEW      826             /* GetView Var */
#define RF_SETCOLOR     827             /* SetColor N, RGB */
#define RF_GETCOLOR     828             /* GetColor N, RGB */
#define RF_SETFILL      829             /* SetFill N, Obj */
#define RF_GETFILL      830             /* Obj = GetFill N */
#define RF_DEFINE       831             /* N = Define "Menu", Macro */
#define RF_UNDEF        832             /* UnDef "Menu" */
#define RF_SCREEN       833             /* N = Screen */
#define RF_GETSTR       834             /* S = GetStr Prompt,OK,Cancel */
#define RF_PUSH_UNDO    835             /* PushUndo */
#define RF_SAVE_UNDO    836             /* SaveUndo Obj */
#define RF_BEGIN_MULT   837             /* BeginMultipleUndo */
#define RF_END_MULT     838             /* EndMultipleUndo */
#define RF_REPAIR       839             /* Repair */
#define RF_RX_DEFINE    840             /* RxDefine Macro */
#define RF_DEFINE_KEY   841             /* DefineKey Char Macro */
#define RF_PROMPT       842             /* Prompt String */
#define RF_END_PROMPT   843             /* EndPrompt */
#define RF_CHECK_OBJS   844             /* CheckObjs Bool */
#define RF_GET_UNITS    845             /* Units = GetUnits */
#define RF_SET_UNITS    846             /* SetUnits Units */
#define RF_GET_PORT     847             /* Bool = GetPortrait */
#define RF_SET_PORT     848             /* SetPortrait Bool */
#define RF_GET_PTYPE    849             /* Type = GetPageType */
#define RF_SET_PTYPE    850             /* SetPageType Type */
#define RF_GET_PDIMS    851             /* GetPageDims Var */
#define RF_SET_PDIMS    852             /* SetPageDims Var */
#define RF_GETBOOL      853             /* GetBool Prompt,OK,Cancel */
#define RF_WAIT         854             /* Wait n */
#define RF_KEY          855             /* Key key1 key2 ... */
#define RF_MOUSE        856             /* Mouse x1 y1 x2 y2 ... */
#define RF_BTN          857             /* Btn b1 b2 b3 b4 ... */
#define RF_RECORD       858             /* Record 'file' */
#define RF_GETMAGNETS   859             /* N = GetMagnets Var */
#define RF_GETGRAD      860             /* GetGrad N Var */
#define RF_SETGRAD      861             /* SetGrad N Var */
#define RF_DAMAGE_ALL   862             /* DamageAll */
#define RF_NUMCOLORS    863             /* N = NumColors */
#define RF_GETCMYK      864             /* GetCMYK N CMYKvar */
#define RF_SETCMYK      865             /* SetCMYK N CMYKvar */
#define RF_GETCOLORNAME 866             /* GetColorName N; Name = Result */
#define RF_SETCOLORNAME 867             /* SetColorName N Name */
#define RF_GETTRAP      868             /* GetTrap N TrapVar */
#define RF_SETTRAP      869             /* SetTrap N TrapVar */

/* Error return values */
#define RE_NO_COMMAND   10              /* Unknown command */
#define RE_ARG_COUNT    11              /* Wrong number of arguments */
#define RE_NO_PROJECT   12              /* No project window open */
#define RE_NO_VAR       13              /* Variable not found */
#define RE_LOCKED       14              /* ProVector is already locked */
#define RE_UNLOCKED     15              /* ProVector is already unlocked */
#define RE_NOT_SEL      16              /* Object is not selected */
#define RE_NO_SELECT    17              /* No objects are selected */
#define RE_NOT_POLY     18              /* Not a polygonal object */
#define RE_NOT_TEXT     19              /* Not a text object */
#define RE_NO_FONT      20              /* Font not found */
#define RE_BAD_OBJ      21              /* Bad object type */
#define RE_NOT_GROUP    22              /* Not a group object */
#define RE_NO_LAYER     23              /* Layer not found */
#define RE_NO_DATA      24              /* No input data available */
#define RE_CANCEL       25              /* User cancelled GetString call */
#define RE_BAD_CHAR     26              /* Bad define for keyboard shortcut */
#define RE_BAD_PROJ     27              /* Bad project */
#define RE_BAD_ARG      28              /* Generic bad argument */

/*** EOF rexxfuncs.h ***/
