/*
 *  $VER: DoSimpleRequest.c $Revision$ (01-Feb-2006)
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
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <graphics/gfxbase.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

#include "extras.h"

/****** dopus/main/DoSimpleRequest ******************************************
*
*   NAME
*      DoSimpleRequest -- Description
*
*   SYNOPSIS
*      int DoSimpleRequest(struct Window * window, 
*          struct DOpusSimpleRequest * simplereq);
*
*   FUNCTION
*
*   INPUTS
*       window - 
*       simplereq - 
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

static BOOL wait_for_requester(struct Window *window, int flags)
{
	ULONG signal_mask;

	signal_mask = 1UL << window->UserPort->mp_SigBit;

	if(flags & SRF_CANCEL_ON_BREAK)
	{
		signal_mask |= SIGBREAKF_CTRL_C;
	}

	if(IExec->Wait(signal_mask) & SIGBREAKF_CTRL_C)
	{
		IExec->SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);
		return FALSE;
	}

	return TRUE;
}

static const char *requester_line(const char *text, int columns, int *length)
{
	int visible;
	int cursor;
	int wrap;

	wrap = 0;
	visible = 0;

	for ( cursor = 0; ( cursor < columns ) && ( text[cursor] ) && ( text[cursor] != '\n' ); ++cursor )
	{
		switch ( text[cursor] )
		{
		case ' ':
		{
			if ( cursor > 0 )
			{
				wrap = cursor + 1;
				visible = cursor;
			}

			break;
		}

		case '.':
		case ',':
		{
			wrap = cursor + 1;
			visible = wrap;
			break;
		}
		}
	}

	*length = cursor;

	if ( ( text[cursor] == '\n' ) || ( text[cursor] == ' ' ) )
	{
		return( text + cursor + 1 );
	}

	if ( ( text[cursor] ) && ( wrap > 0 ) )
	{
		*length = visible;

		return( text + wrap );
	}

	return( text + cursor );
}

int _DOpus_DoSimpleRequest(struct DOpusIFace *Self, struct Window *window, struct DOpusSimpleRequest *simple)
{
	struct Screen *public_screen;
	struct NewWindow *newwindow;
	struct StringExtend *extend;
	struct DOpusRemember *key;
	struct StringInfo *sinfo;
	struct IntuiMessage *Msg;
	struct Gadget *glassgad;
	struct Gadget *gadgets;
	struct Gadget *contgad;
	struct RastPort testrp;
	struct Screen *screen;
	struct Window *Window;
	struct TextFont *fnt;
	struct RastPort *rp;

	const char *next_line;
	char *continue_label;
	const char *text;
	char *shortcut;
	char **gadptr;
	int winheight;
	char *strbuf;
	int maxwidth;
	int gadgetid;
	int winwidth;
	uint32 class;
	int xoffset;
	int yoffset;
	uint16 code;
	char *keys;
	int strgad;
	int height;
	int maxlen;
	int gwidth;
	int gspace;
	int lines;
	int gnum;
	int rows;
	int macc;
	int llen;
	char ch;
	int sfy;
	int ogx;
	int num;
	int ogy;
	int dl;
	int cw;
	int cy;
	int cb;
	int sw;
	int gx;
	int ty;
	int ac;
	int gy;
	int a;
	int b;
	int c;

	if ( ( ! simple ) || ( ! simple->text ) ||
		( ( simple->strbuf ) && ( ( simple->strlen < 0 ) || ( simple->strlen >= 32767 ) ) ) )
	{
		return( 0 );
	}

	key = NULL;
	public_screen = NULL;
	gadgetid = 0;
	gwidth = 0;
	rows = 1;
	strbuf = NULL;
	glassgad = NULL;
	sinfo = NULL;
	extend = NULL;

	if ( window )
	{
		screen = window->WScreen;
		fnt = window->RPort->Font;
	}
	else
	{
		public_screen = IIntuition->LockPubScreen(NULL);
		screen = public_screen;
		fnt = ((struct GfxBase *)IGraphics->Data.LibBase)->DefaultFont;
	}

	if ( simple->font )
	{
		fnt = simple->font;
	}

	if ( ( ! screen ) || ( ! fnt ) || ( fnt->tf_XSize <= 0 ) || ( fnt->tf_YSize <= 0 ) )
	{
		goto setup_failed;
	}

	IGraphics->InitRastPort(&testrp);
	IGraphics->SetFont(&testrp, fnt);

	if(simple->flags & SRF_BORDERS)
	{
		maxwidth = screen->Width - screen->WBorLeft - screen->WBorRight;
	}
	else
	{
		maxwidth = screen->Width;
	}

	ac = 0;
	macc = 0;
	gnum = 0;

	for ( a = 0; ( simple->gads ) && ( simple->gads[a] ); ++a )
	{
		if ( simple->gads[a][0] == '\n' )
		{
			++rows;

			if ( ac > macc )
			{
				macc = ac;
			}

			ac = 0;
		}
		else
		{
			if ( simple->gads[a][0] )
			{
				b = IGraphics->TextLength(&testrp, simple->gads[a], strlen(simple->gads[a])) + fnt->tf_XSize;

				if ( b > gwidth )
				{
					gwidth = b;
				}

				++gnum;
			}

			++ac;
		}
	}

	if ( ( gnum > 0 ) && ( ! simple->rets ) )
	{
		goto setup_failed;
	}

	num = gnum;

	if ( simple->strbuf )
	{
		++num;
	}

	if ( ac > macc )
	{
		macc = ac;
	}

	cw = fnt->tf_XSize;
	cy = fnt->tf_YSize;
	cb = fnt->tf_Baseline;
	sw = (maxwidth / cw) - 2;
	sfy = cy;

	if ( sw < 1 )
	{
		goto setup_failed;
	}

	keys = Self->LAllocRemember(&key, gnum, MEMF_CLEAR);
	newwindow = Self->LAllocRemember(&key, sizeof(*newwindow), MEMF_CLEAR);
	gadgets = Self->LAllocRemember(&key, sizeof(*gadgets) * (num + 1), MEMF_CLEAR);
	contgad = Self->LAllocRemember(&key, sizeof(*contgad), MEMF_CLEAR);
	gadptr = Self->LAllocRemember(&key, sizeof(*gadptr) * (num + 1), MEMF_CLEAR);

	if ( ( ! keys ) || ( ! newwindow ) || ( ! gadgets ) || ( ! contgad ) || ( ! gadptr ) )
	{
		goto setup_failed;
	}

	if ( simple->strbuf )
	{
		sinfo = Self->LAllocRemember(&key, sizeof(*sinfo), MEMF_CLEAR);
		extend = Self->LAllocRemember(&key, sizeof(*extend), MEMF_CLEAR);
		strbuf = Self->LAllocRemember(&key, simple->strlen + 1, MEMF_CLEAR);

		if ( ( ! sinfo ) || ( ! extend ) || ( ! strbuf ) )
		{
			goto setup_failed;
		}

		sinfo->UndoBuffer = Self->LAllocRemember(&key, simple->strlen + 1, MEMF_CLEAR);

		if ( ! sinfo->UndoBuffer )
		{
			goto setup_failed;
		}

		strlcpy(strbuf, simple->strbuf, simple->strlen + 1);

		if ( simple->flags & SRF_GLASS )
		{
			glassgad = Self->LAllocRemember(&key, sizeof(*glassgad), MEMF_CLEAR);
		}
	}

	height = 0;
	maxlen = 0;
	text = simple->text;

	do
	{
		next_line = requester_line(text, sw, &llen);
		a = IGraphics->TextLength(&testrp, text, llen) + cw;

		if ( a > maxlen )
		{
			maxlen = a;
		}

		if ( height < screen->Height )
		{
			height += cy + 1;
		}

		text = next_line;
	} while ( *text );

	if(gwidth < 100)
	{
		gwidth = 100;
	}

	if ( ( macc > 0 ) && ( gwidth > maxwidth / macc ) )
	{
		gwidth = maxwidth / macc;
	}

	newwindow->DetailPen = 255;
	newwindow->BlockPen = 255;
	newwindow->IDCMPFlags = IDCMP_GADGETUP | IDCMP_VANILLAKEY | IDCMP_MOUSEBUTTONS;
	newwindow->Flags = WFLG_ACTIVATE | WFLG_BORDERLESS | WFLG_RMBTRAP;
	newwindow->Type = public_screen ? PUBLICSCREEN : CUSTOMSCREEN;

	if(simple->flags & SRF_BORDERS)
	{
		xoffset = screen->WBorLeft;
		yoffset = screen->WBorTop + screen->Font->ta_YSize + 1;
		newwindow->Title = simple->title;
	}
	else
	{
		xoffset = 0;
		yoffset = 0;
	}

	winwidth = maxlen + 8;
	a = (gwidth * macc) + ((macc + 2) * 10);

	if(simple->strbuf && a < ((42 * cw) + 20))
	{
		a = (42 * cw) + 20;
	}

	if(simple->flags & SRF_BORDERS)
	{
		winwidth += screen->WBorLeft + screen->WBorRight;
		a += screen->WBorLeft + screen->WBorRight;
		newwindow->Flags = WFLG_ACTIVATE | WFLG_RMBTRAP | WFLG_DRAGBAR | WFLG_DEPTHGADGET;
	}
	if ( winwidth < a )
	{
		winwidth = a;
	}

	if ( winwidth > screen->Width )
	{
		winwidth = screen->Width;
	}

	winheight = height + 16 + (num ? ((cy + 6) * rows) : 0);

	if(simple->flags & SRF_BORDERS)
	{
		winheight += yoffset + screen->WBorBottom;
	}

	if(simple->strbuf)
	{
		winheight += sfy + 4;
	}

	if ( winheight > screen->Height )
	{
		winheight = screen->Height;
	}

	newwindow->Width = winwidth;
	newwindow->Height = winheight;

	if(window)
	{
		newwindow->LeftEdge =
			window->LeftEdge +
			((window->Width - newwindow->Width) / 2);
		newwindow->TopEdge =
			window->TopEdge +
			((window->Height - newwindow->Height) / 2);
	}
	else
	{
		newwindow->LeftEdge = (screen->Width - newwindow->Width) / 2;
		newwindow->TopEdge = (screen->Height - newwindow->Height) / 2;
	}

	if(newwindow->LeftEdge + newwindow->Width > screen->Width)
	{
		newwindow->LeftEdge = screen->Width - newwindow->Width;
	}

	if(newwindow->TopEdge + newwindow->Height > screen->Height)
	{
		newwindow->TopEdge = screen->Height - newwindow->Height;
	}

	if(newwindow->LeftEdge < 0)
	{
		newwindow->LeftEdge = 0;
	}

	if(newwindow->TopEdge < 0)
	{
		newwindow->TopEdge = 0;
	}

	newwindow->Screen = screen;

	winwidth = newwindow->Width;
	winheight = newwindow->Height;

	if(simple->flags & SRF_BORDERS)
	{
		winwidth -= screen->WBorLeft + screen->WBorRight;
		winheight -= yoffset + screen->WBorBottom;
	}

	if ( ( ( gnum > 0 ) && ( gwidth < 1 ) ) ||
		( ( num > 0 ) && ( (cy + 6) * rows + 4 >= winheight ) ) )
	{
		goto setup_failed;
	}

	ogx = gx = (winwidth - (gwidth * macc)) / (macc + 1);
	gspace = gx + gwidth;

	ogy = gy = winheight - 4 - (num ? ((cy + 6) * rows) : 0);

	if(simple->strbuf)
	{
		lines = (gy - (sfy + 8) - (7 + cb)) / (cy + 1);
	}
	else
	{
		lines = (gy - (7 + cb)) / (cy + 1);
	}

	a = 0;

	for ( b = 0; ( simple->gads ) && ( simple->gads[b] ); ++b )
	{
		if ( simple->gads[b][0] == '\n' )
		{
			gy += cy + 6;
			gx = ogx;
		}
		else
		{
			if ( simple->gads[b][0] )
			{
				gadgets[a].LeftEdge = gx + xoffset;
				gadgets[a].TopEdge = gy + yoffset;
				gadgets[a].Width = gwidth;
				gadgets[a].Height = cy + 5;
				gadgets[a].Flags = GFLG_GADGHCOMP;
				gadgets[a].Activation = GACT_RELVERIFY;
				gadgets[a].GadgetType = GTYP_BOOLGADGET;
				gadgets[a].GadgetID = simple->rets[a];

				shortcut = strchr(simple->gads[b], '_');

				if ( shortcut )
				{
					keys[a] = IUtility->ToLower(shortcut[1]);
				}

				gadptr[a] = simple->gads[b];
				++a;
			}

			gx += gspace;
		}
	}

	strgad = gnum;

	if ( simple->hi == -1 )
	{
		simple->hi = 2;
	}

	if ( simple->lo == -1 )
	{
		simple->lo = 1;
	}

	if ( simple->fg == -1 )
	{
		simple->fg = 1;
	}

	if ( simple->bg == -1 )
	{
		simple->bg = 0;
	}

	if ( simple->strbuf )
	{
		gadgets[strgad].LeftEdge = 10 + cw + xoffset;
		c = cb + 7 + (lines * cy);
		gadgets[strgad].TopEdge = c + (((ogy - c) - sfy) / 2) + yoffset + 1;
		gadgets[strgad].Width = winwidth - 20 - (cw * 2);
		gadgets[strgad].Height = sfy;
		gadgets[strgad].Flags = GFLG_GADGHCOMP | GFLG_STRINGEXTEND;
		gadgets[strgad].Activation = GACT_RELVERIFY | GACT_TOGGLESELECT;

		if ( simple->flags & SRF_LONGINT )
		{
			gadgets[strgad].Activation |= GACT_LONGINT;
		}

		if ( simple->flags & SRF_CENTJUST )
		{
			gadgets[strgad].Activation |= GACT_STRINGCENTER;
		}

		if ( simple->flags & SRF_RIGHTJUST )
		{
			gadgets[strgad].Activation |= GACT_STRINGRIGHT;
		}

		gadgets[strgad].GadgetType = GTYP_STRGADGET;
		gadgets[strgad].GadgetID = 65535;
		gadgets[strgad].SpecialInfo = sinfo;
		sinfo->Buffer = strbuf;
		sinfo->MaxChars = simple->strlen + 1;

		if ( ( simple->flags & SRF_EXTEND ) && ( simple->value ) )
		{
			memcpy(extend, (void *)simple->value, sizeof(*extend));
		}
		else
		{
			extend->Font = fnt;
			extend->Pens[0] = simple->fg;
			extend->Pens[1] = simple->bg;
			extend->ActivePens[0] = simple->fg;
			extend->ActivePens[1] = simple->bg;
		}

		sinfo->Extension = extend;

		if ( glassgad )
		{
			gadgets[strgad].LeftEdge += 24;
			gadgets[strgad].Width -= 24;
			glassgad->LeftEdge = 4 + cw + xoffset;
			glassgad->TopEdge = gadgets[strgad].TopEdge - 2;
			glassgad->Width = 24;
			glassgad->Height = sfy + 4;
			glassgad->Flags = GFLG_GADGHCOMP;
			glassgad->Activation = GACT_RELVERIFY;
			glassgad->GadgetType = GTYP_BOOLGADGET;
			glassgad->GadgetID = 65534;
		}

		if ( gadgets[strgad].Width <= 0 )
		{
			goto setup_failed;
		}
	}

	for(a = 0; a < num; a++)
	{
		gadgets[a].NextGadget = (a < num - 1) ? &gadgets[a + 1] : NULL;
	}

	contgad->Width = (cw * 10) < 100 ? 100 : cw * 10;
	contgad->LeftEdge = (newwindow->Width - contgad->Width) / 2;
	contgad->TopEdge = ogy + yoffset;
	contgad->Height = cy + 4;
	contgad->Flags = GFLG_GADGHCOMP;
	contgad->Activation = GACT_RELVERIFY;
	contgad->GadgetType = GTYP_BOOLGADGET;

	if(num && (simple->flags & SRF_RECESSHI))
	{
		Self->AddGadgetBorders(&key, contgad, 1, simple->hi, simple->lo);
	}

	if(!(Window = IIntuition->OpenWindow(newwindow)))
	{
		goto setup_failed;
	}

	if ( public_screen )
	{
		IIntuition->UnlockPubScreen(NULL, public_screen);
	}

	rp = Window->RPort;
	IGraphics->SetFont(rp, fnt);

	if((screen->Flags & 15) == CUSTOMSCREEN)
	{
		IIntuition->ModifyIDCMP(Window, IDCMP_GADGETUP | IDCMP_VANILLAKEY | IDCMP_INACTIVEWINDOW | IDCMP_MOUSEBUTTONS);
	}

	if(!(simple->flags & SRF_BORDERS))
	{
		Self->Do3DBox(rp, 2, 1, Window->Width - 4, Window->Height - 2, simple->hi, simple->lo);
	}

	IGraphics->SetAPen(rp, simple->bg);
	IGraphics->RectFill(rp, xoffset + 2, yoffset + 1, xoffset + winwidth - 3, yoffset + winheight - 2);
	IGraphics->SetAPen(rp, simple->fg);
	IGraphics->SetBPen(rp, simple->bg);

	ty = 7 + cb + yoffset;
	dl = 0;
	text = simple->text;

	do
	{
		next_line = requester_line(text, sw, &llen);

		if ( simple->flags & SRF_NOCENTER )
		{
			IGraphics->Move(rp, Window->BorderLeft + 6, ty);
		}
		else
		{
			IGraphics->Move(rp, (Window->Width - IGraphics->TextLength(rp, text, llen)) / 2, ty);
		}

		IGraphics->Text(rp, text, llen);
		text = next_line;
		ty += cy + 1;
		++dl;

		if ( ( dl > lines ) && ( *text ) )
		{
			dl = 0;
			if ( num )
			{
				continue_label = (char *)library_strings[STR_CONTINUE];
				Self->AddGadgets(Window, contgad, &continue_label, 1, simple->hi, simple->lo, 1);
			}

			c = 0;
			for(;;)
			{
				if(!wait_for_requester(Window, simple->flags))
				{
					IIntuition->CloseWindow(Window);
					Self->LFreeRemember(&key);
					return(0);
				}
				while ((Msg = (struct IntuiMessage *)IExec->GetMsg(Window->UserPort)))
				{
					class = Msg->Class;
					code = Msg->Code;
					if(class == IDCMP_GADGETUP)
					{
						gadgetid = ((struct Gadget *)Msg->IAddress)->GadgetID;
					}
					IExec->ReplyMsg((struct Message *)Msg);
					if(class == IDCMP_INACTIVEWINDOW)
					{
						if(((struct IntuitionBase *)(IIntuition->Data.LibBase))->ActiveScreen == screen)
						{
							IIntuition->ActivateWindow(Window);
						}
					}
					else if(num)
					{
						if(class == IDCMP_VANILLAKEY)
						{
							ch = IUtility->ToLower(code);
							if(ch == '\r' || ch == 'c')
							{
								c = 1;
								Self->SelectGadget(Window, contgad);
								break;
							}
							if(ch == '\x1b')
							{
								IIntuition->CloseWindow(Window);
								Self->LFreeRemember(&key);
								return (0);
							}
						}
						else if(class == IDCMP_GADGETUP)
						{
							c = 1;
							break;
						}
					}
					else if(!num && class == IDCMP_MOUSEBUTTONS && code == SELECTDOWN)
					{
						c = 1;
					}
				}
				if(c)
				{
					break;
				}
			}
			if(num)
			{
				IIntuition->RemoveGList(Window, contgad, 1);
			}
			IGraphics->SetAPen(rp, simple->bg);
			IGraphics->RectFill(rp, xoffset + 2, yoffset + 1, xoffset + winwidth - 3, yoffset + winheight - 2);
			IGraphics->SetAPen(rp, simple->fg);
			IGraphics->SetBPen(rp, simple->bg);
			ty = 7 + cb + yoffset;
		}
	} while ( *text );

	if(num)
	{
		if(simple->flags & SRF_RECESSHI)
		{
			Self->AddGadgetBorders(&key, gadgets, num, simple->hi, simple->lo);
		}

		Self->AddGadgets(Window, gadgets, gadptr, num, simple->hi, simple->lo, 1);
	}
	if(simple->strbuf)
	{
		IGraphics->SetAPen(rp, 0);
		IGraphics->RectFill(rp, gadgets[strgad].LeftEdge, gadgets[strgad].TopEdge, gadgets[strgad].LeftEdge + gadgets[strgad].Width - 1, gadgets[strgad].TopEdge + gadgets[strgad].Height - 1);
		IDOS->Delay(5);
		Self->ActivateStrGad(&gadgets[strgad], Window);
		if(glassgad)
		{
			if(simple->flags & SRF_RECESSHI)
			{
				Self->AddGadgetBorders(&key, glassgad, 1, simple->hi, simple->lo);
			}

			Self->AddGadgets(Window, glassgad, NULL, 1, simple->hi, simple->lo, 1);
			Self->DoGlassImage(rp, glassgad, simple->hi, simple->lo, 0);
		}
	}

	for(;;)
	{
		if(!wait_for_requester(Window, simple->flags))
		{
			IIntuition->CloseWindow(Window);
			Self->LFreeRemember(&key);
			return(0);
		}
		while((Msg = (struct IntuiMessage *)IExec->GetMsg(Window->UserPort)))
		{
			class = Msg->Class;
			code = Msg->Code;
			if(class == IDCMP_GADGETUP)
			{
				gadgetid = ((struct Gadget *)Msg->IAddress)->GadgetID;
			}
			IExec->ReplyMsg((struct Message *)Msg);
			switch(class)
			{
			case IDCMP_MOUSEBUTTONS:
				if(!num && (code == MENUDOWN || code == SELECTDOWN))
				{
					IIntuition->CloseWindow(Window);
					Self->LFreeRemember(&key);
					return (1);
				}
				if(simple->strbuf)
				{
					Self->ActivateStrGad(&gadgets[strgad], Window);
				}
				break;
			case IDCMP_INACTIVEWINDOW:
				if(((struct IntuitionBase *)(IIntuition->Data.LibBase))->ActiveScreen == screen)
				{
					IIntuition->ActivateWindow(Window);
					if(simple->strbuf)
					{
						IDOS->Delay(5);
						Self->ActivateStrGad(&gadgets[strgad], Window);
					}
				}
				break;
			case IDCMP_VANILLAKEY:
			{
				ch = IUtility->ToLower(code);

				if ( ( ch == '\x1b' ) || ( ch == '\r' ) )
				{
					a = ch == '\r';

					if ( ! gnum )
					{
						gadgetid = a;

						if ( ( a ) && ( simple->strbuf ) )
						{
							gadgetid = 65535;
						}

						goto gadget_result;
					}

					for ( b = 0; ( b < gnum ) && ( simple->rets[b] != a ); ++b )
					{
					}
				}
				else
				{
					for ( b = 0; ( b < gnum ) && ( ch != keys[b] ); ++b )
					{
					}
				}

				if ( b == gnum )
				{
					break;
				}

				Self->SelectGadget(Window, &gadgets[b]);
				gadgetid = simple->rets[b];

				goto gadget_result;
			}

			case IDCMP_GADGETUP:
			{
gadget_result:
				if ( ( glassgad ) && ( gadgetid == 65534 ) )
				{
					struct DOpusFileReq filereq;

					char filebuf[FILEBUF_SIZE];
					char dirbuf[256];
					char *ptr;

					memset(&filereq, 0, sizeof(filereq));
					filebuf[0] = 0;
					filereq.dirbuf = dirbuf;
					filereq.filebuf = filebuf;
					filereq.window = Window;
					if(simple->flags & SRF_DIRGLASS)
					{
						filereq.flags = DFRF_DIRREQ;
						filereq.title = library_strings[STR_SELECT_DIR];
					}
					else
					{
						filereq.flags = 0;
						filereq.title = library_strings[STR_SELECT_FILE];
					}

					strlcpy(dirbuf, strbuf, sizeof(dirbuf));
					if(!(simple->flags & SRF_DIRGLASS))
					{
						ptr = (STRPTR)IDOS->FilePart(dirbuf);

						if ( ( ptr ) && ( ptr > dirbuf ) )
						{
							strlcpy(filebuf, ptr, sizeof(filebuf));
							*ptr = 0;
						}
						else if(Self->CheckExist(dirbuf, NULL) < 1)
						{
							dirbuf[0] = 0;
							strlcpy(filebuf, strbuf, sizeof(filebuf));
						}
						else
						{
							filebuf[0] = 0;
						}
					}
					if(Self->FileRequest(&filereq))
					{
						strlcpy(strbuf, dirbuf, simple->strlen + 1);
						if(!(simple->flags & SRF_DIRGLASS))
						{
							IDOS->AddPart(strbuf, filebuf, simple->strlen + 1);
						}
					}
					Self->RefreshStrGad(&gadgets[strgad], Window);
					Self->ActivateStrGad(&gadgets[strgad], Window);
					break;
				}
				IIntuition->CloseWindow(Window);
				if(gadgetid && simple->strbuf)
				{
					strlcpy(simple->strbuf, strbuf, simple->strlen + 1);
				}
				Self->LFreeRemember(&key);

				return( gadgetid );
			}
			}
		}
	}

setup_failed:
	if ( public_screen )
	{
		IIntuition->UnlockPubScreen(NULL, public_screen);
	}

	Self->LFreeRemember(&key);

	return( 0 );
}
