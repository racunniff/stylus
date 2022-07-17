#ifndef TEXTFIELD_GADGET_H
#define TEXTFIELD_GADGET_H

/*
 * Original copyright for textfield.h from which this is adapted:
 *
 * textfield.h
 *
 * Copyright © 1995 Mark Thomas
 *
 * Defines for the BOOPSI textfield.gadget V3.1
 *
 * Copyright for (very small) modifications needed for ProVector:
 *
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
 *
 */

/* Amiga-gcc incorporates the 3.9 runtime libraries. They redirect the
 * textfield.gadget stuff to "textfield.library" which does not exist
 * in a 3.1 install. So, we redefine the library to be "pvtextfield.gadget"
 * which requires different pragmas. Here they are.
 */

#ifndef __INLINE_MACROS_H
    #include <inline/macros.h>
#endif // !__INLINE_MACROS_H

extern struct Library *PvTextFieldBase;
#define PVTEXTFIELD_BASE_NAME PvTextFieldBase
#define PVTEXTFIELD_GetClass() \
      LP0(0x1e, Class *, PVTEXTFIELD_GetClass ,\
      , PVTEXTFIELD_BASE_NAME)


#include <utility/tagitem.h>

#define TEXTFIELD_NAME "gadgets/textfield.gadget"
#define TEXTFIELD_VER 3

#define TEXTFIELD_TAG_BASE (TAG_USER + 0x04000000)

// V1 attributes

#define TEXTFIELD_Text           (TEXTFIELD_TAG_BASE + 1)
#define TEXTFIELD_InsertText     (TEXTFIELD_TAG_BASE + 2)
#define TEXTFIELD_TextFont       (TEXTFIELD_TAG_BASE + 3)
#define TEXTFIELD_Delimiters     (TEXTFIELD_TAG_BASE + 4)
#define TEXTFIELD_Top            (TEXTFIELD_TAG_BASE + 5)
#define TEXTFIELD_BlockCursor    (TEXTFIELD_TAG_BASE + 6)
#define TEXTFIELD_Size           (TEXTFIELD_TAG_BASE + 7)
#define TEXTFIELD_Visible        (TEXTFIELD_TAG_BASE + 8)
#define TEXTFIELD_Lines          (TEXTFIELD_TAG_BASE + 9)
#define TEXTFIELD_NoGhost        (TEXTFIELD_TAG_BASE + 10)
#define TEXTFIELD_MaxSize        (TEXTFIELD_TAG_BASE + 11)
#define TEXTFIELD_Border         (TEXTFIELD_TAG_BASE + 12)
#define TEXTFIELD_TextAttr       (TEXTFIELD_TAG_BASE + 13)
#define TEXTFIELD_FontStyle      (TEXTFIELD_TAG_BASE + 14)
#define TEXTFIELD_Up             (TEXTFIELD_TAG_BASE + 15)
#define TEXTFIELD_Down           (TEXTFIELD_TAG_BASE + 16)
#define TEXTFIELD_Alignment      (TEXTFIELD_TAG_BASE + 17)
#define TEXTFIELD_VCenter        (TEXTFIELD_TAG_BASE + 18)
#define TEXTFIELD_RuledPaper     (TEXTFIELD_TAG_BASE + 19)
#define TEXTFIELD_PaperPen       (TEXTFIELD_TAG_BASE + 20)
#define TEXTFIELD_InkPen         (TEXTFIELD_TAG_BASE + 21)
#define TEXTFIELD_LinePen        (TEXTFIELD_TAG_BASE + 22)
#define TEXTFIELD_UserAlign      (TEXTFIELD_TAG_BASE + 23)
#define TEXTFIELD_Spacing        (TEXTFIELD_TAG_BASE + 24)
#define TEXTFIELD_ClipStream     (TEXTFIELD_TAG_BASE + 25)
#define TEXTFIELD_ClipStream2    (TEXTFIELD_TAG_BASE + 26)
#define TEXTFIELD_UndoStream     (TEXTFIELD_TAG_BASE + 26)
#define TEXTFIELD_BlinkRate      (TEXTFIELD_TAG_BASE + 27)
#define TEXTFIELD_Inverted       (TEXTFIELD_TAG_BASE + 28)
#define TEXTFIELD_Partial        (TEXTFIELD_TAG_BASE + 29)
#define TEXTFIELD_CursorPos      (TEXTFIELD_TAG_BASE + 30)

// V2 attributes

#define TEXTFIELD_ReadOnly       (TEXTFIELD_TAG_BASE + 31)
#define TEXTFIELD_Modified       (TEXTFIELD_TAG_BASE + 32)
#define TEXTFIELD_AcceptChars    (TEXTFIELD_TAG_BASE + 33)
#define TEXTFIELD_RejectChars    (TEXTFIELD_TAG_BASE + 34)
#define TEXTFIELD_PassCommand    (TEXTFIELD_TAG_BASE + 35)
#define TEXTFIELD_LineLength     (TEXTFIELD_TAG_BASE + 36)
#define TEXTFIELD_MaxSizeBeep    (TEXTFIELD_TAG_BASE + 37)
#define TEXTFIELD_DeleteText     (TEXTFIELD_TAG_BASE + 38)
#define TEXTFIELD_SelectSize     (TEXTFIELD_TAG_BASE + 39)
#define TEXTFIELD_Copy           (TEXTFIELD_TAG_BASE + 40)
#define TEXTFIELD_CopyAll        (TEXTFIELD_TAG_BASE + 41)
#define TEXTFIELD_Cut            (TEXTFIELD_TAG_BASE + 42)
#define TEXTFIELD_Paste          (TEXTFIELD_TAG_BASE + 43)
#define TEXTFIELD_Erase          (TEXTFIELD_TAG_BASE + 44)
#define TEXTFIELD_Undo           (TEXTFIELD_TAG_BASE + 45)

// V3 attributes

#define TEXTFIELD_TabSpaces      (TEXTFIELD_TAG_BASE + 46)
#define TEXTFIELD_NonPrintChars  (TEXTFIELD_TAG_BASE + 47)

/*
 * TEXTFIELD_Border
 *
 * See docs for width and height sizes for these borders
 */

#define TEXTFIELD_BORDER_NONE              0
#define TEXTFIELD_BORDER_BEVEL             1
#define TEXTFIELD_BORDER_DOUBLEBEVEL       2

/*
 * TEXTFIELD_Alignment
 */

#define TEXTFIELD_ALIGN_LEFT             0
#define TEXTFIELD_ALIGN_CENTER           1
#define TEXTFIELD_ALIGN_RIGHT            2

#endif
