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
/* Constants defining the position and shape of requestor boxes         */
#define RQ_TEXT_LEN     80      /* Length of text editor accepts        */
#define RQ_TBOX_LEN     30      /* Length of text box (in chars)        */
#define RQ_PROMPT_LEN   30      /* Length of prompts                    */

/* Gadget display constants                                             */
#define GAD_LEFT        4       /* Offset from left border              */
#define GAD_RIGHT       17      /* Offset from right border             */
#define GAD_TOP         12      /* Offset from top border       */
#define GAD_BOT         12      /* Offset from bottom border            */

/* A very small number, for use in floating point comparisons           */
#define EPSILON         0.005

/* Three results of checking if an object is selected                   */
#define YES             1
#define NO              0
#define MAYBE           -1

/*** EOF screen.h ***/
