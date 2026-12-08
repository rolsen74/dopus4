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

struct Gadget busygadget =
{
	NULL, 0, 0, 0, 0, GFLG_GADGHNONE, 0, GTYP_BOOLGADGET, NULL, NULL, NULL, 0, NULL, 0, NULL
};
static ULONG previous_idcmp;
static int busy_depth;
static int previous_rmb_trap;

void busy()
{
	if ( ! busy_depth )
	{
		busygadget.TopEdge = Window->BorderTop;
		busygadget.LeftEdge = Window->BorderLeft;
		busygadget.Width = Window->Width - Window->BorderLeft - Window->BorderRight;
		busygadget.Height = Window->Height - Window->BorderTop - Window->BorderBottom;
		IIntuition->AddGList(Window, &busygadget, 0, 1, NULL);
		previous_idcmp = Window->IDCMPFlags;
		previous_rmb_trap = Window->Flags & WFLG_RMBTRAP;
		IIntuition->ModifyIDCMP(Window, IDCMP_CLOSEWINDOW);
		Window->Flags |= WFLG_RMBTRAP;
		IDOpus->SetBusyPointer(Window);
	}

	++busy_depth;
}

void unbusy()
{
	if ( ( busy_depth ) && ( ! --busy_depth ) )
	{
		IIntuition->RemoveGList(Window, &busygadget, 1);
		IIntuition->ModifyIDCMP(Window, previous_idcmp);
		Window->Flags = (Window->Flags & ~WFLG_RMBTRAP) | previous_rmb_trap;
		IIntuition->ClearPointer(Window);
	}
}

int save_staged_file(const char *name, int (*write_file)(const char *))
{
	struct ExamineData *previous;

	char directory[sizeof(configname) + 24];
	char staged[sizeof(directory) + 10];
	char backup[sizeof(directory) + 10];
	int parent_length;
	BOOL replaced;
	int attempt;
	LONG error;
	BPTR lock;

	parent_length = IDOS->FilePart(name) - name;

	if ( parent_length >= (int)sizeof(configname) )
	{
		IDOS->SetIoErr(ERROR_INVALID_COMPONENT_NAME);

		return( 0 );
	}

	lock = 0;

	for ( attempt = 0; attempt < 8; attempt++ )
	{
		snprintf(directory, sizeof(directory), "%.*s.dopus-save-%08lx", parent_length, name,
		         (unsigned long)IUtility->GetUniqueID());
		lock = IDOS->CreateDir(directory);

		if ( lock )
		{
			break;
		}

		if ( IDOS->IoErr() != ERROR_OBJECT_EXISTS )
		{
			return( 0 );
		}
	}

	if ( ! lock )
	{
		return( 0 );
	}

	IDOS->UnLock(lock);
	snprintf(staged, sizeof(staged), "%s/new", directory);
	snprintf(backup, sizeof(backup), "%s/previous", directory);
	replaced = FALSE;
	error = 0;

	if ( ! write_file(staged) )
	{
		error = IDOS->IoErr();
		goto done;
	}

	previous = IDOS->ExamineObjectTags(EX_StringName, name, TAG_END);

	if ( previous )
	{
		if ( ! EXD_IS_FILE(previous) )
		{
			error = ERROR_OBJECT_WRONG_TYPE;
		}
		else if ( previous->Protection & EXDF_NO_WRITE )
		{
			error = ERROR_WRITE_PROTECTED;
		}
		else if ( previous->Protection & EXDF_NO_DELETE )
		{
			error = ERROR_DELETE_PROTECTED;
		}
		else if ( ! IDOS->SetProtection(staged, previous->Protection & ~EXDF_ARCHIVE) )
		{
			error = IDOS->IoErr();
		}

		IDOS->FreeDosObject(DOS_EXAMINEDATA, previous);

		if ( error )
		{
			goto done;
		}

		if ( ! IDOS->Rename(name, backup) )
		{
			error = IDOS->IoErr();
			goto done;
		}

		replaced = TRUE;
	}
	else if ( IDOS->IoErr() != ERROR_OBJECT_NOT_FOUND )
	{
		error = IDOS->IoErr();
		goto done;
	}

	if ( IDOS->Rename(staged, name) )
	{
		if ( replaced )
		{
			IDOS->Delete(backup);
		}
	}
	else
	{
		error = IDOS->IoErr();

		if ( replaced )
		{
			/* Keep the backup if another writer prevents restoring it. */
			IDOS->Rename(backup, name);
		}
	}

done:
	if ( error )
	{
		IDOS->Delete(staged);
	}

	IDOS->Delete(directory);
	IDOS->SetIoErr(error);

	return( error == 0 );
}

