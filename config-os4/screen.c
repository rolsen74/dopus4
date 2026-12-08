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

#include <limits.h>
#include "config.h"

static char displayedGeneralFont[sizeof(config->fontbufs[0])];

static int makescreenedit(int mode);
static void removeScreenEdit(int mode, BOOL refreshScreen);

static int screenPaletteCount(void)
{
	if ( screen_depth < 0 )
	{
		return( 0 );
	}

	return( 1 << (screen_depth > 4 ? 4 : screen_depth) );
}

static void loadWorkbenchPalette(void)
{
	struct Screen *workbenchScreen;
	struct ColorMap *colorMap;

	ULONG palette[sizeof(config->new_palette) / sizeof(config->new_palette[0])];
	int destinationCount;
	int sourceCount;
	int colors;
	int first;
	int last;

	workbenchScreen = IIntuition->LockPubScreen("Workbench");

	if ( ! workbenchScreen )
	{
		return;
	}

	colorMap = workbenchScreen->ViewPort.ColorMap;

	if ( colorMap )
	{
		sourceCount = colorMap->Count;
		destinationCount = screenPaletteCount();
		first = sourceCount < 4 ? sourceCount : 4;
		colors = first < destinationCount ? first : destinationCount;
		IExec->CopyMem(config->new_palette, palette, destinationCount * 3 * sizeof(palette[0]));
		IGraphics->GetRGB32(colorMap, 0, colors, palette);

		last = sourceCount - colors;

		if ( last > destinationCount - colors )
		{
			last = destinationCount - colors;
		}

		if ( last > 4 )
		{
			last = 4;
		}

		if ( last > 0 )
		{
			IGraphics->GetRGB32(colorMap, sourceCount - last, last, &palette[(destinationCount - last) * 3]);
		}

		load_palette(NULL, palette, destinationCount);
	}

	IIntuition->UnlockPubScreen(NULL, workbenchScreen);
}

static void refreshScreenEditor(void)
{
	close_screen();
	open_screen();
	load_palette(NULL, config->new_palette, screenPaletteCount());
	strlcpy(displayedGeneralFont, config->fontbufs[0], sizeof(displayedGeneralFont));
	showconfigscreen(CFG_SCREEN);
}

static void applyScreenMode(struct ScreenMode *mode)
{
	if ( config->screenflags & SCRFLAGS_HALFHEIGHT )
	{
		screenmodegads[SCREENMODE_HALFHEIGHT - 300].Flags |= GFLG_SELECTED;
	}

	IDOpus->EnableGadget(&screenmodegads[SCREENMODE_HALFHEIGHT - 300], rp, 2, 1);

	if ( ( mode->mode == MODE_WORKBENCHCLONE ) || ( mode->mode == MODE_PUBLICSCREENCLONE ) )
	{
		config->screenflags |= SCRFLAGS_DEFWIDTH | SCRFLAGS_DEFHEIGHT;
	}

	fixdefaultgads(mode);

	if ( config->screenflags & SCRFLAGS_DEFWIDTH )
	{
		config->scrw = mode->defw;
	}

	if ( config->screenflags & SCRFLAGS_DEFHEIGHT )
	{
		config->scrh = mode->defh;
	}

	fixmodegads(mode);

	if ( ! ( config->screenflags & SCRFLAGS_DEFWIDTH ) )
	{
		config->scrw = atoi(screenwidth_buf);
	}

	if ( ! ( config->screenflags & SCRFLAGS_DEFHEIGHT ) )
	{
		config->scrh = atoi(screenheight_buf);
	}

	config->scr_winw = config->scrw;
	config->scr_winh = config->scrh;
	config->scrdepth = config->scrdepth < 2 ? 2 : config->scrdepth;

	if ( config->scrdepth > mode->maxdepth )
	{
		config->scrdepth = mode->maxdepth;
	}

	config->screenmode = mode->mode;
	strlcpy(config->pubscreen_name, mode->publicScreenName, sizeof(config->pubscreen_name));
}

