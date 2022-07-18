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
/* The following are on the five pull-down menus */
#define FILE_MENU       0
#define FM_NEW          FULLMENUNUM(0,0,NOSUB)
#define FM_OPEN         FULLMENUNUM(0,1,NOSUB)
/* Divider = 2 */
#define FM_SAVE         FULLMENUNUM(0,3,NOSUB)
#define FM_SAVE_AS      FULLMENUNUM(0,4,NOSUB)
/* Divider = 5 */
#define FM_PAGE         FULLMENUNUM(0,6,NOSUB)
#define FM_OUTPUTSIZE   FULLMENUNUM(0,7,NOSUB)
/* Divider = 8 */
/* Import submenu */
#define FMI_IMPORT      9
#define         FM_IMPORT       FULLMENUNUM(0,9,0)
#define         FM_DR2D         FULLMENUNUM(0,9,1)
#define         FM_BITMAP       FULLMENUNUM(0,9,2)
/* Output submenu */
#define FMI_OUTPUT      10
#define         FM_OUTPUT       FULLMENUNUM(0,10,0)
/* Divider = 11 */
#define FM_CLOSE        FULLMENUNUM(0,12,NOSUB)
/* Divider = 13 */
#define FM_ABOUT        FULLMENUNUM(0,14,NOSUB)
/* Divider = 15 */
#define FM_QUIT         FULLMENUNUM(0,16,NOSUB)

#define EDIT_MENU       1
#define EM_CUT          FULLMENUNUM(1,0,NOSUB)
#define EM_COPY         FULLMENUNUM(1,1,NOSUB)
#define EM_PASTE        FULLMENUNUM(1,2,NOSUB)
#define EM_MASK         FULLMENUNUM(1,3,NOSUB)
/* Line = 4 */
#define EM_DELETE       FULLMENUNUM(1,5,NOSUB)
/* Line = 6 */
#define EM_UNDO         FULLMENUNUM(1,7,NOSUB)
#define EM_REDO         FULLMENUNUM(1,8,NOSUB)
#define EM_SELECT_ALL   FULLMENUNUM(1,9,NOSUB)

/* Object menu */
#define EDIT2_MENU      2
#define EM_ATTR         FULLMENUNUM(2,0,NOSUB)
#define EM_OBJTOFILL    FULLMENUNUM(2,1,NOSUB)
#define EM_FILLTOOBJ    FULLMENUNUM(2,2,NOSUB)
#define EM_TYPEFACE     FULLMENUNUM(2,3,NOSUB)
#define EM_MAKEPATH     FULLMENUNUM(2,4,NOSUB)
/* Line = 5 */
#define EM_ALIGN        FULLMENUNUM(2,6,NOSUB)
#define EM_GROUP        FULLMENUNUM(2,7,NOSUB)
#define EM_UNGROUP      FULLMENUNUM(2,8,NOSUB)
#define EM_CHANGE       FULLMENUNUM(2,9,NOSUB)
/* Line = 10 */
/* Polygon submenu */
#define         EM_OPEN         FULLMENUNUM(2,11,0)
#define         EM_CLOSE        FULLMENUNUM(2,11,1)
#define         EM_SMOOTH       FULLMENUNUM(2,11,2)
#define         EM_UNSMOOTH     FULLMENUNUM(2,11,3)
#define         EM_JOIN         FULLMENUNUM(2,11,4)
#define         EM_BREAK        FULLMENUNUM(2,11,5)
#define         EM_FITCURVE     FULLMENUNUM(2,11,6)
/* Effect submenu */
#define         EM_SKEW         FULLMENUNUM(2,12,0)
#define         EM_MIRROR       FULLMENUNUM(2,12,1)
#define         EM_WARP         FULLMENUNUM(2,12,2)
#define         EM_PERSP        FULLMENUNUM(2,12,3)
#define         EM_BLEND        FULLMENUNUM(2,12,4)

#define EM_EDIT         FULLMENUNUM(1,NOITEM,0)

#define MVIEW_MENU      3
#define VM_100          FULLMENUNUM(3,0,NOSUB)
#define VM_IN           FULLMENUNUM(3,1,NOSUB)
#define VM_OUT          FULLMENUNUM(3,2,NOSUB)
#define VM_PAGE         FULLMENUNUM(3,3,NOSUB)
#define VM_WIDTH        FULLMENUNUM(3,4,NOSUB)
#define VM_HEIGHT       FULLMENUNUM(3,5,NOSUB)
#define VM_VARIABLE     FULLMENUNUM(3,6,NOSUB)
/* Line = 7 */
#define VM_GRID         FULLMENUNUM(3,8,NOSUB)
#define VM_LAYERS       FULLMENUNUM(3,9,NOSUB)
#define VM_RULERS       FULLMENUNUM(3,10,NOSUB)
/* Line == 11 */
#define VM_REPAINT      FULLMENUNUM(3,12,NOSUB)

#define SETTINGS_MENU   4
#define SM_CREATE_ICONS FULLMENUNUM(4,0,NOSUB)
/* Line = 1 */
#define SM_DISP         FULLMENUNUM(4,2,NOSUB)
#define SM_PAGE         FULLMENUNUM(4,3,NOSUB)
#define SM_EDIT         FULLMENUNUM(4,4,NOSUB)
#define SM_FONTMGR      FULLMENUNUM(4,5,NOSUB)
/* Line = 6 */
#define SM_SAVE         FULLMENUNUM(4,7,NOSUB)


