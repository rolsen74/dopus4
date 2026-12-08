/*
 *  $VER: OpenRequester.c $Revision$ (01-Feb-2006)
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
#include <graphics/gfxbase.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/OpenRequester ******************************************
*
*   NAME
*      OpenRequester -- Description
*
*   SYNOPSIS
*      struct Window * OpenRequester(struct RequesterBase * reqbase);
*
*   FUNCTION
*
*   INPUTS
*       reqbase - 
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

struct PrivateData
{
	struct Image *check_off_image;
	struct Image *check_on_image;
	struct Image *button_off_image;
	struct Image *button_on_image;
};

const struct TextAttr topazfont = { (STRPTR)"topaz.font", 8, 0, 0 };

struct Window *_DOpus_OpenDORequester(struct DOpusIFace *Self, struct RequesterBase *reqbase)
{
	struct TextFont *fallback_font;
	struct Window *center_window;
	struct Screen *public_screen;
	struct TextFont *window_font;
	struct NewWindow newwin;
	struct Window *window;
	struct Screen *screen;

	int height;
	int width;
	int left;
	int top;

	if ( ! reqbase )
	{
		return( NULL );
	}

	memset(&newwin, 0, sizeof(newwin));
	center_window = NULL;
	fallback_font = NULL;
	public_screen = NULL;
	window = NULL;

	if ( reqbase->rb_flags & RBF_WINDOWCENTER )
	{
		center_window = reqbase->rb_window;
	}

	reqbase->rb_window = NULL;
	reqbase->rb_objects = NULL;
	reqbase->rb_memory = NULL;
	reqbase->rb_privatedata = NULL;
	reqbase->rb_privateflags &= ~RBP_CLOSEFONT;
	screen = reqbase->rb_screen;

	if ( screen )
	{
		newwin.Type = CUSTOMSCREEN;
	}
	else
	{
		if ( reqbase->rb_screenname )
		{
			public_screen = IIntuition->LockPubScreen(reqbase->rb_screenname);
		}

		if ( ! public_screen )
		{
			public_screen = IIntuition->LockPubScreen(NULL);
		}

		if ( ! public_screen )
		{
			return( NULL );
		}

		screen = public_screen;
		newwin.Type = PUBLICSCREEN;
	}

	newwin.Screen = screen;
	window_font = reqbase->rb_font;

	if ( ! window_font )
	{
		window_font = screen->RastPort.Font;
	}

	if ( ( window_font ) && ( window_font->tf_Flags & FPF_PROPORTIONAL ) )
	{
		window_font = ((struct GfxBase *)IGraphics->Data.LibBase)->DefaultFont;
	}

	newwin.DetailPen = 255;
	newwin.BlockPen = 255;
	newwin.Title = reqbase->rb_title;
	newwin.IDCMPFlags = reqbase->rb_idcmpflags;

	if ( ! newwin.IDCMPFlags )
	{
		newwin.IDCMPFlags = IDCMP_GADGETUP | IDCMP_GADGETDOWN | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE |
			IDCMP_RAWKEY | IDCMP_VANILLAKEY | IDCMP_DISKREMOVED | IDCMP_DISKINSERTED;
	}

	newwin.Flags = WFLG_RMBTRAP | WFLG_ACTIVATE | WFLG_NEWLOOKMENUS;

	if ( reqbase->rb_flags & RBF_BORDERS )
	{
		newwin.Flags |= WFLG_DRAGBAR | WFLG_DEPTHGADGET;

		if ( reqbase->rb_flags & RBF_CLOSEGAD )
		{
			newwin.Flags |= WFLG_CLOSEGADGET;
			newwin.IDCMPFlags |= IDCMP_CLOSEWINDOW;
		}
	}
	else
	{
		newwin.Flags |= WFLG_BORDERLESS;
	}

	for (;;)
	{
		if ( window_font )
		{
			width = reqbase->rb_width * window_font->tf_XSize + reqbase->rb_widthfine;
			height = reqbase->rb_height * window_font->tf_YSize + reqbase->rb_heightfine;

			if ( reqbase->rb_flags & RBF_BORDERS )
			{
				width += screen->WBorLeft + screen->WBorRight;
				height += screen->WBorTop + screen->WBorBottom + screen->Font->ta_YSize + 1;
			}

			if ( ( width > 0 ) && ( height > 0 ) && ( width <= screen->Width ) && ( height <= screen->Height ) )
			{
				if ( ( center_window ) && ( center_window->WScreen == screen ) )
				{
					left = center_window->LeftEdge + (center_window->Width - width) / 2;
					top = center_window->TopEdge + (center_window->Height - height) / 2;
				}
				else
				{
					left = (screen->Width - width) / 2;
					top = (screen->Height - height) / 2;
				}

				if ( left < 0 )
				{
					left = 0;
				}
				else if ( left + width > screen->Width )
				{
					left = screen->Width - width;
				}

				if ( top < 0 )
				{
					top = 0;
				}
				else if ( top + height > screen->Height )
				{
					top = screen->Height - height;
				}

				newwin.LeftEdge = left;
				newwin.TopEdge = top;
				newwin.Width = width;
				newwin.Height = height;
				window = IIntuition->OpenWindow(&newwin);

				if ( window )
				{
					break;
				}
			}
		}

		if ( fallback_font )
		{
			break;
		}

		fallback_font = IGraphics->OpenFont(&topazfont);

		if ( ! fallback_font )
		{
			break;
		}

		window_font = fallback_font;
	}

	if ( public_screen )
	{
		IIntuition->UnlockPubScreen(NULL, public_screen);
	}

	if ( window )
	{
		reqbase->rb_privatedata = Self->LAllocRemember(&reqbase->rb_memory, sizeof(struct PrivateData), MEMF_CLEAR);

		if ( ! reqbase->rb_privatedata )
		{
			IIntuition->CloseWindow(window);
			Self->LFreeRemember(&reqbase->rb_memory);
			window = NULL;
		}
	}

	if ( ! window )
	{
		if ( fallback_font )
		{
			IGraphics->CloseFont(fallback_font);
		}

		return( NULL );
	}

	reqbase->rb_window = window;
	reqbase->rb_font = window_font;

	if ( fallback_font )
	{
		reqbase->rb_privateflags |= RBP_CLOSEFONT;
	}

	if ( reqbase->rb_extend )
	{
		reqbase->rb_extend->Font = window_font;
	}

	IGraphics->SetFont(window->RPort, window_font);

	if ( ! ( reqbase->rb_flags & RBF_BORDERS ) )
	{
		Self->Do3DBox(window->RPort, 2, 1, window->Width - 4, window->Height - 2, reqbase->rb_shine, reqbase->rb_shadow);
	}

	IGraphics->SetAPen(window->RPort, reqbase->rb_bg);
	IGraphics->RectFill(window->RPort, window->BorderLeft + 2, window->BorderTop + 1, window->Width - 3 - window->BorderRight, window->Height - 2 - window->BorderBottom);
	IGraphics->SetAPen(window->RPort, reqbase->rb_fg);
	IGraphics->SetBPen(window->RPort, reqbase->rb_bg);
	IGraphics->SetDrMd(window->RPort, JAM2);

	return( window );
}