static int choose_config_path(STRPTR path, size_t capacity, int save)
{
	size_t length;

	makefilebuffer(path);
	filereq.flags = save ? DFRF_SAVE : 0;
	filereq.title = cfg_string[save ? STR_ENTER_CONFIGURATION_FILENAME : STR_SELECT_CONFIGURATION_TO_LOAD];
	filereq.window = Window;

	if ( ! IDOpus->FileRequest(&filereq) )
	{
		return( 0 );
	}

	if ( ( strlcpy(path, dirbuf, capacity) >= capacity ) ||
	     ( ! IDOS->AddPart(path, filebuf, capacity) ) )
	{
		return( -1 );
	}

	length = strlen(path);

	if ( ( ( length >= 4 ) && ( ! strcasecmp(path + length - 4, ".CFG") ) ) ||
	     ( ! strcasecmp(IDOS->FilePart(path), "DirectoryOpus.DefCFG") ) )
	{
		return( 1 );
	}

	return( strlcat(path, ".CFG", capacity) < capacity ? 1 : -1 );
}

int dosave(int choose_path)
{
	char path[sizeof(configname)];
	char message[80];
	int result;
	LONG error;

	strlcpy(path, configname, sizeof(path));
	busy();
	result = 0;

	for ( ;; )
	{
		if ( choose_path )
		{
			result = choose_config_path(path, sizeof(path), 1);

			if ( ! result )
			{
				break;
			}
		}

		error = ERROR_INVALID_COMPONENT_NAME;

		if ( result >= 0 )
		{
			fixcstuff(&cstuff);
			result = IDOpus->SaveConfig(path, &cstuff);
			error = IDOS->IoErr();

			if ( result )
			{
				strlcpy(configname, path, sizeof(configname));
				lchanged = changed = 0;

				break;
			}
		}

		result = 0;
		snprintf(message, sizeof(message), cfg_string[STR_SAVE_FAILED], (long)error);

		if ( request(message) <= 0 )
		{
			break;
		}

		choose_path = 1;
	}

	unbusy();

	return( result );
}