#define HELP_MENU       5
#define HM_CONTENTS     FULLMENUNUM(5,0,NOSUB)
#define HM_IMPORT       FULLMENUNUM(5,1,NOSUB)
#define HM_EXPORT       FULLMENUNUM(5,2,NOSUB)
#define HM_MACROS       FULLMENUNUM(5,3,NOSUB)
#define HM_AREXX        FULLMENUNUM(5,4,NOSUB)
#define HM_TECH_SUPPORT FULLMENUNUM(5,5,NOSUB)

#define USER_MENU       6

/* The following are all actually gadgets */
#define VIEW_MENU       14
#define VM_INZOOM       FULLMENUNUM(14,0,NOSUB)
#define VM_OUTZOOM      FULLMENUNUM(14,1,NOSUB)
#define VM_COORDS       FULLMENUNUM(14,2,NOSUB)
#define VM_TOOLBOX      FULLMENUNUM(14,3,NOSUB)
#define VM_STATUS       FULLMENUNUM(14,4,NOSUB)
#define VM_GRAVITY      FULLMENUNUM(14,5,NOSUB)

#define DRAW_MENU       13
#define DM_RECTANGLE    FULLMENUNUM(13,0,NOSUB)
#define DM_REGULAR      FULLMENUNUM(13,1,NOSUB)
#define DM_ELLIPSE      FULLMENUNUM(13,2,NOSUB)
#define DM_ARC          FULLMENUNUM(13,3,NOSUB)
#define DM_FREEHAND     FULLMENUNUM(13,4,NOSUB)
#define DM_BEZIER       FULLMENUNUM(13,5,NOSUB)
#define DM_TEXT         FULLMENUNUM(13,6,NOSUB)
#define DM_TEXTPATH     FULLMENUNUM(13,7,NOSUB)
#define DM_SELECT       FULLMENUNUM(13,8,NOSUB)
#define DM_MARQUEE      FULLMENUNUM(13,9,NOSUB)


#define GRID_MENU       12
#define GM_LOCK         FULLMENUNUM(12,0,NOSUB)
#define GM_DISP         FULLMENUNUM(12,1,NOSUB)


#define OBJECT_MENU     11
#define OM_COPY         FULLMENUNUM(11,0,NOSUB)
#define OM_MOVE         FULLMENUNUM(11,1,NOSUB)
#define OM_MOVE_CONTROL FULLMENUNUM(11,2,NOSUB)
#define OM_RESIZE       FULLMENUNUM(11,3,NOSUB)
#define OM_SIZE_CONTROL FULLMENUNUM(11,4,NOSUB)
#define OM_ROTATE       FULLMENUNUM(11,5,NOSUB)
#define OM_ROT_CONTROL  FULLMENUNUM(11,6,NOSUB)
#define OM_CHANGE       FULLMENUNUM(11,7,NOSUB)
#define OM_GETSTYLE     FULLMENUNUM(11,8,NOSUB)
#define OM_RAISE        FULLMENUNUM(11,9,NOSUB)
#define OM_TOP          FULLMENUNUM(11,10,NOSUB)
#define OM_LOWER        FULLMENUNUM(11,11,NOSUB)
#define OM_BOTTOM       FULLMENUNUM(11,12,NOSUB)
#define OM_REXX         FULLMENUNUM(11,13,NOSUB)
#define OM_USERDATA     FULLMENUNUM(11,14,NOSUB)

#define SLIDE_MENU      10
#define SM_LEFT         FULLMENUNUM(10,0,NOSUB)
#define SM_RIGHT        FULLMENUNUM(10,1,NOSUB)
#define SM_UP           FULLMENUNUM(10,2,NOSUB)
#define SM_DOWN         FULLMENUNUM(10,3,NOSUB)
#define SM_HORIZ        FULLMENUNUM(10,4,NOSUB)
#define SM_VERT         FULLMENUNUM(10,5,NOSUB)

/* Pseudo-icons for keyboard */
#define KEYBOARD_MENU   9
#define KM_SETWEIGHT    FULLMENUNUM(9,NOITEM,0)
#define KM_NEXTJOIN     FULLMENUNUM(9,NOITEM,1)
#define KM_PREVJOIN     FULLMENUNUM(9,NOITEM,2)
#define KM_NEXTFILL     FULLMENUNUM(9,NOITEM,3)
#define KM_PREVFILL     FULLMENUNUM(9,NOITEM,4)
#define KM_NEXTEDGE     FULLMENUNUM(9,NOITEM,5)
#define KM_PREVEDGE     FULLMENUNUM(9,NOITEM,6)
#define KM_NEXTFVAL     FULLMENUNUM(9,NOITEM,7)
#define KM_PREVFVAL     FULLMENUNUM(9,NOITEM,8)
#define KM_NEXTEVAL     FULLMENUNUM(9,NOITEM,9)
#define KM_PREVEVAL     FULLMENUNUM(9,NOITEM,10)

/*** EOF command.h ***/
