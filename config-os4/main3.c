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

#include <ctype.h>
#include "config.h"
#define MAXFUNCLISTLEN 100

#define NUM_TYPES 5

static void deleteentry(STRPTR *funclist, STRPTR functype, STRPTR *displist, int selitem);
static int commit_function_entry(STRPTR *funclist, STRPTR functype, STRPTR *displist, int selitem);
static int fixeditfunction(struct dopusfunction *func, STRPTR flagsel, STRPTR *funclist, STRPTR functype,
                           STRPTR *displist, int *selitem, int type, APTR data, int curtype);

int editfunction(struct dopusfunction *func, int type, APTR data)
{
	struct dopusfiletype *ftype;
	struct DOpusListView *view;
	struct dopushotkey *hotkey;
	struct DOpusRemember *key;
	struct fileclass fclass;
	struct Gadget *gad;

	char *funclist[MAXFUNCS + 1];
	char *displist[MAXFUNCS + 1];
	char functype[MAXFUNCS];
	char flagsel[NUMFLAGS];
	USHORT original_qual;
	USHORT original_key;
	USHORT gadgetid;
	unsigned char c;
	char buf1[256];
	char buf[256];
	int waitbits;
	int selitem;
	int curtype;
	ULONG class;
	USHORT code;
	USHORT qual;
	char *ptr;
	int ofp;
	int obp;
	int tof;
	char t;
	int a;
	int x;
	int y;
	int b;

	curtype = 0;
	gad = NULL;
	key = NULL;
	ftype = NULL;
	hotkey = NULL;

	if(type == CFG_FILETYPE)
	{
		ftype = (struct dopusfiletype *)data;
	}
	else if(type == CFG_HOTKEYS)
	{
		hotkey = (struct dopushotkey *)data;
	}

	for(a = 0; a < NUMFLAGS; a++)
	{
		if(type != CFG_HOTKEYS || gadflagvals[a] == FF_OUTPUTWIN || gadflagvals[a] == FF_NOQUOTE || gadflagvals[a] == FF_SHELLSTARTUP || gadflagvals[a] == FF_DOPUSSTARTUP)
		{
			flagsel[a] = 0;
		}
		else
		{
			flagsel[a] = LVARRAY_DISABLED;
		}
	}

	selitem = -1;
	displist[0] = IDOpus->LAllocRemember(&key, MAXFUNCLISTLEN * (MAXFUNCS + 1), MEMF_CLEAR);
	if ( ! displist[0] )
	{
		IIntuition->DisplayBeep(NULL);
		return( 0 );
	}

	for ( a = 1; a < MAXFUNCS; a++ )
	{
		displist[a] = displist[a - 1] + MAXFUNCLISTLEN;
	}

	add_appobject(1);
	ofp = func->fpen;
	obp = func->bpen;
	original_key = 0;
	original_qual = 0;

	if ( hotkey )
	{
		original_key = hotkey->code;
		original_qual = hotkey->qualifier;
	}
	else if ( type != CFG_FILETYPE )
	{
		original_key = func->key;
		original_qual = func->qual;
	}
	editfuncgadgets[1].Flags &= ~GFLG_SELECTED;
	edit_actionbuf[0] = 0;
	makehelpname(cfg_string[STR_EDIT]);

	IDOpus->AddGadgetBorders(&key, &editfuncgadgets[2], 4, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	IDOpus->AddGadgetBorders(&key, &editfuncgadgets[9], 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	IDOpus->AddGadgetBorders(&key, &editfuncgadgets[10], 3, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	IDOpus->AddGadgetBorders(&key, &editfuncgadgets[14], 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);

      startedit:
	edit_funcbuf[0] = 0;
	IGraphics->SetAPen(rp, screen_pens[1].pen);
	IIntuition->ClearMenuStrip(Window);
	IDOpus->FSSetMenuStrip(Window, &editmenu);
	editlists[1].next = NULL;
	if(type == CFG_HOTKEYS)
	{
		namesinfo.MaxChars = 40;
		strlcpy(edit_namebuf, hotkey->name, sizeof(edit_namebuf));
		editfuncgadgets[1].NextGadget = &editfuncgadgets[2];
		editfuncgadgets[12].NextGadget = NULL;
		editfuncgadgets[0].LeftEdge = x_off + 132;
		editfuncgadgets[0].TopEdge = y_off + 22;
		editfuncgadgets[0].Width = 320;
		IDOpus->AddGadgets(Window, editfuncgadgets, editfuncgads2, 13, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
	}
	else if(type == CFG_GADGET || type == CFG_MENU)
	{
		namesinfo.MaxChars = 64;

		if(((struct newdopusfunction *)func)->name)
		{
			strlcpy(edit_namebuf, ((struct newdopusfunction *)func)->name, sizeof(edit_namebuf));
		}
		else
		{
			edit_namebuf[0] = 0;
		}

		editfuncgadgets[1].NextGadget = &editfuncgadgets[2];
		editfuncgadgets[12].NextGadget = NULL;
		editfuncgadgets[0].LeftEdge = x_off + 188;
		editfuncgadgets[0].TopEdge = y_off + 42;
		editfuncgadgets[0].Width = 292;
		IDOpus->AddGadgets(Window, editfuncgadgets, editfuncgads2, 13, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
	}
	else if(type == CFG_FILETYPE)
	{
		curtype = fixfunctypelist(ftype);
		editfuncgadgets[12].NextGadget = &editfuncgadgets[13];

		if(curtype == -1)
		{
			curtype = 0;
		}

		editlists[1].next = &editlists[2];
		editlists[2].topitem = curtype;
		editlists[2].itemselected = curtype;
		IDOpus->AddGadgets(Window, &editfuncgadgets[2], &editfuncgads2[2], 13, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
	}
	setupeditdisplay(func, type, data, curtype, displist, funclist, functype, flagsel, 1);
	doglassimage(&editfuncgadgets[10]);
	if(type == CFG_GADGET || type == CFG_MENU)
	{
		setupcolourbox(rp, x_off + 150, y_off + 15, func->fpen, func->bpen);
		IGraphics->SetAPen(rp, screen_pens[1].pen);
		do_gad_label(cfg_string[STR_SHORTCUT_KEY], x_off + 121, y_off + 62);
		showfuncob(rp, edit_namebuf, func->fpen, func->bpen, type, x_off + 244, y_off + 5);
		showkey(func->key, func->qual, x_off + 130, y_off + 55, 374, 10);
	}
	else if(type == CFG_HOTKEYS)
	{
		IGraphics->SetAPen(rp, screen_pens[1].pen);
		do_gad_label(cfg_string[STR_HOTKEY_USCORE], x_off + 121, y_off + 62);
		showkey(hotkey->code, hotkey->qualifier, x_off + 130, y_off + 55, 374, 10);
	}
	if(type != CFG_FILETYPE)
	{
		fixrmbimage(&sampleclearrmb, &editfuncgadgets[1], 2, -1, -1);
	}

	editgadsoff();

	waitbits = 1 << Window->UserPort->mp_SigBit;

	if(appobject)
	{
		waitbits |= 1 << appport->mp_SigBit;
	}

	for(;;)
	{
		if(appobject)
		{
			tof = 0;
			while((appmsg = (struct AppMessage *)IExec->GetMsg(appport)))
			{
				IIntuition->ActivateWindow(Window);
				if(appmsg->am_ID == MY_APPOBJECT && appmsg->am_NumArgs > 0)
				{
					for(a = 0; a < appmsg->am_NumArgs; a++)
					{
						if((*appmsg->am_ArgList[a].wa_Name))
						{
							if ( selitem >= 0 )
							{
								if ( ! commit_function_entry(funclist, functype, displist, selitem) )
								{
									IIntuition->DisplayBeep(NULL);
									break;
								}

								endedit();
								selitem = -1;
							}

							if(editlists[0].count < MAXFUNCS)
							{
								selitem = editlists[0].count;
								editgadson(0);
								functype[selitem] = 2;
								IDOS->NameFromLock(appmsg->am_ArgList[a].wa_Lock, edit_funcbuf, 256);
								IDOS->AddPart(edit_funcbuf, appmsg->am_ArgList[a].wa_Name, 256);
								editlists[0].itemselected = -1;
								setupforedit(functype[selitem], (a == (appmsg->am_NumArgs - 1)));
								tof = 1;
							}
							else
							{
								IIntuition->DisplayBeep(NULL);
							}
						}
					}
				}
				IExec->ReplyMsg((struct Message *)appmsg);
			}
			if(tof && Screen)
			{
				IIntuition->ScreenToFront(Screen);
			}
		}
		while((IMsg = getintuimsg()))
		{
			if((view = IDOpus->ListViewIDCMP(editlists, IMsg)) == (struct DOpusListView *)-1)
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

					switch (ITEMNUM(code))
					{
					case 0:
					case 1:
						if ( ! commit_function_entry(funclist, functype, displist, selitem) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						if(type == CFG_FILETYPE)
						{
							strlcpy(edit_namebuf, ftype->type, 23);
//							edit_namebuf[22] = 0;
							snprintf(buf, sizeof(buf), " (%d)", curtype + 1);
							strlcat(edit_namebuf, buf, 28);
						}
						copytoclip(func, funclist, functype, flagsel);
						endedit();
						selitem = -1;

						if(ITEMNUM(code) == 1)
						{
							break;
						}

					case 2:
						if(ITEMNUM(code) == 2 && !(pasteclip(func, funclist, functype, displist, flagsel)))
						{
							break;
						}

					case 4:
						if ( ITEMNUM(code) != 2 )
						{
							erasefunction(func, funclist, displist, flagsel);
						}

						endedit();
						selitem = -1;

						if(type == CFG_GADGET || type == CFG_MENU)
						{
							edit_namebuf[255] = 0;
							showfuncob(rp, edit_namebuf, func->fpen, func->bpen, type, x_off + 244, y_off + 5);
							showkey(func->key, func->qual, x_off + 130, y_off + 55, 374, 10);
							setupcolourbox(rp, x_off + 150, y_off + 15, func->fpen, func->bpen);
							IDOpus->RefreshStrGad(&editfuncgadgets[0], Window);
						}
						else if(type == CFG_HOTKEYS)
						{
							edit_namebuf[39] = 0;
							showkey(hotkey->code, hotkey->qualifier, x_off + 130, y_off + 55, 374, 10);
							IDOpus->RefreshStrGad(&editfuncgadgets[0], Window);
						}
						IDOpus->RefreshListView(editlists, 3);
						IIntuition->RefreshGList(&editfuncgadgets[6], Window, NULL, 3);
						break;
					case 6:
						if(request(cfg_string[STR_REALLY_CLEAR_CLIPS]))
						{
							IDOpus->LFreeRemember(&clipkey);
							firstclip = NULL;
							clipcount = 0;
							IDOS->Delete("t:configopus.clip");
						}
						break;
					}
					break;

				case IDCMP_RAWKEY:
					if((code >= 0x60 && code <= 0x67) || code & 0x80)
					{
						break;
					}

					if((type != CFG_GADGET && type != CFG_MENU && type != CFG_HOTKEYS) || !(editfuncgadgets[1].Flags & GFLG_SELECTED))
					{
						buf[0] = 0;
						IDOpus->RawkeyToStr(code, qual, NULL, buf, 10);
						c = IUtility->ToLower(buf[0]);
						if(c == getkeyshortcut(cfg_string[STR_EDIT_NAME]))
						{
							if(type == CFG_GADGET || type == CFG_MENU || type == CFG_HOTKEYS)
							{
								IDOpus->ActivateStrGad(&editfuncgadgets[0], Window);
							}
						}
						else if((c == getkeyshortcut(cfg_string[STR_HOTKEY_USCORE])) || (c == getkeyshortcut(cfg_string[STR_SHORTCUT_KEY])))
						{
							if(type == CFG_GADGET || type == CFG_MENU || type == CFG_HOTKEYS)
							{
								fixrmbimage(&sampleclearrmb, NULL, 0, -1, -1);
								editfuncgadgets[1].Flags |= GFLG_SELECTED;
								select_gadget(&editfuncgadgets[1], 1);
								fixrmbimage(&sampleclearrmb, NULL, 1, -1, -1);
							}
						}
						else if(c == getkeyshortcut(cfg_string[STR_EDIT_STACKSIZE]))
						{
							IDOpus->ActivateStrGad(&editfuncgadgets[6], Window);
						}
						else if(c == getkeyshortcut(cfg_string[STR_EDIT_PRIORITY]))
						{
							IDOpus->ActivateStrGad(&editfuncgadgets[7], Window);
						}
						else if(c == getkeyshortcut(cfg_string[STR_EDIT_CLOSEDELAY]))
						{
							IDOpus->ActivateStrGad(&editfuncgadgets[8], Window);
						}
						else if(c == getkeyshortcut(cfg_string[STR_EDIT_ACTION]))
						{
							if(type == CFG_FILETYPE)
							{
								IDOpus->ActivateStrGad(&editfuncgadgets[13], Window);
							}
						}

						break;
					}
					qual &= IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND | IEQUALIFIER_CONTROL | IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT | IEQUALIFIER_LALT | IEQUALIFIER_RALT;
					if(type == CFG_HOTKEYS)
					{
						hotkey->code = code;
						hotkey->qualifier = qual;
					}
					else
					{
						func->key = code;
						func->qual = qual;
					}
					showkey(code, qual, x_off + 130, y_off + 55, 374, 10);
					break;

				case IDCMP_MOUSEBUTTONS:
					if(code == SELECTDOWN)
					{
						if(type == CFG_GADGET || type == CFG_MENU)
						{
							a = func->fpen;
							b = func->bpen;
							docolourgad(rp, x_off + 150, y_off + 15, x, y, edit_namebuf, &a, &b, type);
							func->fpen = a;
							func->bpen = b;
						}
					}
					else if(code == MENUDOWN)
					{
						if(type != CFG_FILETYPE && (fixrmbimage(&sampleclearrmb, NULL, 0, x, y)))
						{
							a = IDOpus->DoRMBGadget(&sampleclearrmb, Window);
							fixrmbimage(&sampleclearrmb, NULL, 1, -1, -1);
							if(a == 0)
							{
								if(type == CFG_HOTKEYS)
								{
									hotkey->code = 0;
									hotkey->qualifier = 0;
								}
								else
								{
									func->key = 0xff;
									func->qual = 0;
								}
								showkey(/*~*/0, 0, x_off + 130, y_off + 55, 374, 10);
							}
							editfuncgadgets[1].Flags &= ~GFLG_SELECTED;
							help_ok = 1;
							break;
						}
					}
					break;

				case IDCMP_GADGETUP:
					switch (gadgetid)
					{
					case EDIT_CANCEL:
					case EDIT_OKAY:
						if(gadgetid == EDIT_CANCEL)
						{
							func->fpen = ofp;
							func->bpen = obp;

							if ( hotkey )
							{
								hotkey->code = original_key;
								hotkey->qualifier = original_qual;
							}
							else if ( type != CFG_FILETYPE )
							{
								func->key = original_key;
								func->qual = original_qual;
							}
						}
						else if ( ! fixeditfunction(func, flagsel, funclist, functype, displist, &selitem, type, data, curtype) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						freefunclist(funclist);
						editgadson(1);

						if(type == CFG_FILETYPE)
						{
							freefunction(func);
						}

						IDOpus->LFreeRemember(&key);
						IDOpus->RemoveListView(editlists, 3);
						IIntuition->ClearMenuStrip(Window);
						IDOpus->FSSetMenuStrip(Window, &projectmenu);
						makehelpname((STR)-1);
						rem_appobject(1);
						help_ok = 1;
						return ((gadgetid == EDIT_OKAY));

					case EDIT_EDITCLASS:
						if(type != CFG_FILETYPE)
						{
							break;
						}

						if ( ! fixeditfunction(func, flagsel, funclist, functype, displist, &selitem, type, data, curtype) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						freefunclist(funclist);
						editgadson(1);
						IDOpus->RemoveListView(editlists, 3);
						fclass.last = fclass.next = NULL;
						strlcpy(fclass.type, ftype->type, sizeof(fclass.type));
						strlcpy(fclass.typeid, ftype->typeid, sizeof(fclass.typeid));
						fclass.recognition = (unsigned char *)getcopy(ftype->recognition, -1, NULL);

						if ( ( ftype->recognition ) && ( ! fclass.recognition ) )
						{
							IIntuition->DisplayBeep(NULL);
						}
						else if ( editclass(&fclass, -1) )
						{
							freestring(ftype->recognition);
							ftype->recognition = (STR)fclass.recognition;
							fclass.recognition = NULL;
							strlcpy(ftype->type, fclass.type, sizeof(ftype->type));
							strlcpy(ftype->typeid, fclass.typeid, sizeof(ftype->typeid));
						}

						freestring((STR)fclass.recognition);
						selitem = -1;
						cleanconfigscreen();
						filetypetitle(ftype);
						goto startedit;

					case EDIT_NAME:
						if(type != CFG_HOTKEYS)
						{
							showfuncob(rp, edit_namebuf, func->fpen, func->bpen, type, x_off + 244, y_off + 5);
						}

						if(code != 0x9)
						{
							getnextgadget(gad);
						}

						break;

					case EDIT_STACK:
						IDOpus->CheckNumGad(&editfuncgadgets[6], Window, 4000, 999999);

						if(code != 0x9)
						{
							getnextgadget(gad);
						}

						break;

					case EDIT_PRIORITY:
						IDOpus->CheckNumGad(&editfuncgadgets[7], Window, -127, 127);

						if(code != 0x9)
						{
							getnextgadget(gad);
						}

						break;

					case EDIT_DELAY:
						IDOpus->CheckNumGad(&editfuncgadgets[8], Window, -1, 60);

						if(code != 0x9)
						{
							getnextgadget(gad);
						}

						break;

					case EDIT_TYPE:
						checkswapgad();
						if(qual & IEQUALIFIER_LSHIFT || qual & IEQUALIFIER_RSHIFT)
						{
							if(type == CFG_HOTKEYS)
							{
								if((--functype[selitem]) < 1)
								{
									functype[selitem] = NUM_TYPES - 1;
								}
							}
							else
							{
								int8 functypetemp;

								functypetemp = functype[selitem];

								if (--functypetemp < 0)
								{
									functype[selitem] = NUM_TYPES - 1;
								}
								else
								{
									--functype[selitem];
								}
							}
						}
						else if((++functype[selitem]) >= NUM_TYPES)
						{
							functype[selitem] = (type == CFG_HOTKEYS) ? 1 : 0;
						}

						IGraphics->SetAPen(rp, screen_pens[1].pen);
						IDOpus->DoCycleGadget(&editfuncgadgets[9], Window, functypestr, functype[selitem]);
						IDOpus->ActivateStrGad(&editfuncgadgets[11], Window);
						break;

					case EDIT_FUNC:
					case EDIT_DUPLICATE:
					case EDIT_NEWENTRY:
						if ( ! commit_function_entry(funclist, functype, displist, selitem) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						if ( ( gadgetid == EDIT_DUPLICATE ) && ( selitem >= 0 ) && ( edit_funcbuf[0] ) && ( editlists[0].count < MAXFUNCS ) )
						{
							strlcpy(edit_funcbuf, funclist[selitem], sizeof(edit_funcbuf));
							functype[editlists[0].count] = functype[selitem];
							selitem = editlists[0].count;
							editlists[0].topitem += MAXFUNCS;
							editlists[0].itemselected = -1;
							setupforedit(functype[selitem], 1);
						}
						else if(gadgetid == EDIT_NEWENTRY && editlists[0].count < MAXFUNCS)
						{
							if(selitem > -1)
							{
								for(a = MAXFUNCS - 1; a > selitem; a--)
								{
									funclist[a] = funclist[a - 1];
									functype[a] = functype[a - 1];
									makedispfunc(funclist[a], functype[a], displist[a]);
								}
								++editlists[0].count;
								funclist[selitem] = getcopy((STR)" ", 2, NULL);
								makedispfunc(funclist[selitem], (type == CFG_HOTKEYS) ? 1 : 0, displist[selitem]);
							}
							else
							{
								selitem = editlists[0].count;
							}

							editgadson(0);
							functype[selitem] = (type == CFG_HOTKEYS) ? 1 : 0;
							edit_funcbuf[0] = 0;
							editlists[0].itemselected = -1;
							setupforedit(functype[selitem], 1);
						}
						else
						{
							endedit();
							selitem = -1;
						}
						break;

					case EDIT_DELETE:
						if ( ( selitem >= 0 ) && ( selitem < editlists[0].count ) )
						{
							deleteentry(funclist, functype, displist, selitem);
						}

						endedit();
						selitem = -1;
						break;

					case EDIT_ARGREQ:
						cmdlist.topitem = 0;
					case EDIT_REQUESTER:
						if(funcrequester((gadgetid == EDIT_ARGREQ) ? FREQ_ARGREQ : functype[selitem], buf, (gadgetid == EDIT_ARGREQ) ? cfg_string[STR_ARGUMENT_CONTROL_SEQUENCES] : cfg_string[STR_AVAILABLE_COMMANDS], sizeof(buf)))
						{
							strlcpy(buf1, &edit_funcbuf[funcsinfo.BufferPos], sizeof(buf1));
							edit_funcbuf[funcsinfo.BufferPos] = 0;
							strlcat(edit_funcbuf, buf, sizeof(edit_funcbuf));

							if(gadgetid == EDIT_ARGREQ || functype[selitem] != FT_INTERNAL)
							{
								strlcat(edit_funcbuf, " ", sizeof(edit_funcbuf));
							}

							strlcat(edit_funcbuf, buf1, sizeof(edit_funcbuf));
							a = funcsinfo.BufferPos + strlen(buf) + 1;
							IDOpus->RefreshStrGad(&editfuncgadgets[11], Window);
							funcsinfo.BufferPos = (a > 255) ? 255 : a;
						}
//                                if (!version2) Delay(5);
						IIntuition->ActivateGadget(&editfuncgadgets[11], Window, NULL);
						break;

					case EDIT_FILETYPEACTION:
						if(code != 0x9)
						{
							getnextgadget(gad);
						}

						break;

					case EDIT_SAMPLE:
						help_ok = (editfuncgadgets[1].Flags & GFLG_SELECTED) ? 0 : 1;
						break;
					}
					break;
				}
			}
			else if(view)
			{
				switch (view->listid)
				{
				case EDIT_FUNCTIONS:
				{
					a = view->itemselected;

					if ( ( a < 0 ) || ( a >= editlists[0].count ) )
					{
						break;
					}

					b = ( ( selitem >= 0 ) && ( selitem < editlists[0].count ) && ( ! edit_funcbuf[0] ) );

					if ( ! commit_function_entry(funclist, functype, displist, selitem) )
					{
						IIntuition->DisplayBeep(NULL);
						break;
					}

					if ( ( b ) && ( a > selitem ) )
					{
						--a;
					}

					if ( ( editfuncgadgets[4].Flags & GFLG_SELECTED ) && ( selitem >= 0 ) && ( ! b ) )
					{
						ptr = funclist[selitem];
						funclist[selitem] = funclist[a];
						funclist[a] = ptr;
						t = functype[selitem];
						functype[selitem] = functype[a];
						functype[a] = t;
						makedispfunc(funclist[a], functype[a], displist[a]);
						makedispfunc(funclist[selitem], functype[selitem], displist[selitem]);
						endedit();
						selitem = -1;
					}
					else if ( funclist[a] )
					{
						selitem = a;
						editlists[0].itemselected = a;
						editgadson(1);
						strlcpy(edit_funcbuf, funclist[selitem], sizeof(edit_funcbuf));
						setupforedit(functype[selitem], 1);
					}
					else
					{
						endedit();
						selitem = -1;
					}

					break;
				}

				case EDIT_FLAGS:
					flagsel[view->itemselected] ^= LVARRAY_SELECTED;
					checkmutflags(flagsel, view->itemselected);
					IDOpus->RefreshListView(&editlists[1], 1);
					break;
				case EDIT_FUNCTIONTYPE:
					if(type != CFG_FILETYPE)
					{
						break;
					}

					if(curtype == view->itemselected || view->itemselected >= FILETYPE_FUNCNUM)
					{
						break;
					}

					if ( ! fixeditfunction(func, flagsel, funclist, functype, displist, &selitem, type, data, curtype) )
					{
						IIntuition->DisplayBeep(NULL);
						break;
					}

					curtype = view->itemselected;
					freefunclist(funclist);
					setupeditdisplay(func, type, data, curtype, displist, funclist, functype, flagsel, 0);
					break;
				}
			}
		}
		IExec->Wait(waitbits);
	}
}

void setuplist(struct DOpusListView *list, int x, int y)
{
	list->window = Window;
	list->slidercol = screen_pens[1].pen;
	list->sliderbgcol = screen_pens[0].pen;
	list->textcol = screen_pens[1].pen;
	list->boxhi = screen_pens[config->gadgettopcol].pen;
	list->boxlo = screen_pens[config->gadgetbotcol].pen;
	list->arrowfg = screen_pens[1].pen;
	list->arrowbg = screen_pens[0].pen;
	list->itemfg = screen_pens[1].pen;
	list->itembg = screen_pens[0].pen;
	if(x > -1)
	{
		list->x = x_off + x;
		list->y = y_off + y;
	}
}

void makefunclist(STRPTR func, STRPTR *funclist, STRPTR functype)
{
	char buf1[256];
	char buf[256];
	int gottype;
	int len;
	int pos;
	int num;
	int a;

	gottype = -1;
	pos = num = 0;
	if(func)
	{
		len = strlen(func);
		for(a = 0; a <= len; a++)
		{
			if(gottype == -1)
			{
				switch (func[a])
				{
				case FC_CHDIR:
					gottype = FT_CHDIR;
					break;
				case FC_INTERNAL:
					gottype = FT_INTERNAL;
					break;
				case FC_WORKBENCH:
					gottype = FT_WORKBENCH;
					break;
				case FC_BATCH:
					gottype = FT_BATCH;
					break;
				case FC_AREXX:
					gottype = FT_AREXX;
					break;
				case FC_REQUESTER:
					gottype = FT_REQUESTER;
					break;
				default:
					if(!isspace(func[a]) && func[a] != '|')
					{
						gottype = FT_EXECUTABLE;
						--a;
					}
					break;
				}
				continue;
			}
			if((gottype == FT_CHDIR && func[a] == '!') || pos == 255 || func[a] == 0 || (func[a] == '|' && func[a + 1] == '|'))
			{
				buf[pos] = 0;
				if(gottype == FT_CHDIR)
				{
					strlcpy(buf1, "CD ", sizeof(buf1));
					strlcat(buf1, buf, sizeof(buf1));
					strlcpy(buf, buf1, sizeof(buf));
					gottype = FT_EXECUTABLE;
				}
				if((funclist[num] = getcopy(buf, -1, NULL)))
				{
					functype[num] = gottype;
					++num;

					if(num == MAXFUNCS)
					{
						break;
					}
				}
				pos = 0;
				gottype = -1;
			}
			else
			{
				buf[pos++] = func[a];
			}
		}
	}
	for ( a = num; a < MAXFUNCS; a++ )
	{
		funclist[a] = NULL;
		functype[a] = 0;
	}
}

void makedispfunc(STRPTR func, char type, STRPTR disp)
{
	if(!disp)
	{
		return;
	}

	if(!func || !func[0] || (signed char)type < 0 || type >= NUM_TYPES)
	{
		disp[0] = 0;
	}
	else
	{
		strlcpy(disp, functypestr[(int)type], MAXFUNCLISTLEN - 2);
		strlcat(disp, spacestring, 13);
		strlcat(disp, func, MAXFUNCLISTLEN - 2);
	}
}

char *compilefunclist(STRPTR *funclist, STRPTR functype, struct DOpusRemember **key)
{
	char buf2[2];
	char typec;
	char *buf;
	int size;
	int num;
	int a;

	size = 1;
	num = 0;
	for(a = 0; a < MAXFUNCS; a++)
	{
		if(!funclist[a] || !funclist[a][0])
		{
			break;
		}

		if(a > 0)
		{
			size += 2;
		}

		size += strlen(funclist[a]);

		if(functype[a] != FT_EXECUTABLE)
		{
			++size;
		}

		++num;
	}
	if(key)
	{
		buf = IDOpus->LAllocRemember(key, size, MEMF_CLEAR);
	}
	else
	{
		buf = doAllocVec(size, MEMF_CLEAR);
	}

	if(!buf)
	{
		return (NULL);
	}

	buf2[1] = 0;
	for(a = 0; a < num; a++)
	{
		switch (functype[a])
		{
		case FT_INTERNAL:
			typec = FC_INTERNAL;
			break;
		case FT_WORKBENCH:
			typec = FC_WORKBENCH;
			break;
		case FT_BATCH:
			typec = FC_BATCH;
			break;
		case FT_AREXX:
			typec = FC_AREXX;
			break;
		case FT_REQUESTER:
			typec = FC_REQUESTER;
			break;
		default:
			typec = 0;
			break;
		}
		if(typec)
		{
			buf2[0] = typec;
			strlcat(buf, buf2, size);
		}
		strlcat(buf, funclist[a], size);

		if(a < (num - 1))
		{
			strlcat(buf, "||", size);
		}
	}
	return (buf);
}

void freefunclist(STRPTR *funclist)
{
	int a;

	for(a = 0; a < MAXFUNCS; a++)
	{
		freestring(funclist[a]);
		funclist[a] = NULL;
	}
}

void docolourbox(struct RastPort *r, int x, int y, int fg, int num)
{
	char *ptr;
	int ac;
	int dn;
	int x1;
	int y1;
	int a;
	int b;
	int w;
	int h;

	switch ((b = (1 << ((screen_depth > 4) ? 4 : screen_depth))))
	{
	case 4:
		ac = 2;
		dn = 2;
		break;
	case 8:
		ac = 4;
		dn = 2;
		break;
	case 16:
		ac = 4;
		dn = 4;
		break;
	default:
		return;
	}

	IDOpus->Do3DBox(r, x, y, 84, 22, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	IGraphics->SetAPen(r, screen_pens[1].pen);

	a = strlen((ptr = (fg) ? cfg_string[STR_FOREGROUND] : cfg_string[STR_BACKGROUND]));
	IGraphics->Move(r, x + 42 - (a * 4), y - 4);
	IGraphics->Text(r, ptr, a);

	w = 80 / ac;
	h = 20 / dn;
	x += 2;
	x1 = x;
	y1 = y + 1;
	for(a = 0; a < b; a++)
	{
		IGraphics->SetAPen(r, screen_pens[a].pen);
		IGraphics->RectFill(r, x1, y1, x1 + w - 1, y1 + h - 1);
		colour_box_xy[num][a][0] = x1;
		colour_box_xy[num][a][1] = y1;
		colour_box_xy[num][a][2] = x1 + w - 1;
		colour_box_xy[num][a][3] = y1 + h - 1;
		x1 += w;
		if((x1 - x) == 80)
		{
			x1 = x;
			y1 += h;
		}
	}
	colour_box_num = b;
}

void docoloursel(struct RastPort *r, int x, int y, int pen)
{
	int ac;
	int dn;
	int x1;
	int y1;
	int a;
	int w;
	int h;

	a = 1 << ((screen_depth > 4) ? 4 : screen_depth);

	while(pen >= a && pen > -1)
	{
		pen -= a;
	}

	if(pen < 0)
	{
		return;
	}

	switch (a)
	{
	case 4:
		ac = 2;
		dn = 2;
		break;
	case 8:
		ac = 4;
		dn = 2;
		break;
	case 16:
		ac = 4;
		dn = 4;
		break;
	default:
		return;
	}
	w = 80 / ac;
	h = 20 / dn;
	x += 2;
	x1 = x;
	y1 = y + 1;
	for(a = 0; a < pen; a++)
	{
		x1 += w;
		if((x1 - x) == 80)
		{
			x1 = x;
			y1 += h;
		}
	}
	drawcompbox(r, x1, y1, w, h);
}

void drawcompbox(struct RastPort *r, int x1, int y1, int w, int h)
{
	IGraphics->SetDrMd(r, COMPLEMENT);
	IGraphics->Move(r, x1 + 2, y1 + 1);
	IGraphics->Draw(r, x1 + w - 3, y1 + 1);
	IGraphics->Draw(r, x1 + w - 3, y1 + h - 2);
	IGraphics->Draw(r, x1 + 2, y1 + h - 2);
	IGraphics->Draw(r, x1 + 2, y1 + 2);
	IGraphics->Draw(r, x1 + 3, y1 + 2);
	IGraphics->Draw(r, x1 + 3, y1 + h - 3);
	IGraphics->Move(r, x1 + w - 4, y1 + 2);
	IGraphics->Draw(r, x1 + w - 4, y1 + h - 3);
	IGraphics->SetDrMd(r, JAM2);
}

void showkey(USHORT key, USHORT qual, int x, int y, int w, int h)
{
	char buf[60] = { 0, };
	int a;
	int l;

	IDOpus->Do3DBox(rp, x, y, w, h, screen_pens[config->gadgetbotcol].pen, screen_pens[config->gadgettopcol].pen);
	IGraphics->SetAPen(rp, screen_pens[0].pen);
	IGraphics->RectFill(rp, x, y, x + w - 1, y + h - 1);
	IGraphics->SetAPen(rp, screen_pens[1].pen);
	if(key == 0)
	{
		key = 255;
	}
	if(IDOpus->RawkeyToStr(key, qual, buf, NULL, 60))
	{
		l = w / 8;
		IGraphics->Move(rp, x + 2, y + ((h - 8) / 2) + 6);
		a = strlen(buf);
		IGraphics->Text(rp, buf, (a < l) ? a : l);
	}
}

void showfuncob(struct RastPort *r, STRPTR name, int fp, int bp, int type, int x, int y)
{
	int op;
	int a;
	int l;

	op = r->FgPen;

	if(type == CFG_GADGET || type == CFG_DRIVE)
	{
		IDOpus->Do3DBox(r, x + 10, y + 12, 124, 8, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	}

	IGraphics->SetAPen(r, screen_pens[bp].pen);
	a = strlen(name);
	if(type == CFG_GADGET || type == CFG_DRIVE)
	{
		l = 120 / rp->Font->tf_XSize;

		if(a > l)
		{
			a = l;
		}

		IGraphics->RectFill(r, x + 10, y + 12, x + 133, y + 19);
		x += 8 + ((128 - (a * rp->Font->tf_XSize)) / 2);
	}
	else
	{
		if(a > 14)
		{
			a = 14;
		}

		IGraphics->RectFill(r, x + 16, y + 12, x + 127, y + 19);
		x += 16;
	}
	IGraphics->SetDrMd(r, JAM1);
	IGraphics->SetAPen(r, screen_pens[fp].pen);
	IGraphics->Move(r, x, y + 18);
	IGraphics->Text(r, name, a);
	IGraphics->SetDrMd(r, JAM2);
	IGraphics->SetAPen(r, op);
}

void makeselflags(int flags, STRPTR buf)
{
	int a;

	for(a = 0; a < NUMFLAGS; a++)
	{
		if(flags & gadflagvals[a])
		{
			buf[a] |= LVARRAY_SELECTED;
		}
		else
		{
			buf[a] &= ~LVARRAY_SELECTED;
		}
	}
}

int getselflags(STRPTR buf)
{
	int flags;
	int a;

	flags = 0;

	for(a = 0; a < NUMFLAGS; a++)
	{
		if(buf[a] & LVARRAY_SELECTED)
		{
			flags |= gadflagvals[a];
		}
	}

	return (flags);
}

void checkmutflags(STRPTR flags, int sel)
{
	switch (sel)
	{
	case SFB_OUTPUTWIN:
		if(flags[SFB_RUNASYNC] & LVARRAY_SELECTED)
		{
			flags[SFB_WB2F] |= LVARRAY_SELECTED;
		}

		flags[SFB_OUTPUTFILE] &= ~LVARRAY_SELECTED;
		if(!(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED) && flags[SFB_RUNASYNC] & LVARRAY_SELECTED)
		{
			flags[SFB_WB2F] &= ~LVARRAY_SELECTED;
			flags[SFB_DOPUS2F] &= ~LVARRAY_SELECTED;
		}
		if(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED && flags[SFB_AUTOICONIFY] & LVARRAY_SELECTED)
		{
			flags[SFB_WB2F] |= LVARRAY_SELECTED;
		}

		break;
	case SFB_OUTPUTFILE:
		if(flags[SFB_OUTPUTFILE] & LVARRAY_SELECTED)
		{
			flags[SFB_OUTPUTWIN] &= ~LVARRAY_SELECTED;
			if(flags[SFB_RUNASYNC] & LVARRAY_SELECTED)
			{
				flags[SFB_WB2F] &= ~LVARRAY_SELECTED;
				flags[SFB_DOPUS2F] &= ~LVARRAY_SELECTED;
			}
		}
		flags[SFB_RUNASYNC] &= ~LVARRAY_SELECTED;
		flags[SFB_AUTOICONIFY] &= ~LVARRAY_SELECTED;
		break;
	case SFB_WB2F:
		if(!(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED) && flags[SFB_RUNASYNC] & LVARRAY_SELECTED)
		{
			flags[SFB_DOPUS2F] &= ~LVARRAY_SELECTED;
		}
		else if(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED)
		{
			if(!(flags[SFB_WB2F] & LVARRAY_SELECTED))
			{
				flags[SFB_RUNASYNC] &= ~LVARRAY_SELECTED;
			}

			flags[SFB_AUTOICONIFY] &= ~LVARRAY_SELECTED;
		}
		break;
	case SFB_DOPUS2F:
		if(!(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED))
		{
			if(flags[SFB_RUNASYNC] & LVARRAY_SELECTED)
			{
				flags[SFB_WB2F] &= ~LVARRAY_SELECTED;
				flags[SFB_DOPUS2F] &= ~LVARRAY_SELECTED;
			}
			else if(flags[SFB_DOPUS2F] & LVARRAY_SELECTED)
			{
				flags[SFB_RUNASYNC] &= ~LVARRAY_SELECTED;
			}
		}
		break;
	case SFB_RUNASYNC:
		if(flags[SFB_OUTPUTFILE] & LVARRAY_SELECTED)
		{
			flags[SFB_OUTPUTFILE] &= ~LVARRAY_SELECTED;
			flags[SFB_OUTPUTWIN] |= LVARRAY_SELECTED;
		}
		if(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED)
		{
			flags[SFB_WB2F] |= LVARRAY_SELECTED;
		}

		flags[SFB_RELOADFILE] &= ~LVARRAY_SELECTED;
		if(flags[SFB_RUNASYNC] & LVARRAY_SELECTED && !(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED))
		{
			flags[SFB_WB2F] &= ~LVARRAY_SELECTED;
			flags[SFB_DOPUS2F] &= ~LVARRAY_SELECTED;
		}
		if(!(flags[SFB_RUNASYNC] & LVARRAY_SELECTED))
		{
			flags[SFB_AUTOICONIFY] &= ~LVARRAY_SELECTED;
		}

		flags[SFB_OUTPUTFILE] &= ~LVARRAY_SELECTED;
		flags[SFB_RESCANSOURCE] &= ~LVARRAY_SELECTED;
		flags[SFB_RESCANDEST] &= ~LVARRAY_SELECTED;
		break;
	case SFB_CDSOURCE:
		flags[SFB_CDDEST] &= ~LVARRAY_SELECTED;
		break;
	case SFB_CDDEST:
		flags[SFB_CDSOURCE] &= ~LVARRAY_SELECTED;
		break;
	case SFB_RELOADFILE:
		flags[SFB_RUNASYNC] &= ~LVARRAY_SELECTED;
		flags[SFB_AUTOICONIFY] &= ~LVARRAY_SELECTED;
		break;
	case SFB_AUTOICONIFY:
		if(!(flags[SFB_RUNASYNC] & LVARRAY_SELECTED))
		{
			flags[SFB_RUNASYNC] |= LVARRAY_SELECTED;
		}

		if(flags[SFB_OUTPUTFILE] & LVARRAY_SELECTED)
		{
			flags[SFB_OUTPUTWIN] |= LVARRAY_SELECTED;
		}

		if(flags[SFB_OUTPUTWIN] & LVARRAY_SELECTED)
		{
			flags[SFB_WB2F] |= LVARRAY_SELECTED;
		}

		flags[SFB_OUTPUTFILE] &= ~LVARRAY_SELECTED;
		flags[SFB_RESCANSOURCE] &= ~LVARRAY_SELECTED;
		flags[SFB_RESCANDEST] &= ~LVARRAY_SELECTED;
		flags[SFB_RELOADFILE] &= ~LVARRAY_SELECTED;
		break;
	case SFB_RESCANSOURCE:
	case SFB_RESCANDEST:
		flags[SFB_RUNASYNC] &= ~LVARRAY_SELECTED;
		flags[SFB_AUTOICONIFY] &= ~LVARRAY_SELECTED;
		break;
	}
}

void editgadsoff()
{
	int a;

	IGraphics->SetAPen(rp, screen_pens[1].pen);
	IDOpus->DoCycleGadget(&editfuncgadgets[9], Window, functypestr, NUM_TYPES);
	for(a = 2; a < 6; a++)
	{
		if(a > 2 || editlists[0].count >= MAXFUNCS)
		{
			IDOpus->DisableGadget(&editfuncgadgets[a], rp, 4, 2);
		}
	}
	for(a = 9; a < 13; a++)
	{
		IDOpus->DisableGadget(&editfuncgadgets[a], rp, (a == 10 || a == 12) ? 3 : ((a == 9) ? 4 : 0), (a == 11) ? 0 : 2);
	}
}

void editgadson(int sel)
{
	int a;

	for(a = 2; a < 6; a++)
	{
		if((a == 3 || a == 4) && !sel)
		{
			continue;
		}

		if((a == 2 || a == 3) && editlists[0].count >= MAXFUNCS)
		{
			continue;
		}

		IDOpus->EnableGadget(&editfuncgadgets[a], rp, 4, 2);
	}
	for(a = 9; a < 13; a++)
	{
		IDOpus->EnableGadget(&editfuncgadgets[a], rp, (a == 10 || a == 12) ? 3 : ((a == 9) ? 4 : 0), (a == 11) ? 0 : 2);
	}
}

static void deleteentry(STRPTR *funclist, STRPTR functype, STRPTR *displist, int selitem)
{
	int a;

	freestring(funclist[selitem]);

	for ( a = selitem; a < MAXFUNCS - 1; a++ )
	{
		funclist[a] = funclist[a + 1];
		functype[a] = functype[a + 1];
		makedispfunc(funclist[a], functype[a], displist[a]);
	}

	funclist[MAXFUNCS - 1] = NULL;
	functype[MAXFUNCS - 1] = 0;
	displist[MAXFUNCS - 1][0] = 0;
}

void endedit()
{
	checkswapgad();
	edit_funcbuf[0] = 0;
	IDOpus->RefreshStrGad(&editfuncgadgets[11], Window);
	editlists[0].itemselected = -1;
	IDOpus->RefreshListView(&editlists[0], 1);
	editgadson(1);
	editgadsoff();
}

void setupforedit(int type, int act)
{
	checkswapgad();
	IDOpus->RefreshListView(&editlists[0], 1);
	IGraphics->SetAPen(rp, screen_pens[1].pen);
	IDOpus->DoCycleGadget(&editfuncgadgets[9], Window, functypestr, type);
	IDOpus->RefreshStrGad(&editfuncgadgets[11], Window);

	if(act)
	{
		IDOpus->ActivateStrGad(&editfuncgadgets[11], Window);
	}
}

void checkswapgad()
{
	if(editfuncgadgets[4].Flags & GFLG_SELECTED)
	{
		editfuncgadgets[4].Flags &= ~GFLG_SELECTED;
		select_gadget(&editfuncgadgets[4], 0);
	}
}

int funcrequester(int type, STRPTR buf, STRPTR title, int bufsize)
{
	struct DOpusListView *view;
	struct Window *wind;

	const char *filepart;
	USHORT gadgetid;
	ULONG class;
	char *ptr;
	int ret;

	ret = 0;

	switch (type)
	{
	case FT_INTERNAL:
	case FREQ_ARGREQ:
	case FREQ_FILETYPE:
	case FREQ_FILECLASS:
		setup_list_window(&requestwin, &cmdlist, &cmdcancelgad, 1);
		requestwin.Title = title;

		if(!(wind = openwindow(&requestwin)))
		{
			return (0);
		}

		setuplist(&cmdlist, -1, -1);
		switch (type)
		{
		case FREQ_FILETYPE:
			cmdlist.items = classopslist;
			break;
		case FREQ_FILECLASS:
			cmdlist.items = fileclasslist;
			break;
		case FREQ_ARGREQ:
			cmdlist.items = arglist;
			break;
		case FT_INTERNAL:
			cmdlist.items = commandlist;
			break;
		}
		cmdlist.window = wind;
		if(!(IDOpus->AddListView(&cmdlist, 1)))
		{
			IIntuition->CloseWindow(wind);
			return (0);
		}
		IGraphics->SetAPen(wind->RPort, screen_pens[1].pen);
		IDOpus->AddGadgets(wind, &cmdcancelgad, &editfuncgads[4], 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);

		busy();

		for(;;)
		{
			IExec->Wait(1 << wind->UserPort->mp_SigBit);
			while((IMsg = (struct IntuiMessage *)IExec->GetMsg(wind->UserPort)))
			{
				if((view = IDOpus->ListViewIDCMP(&cmdlist, IMsg)) == (struct DOpusListView *)-1)
				{
					class = IMsg->Class;

					if(class == IDCMP_GADGETUP || class == IDCMP_GADGETDOWN)
					{
						gadgetid = ((struct Gadget *)IMsg->IAddress)->GadgetID;
					}

					IExec->ReplyMsg((struct Message *)IMsg);
					if(class == IDCMP_GADGETUP && gadgetid == 0)
					{
						IDOpus->RemoveListView(&cmdlist, 1);
						IIntuition->CloseWindow(wind);
						unbusy();
						return (0);
					}
				}
				else if(view)
				{
					if(buf)
					{
						strlcpy(buf, cmdlist.items[view->itemselected], bufsize);
						ptr = buf;
						while(*(ptr))
						{
							if(*(ptr) == ' ')
							{
								*ptr = 0;
								break;
							}
							++ptr;
						}
					}
					IDOpus->RemoveListView(&cmdlist, 1);
					IIntuition->CloseWindow(wind);
					unbusy();
					return (view->itemselected + 1);
				}
			}
		}
		break;

	default:
		filereq.flags = 0;
		filereq.title = cfg_string[STR_SELECT_DESIRED_FILE];

		switch (type)
		{
		case FT_EXECUTABLE:
		case FT_WORKBENCH:
		case FT_BATCH:
		case FT_AREXX:
			filebuf[0] = 0;

			if(IDOpus->CheckExist(defdir[type], NULL))
			{
				strlcpy(dirbuf, defdir[type], sizeof(dirbuf));
			}
			else
			{
				dirbuf[0] = 0;
			}

			break;
		case FREQ_GENERIC:
			if (buf)
			{
				strlcpy(dirbuf, buf, sizeof(dirbuf));
				if ( ( filepart = IDOS->FilePart(dirbuf) ) > dirbuf )
				{
					strlcpy(filebuf, filepart, sizeof(filebuf));
					dirbuf[filepart - dirbuf] = 0;
				}
				else
				{
					strlcpy(filebuf, buf, sizeof(filebuf));
					dirbuf[0] = 0;
				}
			}
			break;
		case FREQ_PATHREQ:
			filereq.flags = DFRF_DIRREQ;
			filereq.title = cfg_string[STR_SELECT_DESIRED_DIRECTORY];
			break;
		}
		if (buf)
		{
			filereq.window = Window;
			if(!dirbuf[0])
			{
				BPTR lock;

				if((lock = IDOS->Lock("", ACCESS_READ)))
				{
					IDOS->NameFromLock(lock, dirbuf, sizeof(dirbuf));
					IDOS->UnLock(lock);
				}
			}
			busy();

			if(IDOpus->FileRequest(&filereq))
			{
				strlcpy(buf, dirbuf, bufsize);
				if ( type != FREQ_PATHREQ )
				{
					IDOS->AddPart(buf, filebuf, bufsize);
				}
				ret = 1;
			}
			unbusy();
		}
		break;
	}
	return (ret);
}

static int commit_function_entry(STRPTR *funclist, STRPTR functype, STRPTR *displist, int selitem)
{
	char *command;

	if ( selitem < 0 )
	{
		return( 1 );
	}

	if ( ! edit_funcbuf[0] )
	{
		if ( selitem < editlists[0].count )
		{
			deleteentry(funclist, functype, displist, selitem);
		}

		return( 1 );
	}

	command = getcopy(edit_funcbuf, -1, NULL);

	if ( ! command )
	{
		return( 0 );
	}

	freestring(funclist[selitem]);
	funclist[selitem] = command;
	makedispfunc(command, functype[selitem], displist[selitem]);

	if ( ( selitem >= editlists[0].count ) && ( editlists[0].topitem >= editlists[0].count - 5 ) )
	{
		++editlists[0].topitem;
	}

	return( 1 );
}

void setupcolourbox(struct RastPort *r, int x, int y, int fp, int bp)
{
	docolourbox(r, x, y, 1, 0);
	docoloursel(r, x, y, fp);
	docolourbox(r, x + 248, y, 0, 1);
	docoloursel(r, x + 248, y, bp);
	IDOpus->Do3DBox(r, x + 94, y - 10, 144, 32, screen_pens[config->gadgetbotcol].pen, screen_pens[config->gadgettopcol].pen);
}

void getfiletypefunc(struct dopusfunction *func, struct dopusfiletype *ftype, int type)
{
	type = ftype_funcmap[type];

	func->which = ftype->which[type];
	func->stack = ftype->stack[type];
	func->pri = ftype->pri[type];
	func->delay = ftype->delay[type];
	freestring(func->function);
	func->function = getcopy(ftype->function[type], -1, NULL);
	strlcpy(edit_actionbuf, ftype->actionstring[type], sizeof(edit_actionbuf));
}

static void makefiletypefunc(struct dopusfunction *func, struct dopusfiletype *ftype, int type)
{
	type = ftype_funcmap[type];

	ftype->which[type] = func->which;
	ftype->stack[type] = func->stack;
	ftype->pri[type] = func->pri;
	ftype->delay[type] = func->delay;
	freestring(ftype->function[type]);
	ftype->function[type] = func->function;
	func->function = NULL;
	strlcpy(ftype->actionstring[type], edit_actionbuf, sizeof(ftype->actionstring[0]));
}

static int fixeditfunction(struct dopusfunction *func, STRPTR flagsel, STRPTR *funclist, STRPTR functype,
                           STRPTR *displist, int *selitem, int type, APTR data, int curtype)
{
	struct newdopusfunction *named_function;
	struct dopusfiletype *ftype;
	struct dopushotkey *hotkey;

	char *function;
	int priority;
	char *name;
	int delay;

	if ( ! commit_function_entry(funclist, functype, displist, *selitem) )
	{
		return( 0 );
	}

	if ( *selitem >= 0 )
	{
		endedit();
		*selitem = -1;
	}

	function = compilefunclist(funclist, functype, NULL);

	if ( ! function )
	{
		return( 0 );
	}

	name = NULL;

	if ( ( type != CFG_FILETYPE ) && ( type != CFG_HOTKEYS ) )
	{
		name = getcopy(edit_namebuf, -1, NULL);

		if ( ! name )
		{
			freestring(function);

			return( 0 );
		}
	}

	freefunction(func);
	func->function = function;
	func->which = getselflags(flagsel);
	func->stack = atoi(edit_stackbuf);

	if ( func->stack < 8192 )
	{
		func->stack = 8192;
	}

	priority = atoi(edit_prioritybuf);
	delay = atoi(edit_delaybuf);

	if ( priority < -127 )
	{
		priority = -127;
	}
	else if ( priority > 127 )
	{
		priority = 127;
	}

	if ( delay < -1 )
	{
		delay = -1;
	}
	else if ( delay > 60 )
	{
		delay = 60;
	}

	func->pri = priority;
	func->delay = delay;

	if ( type == CFG_FILETYPE )
	{
		ftype = data;
		makefiletypefunc(func, ftype, curtype);
		fixfunctypelist(ftype);
		IDOpus->RefreshListView(&editlists[2], 1);
	}
	else if ( type == CFG_HOTKEYS )
	{
		hotkey = data;
		strlcpy(hotkey->name, edit_namebuf, sizeof(hotkey->name));
	}
	else
	{
		named_function = (struct newdopusfunction *)func;
		freestring(named_function->name);
		named_function->name = name;
	}

	return( 1 );
}

void setupeditdisplay(struct dopusfunction *func, int type, APTR data, int curtype, STRPTR *displist, STRPTR *funclist, STRPTR functype, STRPTR flagsel, int add)
{
	struct dopusfiletype *ftype;

	int a;

	ftype = NULL;

	if(type == CFG_FILETYPE)
	{
		ftype = (struct dopusfiletype *)data;
	}

	for(a = 0; a < 2; a++)
	{
		setuplist(&editlists[a], 130, 69 + (a * 60));
		editlists[a].itemselected = -1;
		editlists[a].topitem = 0;
	}
	if(type == CFG_FILETYPE)
	{
		setuplist(&editlists[2], 173, 4);
		getfiletypefunc(func, ftype, curtype);
	}
	else if(type == CFG_HOTKEYS)
	{
		editlists[1].topitem = 5;
	}

	makefunclist(func->function, funclist, functype);

	for(a = 0; a < MAXFUNCS; a++)
	{
		makedispfunc(funclist[a], functype[a], displist[a]);
	}

	displist[MAXFUNCS] = funclist[MAXFUNCS] = NULL;
	editlists[0].items = displist;
	makeselflags(func->which, flagsel);
	editlists[1].selectarray = flagsel;
	if(add)
	{
		IDOpus->AddListView(editlists, 3);
		initsidegads(editfuncgads, 0, 0);
	}
	else
	{
		IDOpus->RefreshListView(editlists, 3);
	}

	edit_funcbuf[0] = 0;
	snprintf(edit_stackbuf, sizeof(edit_stackbuf), "%d", func->stack);
	snprintf(edit_prioritybuf, sizeof(edit_prioritybuf), "%d", func->pri);
	snprintf(edit_delaybuf, sizeof(edit_delaybuf), "%d", func->delay);
	IIntuition->RefreshGList(&editfuncgadgets[6], Window, NULL, 3);

	if(type == CFG_FILETYPE)
	{
		IIntuition->RefreshGList(&editfuncgadgets[13], Window, NULL, 1);
	}
}

void erasefunction(struct dopusfunction *func, STRPTR *funclist, STRPTR *displist, STRPTR flagsel)
{
	int a;

	freefunclist(funclist);

	for(a = 0; a < MAXFUNCS; a++)
	{
		displist[a][0] = 0;
	}

	strlcpy(edit_stackbuf, "8192", sizeof(edit_stackbuf));
	edit_prioritybuf[0] = '0';
	edit_prioritybuf[1] = 0;
	edit_delaybuf[0] = '2';
	edit_delaybuf[1] = 0;
	edit_namebuf[0] = 0;
	if(func)
	{
		func->key = 0;
		func->qual = 0;
	}
	makeselflags(0, flagsel);
}

int fixfunctypelist(struct dopusfiletype *ftype)
{
	int type;
	int a;
	int b;

	type = -1;

	for(a = 0; a < FILETYPE_FUNCNUM; a++)
	{
		if(!functypelist[a])
		{
			break;
		}

		b = ftype_funcmap[a];
		if(ftype->function[b] && ftype->function[b][0])
		{
			if(type == -1)
			{
				type = a;
			}

			functypelist[a][1] = '*';
		}
		else
		{
			functypelist[a][1] = ' ';
		}
	}
	if(type == -1)
	{
		type = 0;
	}

	return (type);
}

void add_appobject(int type)
{
	if(WorkbenchBase && IWorkbench && appport)
	{
		if(Screen && type)
		{
			appobject = (void *)IWorkbench->AddAppIconA(MY_APPOBJECT, 0, cfg_string[STR_DROP_A_TOOL_HERE], appport, 0, dropboxicon, NULL);
		}
		else if(!Screen)
		{
			appobject = (void *)IWorkbench->AddAppWindowA(MY_APPOBJECT, 0, Window, appport, NULL);
		}
	}
}

void rem_appobject(int type)
{
	if(WorkbenchBase && IWorkbench && appobject)
	{
		if(Screen && type)
		{
			IWorkbench->RemoveAppIcon(appobject);
		}
		else if(!Screen)
		{
			IWorkbench->RemoveAppWindow(appobject);
		}

		while((appmsg = (struct AppMessage *)IExec->GetMsg(appport)))
		{
			IExec->ReplyMsg((struct Message *)appmsg);
		}
	}
	appobject = NULL;
}

void do_gad_label(STRPTR txt, int x, int y)
{
	char buf[140];
	int uspos;
	int len;
	int a;

	uspos = -1;

	for(len = 0, a = 0; txt[len] && a < 139; len++)
	{
		if(txt[len] == '_' && uspos == -1)
		{
			uspos = a;
			continue;
		}
		buf[a++] = txt[len];
	}
	buf[a] = 0;

	x -= a * 8;
	IDOpus->UScoreText(rp, buf, x, y, uspos);
}