int doload(int type, int from_file)
{
	struct dopushotkey **hotkey_destination;
	struct dopushotkey **source_hotkey;
	struct dopusgadgetbanks *bank;
	struct ConfigStuff *newcstuff;
	struct dopushotkey *fhotkey;
	struct dopusfiletype *ftype;
	struct dopusfiletype *ntype;
	struct DOpusRemember *fkey;

	char path[sizeof(loadnamebuf)];
	char *menulist[6];
	char menuarray[6];
	char **ftypelist;
	int menuindex[5];
	char *typearray;
	char buf[80];
	int ret;
	int m1;
	int m2;
	int a;
	int b;
	int c;

	busy();
	fkey = NULL;
	ret = 0;
	newcstuff = doAllocVec(sizeof(*newcstuff), MEMF_CLEAR);

	if ( ! newcstuff )
	{
		unbusy();

		return( 0 );
	}

	newcstuff->config = doAllocVec(sizeof(*newcstuff->config), MEMF_CLEAR);

	if ( ! newcstuff->config )
	{
		IExec->FreeVec(newcstuff);
		unbusy();

		return( 0 );
	}

	strlcpy(path, type == CFG_MAINMENU ? configname : loadnamebuf, sizeof(path));

	if ( from_file )
	{
		for ( ;; )
		{
			a = choose_config_path(path, sizeof(path), 0);

			if ( ! a )
			{
				break;
			}

			a = a > 0 ? IDOpus->ReadConfig(path, newcstuff) : ERROR_INVALID_COMPONENT_NAME;

			if ( a == 1 )
			{
				IDOpus->CheckConfig(newcstuff);
				strlcpy(loadnamebuf, path, sizeof(loadnamebuf));
				ret = 1;

				break;
			}

			if ( a == ERROR_NOT_CONFIG )
			{
				strlcpy(buf, cfg_string[STR_FILE_NOT_VALID_CONFIGURATION], sizeof(buf));
			}
			else
			{
				snprintf(buf, sizeof(buf), cfg_string[STR_OPEN_FAILED], (long)a);
			}

			if ( request(buf) <= 0 )
			{
				break;
			}

			IDOpus->FreeConfig(newcstuff);
		}
	}
	else
	{
		ret = IDOpus->DefaultConfig(newcstuff);
	}

	if ( ret )
	{
		switch ( type )
		{
		case CFG_MAINMENU:
		{
			fixcstuff(&cstuff);
			IDOpus->FreeConfig(&cstuff);
			cstuff = *newcstuff;
			cstuff.config = config;
			*config = *newcstuff->config;

			if ( from_file )
			{
				strlcpy(configname, path, sizeof(configname));
				lchanged = 0;
				changed = cmdport ? 2 : 0;
			}
			else
			{
				lchanged = 1;
			}

			IExec->FreeVec(newcstuff->config);
			newcstuff->config = NULL;
			cstufffix(&cstuff);

			break;
		}

		case CFG_OPERATION:
		{
			IExec->CopyMem(&newcstuff->config->copyflags, &config->copyflags,
			               offsetof(struct Config, dynamicflags) - offsetof(struct Config, copyflags) + 1);
			config->dateformat = newcstuff->config->dateformat;
			config->formatflags = newcstuff->config->formatflags;

			for ( a = 0; a < 2; a++ )
			{
				config->sortmethod[a] = newcstuff->config->sortmethod[a];
				config->separatemethod[a] = newcstuff->config->separatemethod[a];
				IExec->CopyMem(newcstuff->config->displaypos[a], config->displaypos[a],
				               sizeof(config->displaypos[a]));
				IExec->CopyMem(newcstuff->config->displaylength[a], config->displaylength[a],
				               sizeof(config->displaylength[a]));
			}

			break;
		}

		case CFG_GADGET:
		{
			if ( firstbank )
			{
				bank = firstbank;

				while ( bank->next )
				{
					bank = bank->next;
				}

				bank->next = newcstuff->firstbank;
			}
			else
			{
				firstbank = newcstuff->firstbank;
			}

			newcstuff->firstbank = NULL;

			break;
		}

		case CFG_MENU:
		{
			memset(menulist, 0, sizeof(menulist));
			memset(menuarray, 0, sizeof(menuarray));

			for ( a = 0, b = 0; a < 5; a++ )
			{
				if ( newcstuff->config->menutit[a][0] )
				{
					menuindex[b] = a;
					menulist[b++] = newcstuff->config->menutit[a];
				}
			}

			if ( ( ! menulist[0] ) ||
			     ( ! dolistwindow(cfg_string[STR_SELECT_MENUS_TO_IMPORT], 332, 40,
			                     menulist, DLVF_MULTI | DLVF_HIREC, menuarray, NULL) ) )
			{
				ret = 0;

				break;
			}

			ret = 0;

			for ( a = 0, b = 0; a < 5; a++ )
			{
				m1 = a * 20;
				m2 = m1 + 20;

				for ( c = m1; c < m2; c++ )
				{
					if ( ( config->menu[c].name ) && ( config->menu[c].name[0] ) )
					{
						break;
					}
				}

				if ( c == m2 )
				{
					while ( ( menulist[b] ) && ( ! menuarray[b] ) )
					{
						++b;
					}

					if ( ! menulist[b] )
					{
						break;
					}

					for ( c = m1; c < m2; c++ )
					{
						freenewfunction(&config->menu[c]);
						config->menu[c] = newcstuff->config->menu[menuindex[b] * 20 + c - m1];
						newcstuff->config->menu[menuindex[b] * 20 + c - m1].name = NULL;
						newcstuff->config->menu[menuindex[b] * 20 + c - m1].function = NULL;
					}

					strlcpy(config->menutit[a], menulist[b], sizeof(config->menutit[0]));
					++b;
					ret = 1;
				}
			}

			while ( ( menulist[b] ) && ( ! menuarray[b] ) )
			{
				++b;
			}

			if ( menulist[b] )
			{
				ret = 2;
			}

			break;
		}

		case CFG_DRIVE:
		{
			for ( a = 0; a < DRIVECOUNT; a++ )
			{
				freefunction(&config->drive[a]);
				config->drive[a] = newcstuff->config->drive[a];
				newcstuff->config->drive[a].function = NULL;
			}

			break;
		}

		case CFG_FILETYPE:
		{
			b = 0;
			ftype = newcstuff->firsttype;
			while(ftype)
			{
				b++;
				ftype = ftype->next;
			}
			if ( ( ! (ftypelist = IDOpus->LAllocRemember(&fkey, (b + 1) * sizeof(*ftypelist), MEMF_CLEAR)) ) ||
			     ( ! (typearray = IDOpus->LAllocRemember(&fkey, b + 1, MEMF_CLEAR)) ) )
			{
				ret = 0;

				break;
			}
			ftype = newcstuff->firsttype;
			for(a = 0; a < b; a++)
			{
				ftypelist[a] = ftype->type;
				ftype = ftype->next;
			}
			if(!ftypelist[0] || !(dolistwindow(cfg_string[STR_SELECT_FILETYPES_TO_IMPORT], 332, 72, ftypelist, DLVF_MULTI | DLVF_HIREC, typearray, NULL)))
			{
				ret = 0;
				break;
			}
			ftype = newcstuff->firsttype;
			b = 0;
			while(ftype)
			{
				if(typearray[b])
				{
					if((ntype = (struct dopusfiletype *)getcopy((STR)ftype, sizeof(struct dopusfiletype), &typekey)))
					{
						ntype->next = NULL;
						ntype->recognition = getcopy(ftype->recognition, -1, &typekey);
						ntype->iconpath = getcopy(ftype->iconpath, -1, &typekey);

						for(a = 0; a < FILETYPE_FUNCNUM; a++)
						{
							ntype->function[a] = getcopy(ftype->function[a], -1, &typekey);
						}

						addfiletype(ntype);
					}
				}
				ftype = ftype->next;
				++b;
			}
			break;
		}

		case CFG_HOTKEYS:
		{
			b = 0;

			for ( fhotkey = newcstuff->firsthotkey; fhotkey; fhotkey = fhotkey->next )
			{
				++b;
			}

			ftypelist = IDOpus->LAllocRemember(&fkey, (b + 1) * sizeof(*ftypelist), MEMF_CLEAR);
			typearray = IDOpus->LAllocRemember(&fkey, b + 1, MEMF_CLEAR);

			if ( ( ! ftypelist ) || ( ! typearray ) )
			{
				ret = 0;

				break;
			}

			fhotkey = newcstuff->firsthotkey;

			for ( a = 0; a < b; a++ )
			{
				ftypelist[a] = fhotkey->name;
				fhotkey = fhotkey->next;
			}

			ret = 0;

			if ( ( ! ftypelist[0] ) ||
			     ( ! dolistwindow(cfg_string[STR_SELECT_HOTKEYS_TO_IMPORT], 332, 72,
			                     ftypelist, DLVF_MULTI | DLVF_HIREC, typearray, NULL) ) )
			{
				break;
			}

			hotkey_destination = &firsthotkey;

			while ( *hotkey_destination )
			{
				hotkey_destination = &(*hotkey_destination)->next;
			}

			source_hotkey = &newcstuff->firsthotkey;

			for ( b = 0; *source_hotkey; b++ )
			{
				fhotkey = *source_hotkey;

				if ( typearray[b] )
				{
					*source_hotkey = fhotkey->next;
					fhotkey->next = NULL;
					*hotkey_destination = fhotkey;
					hotkey_destination = &fhotkey->next;
					ret = 1;
				}
				else
				{
					source_hotkey = &fhotkey->next;
				}
			}

			break;
		}

		case CFG_SCREEN:
		{
			IExec->CopyMem(newcstuff->config->fontsizes, config->fontsizes, NUMFONTS);
			IExec->CopyMem(newcstuff->config->fontbufs, config->fontbufs, NUMFONTS * 40);
			config->sliderbgcol = newcstuff->config->sliderbgcol;
			config->stringfgcol = newcstuff->config->stringfgcol;
			config->stringbgcol = newcstuff->config->stringbgcol;
			config->sliderwidth = newcstuff->config->sliderwidth;
			config->sliderheight = newcstuff->config->sliderheight;
			config->stringheight = newcstuff->config->stringheight;
			config->stringselfgcol = newcstuff->config->stringselfgcol;
			config->stringselbgcol = newcstuff->config->stringselbgcol;
			config->generalscreenflags = newcstuff->config->generalscreenflags;
			IExec->CopyMem((STR)newcstuff->config->scrollborders, (STR)config->scrollborders, sizeof(struct Rectangle) * 2);
			IExec->CopyMem((STR)newcstuff->config->new_palette, (STR)config->new_palette, sizeof(ULONG) * 48);
			strlcpy(config->pubscreen_name, newcstuff->config->pubscreen_name, sizeof(config->pubscreen_name));
			config->slider_pos = newcstuff->config->slider_pos;
			break;
		}

		case CFG_SYSTEM:
		{
			IExec->CopyMem((STR)newcstuff->config->outputcmd, (STR)config->outputcmd, offsetof(struct Config, gadgetrows) - offsetof(struct Config, outputcmd));
			IExec->CopyMem((STR)newcstuff->config->startupscript, (STR)config->startupscript, offsetof(struct Config, pad8) - offsetof(struct Config, startupscript));
			strlcpy(config->uniconscript, newcstuff->config->uniconscript, sizeof(config->uniconscript));
			config->addiconflags = newcstuff->config->addiconflags;
			strlcpy(config->shellstartup, newcstuff->config->shellstartup, sizeof(config->shellstartup));
			strlcpy(config->language, newcstuff->config->language, sizeof(config->language));
			config->loadexternal = newcstuff->config->loadexternal;
			break;
		}
		}
	}

	if ( newcstuff->config )
	{
		IDOpus->FreeConfig(newcstuff);
		IExec->FreeVec(newcstuff->config);
	}

	IExec->FreeVec(newcstuff);
	IDOpus->LFreeRemember(&fkey);
	unbusy();

	return( ret );
}

