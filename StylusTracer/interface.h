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
/* Project menu */
#define PROJ_LOAD               FULLMENUNUM(0,0,NOSUB)
#define PROJ_SAVE               FULLMENUNUM(0,1,NOSUB)
#define PROJ_SAVE_AS            FULLMENUNUM(0,2,NOSUB)
#define PROJ_TRACE              FULLMENUNUM(0,3,NOSUB)
#define PROJ_CLOSE              FULLMENUNUM(0,4,NOSUB)
#define PROJ_ABOUT              FULLMENUNUM(0,5,NOSUB)
#define PROJ_QUIT               FULLMENUNUM(0,6,NOSUB)

/* Process menu */
#define PROC_UNDO               FULLMENUNUM(1,0,NOSUB)

#define PROC_SM_AVG             FULLMENUNUM(1,1,0)
#define PROC_SM_MED             FULLMENUNUM(1,1,1)
#define PROC_SM_BLUR            FULLMENUNUM(1,1,2)
#define PROC_SM_GRAD            FULLMENUNUM(1,1,3)
#define PROC_SM_REG             FULLMENUNUM(1,1,4)
#define PROC_SM_MIN             FULLMENUNUM(1,1,5)
#define PROC_SM_MAX             FULLMENUNUM(1,1,6)

#define PROC_MF_GROW            FULLMENUNUM(1,2,0)
#define PROC_MF_PIX             FULLMENUNUM(1,2,1)
#define PROC_MF_SHARP           FULLMENUNUM(1,2,2)
#define PROC_MF_EDGE            FULLMENUNUM(1,2,3)
#define PROC_MF_THIN            FULLMENUNUM(1,2,4)
#define PROC_MF_SCALE           FULLMENUNUM(1,2,5)

#define PROC_PT_INV             FULLMENUNUM(1,3,0)
#define PROC_PT_STRIP           FULLMENUNUM(1,3,1)
#define PROC_PT_BRT             FULLMENUNUM(1,3,2)
#define PROC_PT_CONT            FULLMENUNUM(1,3,3)
#define PROC_PT_GAM             FULLMENUNUM(1,3,4)

#define PROC_CVT_BILEVEL        FULLMENUNUM(1,4,0)
#define PROC_CVT_GRAY           FULLMENUNUM(1,4,1)
#define PROC_CVT_INDEX          FULLMENUNUM(1,4,2)
#define PROC_CVT_RGB            FULLMENUNUM(1,4,3)
#define PROC_CVT_YBR            FULLMENUNUM(1,4,4)

/* Misc menu */
#define MISC_HELP               FULLMENUNUM(2,0,NOSUB)
#define MISC_ACTIVE             FULLMENUNUM(2,1,NOSUB)
#define MISC_BG                 FULLMENUNUM(2,2,NOSUB)
#define MISC_SCREENMODES        FULLMENUNUM(2,3,NOSUB)
#define MISC_DISPLAYPREFS       FULLMENUNUM(2,4,NOSUB)
#define MISC_SAVESETTINGS       FULLMENUNUM(2,5,NOSUB)
 
#define ICON_HELP       0xFFF0

#define I_ZOOM_IN       0
#define I_ZOOM_OUT      1
#define I_PALETTE       2
#define I_EYEDROPPER    3
#define I_BOUNDS        4
#define I_POLYGON       5
#define I_FLOOD         6
#define I_RECT          7
#define I_LINE          8
#define I_BRUSH         9
#define I_BRUSH1        10
#define I_BRUSH3        11
#define I_BRUSH5        12
#define I_BRUSH7        13

/*** EOF interface.h ***/
