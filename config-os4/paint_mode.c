/*

Directory Opus 4
Original GPL release version 4.12
Copyright 1993-2000 Jonathan Potter

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

All users of Directory Opus 4 distributed under the GPL may be entitled
to upgrade to the latest versions of Directory Opus at a reduced price.
Please see http://www.gpsoft.com.au for more information.

The release of Directory Opus 4 under the GPL in NO WAY affects
the existing commercial status of Directory Opus 5.

*/

#include "config.h"

int get_paint_colours(int *fg, int *bg, int type)
{
	struct NewWindow paintWindowTemplate;
	struct DOpusListView paintLayout;
	struct Gadget paintGadgets[2];
	struct IntuiMessage *message;
	struct Window *window;

	ULONG messageClass;
	USHORT gadgetId;
	int foreground;
	int background;
	USHORT code;
	int x;
	int y;

	paintGadgets[0] = listokaygad[0];
	paintGadgets[1] = listokaygad[1];
	paintGadgets[0].NextGadget = &paintGadgets[1];
	paintGadgets[1].NextGadget = NULL;
	paintLayout.w = 330;
	paintLayout.h = 37;
	paintWindowTemplate = requestwin;
	setup_list_window(&paintWindowTemplate, &paintLayout, paintGadgets, 2);
	paintWindowTemplate.Title = cfg_string[STR_PAINT_SELECT_COLOURS];
	window = openwindow(&paintWindowTemplate);

	if ( ! window )
	{
		return( 0 );
	}

	foreground = *fg;
	background = *bg;
	IDOpus->AddGadgets(window, paintGadgets, listviewgads, 2, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
	setupcolourbox(window->RPort, paintLayout.x + 7, paintLayout.y + 13, foreground, background);
	showfuncob(window->RPort, cfg_string[STR_EXAMPLE], foreground, background, type, paintLayout.x + 101, paintLayout.y + 3);
	busy();

	for ( ;; )
	{
		while ( (message = (struct IntuiMessage *)IExec->GetMsg(window->UserPort)) )
		{
			messageClass = message->Class;
			code = message->Code;
			x = message->MouseX;
			y = message->MouseY;
			gadgetId = 2;

			if ( messageClass == IDCMP_GADGETUP )
			{
				gadgetId = ((struct Gadget *)message->IAddress)->GadgetID;
			}

			IExec->ReplyMsg((struct Message *)message);

			if ( ( messageClass == IDCMP_MOUSEBUTTONS ) && ( code == SELECTDOWN ) )
			{
				docolourgad(window->RPort, paintLayout.x + 7, paintLayout.y + 13, x, y, cfg_string[STR_EXAMPLE], &foreground, &background, type);
			}
			else if ( ( messageClass == IDCMP_VANILLAKEY ) && ( ( code == '\r' ) || ( code == 0x1b ) ) )
			{
				gadgetId = code == '\r' ? 1 : 0;
				IDOpus->SelectGadget(window, &paintGadgets[1 - gadgetId]);
			}

			if ( gadgetId < 2 )
			{
				if ( gadgetId == 1 )
				{
					*fg = foreground;
					*bg = background;
				}

				IIntuition->CloseWindow(window);
				unbusy();

				return( gadgetId );
			}
		}

		IExec->Wait(1UL << window->UserPort->mp_SigBit);
	}
}

void do3dbox(int x, int y, int w, int h)
{
	IDOpus->Do3DBox(rp, x, y, w, h, screen_pens[(int)config->gadgettopcol].pen, screen_pens[(int)config->gadgetbotcol].pen);
}

void fix_slider(struct Gadget *gad)
{
	gad->MutualExclude = screen_pens[0].pen;
	((struct Image *)gad->GadgetRender)->PlaneOnOff = screen_pens[1].pen;
}

struct Window *openwindow(struct NewWindow *newwin)
{
	struct Window *win;

	if((win = IIntuition->OpenWindow(newwin)))
	{
		if(tfont)
		{
			IGraphics->SetFont(win->RPort, tfont);
		}

		IGraphics->SetAPen(win->RPort, screen_pens[0].pen);
		IGraphics->RectFill(win->RPort, win->BorderLeft, win->BorderTop, win->Width - win->BorderRight - 1, win->Height - win->BorderBottom - 1);
		IGraphics->SetAPen(win->RPort, screen_pens[1].pen);
		IGraphics->SetBPen(win->RPort, screen_pens[0].pen);
	}
	return (win);
}