void copyconfigonly(struct Config *source, struct Config *destination)
{
	IExec->CopyMem(source, destination, offsetof(struct Config, menu));
	IExec->CopyMem((char *)source + offsetof(struct Config, outputcmd),
	               (char *)destination + offsetof(struct Config, outputcmd),
	               sizeof(*source) - offsetof(struct Config, outputcmd));
}

int dolistwindow(STRPTR title, int w, int h, STRPTR *items, int flags, STRPTR selarray, int *item)
{
	struct DOpusListView *view;
	struct Window *wind;

	char **gadtxt;
	int gadgetid;
	ULONG class;
	USHORT code;
	int count;
	int all;
	int a;

	gadgetid = 0;
	all = 1;

	listlist.w = w;
	listlist.h = h;

	if(selarray && flags & DLVF_MULTI)
	{
		listokaygad[0].NextGadget = &listokaygad[2];
		listokaygad[2].NextGadget = &listokaygad[1];
		gadtxt = listviewgads2;
		count = 3;
	}
	else
	{
		listokaygad[0].NextGadget = &listokaygad[1];
		gadtxt = listviewgads;
		count = 2;
	}
	listokaygad[1].NextGadget = NULL;

	setup_list_window(&requestwin, &listlist, listokaygad, count);

	listlist.items = items;
	listlist.selectarray = selarray;
	listlist.flags = flags;
	listlist.itemselected = -1;
	setuplist(&listlist, -1, -1);

	requestwin.Title = title;

	if(!(wind = openwindow(&requestwin)))
	{
		return (0);
	}

	listlist.window = wind;
	if(!(IDOpus->AddListView(&listlist, 1)))
	{
		IIntuition->CloseWindow(wind);
		return (0);
	}

	IGraphics->SetAPen(wind->RPort, screen_pens[1].pen);
	IDOpus->AddGadgets(wind, listokaygad, gadtxt, count, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
	busy();

	for(;;)
	{
		IExec->Wait(1 << wind->UserPort->mp_SigBit);
		while((IMsg = (struct IntuiMessage *)IExec->GetMsg(wind->UserPort)))
		{
			if((view = IDOpus->ListViewIDCMP(&listlist, IMsg)) == (struct DOpusListView *)-1)
			{
				class = IMsg->Class;
				code = IMsg->Code;

				if(class == IDCMP_GADGETUP || class == IDCMP_GADGETDOWN)
				{
					gadgetid = ((struct Gadget *)IMsg->IAddress)->GadgetID;
				}

				IExec->ReplyMsg((struct Message *)IMsg);
				if(class == IDCMP_VANILLAKEY)
				{
					a = -1;

					if(code == '\r')
					{
						a = 0;
					}
					else if(code == '')
					{
						a = 1;
					}

					if(a != -1)
					{
						IDOpus->SelectGadget(wind, &listokaygad[a]);
						class = IDCMP_GADGETUP;
						gadgetid = 1 - a;
					}
				}
				if(class == IDCMP_GADGETUP)
				{
					if(gadgetid < 2)
					{
						unbusy();
						IDOpus->RemoveListView(&listlist, 1);
						IIntuition->CloseWindow(wind);
						return (gadgetid);
					}
					else if(gadgetid == 2 && flags & DLVF_MULTI)
					{
						for(a = 0; a < listlist.count; a++)
						{
							selarray[a] = all;
						}

						IDOpus->RefreshListView(&listlist, 1);
						all = 1 - all;
					}
				}
			}
			else if(view)
			{
				if(flags & DLVF_MULTI)
				{
					selarray[view->itemselected] = 1 - selarray[view->itemselected];
				}
				else
				{
					if(item)
					{
						*item = view->itemselected;
					}

					if(!(flags & DLVF_LEAVE))
					{
						unbusy();
						IDOpus->RemoveListView(&listlist, 1);
						IIntuition->CloseWindow(wind);
						return (1);
					}
				}
			}
		}
	}
}

void copytoclip(struct dopusfunction *func, STRPTR *funclist, STRPTR functype, STRPTR flagsel)
{
	struct Clip *newclip;
	struct Clip *pos;

	busy();
	if((newclip = IDOpus->LAllocRemember(&clipkey, sizeof(struct Clip), MEMF_CLEAR)))
	{
		newclip->func.function = compilefunclist(funclist, functype, &clipkey);
		newclip->func.which = getselflags(flagsel);
		newclip->func.stack = atoi(edit_stackbuf);
		newclip->func.pri = atoi(edit_prioritybuf);
		newclip->func.delay = atoi(edit_delaybuf);
		newclip->func.fpen = func->fpen;
		newclip->func.bpen = func->bpen;
		strlcpy(newclip->name, edit_namebuf, sizeof(newclip->name));
		pos = firstclip;

		while(pos && pos->next)
		{
			pos = pos->next;
		}

		if(pos)
		{
			pos->next = newclip;
		}
		else
		{
			firstclip = newclip;
		}

		++clipcount;
	}
	unbusy();
}

int pasteclip(struct dopusfunction *func, STRPTR *funclist, STRPTR functype, STRPTR *displist, STRPTR flagsel)
{
	struct DOpusRemember *key;
	struct Clip *clip;

	char **cliplist;
	int selected;
	int ret;
	int a;
	int b;

	key = NULL;
	ret = 0;

	if(!clipcount)
	{
		return (0);
	}

	if(!(cliplist = IDOpus->LAllocRemember(&key, (clipcount + 1) * sizeof(*cliplist), MEMF_CLEAR)))
	{
		return (0);
	}

	busy();
	clip = firstclip;
	for(a = 0; a < clipcount; a++)
	{
		if(!clip)
		{
			break;
		}

		if(!(cliplist[a] = IDOpus->LAllocRemember(&key, 40, MEMF_CLEAR)))
		{
			break;
		}

		strlcpy(cliplist[a], clip->name, 40);
		clip = clip->next;
	}
	cliplist[a] = NULL;
	selected = -1;

	if ( ( a > 0 ) &&
	     ( dolistwindow(cfg_string[STR_SELECT_FUNCTION_TO_PASTE], 212, 40, cliplist,
	                    DLVF_LEAVE | DLVF_HIREC, NULL, &selected) ) &&
	     ( selected >= 0 ) && ( selected < a ) )
	{
		clip = firstclip;

		for ( b = 0; b < selected; b++ )
		{
			clip = clip->next;
		}

		if(clip)
		{
			erasefunction(func, funclist, displist, flagsel);
			snprintf(edit_stackbuf, sizeof(edit_stackbuf), "%d", clip->func.stack);
			snprintf(edit_prioritybuf, sizeof(edit_prioritybuf), "%d", clip->func.pri);
			snprintf(edit_delaybuf, sizeof(edit_delaybuf), "%d", clip->func.delay);
			strlcpy(edit_namebuf, clip->name, sizeof(edit_namebuf));
			func->key = 0;
			func->qual = 0;
			func->fpen = clip->func.fpen;
			func->bpen = clip->func.bpen;
			makefunclist(clip->func.function, funclist, functype);

			for(a = 0; a < MAXFUNCS; a++)
			{
				makedispfunc(funclist[a], functype[a], displist[a]);
			}

			makeselflags(clip->func.which, flagsel);
			ret = 1;
		}
	}
	IDOpus->LFreeRemember(&key);
	unbusy();
	return (ret);
}

void makefilebuffer(STRPTR buf)
{
	CONST_STRPTR ptr;

	strlcpy(dirbuf, buf, sizeof(dirbuf));
	ptr = IDOS->FilePart(dirbuf);
	if ( ptr > dirbuf )
	{
		strlcpy(filebuf, ptr, sizeof(filebuf));
		dirbuf[ptr - dirbuf] = 0;
	}
	else if ( IDOpus->CheckExist(dirbuf, NULL) < 1 )
	{
		dirbuf[0] = 0;
		strlcpy(filebuf, buf, sizeof(filebuf));
	}
	else
	{
		filebuf[0] = 0;
	}
}

char *strstri(STRPTR string, CONST_STRPTR substring)
{
	int sublen;
	int len;
	int a;

	len = (strlen(string) - (sublen = strlen(substring))) + 1;

	if(len < 1)
	{
		return (NULL);
	}

	for(a = 0; a < len; a++)
	{
		if(strncasecmp(&string[a], substring, sublen) == 0)
		{
			return (string + a);
		}
	}
	return (NULL);
}
