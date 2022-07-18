/*Relay-Version: version Notes 2.7.5 (840 Contrib) 87/2/5; site hpfcdc.HP.COM
 *From: jimm@amiga.UUCP (Jim Mackraz)
 *Date: Thu, 6 Apr 89 00:58:23 GMT
 *Date-Received: Thu, 6 Apr 89 17:24:47 GMT
 *Subject: CloseWindowSafely
 *Message-ID: <3719@amiga.UUCP>
 *Organization: Commodore-Amiga Inc, Los Gatos CA
 *Path: hpfcdc!hplabs!hp-sdd!ucsdhub!sdcsvax!ucsd!nosc!helios.ee.lbl.gov!pasteur!ucbvax!bloom-beacon!apple!oliveb!amiga!jimm
 *Newsgroups: comp.sys.amiga.tech
 *Reply-To: jimm@amiga.UUCP (Jim Mackraz)
 *Lines: 88
 *
 *So, I found my copy of CloseWindowSafely(), so I thought I'd toss it
 *out there for those who haven't got it.  I apologize to those who
 *asked for me to mail it to them and got no response.  I knew it
 *was around somewhere.
 *
 *Some people think that this function should test for NULL window pointer.  Bah.
 */

/* CloseWindowSafely.c -- use like crazy
 * Author: Neil Katin (edited by Jim Mackraz)
 */

#include "globals.h"

/* Remove and reply any IntuiMessages hanging off of a port
 * which were addressed to a particular window.
 * Note that technique does not rely on ln_Succ of a message
 * after it has been replied.
 */
static void StripIntuiMessages( struct MsgPort *mp, struct Window *win )
{
    struct IntuiMessage *msg;
    struct Node *succ;

    if( !mp )   return;

    msg = (struct IntuiMessage *) mp->mp_MsgList.lh_Head;
    if( !msg )  return;

    while( succ = msg->ExecMessage.mn_Node.ln_Succ ) {

        if( msg->IDCMPWindow ==  win ) {
            /* Intuition is about to rudely free this message.
             * Make sure that we have politely sent it back.
             */
            Remove( (struct Node *)msg );

            ReplyMsg( (struct Message *)msg );
        }

        msg = (struct IntuiMessage *) succ;
    }
}

/* this function closes an Intuition window
 * that shares a port with other Intuition
 * windows (or other compatible IPC).
 *
 * It is careful to set the window's UserPort to
 * null before closing, and to reply to
 * any messages that might be pending.
 */

void CloseWindowSafely( struct Window *win, long keepidcmp )
{
    /* we forbid here to keep out of race conditions with Intuition */
    Forbid();

    /* send back any messages for this window 
     * that have not yet been processed
     */
    StripIntuiMessages( win->UserPort, win );

    if( keepidcmp ) {
        /* clear UserPort so Intuition will not free it */
        win->UserPort = NULL;

        /* tell inuition to stop sending more messages */
        ModifyIDCMP( win, 0L );
    }

    /* turn tasking back on */
    Permit();

    /* and really close the window */
    CloseWindow( win );
}


/*enjoy
 *      jimm
 *-- 
 *Jim Mackraz, I and I Computing        "Like you said when we crawled down
 *{cbmvax,well,oliveb}!amiga!jimm        from the trees: We're in transition."
 *                                                      - Gang of Four
 *Opinions are my own.  Comments are not to be taken as Commodore official policy.
 */