int doscreenconfig()
{
	struct DOpusListView *view;
	struct ConfigUndo *undo;
	struct Gadget *gad;

	ULONG originalPalette[sizeof(config->new_palette) / sizeof(config->new_palette[0])];
	int originalPaletteCount;
	int restoredPaletteCount;
	USHORT gadgetid;
	unsigned char k;
	char buf[256];
	int arrowact;
	int realpen;
	int fontnum;
	USHORT code;
	USHORT qual;
	ULONG class;
	int cursel;
	char *ptr;
	UBYTE *fg;
	UBYTE *bg;
	int mode;
	int a;
	int b;
	int x;
	int y;

	undo = makeundo(UNDO_MAIN);

	if ( ( ! undo ) || ( ! undo->config ) )
	{
		doundo(undo, 0);

		return( 0 );
	}

	showconfigscreen(CFG_SCREEN);
	originalPaletteCount = screenPaletteCount();
	get_palette(Screen, originalPalette, originalPaletteCount);
	strlcpy(displayedGeneralFont, config->fontbufs[0], sizeof(displayedGeneralFont));
	curmode = NULL;
	gadgetid = 0;
	gad = NULL;
	mode = -1;
	realpen = 1;
	cursel = -1;
	fontnum = 0;
	arrowact = 0;
	fg = NULL;
	bg = NULL;
	fontsizelistview.h = 52;

	for(;;)
	{
		IExec->Wait(1 << Window->UserPort->mp_SigBit);
		while((IMsg = getintuimsg()))
		{
			if(!(mode == SCREEN_SCREENMODE && (view = IDOpus->ListViewIDCMP(&screenmodeview, IMsg)) != (struct DOpusListView *)-1) && !(mode == SCREEN_FONTS && (view = IDOpus->ListViewIDCMP(&fontplacelist, IMsg)) != (struct DOpusListView *)-1) && !(mode == SCREEN_PALETTE && (view = IDOpus->ListViewIDCMP(&palettelist, IMsg)) != (struct DOpusListView *)-1))
			{
				class = IMsg->Class;
				code = IMsg->Code;
				qual = IMsg->Qualifier;
				x = IMsg->MouseX;
				y = IMsg->MouseY;
				if(class == IDCMP_GADGETUP || class == IDCMP_GADGETDOWN)
				{
					gad = (struct Gadget *)IMsg->IAddress;
					gadgetid = gad->GadgetID;
				}
				IExec->ReplyMsg((struct Message *)IMsg);
				switch (class)
				{
				case IDCMP_MENUPICK:
					if(code == MENUNULL)
					{
						break;
					}

					if(mode > -1)
					{
						select_gadget(&maingad[mode], 0);
						removeScreenEdit(mode, TRUE);
						mode = realpen = cursel = -1;
					}
					switch ((a = ITEMNUM(code)))
					{
					case 0:
					case 1:
					{
						if ( doload(CFG_SCREEN, a) )
						{
							if ( ( config->scrdepth != screen_depth ) || ( strcasecmp(config->fontbufs[0], displayedGeneralFont) != 0 ) )
							{
								refreshScreenEditor();
							}
							else
							{
								load_palette(NULL, config->new_palette, screenPaletteCount());
								showconfigscreen(CFG_SCREEN);
							}
						}

						break;
					}
					}
					break;

				case IDCMP_MOUSEBUTTONS:
					if(code == SELECTDOWN)
					{
						if(mode == SCREEN_PALETTE)
						{
							if(x > x_off + 297 && y > y_off + 33 && x < x_off + 514 && y < y_off + 46)
							{
								for(a = 0; a < (screenPaletteCount()); a++)
								{
									if(x >= palettegad_xy[a][0] && x <= palettegad_xy[a][2] && y >= palettegad_xy[a][1] && y <= palettegad_xy[a][3])
									{
										realpen = screen_pens[a].pen;
										showcolourvals(realpen, 1);
										showpalettegad(a);
										break;
									}
								}
							}
						}
						else if(mode == SCREEN_ARROWS)
						{
							for(a = 0; a < 3; a++)
							{
								if(x > x_off + 182 + (a * 129) && x < x_off + 307 + (a * 129) && y > y_off + 32 && y < y_off + 89)
								{
									if(arrowact != a)
									{
										showarrowborders(a, arrowact);
										arrowact = a;
										IDOpus->DoCycleGadget(&arrowgadgets[7], Window, arrowtypetxt, arrowact);
										fixarrowgads(arrowact);
										break;
									}
								}
							}
						}
						else if(mode == SCREEN_COLOURS && fg && bg)
						{
							a = *fg;
							b = *bg;
							if(docolourgad(rp, x_off + 208, y_off + 33, x, y, (cursel == COLBIT_3DBOXES) ? NULL : cfg_string[STR_EXAMPLE], &a, &b, CFG_GADGET))
							{
								*fg = a;
								*bg = b;
								if(cursel == COLBIT_3DBOXES)
								{
									showfuncob(rp, cfg_string[STR_EXAMPLE], 1, 0, CFG_GADGET, x_off + 302, y_off + 23);
									showscreencolours(COLOURS_ALL, NULL, NULL, 4);
								}
								else
								{
									showscreencolours((1 << cursel), NULL, NULL, 0);
								}
							}
							else
							{
								for(a = 0;; a++)
								{
									if(coloursel[a].item == -1)
									{
										break;
									}

									if(x >= x_off + coloursel[a].x1 && x <= x_off + coloursel[a].x2 && y >= y_off + coloursel[a].y1 && y <= y_off + coloursel[a].y2)
									{
										if ( ( coloursel[a].item != COLBIT_STRINGS ) && ( coloursel[a].item != COLBIT_SELSTRINGS ) )
										{
											cursel = coloursel[a].item;
											showscreencolours((1 << cursel), &fg, &bg, 0);
											showcolourscycle(*fg, *bg, cursel);
											setupcolourbox(rp, x_off + 208, y_off + 33, *fg, *bg);
										}
										break;
									}
								}
							}
						}
					}
					break;

				case IDCMP_RAWKEY:
					if((code >= 0x60 && code <= 0x67) || code & 0x80)
					{
						break;
					}

					buf[0] = 0;
					IDOpus->RawkeyToStr(code, qual, NULL, buf, 10);
					k = IUtility->ToLower(buf[0]);
					if(mode == SCREEN_PALETTE)
					{
						if(k == getkeyshortcut(cfg_string[STR_PALETTE_RED]))
						{
							IDOpus->ActivateStrGad(&palettegads[3], Window);
						}
						else if(k == getkeyshortcut(cfg_string[STR_PALETTE_GREEN]))
						{
							IDOpus->ActivateStrGad(&palettegads[4], Window);
						}
						else if(k == getkeyshortcut(cfg_string[STR_PALETTE_BLUE]))
						{
							IDOpus->ActivateStrGad(&palettegads[5], Window);
						}
					}
					else if(mode == SCREEN_SCREENMODE)
					{
						if(k == getkeyshortcut(cfg_string[STR_SCREENMODE_WIDTH]))
						{
							IDOpus->ActivateStrGad(&screenmodegads[0], Window);
						}
						else if(k == getkeyshortcut(cfg_string[STR_SCREENMODE_HEIGHT]))
						{
							IDOpus->ActivateStrGad(&screenmodegads[1], Window);
						}
						else if(k == getkeyshortcut(cfg_string[STR_SCREENMODE_COLORS]))
						{
							IDOpus->ActivateStrGad(&screenmodegads[2], Window);
						}
					}
					break;

				case IDCMP_GADGETDOWN:
					if(gadgetid >= PALETTE_SLIDER && gadgetid < PALETTE_SLIDER + 3)
					{
						updatecolourvals(realpen, 0);
						for(;;)
						{
							IExec->Wait(1 << Window->UserPort->mp_SigBit);
							while((IMsg = getintuimsg()))
							{
								class = IMsg->Class;
								IExec->ReplyMsg((struct Message *)IMsg);

								if(class == IDCMP_GADGETUP)
								{
									break;
								}

								if(class == IDCMP_MOUSEMOVE)
								{
									updatecolourvals(realpen, 0);
								}
							}
							if(class == IDCMP_GADGETUP)
							{
								updatecolourvals(realpen, 1);
								break;
							}
						}
					}
					else if(gadgetid >= ARROWBASE + 3 && gadgetid < ARROWBASE + 7)
					{
						gadgetid -= ARROWBASE + 3;
						a = 0;
						for(;;)
						{
							if(((struct IntuitionBase *)(IIntuition->Data.LibBase))->ActiveWindow != Window || !(gad->Flags & GFLG_SELECTED))
							{
								break;
							}

							if((arrowact == 0 && gadgetid > 1) || (arrowact > 0 && gadgetid < 2))
							{
								b = config->arrowsize[arrowact];

								if((arrowact == 0 && gadgetid == 2) || (arrowact > 0 && gadgetid == 0))
								{
									++config->arrowsize[arrowact];
								}
								else
								{
									--config->arrowsize[arrowact];
								}

								switch (arrowact)
								{
								case 0:
									showupdownslider();
									break;
								case 1:
									showleftrightslider();
									break;
								case 2:
									showstringgadget();
									break;
								}
								if(b == config->arrowsize[arrowact])
								{
									a = -1;
								}
							}
							else
							{
								switch (arrowact)
								{
								case 0:
									b = config->sliderwidth;

									if(gadgetid == 1)
									{
										config->sliderwidth -= 2;
									}
									else
									{
										config->sliderwidth += 2;
									}

									showupdownslider();
									if(b == config->sliderwidth)
									{
										a = -1;
										break;
									}
									break;
								case 1:
									b = config->sliderheight;

									if(gadgetid == 3)
									{
										config->sliderheight -= 2;
									}
									else
									{
										config->sliderheight += 2;
									}

									showleftrightslider();
									if(b == config->sliderheight)
									{
										a = -1;
										break;
									}
									break;
								case 2:
									b = config->stringheight;

									if(gadgetid == 3)
									{
										config->stringheight -= 2;
									}
									else
									{
										config->stringheight += 2;
									}

									showstringgadget();
									if(b == config->stringheight)
									{
										a = -1;
										break;
									}
									break;
								}
							}
							if(a == -1)
							{
								break;
							}
							else if(a == 0)
							{
								IDOS->Delay(5);
								a = 1;
							}
							else
							{
								IDOS->Delay(1);
							}

							while((IMsg = getintuimsg()))
							{
								class = IMsg->Class;
								IExec->ReplyMsg((struct Message *)IMsg);

								if(class == IDCMP_GADGETUP)
								{
									break;
								}
							}
							if(class == IDCMP_GADGETUP)
							{
								break;
							}
						}
					}
					else if(gadgetid >= ARROWBASE && gadgetid < ARROWBASE + 3)
					{
						gadgetid -= ARROWBASE;
						if(config->arrowpos[arrowact] != gadgetid)
						{
							config->arrowpos[arrowact] = gadgetid;

							if(arrowact == 0)
							{
								showupdownslider();
							}
							else if(arrowact == 1)
							{
								showleftrightslider();
							}
							else
							{
								showstringgadget();
							}
						}
						fixarrowgads(arrowact);
					}
					break;

				case IDCMP_GADGETUP:
					if(mode == SCREEN_GENERAL && gadgetid > GAD_BASE)
					{
						config->generalscreenflags = processtickgad(scr_generalgadgets, config->generalscreenflags, gadgetid - GAD_BASE, -1);
						break;
					}
					if(gadgetid < SCREEN_OKAY)
					{
						if(mode == gadgetid)
						{
							removeScreenEdit(mode, TRUE);
							mode = realpen = cursel = -1;
							makehelpname((STR)-1);
							doscreentitle(cfg_string[STR_SCREEN_SCREEN]);
							break;
						}
						if(mode > -1)
						{
							if(mode == SCREEN_SCREENMODE || mode == SCREEN_FONTS)
							{
								select_gadget(&maingad[gadgetid], 0);
							}

							select_gadget(&maingad[mode], 0);
							removeScreenEdit(mode, TRUE);

							if(mode == SCREEN_SCREENMODE || mode == SCREEN_FONTS)
							{
								select_gadget(&maingad[gadgetid], 1);
							}

							mode = realpen = cursel = -1;
							makehelpname((STR)-1);
						}
						makehelpname(screengadgets[gadgetid]);
						doscreentitle(currenthelpname);
					}
					if(gadgetid >= PALETTE_STRING && gadgetid < PALETTE_STRING + 3)
					{
						updatecolourvals(realpen, -1);

						if(code != 0x9)
						{
							getnextgadget(gad);
						}
					}
					else
					{
						switch (gadgetid)
						{
						case FONT_SIZE:
						{
							a = atoi(fontsize_buf);

							if ( ( a >= 1 ) && ( a <= CHAR_MAX ) && ( ( fontplaceflags[fontnum] != FFLAG_8ONLY ) || ( a == 8 ) ) )
							{
								config->fontsizes[fontnum] = a;
							}

							initfontlist(fontnum, 1, fontplaceflags[fontnum]);
							break;
						}

						case ARROWCYCLE:
							a = arrowact;
							if(qual & IEQUALIFIER_LSHIFT || qual & IEQUALIFIER_RSHIFT)
							{
								if((--arrowact) < 0)
								{
									arrowact = 2;
								}
							}
							else if((++arrowact) == 3)
							{
								arrowact = 0;
							}

							showarrowborders(arrowact, a);
							IDOpus->DoCycleGadget(&arrowgadgets[7], Window, arrowtypetxt, arrowact);
							fixarrowgads(arrowact);
							break;

						case SCREEN_SLIDER_LEFTCYCLE:
							config->slider_pos ^= 1;
							show_slider_setup(182, 32, 0);
							break;

						case SCREEN_SLIDER_RIGHTCYCLE:
							config->slider_pos ^= 2;
							show_slider_setup(373, 32, 1);
							break;

						case SCREEN_PALETTE:
							realpen = screen_pens[1].pen;
						case SCREEN_FONTS:
							fontnum = FONT_CLOCK;
						case SCREEN_ARROWS:
							arrowact = 0;
						case SCREEN_COLOURS:
						case SCREEN_GENERAL:
						case SCREEN_SCREENMODE:
						case SCREEN_SLIDERS:
							mode = gadgetid;

							if ( ! makescreenedit(mode) )
							{
								select_gadget(&maingad[mode], 0);
								mode = realpen = cursel = -1;
								makehelpname((STR)-1);
								doscreentitle(cfg_string[STR_SCREEN_SCREEN]);
								break;
							}

							if(gadgetid == SCREEN_COLOURS)
							{
								cursel = 0;
								fg = &config->statusfg;
								bg = &config->statusbg;
							}
							break;

						case COLOURS_SELECT:
							if(qual & IEQUALIFIER_LSHIFT || qual & IEQUALIFIER_RSHIFT)
							{
								if((--cursel) < 0)
								{
									cursel = COLBIT_SELSTRINGS;
								}
							}
							else
							{
								if(!coloursgadgets[++cursel])
								{
									cursel = 0;
								}
							}
							showscreencolours((1 << cursel), &fg, &bg, 0);
							showcolourscycle(*fg, *bg, cursel);
							setupcolourbox(rp, x_off + 208, y_off + 33, *fg, *bg);
							break;

						case SCREENMODE_WIDTH:
						{
							IDOpus->CheckNumGad(&screenmodegads[SCREENMODE_WIDTH - 300], Window, curmode->minw, curmode->maxw);
							a = atoi(screenwidth_buf);

							if ( ( a % 2 ) && ( a < curmode->maxw ) )
							{
								++a;
								snprintf(screenwidth_buf, sizeof(screenwidth_buf), "%u", (unsigned)(UWORD)a);
								IDOpus->RefreshStrGad(&screenmodegads[SCREENMODE_WIDTH - 300], Window);
							}

							config->scrw = a;
							config->scr_winw = a;

							if ( code != 0x9 )
							{
								getnextgadget(gad);
							}

							break;
						}

						case SCREENMODE_HEIGHT:
							IDOpus->CheckNumGad(&screenmodegads[SCREENMODE_HEIGHT - 300], Window, curmode->minh, curmode->maxh);
							config->scrh = atoi(screenheight_buf);
							config->scr_winh = config->scrh;

							if(code != 0x9)
							{
								getnextgadget(gad);
							}

							break;

						case SCREENMODE_DEPTH:
							a = atoi(screendepth_buf);
							for(b = curmode->maxdepth; b >= 2; b--)
							{
								if(a >= (1 << b))
								{
									a = b;
									break;
								}
							}
							if(b <= 2)
							{
								a = 2;
							}

						case SCREENMODE_SLIDER:
							if(gadgetid == SCREENMODE_SLIDER)
							{
								a = IDOpus->GetSliderPos(&screenmodegads[SCREENMODE_SLIDER - 300], curmode->maxdepth - 1, 1) + 2;
							}

							if(a > curmode->maxdepth)
							{
								a = curmode->maxdepth;
							}
							else if(a < 2)
							{
								a = 2;
							}

							snprintf(screendepth_buf, sizeof(screendepth_buf), "%d", (1 << a));
							IDOpus->RefreshStrGad(&screenmodegads[SCREENMODE_DEPTH - 300], Window);
							config->scrdepth = a;
							IDOpus->FixSliderPot(Window, &screenmodegads[SCREENMODE_SLIDER - 300], config->scrdepth - 2, curmode->maxdepth - 1, 1, 2);

							if(gadgetid == SCREENMODE_DEPTH && code != 0x9)
							{
								getnextgadget(gad);
							}

							break;

						case SCREENMODE_DEFWIDTH:
						{
							if ( screenmodegads[SCREENMODE_DEFWIDTH - 300].Flags & GFLG_SELECTED )
							{
								config->screenflags |= SCRFLAGS_DEFWIDTH;
								config->scrw = curmode->defw;
								config->scr_winw = config->scrw;
							}
							else
							{
								config->screenflags &= ~SCRFLAGS_DEFWIDTH;
							}

							fixdefaultgads(curmode);
							fixmodegads(curmode);
							break;
						}

						case SCREENMODE_DEFHEIGHT:
						{
							if ( screenmodegads[SCREENMODE_DEFHEIGHT - 300].Flags & GFLG_SELECTED )
							{
								config->screenflags |= SCRFLAGS_DEFHEIGHT;
								config->scrh = curmode->defh;
								config->scr_winh = config->scrh;
							}
							else
							{
								config->screenflags &= ~SCRFLAGS_DEFHEIGHT;
							}

							fixdefaultgads(curmode);
							fixmodegads(curmode);
							break;
						}

						case SCREENMODE_HALFHEIGHT:
							if(screenmodegads[SCREENMODE_HALFHEIGHT - 300].Flags & GFLG_SELECTED)
							{
								config->screenflags |= SCRFLAGS_HALFHEIGHT;
							}
							else
							{
								config->screenflags &= ~SCRFLAGS_HALFHEIGHT;
							}

							break;

						case SCREEN_CANCEL:
						{
							if ( mode > -1 )
							{
								removeScreenEdit(mode, FALSE);
							}

							doundo(undo, UNDO_MAIN);

							if ( ( config->scrdepth != screen_depth ) || ( strcasecmp(config->fontbufs[0], displayedGeneralFont) != 0 ) )
							{
								close_screen();
								open_screen();
							}

							restoredPaletteCount = screenPaletteCount();

							if ( restoredPaletteCount > originalPaletteCount )
							{
								restoredPaletteCount = originalPaletteCount;
							}

							load_palette(NULL, originalPalette, restoredPaletteCount);
							doundo(undo, 0);

							return( 0 );
						}

						case SCREEN_OKAY:
						{
							if ( mode > -1 )
							{
								removeScreenEdit(mode, TRUE);
							}

							doundo(undo, 0);

							return( 1 );
						}
						}
					}

					break;
				}
			}
			else if(view)
			{
				if(mode == SCREEN_FONTS)
				{
					if(view->listid == 1)
					{
						fontsize_buf[0] = 0;
						IDOpus->RefreshStrGad(&fontsizegadget, Window);

						fontnum = fontplacevals[view->itemselected];
						initfontlist(fontnum, 1, fontplaceflags[fontnum]);
					}
					else if(fontnum >= 0 && fontnum < NUMFONTS)
					{
						if(view->listid == 2)
						{
							strlcpy(buf, config->fontbufs[fontnum], sizeof(buf));

							if((ptr = strstri(buf, ".font")))
							{
								*ptr = 0;
							}

							if(strcmp(buf, view->items[view->itemselected]))
							{
								fontsize_buf[0] = 0;
								IDOpus->RefreshStrGad(&fontsizegadget, Window);

								snprintf(config->fontbufs[fontnum], sizeof(config->fontbufs[fontnum]), "%s.font", view->items[view->itemselected]);
								initfontlist(fontnum, 0, fontplaceflags[fontnum]);
							}
						}
						else if(view->listid == 3)
						{
							fontsize_buf[0] = 0;
							IDOpus->RefreshStrGad(&fontsizegadget, Window);

							a = config->fontsizes[fontnum];
							config->fontsizes[fontnum] = atoi(view->items[view->itemselected]);

							if(a != config->fontsizes[fontnum])
							{
								dofontdemo(config->fontbufs[fontnum], config->fontsizes[fontnum], sizeof(config->fontbufs[fontnum]));
							}
						}
					}
				}
				else if ( ( mode == SCREEN_SCREENMODE ) && ( view->listid == 1 ) )
				{
					curmode = showdisplaydesc();

					if ( curmode )
					{
						applyScreenMode(curmode);
					}
				}
				else if ( ( mode == SCREEN_PALETTE ) && ( view->listid == 2 ) )
				{
					if(view->itemselected >= 0 && view->itemselected < 13)
					{
						if(view->itemselected == 0)
						{
							load_palette(Screen, palette_backup, screenPaletteCount());
						}
						else if(view->itemselected == 1)
						{
							loadrgb4(Screen, def_dopus_palette, screenPaletteCount());
						}
						else if(view->itemselected == 3)
						{
							loadWorkbenchPalette();
						}
						else
						{
							loadrgb4(Screen, defpalettes[view->itemselected - 2], 4);
						}

						get_palette(Screen, config->new_palette, screenPaletteCount());
						showcolourvals(realpen, 1);
					}
				}
				break;
			}
		}
	}
}

