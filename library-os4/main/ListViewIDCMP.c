/*
 *  $VER: ListViewIDCMP.c $Revision$ (01-Feb-2006)
 *
 *  This file is part of dopus.
 *
 *  (C) Copyright 2006 Hyperion Entertainment
 *      All rights reserved
 *
 * $Id$
 *
 * $Log$
 *
 *
 */


#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dos.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

#include "extras.h"

/****** dopus/main/ListViewIDCMP ******************************************
*
*   NAME
*      ListViewIDCMP -- Description
*
*   SYNOPSIS
*      struct DOpusListView * ListViewIDCMP(struct DOpusListView * listview, 
*          struct IntuiMessage * imsg);
*
*   FUNCTION
*
*   INPUTS
*       listview - 
*       imsg - 
*
*   RESULT
*       The result ...
*
*   EXAMPLE
*
*   NOTES
*
*   BUGS
*
*   SEE ALSO
*
*****************************************************************************
*
*/

#define GAD_SLIDER 0
#define GAD_UP     1
#define GAD_DOWN   2

#define TRACK_END_EVENTS (IDCMP_INACTIVEWINDOW | IDCMP_CLOSEWINDOW)

static struct IntuiMessage *next_tracking_message(struct Window *window, struct Gadget *gadget, struct List *pending, ULONG classes)
{
	struct IntuiMessage *message;

	while ( ( message = (struct IntuiMessage *)IExec->GetMsg(window->UserPort) ) )
	{
		if ( ( message->IDCMPWindow == window ) && ( message->Class & (classes | TRACK_END_EVENTS) ) &&
			( ( message->Class != IDCMP_GADGETUP ) || ( message->IAddress == gadget ) ) &&
			( ( message->Class != IDCMP_MOUSEBUTTONS ) ||
				( message->Code == SELECTUP ) || ( ( ! gadget ) && ( message->Code == MENUUP ) ) ) )
		{
			return( message );
		}

		IExec->AddTail(pending, &message->ExecMessage.mn_Node);
	}

	return( NULL );
}

static BOOL tracking_stopped(struct IntuiMessage *message, struct List *pending, ULONG original_flags)
{
	if ( ! ( message->Class & TRACK_END_EVENTS ) )
	{
		return( FALSE );
	}

	if ( message->Class & original_flags )
	{
		IExec->AddTail(pending, &message->ExecMessage.mn_Node);
	}
	else
	{
		IExec->ReplyMsg(&message->ExecMessage);
	}

	return( TRUE );
}

static void restore_tracking_messages(struct Window *window, struct List *pending)
{
	struct Message *message;
	struct MsgPort *port;

	if ( IsListEmpty(pending) )
	{
		return;
	}

	port = window->UserPort;

	while ( ( message = IExec->GetMsg(port) ) )
	{
		IExec->AddTail(pending, &message->mn_Node);
	}

	while ( ( message = (struct Message *)IExec->RemHead(pending) ) )
	{
		IExec->PutMsg(port, message);
	}
}

struct DOpusListView * _DOpus_ListViewIDCMP(struct DOpusIFace *Self, struct DOpusListView *view, struct IntuiMessage *imsg)
{
	struct IntuiWheelData *wheel_data;
	struct Gadget *gadget;
	struct Window *window;
	struct List pending;

	BOOL report_mouse;
	ULONG idcmpflags;
	BOOL first_step;
	int newoffset;
	int direction;
	int gadgetid;
	int itemnum;
	int histate;
	int lastout;
	ULONG class;
	USHORT code;
	int offset;
	BOOL done;
	int temp;
	int xo;
	int x;
	int y;

	if ( ( ! view ) || ( ! imsg ) )
	{
		return( (struct DOpusListView *)-1 );
	}

	class = imsg->Class;
	code = imsg->Code;
	window = imsg->IDCMPWindow;

	if ( ! window )
	{
		return( (struct DOpusListView *)-1 );
	}

	idcmpflags = window->IDCMPFlags;
	histate = 0;
	lastout = 0;

