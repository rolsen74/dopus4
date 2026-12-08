/*
 *  $VER: DoRMBGadget.c $Revision$ (01-Feb-2006)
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


#include <string.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

#include "extras.h"

/****** dopus/main/DoRMBGadget ******************************************
*
*   NAME
*      DoRMBGadget -- Description
*
*   SYNOPSIS
*      int DoRMBGadget(struct RMBGadget * rmbgadget, struct Window * window);
*
*   FUNCTION
*
*   INPUTS
*       rmbgadget - 
*       window - 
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

#define isinside(x,y,x1,y1,x2,y2) (x>=x1 && x<=x2 && y>=y1 && y<=y2)

int _DOpus_DoRMBGadget(struct DOpusIFace *Self, struct RMBGadget *gad, struct Window *window)
{
	struct Gadget dummy_gadget;
	struct IntuiMessage *Msg;
	struct RastPort *rp;

	BOOL report_mouse;
	ULONG idcmpflags;
	ULONG class;
	USHORT code;
	BOOL inside;
	int ret;
	int x1;
	int y1;
	int x;
	int y;

	ret = -1;

	x = window->MouseX;
	y = window->MouseY;
	while (gad)
	{
		if(gad->w > 0 && gad->h > 0)
		{
			x1 = gad->x + gad->w - 1;
			y1 = gad->y + gad->h - 1;

			if(isinside(x, y, gad->x, gad->y, x1, y1))
			{
				break;
			}
		}
		gad = gad->next;
	}
	if(!gad)
	{
		return (-1);
	}

	rp = window->RPort;

	idcmpflags = window->IDCMPFlags;
	IIntuition->ModifyIDCMP(window, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_INACTIVEWINDOW);

	report_mouse = (window->Flags & WFLG_REPORTMOUSE) != 0;
	IIntuition->ReportMouse(TRUE, window);

	if(isinside(x, y, gad->x, gad->y, x1, y1))
	{
		if(gad->flags & RGF_ALTTEXT)
		{
			ShowRMBGadName(Self, rp, gad, 1);
		}
//			ShowRMBGadName(rp, gad, 1);
		HighlightRMBGad(rp, gad, 1);
		inside = TRUE;
	}
	else
	{
		inside = FALSE;
	}

	memset(&dummy_gadget, 0, sizeof(dummy_gadget));
	dummy_gadget.Width = window->Width;
	dummy_gadget.Height = window->Height;
	dummy_gadget.Flags = GFLG_GADGHNONE;
	dummy_gadget.Activation = GACT_IMMEDIATE;
	dummy_gadget.GadgetType = GTYP_BOOLGADGET;
	IIntuition->AddGList(window, &dummy_gadget, 0, 1, NULL);

	FOREVER
	{
		while((Msg = (struct IntuiMessage *)IExec->GetMsg(window->UserPort)))
		{
			class = Msg->Class;
			code = Msg->Code;
			x = Msg->MouseX;
			y = Msg->MouseY;
			IExec->ReplyMsg((struct Message *)Msg);

			if(class == IDCMP_INACTIVEWINDOW)
			{
				goto end_rmb;
			}

			if(class == IDCMP_MOUSEBUTTONS && code == MENUUP)
			{
				if ( isinside(x, y, gad->x, gad->y, x1, y1) )
				{
					ret = gad->id;
				}

				goto end_rmb;
			}
			if(class == IDCMP_MOUSEMOVE)
			{
				if(!(isinside(x, y, gad->x, gad->y, x1, y1)))
				{
					if(inside)
					{
						HighlightRMBGad(rp, gad, 0);

						if(gad->flags & RGF_ALTTEXT)
						{
							ShowRMBGadName(Self, rp, gad, 0);
						}
//							ShowRMBGadName(rp, gad, 0);
						inside = FALSE;
					}
				}
				else
				{
					if(!inside)
					{
						if(gad->flags & RGF_ALTTEXT)
						{
							ShowRMBGadName(Self, rp, gad, 1);
						}
//							ShowRMBGadName(rp, gad, 1);
						HighlightRMBGad(rp, gad, 1);
						inside = TRUE;
					}
				}
			}
		}
		IExec->Wait(1 << window->UserPort->mp_SigBit);
	}
      end_rmb:
	if(inside)
	{
		HighlightRMBGad(rp, gad, 0);

		if(gad->flags & RGF_ALTTEXT)
		{
			ShowRMBGadName(Self, rp, gad, 0);
		}
//			ShowRMBGadName(rp, gad, 0);
	}
	IIntuition->RemoveGList(window, &dummy_gadget, 1);
	IIntuition->ModifyIDCMP(window, idcmpflags);
	IIntuition->ReportMouse(report_mouse, window);

	return (ret);
}