static BOOL buildFontLists(void)
{
	struct AvailFontsHeader *fontHeader;
	struct DOpusRemember *rememberKey;
	struct AvailFonts *availableFonts;

	char ***fixedSizeLists;
	char **eightPointNames;
	int previousFixedSize;
	int eightPointCount;
	int fixedSizeCount;
	char ***sizeLists;
	char **fixedNames;
	int previousSize;
	char *extension;
	LONG bufferSize;
	BOOL eightPoint;
	int fixedCount;
	char *sizeText;
	int fontCount;
	int sizeCount;
	LONG shortage;
	char **names;
	int groupEnd;
	int fontSize;
	int entries;
	char *name;
	int index;
	int entry;

	if ( fontdatabuf )
	{
		return( TRUE );
	}

	if ( ! IDiskfont )
	{
		return( FALSE );
	}

	rememberKey = NULL;
	bufferSize = sizeof(*fontHeader) + sizeof(*availableFonts) * 512;

	for ( ;; )
	{
		fontHeader = IDOpus->LAllocRemember(&rememberKey, bufferSize, MEMF_CLEAR);

		if ( ! fontHeader )
		{
			goto failed;
		}

		shortage = IDiskfont->AvailFonts((STRPTR)fontHeader, bufferSize, AFF_MEMORY | AFF_DISK);

		if ( ! shortage )
		{
			break;
		}

		IDOpus->LFreeRemember(&rememberKey);

		if ( ( shortage < 0 ) || ( shortage > INT_MAX - bufferSize ) )
		{
			return( FALSE );
		}

		bufferSize += shortage;
	}

	entries = fontHeader->afh_NumEntries;

	if ( ! entries )
	{
		goto failed;
	}

	availableFonts = (struct AvailFonts *)(fontHeader + 1);

	for ( index = 0; index < entries; ++index )
	{
		name = (char *)availableFonts[index].af_Attr.ta_Name;
		extension = strstri(name, ".font");

		if ( extension )
		{
			*extension = 0;
		}
	}

	sortfontlist(availableFonts, entries, 0);
	sortfontlist(availableFonts, entries, 1);
	names = IDOpus->LAllocRemember(&rememberKey, (entries + 1) * sizeof(*names), MEMF_CLEAR);
	fixedNames = IDOpus->LAllocRemember(&rememberKey, (entries + 1) * sizeof(*fixedNames), MEMF_CLEAR);
	eightPointNames = IDOpus->LAllocRemember(&rememberKey, (entries + 1) * sizeof(*eightPointNames), MEMF_CLEAR);
	sizeLists = IDOpus->LAllocRemember(&rememberKey, (entries + 1) * sizeof(*sizeLists), MEMF_CLEAR);
	fixedSizeLists = IDOpus->LAllocRemember(&rememberKey, (entries + 1) * sizeof(*fixedSizeLists), MEMF_CLEAR);

	if ( ( ! names ) || ( ! fixedNames ) || ( ! eightPointNames ) || ( ! sizeLists ) || ( ! fixedSizeLists ) )
	{
		goto failed;
	}

	fontCount = 0;
	fixedCount = 0;
	eightPointCount = 0;

	for ( index = 0; index < entries; index = groupEnd )
	{
		name = (char *)availableFonts[index].af_Attr.ta_Name;
		groupEnd = index + 1;

		while ( ( groupEnd < entries ) && ( strcasecmp(name, availableFonts[groupEnd].af_Attr.ta_Name) == 0 ) )
		{
			++groupEnd;
		}

		if ( ( ! name[0] ) || ( strlen(name) + sizeof(".font") > sizeof(config->fontbufs[0]) ) )
		{
			continue;
		}

		sizeLists[fontCount] = IDOpus->LAllocRemember(&rememberKey, (groupEnd - index + 1) * sizeof(**sizeLists), MEMF_CLEAR);

		if ( ! sizeLists[fontCount] )
		{
			goto failed;
		}

		sizeCount = 0;
		fixedSizeCount = 0;
		previousSize = -1;
		previousFixedSize = -1;
		eightPoint = FALSE;

		for ( entry = index; entry < groupEnd; ++entry )
		{
			fontSize = availableFonts[entry].af_Attr.ta_YSize;

			if ( ( fontSize < 1 ) || ( fontSize > CHAR_MAX ) )
			{
				continue;
			}

			if ( fontSize != previousSize )
			{
				sizeText = IDOpus->LAllocRemember(&rememberKey, 8, MEMF_CLEAR);

				if ( ! sizeText )
				{
					goto failed;
				}

				snprintf(sizeText, 8, "%4d", fontSize);
				sizeLists[fontCount][sizeCount++] = sizeText;
				previousSize = fontSize;
			}

			if ( ( ! ( availableFonts[entry].af_Attr.ta_Flags & FPF_PROPORTIONAL ) ) && ( fontSize != previousFixedSize ) )
			{
				if ( ! fixedSizeCount )
				{
					fixedSizeLists[fixedCount] = IDOpus->LAllocRemember(&rememberKey, (groupEnd - index + 1) * sizeof(**fixedSizeLists), MEMF_CLEAR);

					if ( ! fixedSizeLists[fixedCount] )
					{
						goto failed;
					}
				}

				fixedSizeLists[fixedCount][fixedSizeCount++] = sizeLists[fontCount][sizeCount - 1];
				previousFixedSize = fontSize;

				if ( fontSize == 8 )
				{
					eightPoint = TRUE;
				}
			}
		}

		if ( ! sizeCount )
		{
			continue;
		}

		if ( fixedSizeCount )
		{
			fixedNames[fixedCount++] = name;
		}

		if ( eightPoint )
		{
			eightPointNames[eightPointCount++] = name;
		}

		names[fontCount++] = name;
	}

	if ( ! fontCount )
	{
		goto failed;
	}

	fontkey = rememberKey;
	fontdatabuf = (char *)fontHeader;
	fontlist = names;
	fontsizelist = sizeLists;
	noproplist = fixedNames;
	nopropsizelist = fixedSizeLists;
	only8list = eightPointNames;

	return( TRUE );

failed:
	IDOpus->LFreeRemember(&rememberKey);

	return( FALSE );
}