	if ( ( class == IDCMP_GADGETUP ) || ( class == IDCMP_GADGETDOWN ) )
	{
		gadget = imsg->IAddress;
		gadgetid = 0;

		while ( view )
		{
			if ( ( view->window == window ) && ( view->gadadd == 3 ) )
			{
				for ( gadgetid = GAD_SLIDER; gadgetid <= GAD_DOWN; ++gadgetid )
				{
					if ( gadget == &view->listgads[gadgetid] )
					{
						break;
					}
				}

				if ( gadgetid <= GAD_DOWN )
				{
					break;
				}
			}

			view = view->next;
		}

		if ( ! view )
		{
			return( (struct DOpusListView *)-1 );
		}

		IExec->ReplyMsg(&imsg->ExecMessage);

		if ( class == IDCMP_GADGETUP )
		{
			if ( gadgetid == GAD_SLIDER )
			{
				view->topitem = Self->GetSliderPos(gadget, view->count, view->lines);
				DisplayView(Self, view);

				if ( view->sliderbgcol )
				{
					Self->ShowSlider(window, gadget);
				}
			}

			return( NULL );
		}

		IExec->NewList(&pending);
		done = FALSE;

		if ( gadgetid == GAD_SLIDER )
		{
			IIntuition->ModifyIDCMP(window, idcmpflags | IDCMP_MOUSEMOVE | IDCMP_INACTIVEWINDOW);
			view->topitem = Self->GetSliderPos(gadget, view->count, view->lines);
			DisplayView(Self, view);

			if ( view->sliderbgcol )
			{
				Self->ShowSlider(window, gadget);
			}

			while ( ! done )
			{
				while ( ( imsg = next_tracking_message(window, gadget, &pending, IDCMP_MOUSEMOVE | IDCMP_GADGETUP) ) )
				{
					if ( tracking_stopped(imsg, &pending, idcmpflags) )
					{
						done = TRUE;
						break;
					}

					class = imsg->Class;
					IExec->ReplyMsg(&imsg->ExecMessage);
					view->topitem = Self->GetSliderPos(gadget, view->count, view->lines);
					DisplayView(Self, view);

					if ( view->sliderbgcol )
					{
						Self->ShowSlider(window, gadget);
					}

					if ( class == IDCMP_GADGETUP )
					{
						done = TRUE;
						break;
					}
				}

				if ( ! done )
				{
					IExec->Wait(1UL << window->UserPort->mp_SigBit);
				}
			}
		}
		else
		{
			IIntuition->ModifyIDCMP(window, idcmpflags | IDCMP_MOUSEBUTTONS | IDCMP_INACTIVEWINDOW);
			direction = gadgetid == GAD_UP ? -1 : 1;
			first_step = TRUE;

			while ( ! done )
			{
				newoffset = view->topitem + direction;

				if ( ( newoffset < 0 ) || ( newoffset > view->count - view->lines ) )
				{
					break;
				}

				view->topitem = newoffset;
				Self->FixSliderPot(window, &view->listgads[GAD_SLIDER], view->topitem, view->count, view->lines, 1);
				DisplayView(Self, view);

				if ( first_step )
				{
					first_step = FALSE;
					IDOS->Delay(5);
				}
				else if ( view->flags & DLVF_SLOW )
				{
					IDOS->Delay(1);
				}
				else
				{
					IGraphics->WaitTOF();
				}

				imsg = next_tracking_message(window, gadget, &pending, IDCMP_GADGETUP | IDCMP_MOUSEBUTTONS);

				if ( imsg )
				{
					if ( ! tracking_stopped(imsg, &pending, idcmpflags) )
					{
						IExec->ReplyMsg(&imsg->ExecMessage);
					}

					done = TRUE;
				}
			}
		}

		IIntuition->ModifyIDCMP(window, idcmpflags);
		restore_tracking_messages(window, &pending);

		return( NULL );
	}
	else if ( class == IDCMP_EXTENDEDMOUSE )
	{
		wheel_data = imsg->IAddress;

		if ( ( code != IMSGCODE_INTUIWHEELDATA ) || ( ! wheel_data ) ||
			( wheel_data->Version != INTUIWHEELDATA_VERSION ) || ( ! wheel_data->WheelY ) )
		{
			return( (struct DOpusListView *)-1 );
		}

		x = imsg->MouseX;
		y = imsg->MouseY;

		while ( view )
		{
			if ( ( view->window == window ) && ( view->gadadd == 3 ) &&
				( x >= view->x - 2 ) && ( x <= view->x + view->w + view->sliderwidth + 10 ) &&
				( y >= view->y - 1 ) && ( y <= view->y + view->h + 1 ) )
			{
				break;
			}

			view = view->next;
		}

		if ( ! view )
		{
			return( (struct DOpusListView *)-1 );
		}

		newoffset = view->topitem + wheel_data->WheelY;
		IExec->ReplyMsg(&imsg->ExecMessage);

		if ( newoffset > view->count - view->lines )
		{
			newoffset = view->count - view->lines;
		}

		if ( newoffset < 0 )
		{
			newoffset = 0;
		}

		if ( newoffset != view->topitem )
		{
			view->topitem = newoffset;
			Self->FixSliderPot(window, &view->listgads[GAD_SLIDER], view->topitem, view->count, view->lines, 1);
			DisplayView(Self, view);
		}

		return( NULL );
	}
	else if(class == IDCMP_MOUSEBUTTONS && code == SELECTDOWN)
	{
		x = imsg->MouseX;
		y = imsg->MouseY;

		while (view)
		{
			if ( ( view->window == window ) && ( view->gadadd == 3 ) && ( ! ( view->flags & DLVF_DUMB ) ) )
			{
				if(view->flags & DLVF_CHECK)
				{
					xo = view->xo - 22;
				}
				else
				{
					xo = view->xo;
				}

				if ( ( x >= xo ) && ( x <= view->mx ) && ( y >= view->yo ) && ( y <= view->my ) )
				{
					break;
				}
			}
			view = view->next;
		}
		if(!view)
		{
			return ((struct DOpusListView *)-1);
		}

		IExec->ReplyMsg((struct Message *)imsg);

		offset = (y - view->yo) / view->fh;
		itemnum = offset + view->topitem;
		if(itemnum >= view->count)
		{
			itemnum = view->count - 1;
			offset = itemnum - view->topitem;

			if(offset < 0)
			{
				return (NULL);
			}
		}

		IExec->NewList(&pending);
		IIntuition->ModifyIDCMP(window, idcmpflags | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_INTUITICKS | IDCMP_INACTIVEWINDOW);
		report_mouse = (window->Flags & WFLG_REPORTMOUSE) != 0;
		IIntuition->ReportMouse(TRUE, window);

		savepens(view);
		if(view_valid(view, itemnum))
		{
			dohilite(view, offset);
			histate = 1;
		}

		done = FALSE;

		while ( ! done )
		{
			while ( ( imsg = next_tracking_message(window, NULL, &pending, IDCMP_MOUSEMOVE | IDCMP_INTUITICKS | IDCMP_MOUSEBUTTONS) ) )
			{
				if ( tracking_stopped(imsg, &pending, idcmpflags) )
				{
					if ( histate )
					{
						histate = 0;
						dohilite(view, offset);
					}

					done = TRUE;
					break;
				}

				class = imsg->Class;
				code = imsg->Code;
				x = imsg->MouseX;
				y = imsg->MouseY;
				IExec->ReplyMsg((struct Message *)imsg);

				if(class == IDCMP_MOUSEBUTTONS)
				{
					if ( code == SELECTUP )
					{
						done = TRUE;
						break;
					}

					if(code == MENUUP)
					{
						if(histate)
						{
							histate = 0;
							dohilite(view, offset);
						}
						done = TRUE;
						break;
					}
				}
				else if(class == IDCMP_INTUITICKS)
				{
					if((newoffset = ((y - view->yo) / view->fh)) != offset)
					{
						newoffset = scroll_view(Self, view, newoffset, &histate, offset);
						if(newoffset >= 0 && newoffset < view->lines)
						{
							offset = newoffset;
							temp = itemnum;
							itemnum = view->topitem + offset;
							if(itemnum != temp && view_valid(view, itemnum))
							{
								histate = 1;
								dohilite(view, offset);
							}
						}
					}
				}
				else if(class == IDCMP_MOUSEMOVE)
				{
					if((newoffset = ((y - view->yo) / view->fh)) != offset || x < xo || x > view->mx || y < view->yo)
					{
						if(y < view->yo || y > view->yo + view->h)
						{
							if(lastout)
							{
								continue;
							}

							lastout = 1;
						}
						else
						{
							lastout = 0;
						}

						if(view->count < view->lines && newoffset >= view->count && offset >= view->count - 1 && histate)
						{
							continue;
						}

						if(histate)
						{
							histate = 0;
							dohilite(view, offset);
						}
						if(x < xo || x > view->mx)
						{
							continue;
						}

						newoffset = scroll_view(Self, view, newoffset, &histate, 0);
						if(newoffset >= 0 && newoffset < view->lines)
						{
							offset = newoffset;
							itemnum = view->topitem + offset;
							if(view_valid(view, itemnum))
							{
								histate = 1;
								dohilite(view, offset);
							}
						}
					}
					else if(!histate)
					{
						if(view_valid(view, itemnum))
						{
							histate = 1;
							dohilite(view, offset);
						}
					}
				}
			}
			if ( ! done )
			{
				IExec->Wait(1UL << window->UserPort->mp_SigBit);
			}
		}

		if(histate)
		{
			if(view->flags & DLVF_MULTI)
			{
				view->selected[itemnum] ^= LVARRAY_SELECTED;
				if(view->flags & DLVF_CHECK)
				{
					dohilite(view, offset);
					IGraphics->SetAPen(view->window->RPort, view->itemfg);
					Self->DrawCheckMark(view->window->RPort, view->xo - 18, view->yo + (view->fh * offset) + view->ty, (view->selected[itemnum] & LVARRAY_SELECTED));
				}
			}
			else if(view->flags & DLVF_LEAVE)
			{
				dohilite(view, offset);
				IGraphics->SetAPen(view->window->RPort, view->itemfg);
				if(view->itemselected == itemnum)
				{
					if(view->flags & DLVF_TOGGLE)
					{
						if(view->chk == view->itemselected)
						{
							if(view->flags & DLVF_CHECK)
							{
								Self->DrawCheckMark(view->window->RPort, view->xo - 18, view->yo + (view->fh * offset) + view->ty, 0);
							}
							else
							{
								dohilite(view, offset);
							}

							view->chk = -1;
						}
						else
						{
							if(view->flags & DLVF_CHECK)
							{
								Self->DrawCheckMark(view->window->RPort, view->xo - 18, view->yo + (view->fh * offset) + view->ty, 1);
							}
							else
							{
								dohilite(view, offset);
							}

							view->chk = view->itemselected;
						}
					}
				}
				else
				{
					if(view->flags & DLVF_CHECK)
					{
						Self->DrawCheckMark(view->window->RPort, view->xo - 18, view->yo + (view->fh * offset) + view->ty, 1);
					}
					else
					{
						dohilite(view, offset);
					}

					if(view->chk > -1)
					{
						y = view->chk - view->topitem;
						if(y >= 0 && y < view->lines)
						{
							if(view->flags & DLVF_CHECK)
							{
								Self->DrawCheckMark(view->window->RPort, view->xo - 18, view->yo + (view->fh * y) + view->ty, 0);
							}
							else
							{
								dohilite(view, y);
							}
						}
					}
					view->chk = itemnum;
				}
			}
			else
			{
				dohilite(view, offset);
			}
		}
		IIntuition->ReportMouse(report_mouse, window);
		IIntuition->ModifyIDCMP(window, idcmpflags);
		restorepens(view);
		restore_tracking_messages(window, &pending);
		if(histate)
		{
			view->itemselected = itemnum;
			return (view);
		}
		return (NULL);
	}

	return ((struct DOpusListView *)-1);
}