static void freeScreenModes(void)
{
	IDOpus->LFreeRemember(&screenkey);
	screenmodeview.items = NULL;
	screenmodelist = NULL;
	firstmode = NULL;
	screenmode = NULL;
	curmode = NULL;
}

static int makescreenedit(int mode)
{
	struct DisplayInfo displayInfo;

	DisplayInfoHandle handle;
	int fallbackMode;
	int precision;
	ULONG modeid;
	int added;
	int a;
	int b;

	borderkey = NULL;
	IGraphics->SetAPen(rp, screen_pens[1].pen);

	switch ( mode )
	{
	case SCREEN_PALETTE:
	{
		setuplist(&palettelist, 250, 93);

		if ( ! IDOpus->AddListView(&palettelist, 1) )
		{
			return( FALSE );
		}

		bpg = 4;
		modeid = IGraphics->GetVPModeID(vp);
		handle = IGraphics->FindDisplayInfo(modeid);

		if ( ( handle ) && ( IGraphics->GetDisplayInfoData(handle, &displayInfo, sizeof(displayInfo), DTAG_DISP, modeid) >= offsetof(struct DisplayInfo, BlueBits) + sizeof(displayInfo.BlueBits) ) )
		{
			precision = (displayInfo.RedBits + displayInfo.GreenBits + displayInfo.BlueBits) / 3;

			if ( ( precision >= 1 ) && ( precision <= 8 ) )
			{
				bpg = precision;
			}
		}

		for ( a = 0; a < 3; ++a )
		{
			fix_slider(&palettegads[a]);
			IDOpus->FixSliderBody(Window, &palettegads[a], 1 << bpg, 1, 2);
		}

		IDOpus->AddGadgets(Window, palettegads, palettegadgets, 6, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
		do3dbox(x_off + 296, y_off + 33, 220, 14);
		do3dbox(x_off + 250, y_off + 33, 40, 14);
		showpalettegad(1);
		showcolourvals(screen_pens[1].pen, 1);
		get_palette(Screen, palette_backup, screenPaletteCount());
		break;
	}

	case SCREEN_COLOURS:
	{
		do3dbox(x_off + 142, y_off + 61, 464, 122);
		IDOpus->AddGadgetBorders(&borderkey, &coloursgad, 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
		IDOpus->AddGadgets(Window, &coloursgad, NULL, 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
		setupcolourbox(rp, x_off + 208, y_off + 33, config->statusfg, config->statusbg);
		showscreencolours(COLOURS_ALL, NULL, NULL, 0);
		showcolourscycle(config->statusfg, config->statusbg, 0);
		break;
	}

	case SCREEN_SCREENMODE:
	{
		screenmodeview.itemselected = -1;
		fallbackMode = 0;
		busy();
		a = initscreenmodes();

		if ( a > 0 )
		{
			screenmodelist = IDOpus->LAllocRemember(&screenkey, (a + 1) * sizeof(*screenmodelist), MEMF_CLEAR);
		}

		unbusy();

		if ( ! screenmodelist )
		{
			freeScreenModes();

			return( FALSE );
		}

		screenmode = firstmode;

		for ( b = 0; screenmode; ++b )
		{
			screenmodelist[b] = screenmode->name;

			if ( screenmode->mode == MODE_WORKBENCHCLONE )
			{
				fallbackMode = b;
			}

			if ( ( screenmode->mode == config->screenmode ) &&
			     ( ( screenmode->mode != MODE_PUBLICSCREENUSE ) || ( strcasecmp(config->pubscreen_name, screenmode->publicScreenName) == 0 ) ) )
			{
				screenmodeview.itemselected = b;
			}

			screenmode = screenmode->next;
		}

		setuplist(&screenmodeview, 238, 17);
		screenmodeview.items = screenmodelist;
		screenmodeview.topitem = screenmodeview.itemselected == -1 ? fallbackMode : screenmodeview.itemselected;

		if ( ! IDOpus->AddListView(&screenmodeview, 1) )
		{
			freeScreenModes();

			return( FALSE );
		}

		for ( a = 0; a < 7; ++a )
		{
			screenmodegads[a].Flags &= ~(GFLG_SELECTED | GFLG_DISABLED);
		}

		curmode = getscreenmode(screenmodeview.itemselected);

		if ( curmode )
		{
			if ( config->screenflags & SCRFLAGS_HALFHEIGHT )
			{
				screenmodegads[SCREENMODE_HALFHEIGHT - 300].Flags |= GFLG_SELECTED;
			}
		}
		else
		{
			for ( a = 0; a < 7; ++a )
			{
				screenmodegads[a].Flags |= GFLG_DISABLED;
			}
		}

		fix_slider(&screenmodegads[SCREENMODE_SLIDER - 300]);
		IDOpus->AddGadgets(Window, screenmodegads, screenmodegadgets, 7, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
		IDOpus->Do3DBox(rp, x_off + 238, y_off + 140, 272, 40, screen_pens[config->gadgetbotcol].pen, screen_pens[config->gadgettopcol].pen);
		IGraphics->SetAPen(rp, screen_pens[1].pen);
		IDOpus->UScoreText(rp, cfg_string[STR_DISPLAY_MODE_DESCRIPTION], x_off + 238, y_off + 136, -1);

		if ( showdisplaydesc() )
		{
			fixdefaultgads(curmode);
			fixmodegads(curmode);
		}

		break;
	}

	case SCREEN_FONTS:
	{
		busy();
		added = buildFontLists();
		unbusy();

		if ( ! added )
		{
			return( FALSE );
		}

		setuplist(&fontplacelist, 146, 18);
		setuplist(&fontlistview, 360, 18);
		setuplist(&fontsizelistview, 566, 18);
		fontplacelist.itemselected = fontplacelist.topitem = 0;
		fontsizelistview.items = fontlistview.items = NULL;
		added = IDOpus->AddListView(&fontplacelist, 3);

		if ( added != 3 )
		{
			IDOpus->RemoveListView(&fontplacelist, added);
			IGraphics->SetAPen(rp, screen_pens[0].pen);
			IGraphics->RectFill(rp, x_off + 120, y_off + 4, x_bot, y_bot);

			return( FALSE );
		}

		IGraphics->SetAPen(rp, screen_pens[1].pen);
		IDOpus->UScoreText(rp, cfg_string[STR_DISPLAY_ITEM], x_off + 146, y_off + 14, -1);
		IDOpus->UScoreText(rp, cfg_string[STR_FONT], x_off + 360, y_off + 14, -1);
		IDOpus->UScoreText(rp, cfg_string[STR_FONT_SIZE], x_off + 566, y_off + 14, -1);
		fontsize_buf[0] = 0;
		IDOpus->AddGadgets(Window, &fontsizegadget, NULL, 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
		initfontlist(FONT_CLOCK, 1, fontplaceflags[FONT_CLOCK]);
		break;
	}

	case SCREEN_GENERAL:
		inittickgads(scr_generalgadgets, config->generalscreenflags, 0);
		break;

	case SCREEN_ARROWS:
		for(a = 0; a < 3; a++)
		{
			arrowgadgets[a].GadgetRender = (APTR) buttonoffimage;
			arrowgadgets[a].SelectRender = (APTR) buttononimage;
			do3dbox(x_off + 184 + (a * 129), y_off + 33, 121, 55);
		}

		IDOpus->AddGadgetBorders(&borderkey, &arrowgadgets[3], 2, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
		IDOpus->AddGadgetBorders(&borderkey, &arrowgadgets[5], 2, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
		IDOpus->AddGadgetBorders(&borderkey, &arrowgadgets[7], 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);

		IDOpus->AddGadgets(Window, arrowgadgets, arrowgadtxt, 8, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
		for(a = 0; a < 2; a++)
		{
			IDOpus->DoArrow(rp, x_off + 420 + (a * 34), y_off + 144, 10, 9, screen_pens[1].pen, screen_pens[0].pen, 3 - a);
			IDOpus->DoArrow(rp, x_off + 436, y_off + 138 + (a * 12), 12, 9, screen_pens[1].pen, screen_pens[0].pen, a);
		}
		showupdownslider();
		showleftrightslider();
		showstringgadget();
		showarrowborders(0, -1);
		fixarrowgads(0);
		IGraphics->SetAPen(rp, screen_pens[1].pen);
		IDOpus->UScoreText(rp, cfg_string[STR_MODIFY_SIZE], x_off + 294, y_off + 151, -1);
		IDOpus->DoCycleGadget(&arrowgadgets[7], Window, arrowtypetxt, 0);
		break;

	case SCREEN_SLIDERS:
		for(a = 0; a < 2; a++)
		{
			IDOpus->AddGadgetBorders(&borderkey, &screen_sliders_gadgets[a], 2, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
		}

		IDOpus->AddGadgets(Window, screen_sliders_gadgets, NULL, 2, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);

		for(a = 0; a < 2; a++)
		{
			show_slider_setup(182 + (a * 191), 32, a);
		}

		break;
	}

	return( TRUE );
}

static void removeScreenEdit(int mode, BOOL refreshScreen)
{
	BOOL reopen;

	reopen = FALSE;
	IGraphics->SetAPen(rp, screen_pens[0].pen);
	IGraphics->RectFill(rp, x_off + 120, y_off + 4, x_bot, y_bot);
	IGraphics->SetAPen(rp, screen_pens[1].pen);
	switch (mode)
	{
	case SCREEN_PALETTE:
		IIntuition->RemoveGList(Window, palettegads, 6);
		IDOpus->RemoveListView(&palettelist, 1);
		break;

	case SCREEN_COLOURS:
		IIntuition->RemoveGList(Window, &coloursgad, 1);
		doradiobuttons();
		break;

	case SCREEN_SCREENMODE:
		IDOpus->RemoveListView(&screenmodeview, 1);
		IIntuition->RemoveGList(Window, screenmodegads, 7);
		freeScreenModes();
		reopen = config->scrdepth != screen_depth;
		break;

	case SCREEN_FONTS:
		IDOpus->RemoveListView(&fontplacelist, 3);
		IIntuition->RemoveGList(Window, &fontsizegadget, 1);
		reopen = strcasecmp(config->fontbufs[0], displayedGeneralFont) != 0;
		break;

	case SCREEN_ARROWS:
		IIntuition->RemoveGList(Window, arrowgadgets, 8);
		break;

	case SCREEN_GENERAL:
		removetickgads();
		break;

	case SCREEN_SLIDERS:
		IIntuition->RemoveGList(Window, screen_sliders_gadgets, 2);
		break;
	}
	IDOpus->LFreeRemember(&borderkey);

	if ( ( refreshScreen ) && ( reopen ) )
	{
		refreshScreenEditor();
	}
}
