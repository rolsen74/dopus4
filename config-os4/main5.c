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

static int makeeditclasslist(struct fileclass *fclass, STRPTR *classlist, STRPTR classtype);
static int endclassedit(int item, STRPTR *classlist, STRPTR classtype, STRPTR *displist);
static int makeclassrecog(struct fileclass *fclass, STRPTR *classlist, STRPTR classtype);

int dofiletypeconfig()
{
	struct dopusfiletype *type1;
	struct DOpusListView *view;
	struct dopusfiletype *type;
	struct dopusfiletype *tpos;
	struct DOpusRemember *key;
	struct fileclass classbuf;
	struct fileclass *fclass;
	struct ConfigUndo *undo;

	USHORT gadgetid;
	int classchange;
	const char *ptr;
	char **listptr;
	char buf[256];
	ULONG class;
	USHORT code;
	int mode;
	int a;

	gadgetid = FILETYPE_CANCEL;
	mode = -1;
	classchange = 0;

	undo = makeundo(UNDO_FILETYPE);

	if ( ! undo )
	{
		return( 0 );
	}

	key = NULL;
	type1 = NULL;
	firstclass = NULL;
	filetypeactionlist.items = NULL;
	filetypeactionlist.topitem = 0;
	showconfigscreen(CFG_FILETYPE);
	IIntuition->ClearMenuStrip(Window);
	projectmenu.NextMenu = &classmenu;
	IDOpus->FSSetMenuStrip(Window, &projectmenu);
	listptr = makefiletypelist(&key);
	showtypelist(listptr);
	busy();
	readfileclasses();
	unbusy();

	for(;;)
	{
		IExec->Wait(1 << Window->UserPort->mp_SigBit);
		while((IMsg = getintuimsg()))
		{
			if((view = IDOpus->ListViewIDCMP(&filetypeactionlist, IMsg)) == (struct DOpusListView *)-1)
			{
				class = IMsg->Class;
				code = IMsg->Code;

				if(class == IDCMP_GADGETUP || class == IDCMP_GADGETDOWN)
				{
					gadgetid = ((struct Gadget *)IMsg->IAddress)->GadgetID;
				}

				IExec->ReplyMsg((struct Message *)IMsg);
				switch (class)
				{
				case IDCMP_MENUPICK:
					if(code == MENUNULL)
					{
						break;
					}

					switch (MENUNUM(code))
					{
					case 0:
						if(type1)
						{
							showtypelist(listptr);
							type1 = NULL;
						}
						if(mode > -1)
						{
							select_gadget(&maingad[mode], 0);
							mode = -1;
						}
						dogadgetinfo(NULL);
						switch ((a = ITEMNUM(code)))
						{
						case 0:
						case 1:
							if(doload(CFG_FILETYPE, a))
							{
								listptr = makefiletypelist(&key);
								showtypelist(listptr);

								if(a)
								{
									dogadgetinfo(cfg_string[STR_NEW_FILETYPES_MERGED]);
								}
								else
								{
									dogadgetinfo(cfg_string[STR_DEFAULT_FILETYPES_MERGED]);
								}
							}
							break;
						}
						break;
					case 1:
						switch (ITEMNUM(code))
						{
						case 0:
							classbuf.type[0] = 0;
							classbuf.typeid[0] = 0;
							classbuf.recognition = NULL;
							classbuf.next = classbuf.last = NULL;

							if(editclass(&classbuf, 1))
							{
								classchange = 1;
							}

							break;
						case 1:
							if(!(fclass = getfileclasslist(1)))
							{
								break;
							}

							if(editclass(fclass, 0))
							{
								classchange = 1;
							}

							break;
						case 2:
							if(!(fclass = getfileclasslist(3)))
							{
								break;
							}

							IExec->CopyMem((STR)fclass, (STR)&classbuf, sizeof(struct fileclass));
							classbuf.next = classbuf.last = NULL;

							if(editclass(&classbuf, 1))
							{
								classchange = 1;
							}

							break;
						case 3:
							if(!(fclass = getfileclasslist(2)))
							{
								break;
							}

							sprintf(buf, "\"%s\"\n%s", fclass->type, cfg_string[STR_REALLY_DELETE_THIS_CLASS]);
							if(request(buf))
							{
								dogadgetinfo(cfg_string[STR_FILE_CLASS_DELETED]);
								removefileclass(fclass);
								classchange = 1;
							}
							else
							{
								dogadgetinfo(NULL);
							}

							break;
						case 5:
							if(importfileclasses())
							{
								classchange = 1;
							}

							break;
						case 6:
							busy();

							if(savefileclasses())
							{
								classchange = 0;
							}

							unbusy();
							break;
						case 7:
							if(classname[0])
							{
								strlcpy(dirbuf, classname, sizeof(dirbuf));
							}
							else
							{
								strlcpy(dirbuf, "PROGDIR:S/DirectoryOpus.CLA", sizeof(dirbuf));
							}

							if((ptr = IDOS->FilePart(dirbuf)))
							{
								strlcpy(filebuf, ptr, sizeof(filebuf));
								dirbuf[ptr - dirbuf] = 0;
							}
							filereq.flags = 0;
							filereq.title = cfg_string[STR_ENTER_NAME_TO_SAVE_CLASSES];
							filereq.window = Window;

							if(!(IDOpus->FileRequest(&filereq)))
							{
								filebuf[0] = 0;
							}

							if(!filebuf[0])
							{
								break;
							}

							strlcpy(classname, dirbuf, sizeof(classname));
							IDOS->AddPart(classname, filebuf, sizeof(classname));
							busy();

							if(savefileclasses())
							{
								classchange = 0;
							}

							unbusy();
							break;
						case 8:
							if(firstclass && (request(cfg_string[STR_ERASE_ALL_CLASSES])))
							{
								freefileclasses();
								classchange = 1;
							}
							break;
						}
						break;
					}
					break;
				case IDCMP_GADGETUP:
					if(gadgetid < FILETYPE_OKAY)
					{
						if(type1)
						{
							showtypelist(listptr);
							type1 = NULL;
						}
						if(mode == gadgetid)
						{
							mode = -1;
							dogadgetinfo(NULL);
							break;
						}
						if(mode > -1)
						{
							select_gadget(&maingad[mode], 0);
						}
					}
					switch (gadgetid)
					{
					case FILETYPE_OKAY:
					case FILETYPE_CANCEL:
						if(classchange && !(request(cfg_string[STR_EXIT_WITHOUT_SAVING_CLASSES])))
						{
							break;
						}

						if(gadgetid == FILETYPE_CANCEL)
						{
							doundo(undo, UNDO_FILETYPE);
						}

						doundo(undo, 0);
						IDOpus->RemoveListView(&filetypeactionlist, 1);
						IDOpus->LFreeRemember(&key);
						freefileclasses();
						IIntuition->ClearMenuStrip(Window);
						projectmenu.NextMenu = NULL;
						IDOpus->FSSetMenuStrip(Window, &projectmenu);
						return ((gadgetid == FILETYPE_OKAY));
					case FILETYPE_NEW:
						dogadgetinfo(NULL);

						if(!(fclass = getfileclasslist(0)))
						{
							break;
						}

						type = firsttype;
						while(type)
						{
							if(strcmp(type->type, fclass->type) == 0)
							{
								break;
							}

							type = type->next;
						}
						if(!type || request(cfg_string[STR_REDEFINE_EXISTING_CLASS_ACTION]))
						{
							if((type = doAllocVec(sizeof(struct dopusfiletype), MEMF_CLEAR)))
							{
								strlcpy(type->type, fclass->type, sizeof(type->type));
								strlcpy(type->typeid, fclass->typeid, sizeof(type->typeid));
								type->recognition = (STR)fclass->recognition;

								for ( a = 0; a < FILETYPE_FUNCNUM; a++ )
								{
									type->stack[a] = 8192;
									type->delay[a] = 2;
								}

								editfiletype(type, &key, 1);
								IExec->FreeVec(type);
								listptr = makefiletypelist(&key);
								showtypelist(listptr);
							}
						}
						break;
					}
					mode = doinitfiletypetext(gadgetid);
					break;
				}
			}
			else if(view)
			{
				if(view->listid == 2)
				{
					if(view->itemselected > -1)
					{
						type = firsttype;

						for(a = 0; a < view->itemselected; a++, type = type->next)
						{
							if(!type)
							{
								break;
							}
						}

						if(type)
						{
							switch (mode)
							{
							case -1:
								editfiletype(type, &key, 0);
								listptr = makefiletypelist(&key);
								showtypelist(listptr);
								break;
							case FILETYPE_SWAP:
								if(type1)
								{
									if(strcmp(type->type, "Default") == 0)
									{
										dogadgetinfo(cfg_string[STR_DEFAULT_ACTION_CAN_NOT_BE_MOVED]);
									}
									else if(type != type1)
									{
										SwapMem((STR)type->type, (STR)type1->type, sizeof(struct dopusfiletype) - 4);
										listptr = makefiletypelist(&key);
										dogadgetinfo(cfg_string[STR_CLASS_ACTIONS_SWAPPED]);
									}
									else
									{
										dogadgetinfo(NULL);
									}

									showtypelist(listptr);
									type1 = NULL;
								}
								else
								{
									if(strcmp(type->type, "Default") == 0)
									{
										showtypelist(listptr);
										dogadgetinfo(cfg_string[STR_DEFAULT_ACTION_CAN_NOT_BE_MOVED]);
									}
									else
									{
										type1 = type;
										dogadgetinfo(cfg_string[STR_SELECT_ACTION_TO_SWAP_WITH_FIRST]);
									}
								}
								break;
							case FILETYPE_DELETE:
								if(request(cfg_string[STR_REALLY_DELETE_THIS_ACTION]))
								{
									if(type == firsttype)
									{
										firsttype = type->next;
									}
									else
									{
										tpos = firsttype;
										while(tpos)
										{
											if(tpos->next == type)
											{
												tpos->next = type->next;
												break;
											}
											tpos = tpos->next;
										}
									}
									dogadgetinfo(cfg_string[STR_ACTION_DELETED]);
									listptr = makefiletypelist(&key);
								}
								else
								{
									dogadgetinfo(NULL);
								}

								showtypelist(listptr);
								break;
							}
						}
					}
				}
			}
		}
	}
}

char **makefiletypelist(struct DOpusRemember **key)
{
	struct dopusfiletype *type;

	char **list;
	int count;
	int a;

	IDOpus->LFreeRemember(key);
	type = firsttype;

	for(count = 0; type; count++, type = type->next)
	{
		;
	}

	if(!(list = IDOpus->LAllocRemember(key, (count + 1) * 4, MEMF_CLEAR)))
	{
		return (NULL);
	}

	type = firsttype;
	for(a = 0; a < count; a++)
	{
		if((list[a] = IDOpus->LAllocRemember(key, 60, MEMF_CLEAR)))
		{
			if(type->type[0])
			{
				sprintf(list[a], "%-50s%s", type->type, type->typeid);
			}
			else
			{
				list[a][0] = ' ';
				list[a][1] = 0;
			}
		}
		type = type->next;
	}
	return (list);
}

void showtypelist(STRPTR *list)
{
	filetypeactionlist.items = list;
	filetypeactionlist.itemselected = -1;
	IDOpus->RefreshListView(&filetypeactionlist, 1);
}

int doinitfiletypetext(int id)
{
	int mode;

	mode = -1;

	switch (id)
	{
	case FILETYPE_SWAP:
		mode = FILETYPE_SWAP;
		dogadgetinfo(cfg_string[STR_SELECT_ACTION_TO_SWAP]);
		break;
	case FILETYPE_DELETE:
		mode = FILETYPE_DELETE;
		dogadgetinfo(cfg_string[STR_SELECT_ACTION_TO_DELETE]);
		break;
	}
	return (mode);
}

void filetypetitle(struct dopusfiletype *type)
{
	char title[80];

	snprintf(title, sizeof(title), "%s : %s", cfg_string[STR_FILETYPE_CLASS], type->type);
	if(type->typeid[0])
	{
		char extra[16];

		snprintf(extra, sizeof(extra), " (%s)", type->typeid);
		strlcat(title, extra, sizeof(title));
	}
	doscreentitle(title);
}

static void free_filetype_text(char *text, struct DOpusRemember **key)
{
	if ( ! text )
	{
		return;
	}

	if ( key )
	{
		IDOpus->LFreeRemEntry(key, text);
	}
	else
	{
		freestring(text);
	}
}

static void free_filetype_details(struct dopusfiletype *type, struct DOpusRemember **key)
{
	int action;

	free_filetype_text(type->recognition, key);

	for ( action = 0; action < FILETYPE_FUNCNUM; action++ )
	{
		free_filetype_text(type->function[action], key);
	}
}

static int copy_filetype_details(struct dopusfiletype *destination, const struct dopusfiletype *source,
                                 struct DOpusRemember **key)
{
	int action;

	*destination = *source;
	memset(destination->function, 0, sizeof(destination->function));
	destination->recognition = getcopy(source->recognition, -1, key);

	if ( ( source->recognition ) && ( ! destination->recognition ) )
	{
		return( 0 );
	}

	for ( action = 0; action < FILETYPE_FUNCNUM; action++ )
	{
		destination->function[action] = getcopy(source->function[action], -1, key);

		if ( ( source->function[action] ) && ( ! destination->function[action] ) )
		{
			free_filetype_details(destination, key);

			return( 0 );
		}
	}

	return( 1 );
}

int editfiletype(struct dopusfiletype *type, struct DOpusRemember **key, int new)
{
	struct dopusfiletype committed;
	struct dopusfiletype *new_type;
	struct dopusfunction editbuf;
	struct dopusfiletype draft;

	int accepted;

	(void)key;

	if ( ! copy_filetype_details(&draft, type, NULL) )
	{
		IIntuition->DisplayBeep(NULL);

		return( 0 );
	}

	IDOpus->RemoveListView(&filetypeactionlist, 1);
	cleanconfigscreen();
	filetypetitle(type);
	memset(&editbuf, 0, sizeof(editbuf));
	accepted = editfunction(&editbuf, CFG_FILETYPE, &draft);

	if ( accepted )
	{
		accepted = copy_filetype_details(&committed, &draft, &typekey);

		if ( ( accepted ) && ( new ) )
		{
			new_type = (struct dopusfiletype *)getcopy((STR)&committed, sizeof(committed), &typekey);

			if ( new_type )
			{
				addfiletype(new_type);
			}
			else
			{
				free_filetype_details(&committed, &typekey);
				accepted = 0;
			}
		}
		else if ( accepted )
		{
			free_filetype_details(type, &typekey);
			*type = committed;
		}

		if ( ! accepted )
		{
			IIntuition->DisplayBeep(NULL);
		}
	}

	free_filetype_details(&draft, NULL);
	showconfigscreen(CFG_FILETYPE);

	return( accepted );
}

int editclass(struct fileclass *class, int new)
{
	struct fileclass editbuf;

	int on_class_screen;
	int saved;

	on_class_screen = new != -1;
	editbuf = *class;
	editbuf.recognition = (unsigned char *)getcopy((STRPTR)class->recognition, -1, NULL);

	if ( ( class->recognition ) && ( ! editbuf.recognition ) )
	{
		IIntuition->DisplayBeep(NULL);

		return( 0 );
	}

	makehelpname(cfg_string[STR_EDIT_CLASS]);

	if ( on_class_screen )
	{
		IDOpus->RemoveListView(&filetypeactionlist, 1);
	}

	cleanconfigscreen();
	doscreentitle(cfg_string[STR_FILE_CLASS_EDIT_SCREEN]);
	saved = editfileclass(&editbuf, new > 0);

	if ( ( saved ) && ( on_class_screen ) )
	{
		saved = addfileclass(editbuf.type, editbuf.typeid, (STR)editbuf.recognition);

		if ( ( saved ) && ( ! new ) )
		{
			removefileclass(class);
		}
	}
	else if ( saved )
	{
		freestring((STR)class->recognition);
		class->recognition = editbuf.recognition;
		editbuf.recognition = NULL;
		strlcpy(class->type, editbuf.type, sizeof(class->type));
		strlcpy(class->typeid, editbuf.typeid, sizeof(class->typeid));
	}

	if ( on_class_screen )
	{
		showconfigscreen(CFG_FILETYPE);
	}

	freestring((STR)editbuf.recognition);
	makehelpname((STR)-1);

	return( saved );
}

void addfiletype(struct dopusfiletype *type)
{
	struct dopusfiletype *tpos;

	if(!(tpos = firsttype))
	{
		firsttype = type;
	}
	else
	{
		while(tpos->next)
		{
			if(strcmp(tpos->next->type, "Default") == 0)
			{
				type->next = tpos->next;
				break;
			}
			tpos = tpos->next;
		}
		tpos->next = type;
	}
}

static char *read_class_file(STRPTR path, int *size)
{
	char *buffer;
	LONG offset;
	LONG amount;
	BPTR in;

	if ( ( IDOpus->CheckExist(path, size) >= 0 ) || ( *size < 0 ) )
	{
		return( NULL );
	}

	in = IDOS->Open(path, MODE_OLDFILE);

	if ( ! in )
	{
		return( NULL );
	}

	buffer = doAllocVec(*size ? *size : 1, MEMF_ANY);

	if ( buffer )
	{
		offset = 0;

		while ( offset < *size )
		{
			amount = IDOS->Read(in, buffer + offset, *size - offset);

			if ( amount <= 0 )
			{
				IExec->FreeVec(buffer);
				buffer = NULL;
				break;
			}

			offset += amount;
		}
	}

	IDOS->Close(in);

	return( buffer );
}

static int read_class_record(char **cursor, char *end, char **name, char **recognition)
{
	char *terminator;
	char *separator;

	separator = memchr(*cursor, 0, end - *cursor);

	if ( ! separator )
	{
		return( 0 );
	}

	terminator = memchr(separator + 1, 0, end - (separator + 1));

	if ( ! terminator )
	{
		return( 0 );
	}

	*name = *cursor;
	*recognition = separator + 1;
	*cursor = terminator + 1;

	return( 1 );
}

static int count_class_records(char *buffer, char *end)
{
	char *recognition;
	char *cursor;
	char *name;
	int count;

	cursor = buffer;
	count = 0;

	while ( cursor < end )
	{
		if ( ! read_class_record(&cursor, end, &name, &recognition) )
		{
			return( -1 );
		}

		++count;
	}

	return( count );
}

static char *split_class_header(char *name)
{
	char *separator;

	separator = strchr(name, 1);

	if ( ! separator )
	{
		return( (STR)"" );
	}

	*separator = 0;

	return( separator + 1 );
}

void readfileclasses()
{
	char *recognition;
	char *buffer;
	char *cursor;
	char *typeid;
	char *name;
	char *end;
	int count;
	int size;

	buffer = read_class_file(classname, &size);

	if ( ! buffer )
	{
		return;
	}

	end = buffer + size;
	count = count_class_records(buffer, end);
	cursor = buffer;

	while ( count > 0 )
	{
		if ( ! read_class_record(&cursor, end, &name, &recognition) )
		{
			break;
		}

		typeid = split_class_header(name);

		if ( ! addfileclass(name, typeid, recognition) )
		{
			freefileclasses();
			break;
		}

		--count;
	}

	IExec->FreeVec(buffer);
}

int importfileclasses()
{
	struct DOpusRemember *key;

	char path[sizeof(classname)];
	char **classtypeid;
	char **classrecog;
	char **classlist;
	char *selected;
	char *buffer;
	char *cursor;
	int imported;
	char *end;
	int entry;
	int count;
	int size;

	filereq.flags = 0;
	filereq.title = cfg_string[STR_SELECT_CLASS_FILE_TO_LOAD];
	strlcpy(dirbuf, classname, sizeof(dirbuf));
	dirbuf[IDOS->FilePart(dirbuf) - dirbuf] = 0;
	filebuf[0] = 0;
	filereq.window = Window;

	if ( ( ! IDOpus->FileRequest(&filereq) ) || ( ! filebuf[0] ) )
	{
		return( 0 );
	}

	strlcpy(path, dirbuf, sizeof(path));

	if ( ! IDOS->AddPart(path, filebuf, sizeof(path)) )
	{
		return( 0 );
	}

	buffer = read_class_file(path, &size);

	if ( ! buffer )
	{
		IIntuition->DisplayBeep(NULL);

		return( 0 );
	}

	end = buffer + size;
	count = count_class_records(buffer, end);
	key = NULL;
	imported = 0;

	if ( count > 0 )
	{
		classlist = IDOpus->LAllocRemember(&key, (count + 1) * sizeof(*classlist), MEMF_CLEAR);
		classtypeid = IDOpus->LAllocRemember(&key, count * sizeof(*classtypeid), MEMF_CLEAR);
		classrecog = IDOpus->LAllocRemember(&key, count * sizeof(*classrecog), MEMF_CLEAR);
		selected = IDOpus->LAllocRemember(&key, count, MEMF_CLEAR);

		if ( ( classlist ) && ( classtypeid ) && ( classrecog ) && ( selected ) )
		{
			cursor = buffer;

			for ( entry = 0; entry < count; entry++ )
			{
				if ( ! read_class_record(&cursor, end, &classlist[entry], &classrecog[entry]) )
				{
					break;
				}

				classtypeid[entry] = split_class_header(classlist[entry]);
			}

			if ( ( entry == count ) &&
			     ( dolistwindow(cfg_string[STR_SELECT_CLASSES_TO_IMPORT], 332, 72, classlist, DLVF_MULTI | DLVF_HIREC, selected, NULL) ) )
			{
				for ( entry = 0; entry < count; entry++ )
				{
					if ( selected[entry] )
					{
						if ( ! addfileclass(classlist[entry], classtypeid[entry], classrecog[entry]) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						imported = 1;
					}
				}
			}
		}
	}
	else if ( count < 0 )
	{
		IIntuition->DisplayBeep(NULL);
	}

	IDOpus->LFreeRemember(&key);
	IExec->FreeVec(buffer);

	return( imported );
}

static int write_class_text(BPTR out, const char *text, LONG length)
{
	if ( ( ! length ) || ( IDOS->Write(out, (STR)text, length) == length ) )
	{
		return( 1 );
	}

	if ( ! IDOS->IoErr() )
	{
		IDOS->SetIoErr(ERROR_DISK_FULL);
	}

	return( 0 );
}

static int write_classes(const char *path)
{
	struct fileclass *fclass;

	const char *recognition;
	LONG error;
	BPTR out;

	out = IDOS->Open(path, MODE_NEWFILE);

	if ( ! out )
	{
		return( 0 );
	}

	error = 0;

	for ( fclass = firstclass; fclass; fclass = fclass->next )
	{
		recognition = fclass->recognition ? (STR)fclass->recognition : "";

		if ( ( ! write_class_text(out, fclass->type, strlen(fclass->type)) ) ||
		     ( ( fclass->type[0] ) && ( fclass->typeid[0] ) &&
		       ( ( ! write_class_text(out, "\1", 1) ) ||
		         ( ! write_class_text(out, fclass->typeid, strlen(fclass->typeid)) ) ) ) ||
		     ( ! write_class_text(out, "", 1) ) ||
		     ( ! write_class_text(out, recognition, strlen(recognition) + 1) ) )
		{
			error = IDOS->IoErr();
			break;
		}
	}

	if ( ( ! IDOS->Close(out) ) && ( ! error ) )
	{
		error = IDOS->IoErr();

		if ( ! error )
		{
			error = ERROR_DISK_FULL;
		}
	}

	IDOS->SetIoErr(error);

	return( error == 0 );
}

int savefileclasses()
{
	char message[100];

	if ( ! classname[0] )
	{
		strlcpy(classname, "PROGDIR:S/DirectoryOpus.CLA", sizeof(classname));
	}

	while ( ! save_staged_file(classname, write_classes) )
	{
		snprintf(message, sizeof(message), cfg_string[STR_SAVE_FAILED], IDOS->IoErr());

		if ( ! request(message) )
		{
			return( 0 );
		}
	}

	return( 1 );
}

int addfileclass(STRPTR type, STRPTR typeid, STRPTR recog)
{
	struct fileclass *newclass;
	struct fileclass *fclass;
	struct fileclass *last;

	last = NULL;

	fclass = firstclass;
	while(fclass)
	{
		if(strncasecmp(fclass->type, type, sizeof(fclass->type)) >= 0)
		{
			break;
		}

		if(!fclass->next)
		{
			last = fclass;
		}

		fclass = fclass->next;
	}
	newclass = doAllocVec(sizeof(*newclass), MEMF_CLEAR);

	if ( ! newclass )
	{
		return( 0 );
	}

	newclass->recognition = (unsigned char *)getcopy(recog, -1, NULL);

	if ( ( recog ) && ( ! newclass->recognition ) )
	{
		IExec->FreeVec(newclass);

		return( 0 );
	}

	if(fclass)
	{
		if(fclass->last)
		{
			fclass->last->next = newclass;
			newclass->last = fclass->last;
		}
		else if(fclass == firstclass)
		{
			firstclass = newclass;
		}

		newclass->next = fclass;
		fclass->last = newclass;
	}
	else if(firstclass)
	{
		last->next = newclass;
		newclass->last = last;
	}
	else
	{
		firstclass = newclass;
	}

	strlcpy(newclass->type, type, sizeof(newclass->type));
	strlcpy(newclass->typeid, typeid, sizeof(newclass->typeid));
	return (1);
}

void freefileclasses()
{
	struct fileclass *newclass;
	struct fileclass *fclass;

	fclass = firstclass;
	while(fclass)
	{
		newclass = fclass->next;
		freestring((STR)fclass->recognition);
		IExec->FreeVec(fclass);
		fclass = newclass;
	}
	firstclass = NULL;
}

void removefileclass(struct fileclass *fclass)
{
	if(fclass->last)
	{
		fclass->last->next = fclass->next;
	}

	if(fclass->next)
	{
		fclass->next->last = fclass->last;
	}

	if(fclass == firstclass)
	{
		firstclass = fclass->next;
	}

	freestring((STR)fclass->recognition);
	IExec->FreeVec(fclass);
}

char **makeclasslist(struct DOpusRemember **key)
{
	struct fileclass *fclass;

	char **list;
	int count;
	int a;

	IDOpus->LFreeRemember(key);

	if(!firstclass)
	{
		return (NULL);
	}

	fclass = firstclass;

	for(count = 0; fclass; count++, fclass = fclass->next)
	{
		;
	}

	if(!(list = IDOpus->LAllocRemember(key, (count + 1) * 4, MEMF_CLEAR)))
	{
		return (NULL);
	}

	fclass = firstclass;
	for(a = 0; a < count; a++)
	{
		if((list[a] = IDOpus->LAllocRemember(key, 40, MEMF_CLEAR)))
		{
			strlcpy(list[a], fclass->type, 40);
		}

		fclass = fclass->next;
	}
	return (list);
}

int editfileclass(struct fileclass *fclass, int new)
{
	struct DOpusListView *view;
	struct DOpusRemember *key;
	struct Gadget *gad;

	USHORT gadgetid = CLASS_CANCEL;
	char *classlist[MAXFUNCS + 1];
	char *displist[MAXFUNCS + 1];
	char classtype[MAXFUNCS];
	unsigned char c;
	char *templist;
	char temptype;
	int waitbits;
	ULONG oldsec;
	ULONG oldmic;
	char buf[16];
	int selitem;
	ULONG class;
	USHORT code;
	USHORT qual;
	int remapp;
	int char_w;
	int lasta;
	ULONG sec;
	ULONG mic;
	int temp;
	int old;
	int off;
	int mx;
	int my;
	int a;
	int b;
	int x;
	int y;

	lasta = -1;
	remapp = 0;
	key = NULL;

	displist[0] = IDOpus->LAllocRemember(&key, MAXFUNCS * 80, MEMF_CLEAR);

	if ( ! displist[0] )
	{
		IDOpus->LFreeRemember(&key);
		IIntuition->DisplayBeep(NULL);

		return( 0 );
	}

	for ( a = 1; a < MAXFUNCS; a++ )
	{
		displist[a] = displist[a - 1] + 80;
	}

	displist[MAXFUNCS] = NULL;
	memset(classlist, 0, sizeof(classlist));
	memset(classtype, 0, sizeof(classtype));

	if ( ! makeeditclasslist(fclass, classlist, classtype) )
	{
		freefunclist(classlist);
		IDOpus->LFreeRemember(&key);
		IIntuition->DisplayBeep(NULL);

		return( 0 );
	}
	dispclasslist(classlist, classtype, displist);

	namesinfo.MaxChars = 32;
	strlcpy(edit_namebuf, fclass->type, sizeof(edit_namebuf));
	strlcpy(edit_typeidbuf, fclass->typeid, sizeof(edit_typeidbuf));
	edit_funcbuf[0] = 0;
	edit_pathbuf[0] = 0;
	editclassgadgets[4].Flags &= ~GFLG_SELECTED;

	IDOpus->AddGadgetBorders(&key, &editclassgadgets[2], 4, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	IDOpus->AddGadgetBorders(&key, &editclassgadgets[6], 3, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	IDOpus->AddGadgetBorders(&key, &editclassgadgets[10], 1, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);
	IDOpus->AddGadgetBorders(&key, &editclassgadgets[12], 2, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen);

	IGraphics->SetAPen(rp, screen_pens[1].pen);
	IDOpus->AddGadgets(Window, editclassgadgets, editclassgads, 14, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen, 1);
	doglassimage(&editclassgadgets[6]);
	doglassimage(&editclassgadgets[8]);
	IDOpus->Do3DBox(rp, x_off + 37, y_off + 140, 116, 12, screen_pens[config->gadgetbotcol].pen, screen_pens[config->gadgettopcol].pen);

	fileview_buf = NULL;
	fileview_size = fileview_lines = fileview_topline = 0;
	fileview_oldtop = fileview_offset = fileview_position = -1;
	fileview_type = 1;
	char_w = rp->Font->tf_XSize;
	draw_file_view();

	showclassop(0);
	seteditclassgads(0);
	setuplist(&editclasslist, 7, 88);
	editclasslist.topitem = 0;
	editclasslist.itemselected = -1;
	editclasslist.items = displist;
	if ( ! IDOpus->AddListView(&editclasslist, 1) )
	{
		IIntuition->RemoveGList(Window, editclassgadgets, 14);
		freefunclist(classlist);
		IDOpus->LFreeRemember(&key);
		IIntuition->DisplayBeep(NULL);

		return( 0 );
	}

	initsidegads(editfuncgads, 0, 0);
	IIntuition->ClearMenuStrip(Window);
	Window->Flags |= WFLG_RMBTRAP;
	selitem = -1;

	if(new)
	{
		IDOpus->ActivateStrGad(&editclassgadgets[0], Window);
	}

	oldsec = oldmic = 0;

	if(!appobject)
	{
		add_appobject(0);
		remapp = 1;
	}

	waitbits = 1 << Window->UserPort->mp_SigBit;

	if(appobject)
	{
		waitbits |= 1 << appport->mp_SigBit;
	}

	for(;;)
	{
		if(appobject)
		{
			while((appmsg = (struct AppMessage *)IExec->GetMsg(appport)))
			{
				IIntuition->ActivateWindow(Window);
				if(appmsg->am_ID == MY_APPOBJECT && appmsg->am_NumArgs > 0 && (*appmsg->am_ArgList[0].wa_Name))
				{
					IDOS->NameFromLock(appmsg->am_ArgList[0].wa_Lock, edit_pathbuf, 256);
					IDOS->AddPart(edit_pathbuf, appmsg->am_ArgList[0].wa_Name, 256);
					IDOpus->RefreshStrGad(&editclassgadgets[9], Window);
					load_file_view();
				}
				IExec->ReplyMsg((struct Message *)appmsg);
			}
		}
		while((IMsg = getintuimsg()))
		{
			if((view = IDOpus->ListViewIDCMP(&editclasslist, IMsg)) == (struct DOpusListView *)-1)
			{
				class = IMsg->Class;
				code = IMsg->Code;
				qual = IMsg->Qualifier;
				mx = IMsg->MouseX;
				my = IMsg->MouseY;
				sec = IMsg->Seconds;
				mic = IMsg->Micros;
				if(class == IDCMP_GADGETUP || class == IDCMP_GADGETDOWN)
				{
					gad = (struct Gadget *)IMsg->IAddress;
					gadgetid = gad->GadgetID;
				}
				IExec->ReplyMsg((struct Message *)IMsg);
				switch (class)
				{
				case IDCMP_MOUSEBUTTONS:
					if(code != SELECTDOWN || mx < x_off + 11 || mx > x_off + 505 || my < y_off + 21 || my > y_off + 68)
					{
						break;
					}

					if(oldsec && IIntuition->DoubleClick(oldsec, oldmic, sec, mic))
					{
						off = 1;
					}
					else
					{
						off = 0;
					}

					oldsec = sec;
					oldmic = mic;
					for(;;)
					{
						if(my > y_off + 20 && my < y_off + 69)
						{

							x = ((mx - x_off - 11) / char_w) - 10;

							if(x < 0)
							{
								x = 0;
							}

							if(x < 36)
							{
								if((x % 9) == 8)
								{
									--x;
								}

								a = x / 9;
								x = (a * 4) + ((x % 9) / 2);
							}
							else if(x > 35)
							{
								x -= 36;

								if(x > 15)
								{
									x = 15;
								}
							}

							y = ((my - y_off - 21) / 8) + fileview_topline;

							if(y < fileview_topline)
							{
								y = fileview_topline;
							}

							if(off)
							{
								a = (y * 16) + x;
								if(a == fileview_position)
								{
									old = fileview_offset;

									if((fileview_offset = a) < 0 || fileview_offset >= fileview_size)
									{
										fileview_offset = -1;
									}

									a = 0;
									b = 1;
								}
								else
								{
									a = -1;
									off = 0;
								}
							}
							else
							{
								old = fileview_position;

								if((fileview_position = (y * 16) + x) < 0 || fileview_position >= fileview_size)
								{
									fileview_position = -1;
								}

								a = fileview_position;
								b = 0;

								if(fileview_offset > fileview_position)
								{
									show_view_number(-1, 1);
								}
								else if(fileview_offset > -1)
								{
									show_view_number(fileview_position - fileview_offset, 1);
								}
							}
							if(a > -1 && a != old)
							{
								fileview_oldtop = -1;
								show_file_view();
								show_view_number(a, b);
							}
						}
						if(off)
						{
							break;
						}

						class = 0;
						while((IMsg = getintuimsg()))
						{
							if(IMsg->Class == IDCMP_MOUSEMOVE || IMsg->Class == IDCMP_MOUSEBUTTONS)
							{
								class = IMsg->Class;
							}

							code = IMsg->Code;
							IExec->ReplyMsg((struct Message *)IMsg);

							if(class == IDCMP_MOUSEBUTTONS && code == SELECTUP)
							{
								break;
							}
						}
						if(class == IDCMP_MOUSEBUTTONS && code == SELECTUP)
						{
							break;
						}

						mx = Window->MouseX;
						my = Window->MouseY;
						if(my < y_off + 21)
						{
							my = y_off + 21;
							if(fileview_topline > 0)
							{
								--fileview_topline;
								fileview_oldtop = fileview_position = -1;
								show_file_view();
								IDOpus->FixSliderPot(Window, &editclassgadgets[11], fileview_topline, fileview_lines, 6, 1);
							}
						}
						else if(my > y_off + 68)
						{
							my = y_off + 68;
							if(fileview_topline < fileview_lines - 6)
							{
								++fileview_topline;
								fileview_oldtop = fileview_position = -1;
								show_file_view();
								IDOpus->FixSliderPot(Window, &editclassgadgets[11], fileview_topline, fileview_lines, 6, 1);
							}
						}
						else if(class != IDCMP_MOUSEMOVE)
						{
							IExec->Wait(1 << Window->UserPort->mp_SigBit);
						}
					}
					break;

				case IDCMP_RAWKEY:
					switch (code)
					{
					case CURSORUP:
						if(fileview_position > 15)
						{
							cursor_fileview(-16);
						}

						break;
					case CURSORDOWN:
						if(fileview_position < fileview_size - 16)
						{
							cursor_fileview(16);
						}

						break;
					case CURSORLEFT:
						if(fileview_position)
						{
							cursor_fileview(-1);
						}

						break;
					case CURSORRIGHT:
						if(fileview_position < fileview_size - 1)
						{
							cursor_fileview(1);
						}

						break;
					default:
						{
							buf[0] = 0;
							IDOpus->RawkeyToStr(code, qual, NULL, buf, 10);
							c = IUtility->ToLower(buf[0]);

							if(c == getkeyshortcut(cfg_string[STR_EDITCLASS_FILECLASS]))
							{
								IDOpus->ActivateStrGad(&editclassgadgets[0], Window);
							}
							else if(c == getkeyshortcut(cfg_string[STR_EDITCLASS_CLASSID]))
							{
								IDOpus->ActivateStrGad(&editclassgadgets[1], Window);
							}
							else if(c == getkeyshortcut(cfg_string[STR_EDITCLASS_FILEVIEWER]))
							{
								goto getfileview;
							}
						}
					}
					break;

				case IDCMP_GADGETDOWN:
					switch (gadgetid)
					{
					case CLASS_VIEWUP:
					case CLASS_VIEWDOWN:
					case CLASS_VIEWSLIDER:
						temp = 0;
						for(;;)
						{
							if(gadgetid == CLASS_VIEWUP)
							{
								if(fileview_topline == 0)
								{
									break;
								}

								--fileview_topline;
							}
							else if(gadgetid == CLASS_VIEWDOWN)
							{
								if(fileview_topline >= fileview_lines - 6)
								{
									break;
								}

								++fileview_topline;
							}
							else
							{
								fileview_topline = IDOpus->GetSliderPos(&editclassgadgets[11], fileview_lines, 6);
							}
							if(fileview_topline != fileview_oldtop)
							{
								show_file_view();
							}

							if(gadgetid != CLASS_VIEWSLIDER)
							{
								IDOpus->FixSliderPot(Window, &editclassgadgets[11], fileview_topline, fileview_lines, 6, 1);

								if(!temp++)
								{
									IDOS->Delay(10);
								}
							}
							while((IMsg = getintuimsg()))
							{
								class = IMsg->Class;
								code = IMsg->Code;
								IExec->ReplyMsg((struct Message *)IMsg);

								if(class == IDCMP_MOUSEBUTTONS && code == SELECTUP)
								{
									class = IDCMP_GADGETUP;
								}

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
						IDOpus->ShowSlider(Window, &editclassgadgets[11]);
						break;
					}
					break;

				case IDCMP_GADGETUP:
					switch (gadgetid)
					{
					case CLASS_OKAY:
						if ( ( selitem >= 0 ) && ( ! endclassedit(selitem, classlist, classtype, displist) ) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						selitem = -1;
						seteditclassgads(0);

						if ( ! makeclassrecog(fclass, classlist, classtype) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						strlcpy(fclass->type, edit_namebuf, sizeof(fclass->type));
						strlcpy(fclass->typeid, edit_typeidbuf, sizeof(fclass->typeid));
					case CLASS_CANCEL:
						if(editclassgadgets[3].Flags & GFLG_DISABLED)
						{
							seteditclassgads(1);
						}

						IDOpus->RemoveListView(&editclasslist, 1);
						IIntuition->RemoveGList(Window, editclassgadgets, 14);
						IDOpus->LFreeRemember(&key);
						freefunclist(classlist);
						free_file_view();
						Window->Flags &= ~WFLG_RMBTRAP;
						IDOpus->FSSetMenuStrip(Window, &projectmenu);

						if(remapp)
						{
							rem_appobject(0);
						}

						return ((gadgetid == CLASS_OKAY));

					case CLASS_OPERATION:
						checkclassswap();
						if((a = funcrequester(FREQ_FILETYPE, NULL, cfg_string[STR_LIST_OF_FILETYPE_COMMANDS], 0)))
						{
							classtype[selitem] = a;
							showclassop(classtype[selitem]);
							IDOpus->ActivateStrGad(&editclassgadgets[7], Window);
						}
						break;

					case CLASS_DELETE:
						edit_funcbuf[0] = 0;
						classtype[selitem] = 0;
					case CLASS_FUNC:
						lasta = -1;
					case CLASS_NEWENTRY:
						checkclassswap();
						a = -1;
						if(selitem > -1)
						{
							if(gadgetid == CLASS_NEWENTRY && !edit_funcbuf[0])
							{
								IDOpus->ActivateStrGad(&editclassgadgets[7], Window);
								break;
							}
							editclasslist.itemselected = -1;

							if(!edit_funcbuf[0])
							{
								lasta = -1;
							}

							if ( ! endclassedit(selitem, classlist, classtype, displist) )
							{
								IIntuition->DisplayBeep(NULL);
								break;
							}

							if(lasta == -1)
							{
								a = selitem;
							}
							else
							{
								a = lasta + 1;
							}

							selitem = -1;
						}
						if(gadgetid == CLASS_NEWENTRY)
						{
							if(editclasslist.count >= MAXFUNCS)
							{
								break;
							}

							if(a > -1)
							{
								selitem = a;
							}
							else
							{
								selitem = editclasslist.count;
								seteditclassgads(1);
							}
							insertnewclass(classlist, classtype, selitem, displist, (STR)" ", 2);
							lasta = selitem;
						}
						else
						{
							seteditclassgads(0);
						}

						break;

					case CLASS_DUPLICATE:
						checkclassswap();
						if(editclasslist.count >= MAXFUNCS || !edit_funcbuf[0])
						{
							IDOpus->ActivateStrGad(&editclassgadgets[7], Window);
							break;
						}
						editclasslist.itemselected = -1;
						if ( ! endclassedit(selitem, classlist, classtype, displist) )
						{
							IIntuition->DisplayBeep(NULL);
							break;
						}

						a = selitem;
						selitem = editclasslist.count;
						insertnewclass(classlist, classtype, selitem, displist, classlist[a], classtype[a]);
						break;

					case CLASS_FILEVIEWREQ:
					      getfileview:
						if(!(funcrequester(FREQ_GENERIC, edit_pathbuf, NULL, sizeof(edit_pathbuf))))
						{
							break;
						}

						IDOpus->RefreshStrGad(&editclassgadgets[9], Window);
					case CLASS_FILEVIEW:
						if(code != 0x9)
						{
							load_file_view();
						}

						break;
					case CLASS_HEXDEC:
						fileview_type = 1 - fileview_type;
						IDOpus->DoCycleGadget(&editclassgadgets[10], Window, fileview_types, fileview_type);
						show_view_number(fileview_position, 0);

						if(fileview_offset > fileview_position)
						{
							show_view_number(-1, 1);
						}
						else if(fileview_offset > -1)
						{
							show_view_number(fileview_position - fileview_offset, 1);
						}

						break;
					case CLASS_TYPE:
						IDOpus->ActivateStrGad(&editclassgadgets[1], Window);
						break;
					case CLASS_TYPEID:
						IDOpus->StrToUpper(edit_typeidbuf, edit_typeidbuf);
						IDOpus->RefreshStrGad(&editclassgadgets[1], Window);
						break;
					}
					break;
				}
			}
			else if ( view )
			{
				a = view->itemselected;

				if ( ( a < 0 ) || ( a >= editclasslist.count ) )
				{
					continue;
				}

				if ( selitem >= 0 )
				{
					old = ( ! edit_funcbuf[0] ) &&
					      ( classopvals[classtype[selitem] - 1] < FTYC_COMMANDOK );

					if ( ! endclassedit(selitem, classlist, classtype, displist) )
					{
						IIntuition->DisplayBeep(NULL);
						continue;
					}

					if ( ( old ) && ( a > selitem ) )
					{
						--a;
					}

					if ( ( editclassgadgets[4].Flags & GFLG_SELECTED ) && ( ! old ) )
					{
						checkclassswap();
						seteditclassgads(0);
						templist = classlist[selitem];
						classlist[selitem] = classlist[a];
						classlist[a] = templist;
						temptype = classtype[selitem];
						classtype[selitem] = classtype[a];
						classtype[a] = temptype;
						dispclasslist(classlist, classtype, displist);
						editclasslist.itemselected = -1;
						IDOpus->RefreshListView(&editclasslist, 1);
						selitem = -1;
						continue;
					}

					checkclassswap();
				}

				if ( ! classlist[a] )
				{
					seteditclassgads(0);
					selitem = -1;
					editclasslist.itemselected = -1;
					IDOpus->RefreshListView(&editclasslist, 1);
					continue;
				}

				seteditclassgads(1);
				selitem = a;
				editclasslist.itemselected = a;
				IDOpus->RefreshListView(&editclasslist, 1);
				strlcpy(edit_funcbuf, classlist[selitem], sizeof(edit_funcbuf));
				IDOpus->RefreshStrGad(&editclassgadgets[7], Window);
				showclassop(classtype[selitem]);
				IDOpus->ActivateStrGad(&editclassgadgets[7], Window);
			}
		}
		IExec->Wait(waitbits);
	}
}

static int makeeditclasslist(struct fileclass *fclass, STRPTR *classlist, STRPTR classtype)
{
	char operand[sizeof(edit_funcbuf)];
	const unsigned char *cursor;
	const unsigned char *start;
	size_t operation;
	size_t length;
	int opcode;
	int count;

	if ( ! fclass->recognition )
	{
		return( 1 );
	}

	cursor = fclass->recognition;
	count = 0;

	while ( *cursor )
	{
		opcode = *cursor++;

		if ( opcode == FTYC_ENDSECTION )
		{
			continue;
		}

		for ( operation = 0; operation < sizeof(classopvals) / sizeof(classopvals[0]); operation++ )
		{
			if ( classopvals[operation] == opcode )
			{
				break;
			}
		}

		if ( ( count == MAXFUNCS ) || ( operation == sizeof(classopvals) / sizeof(classopvals[0]) ) )
		{
			return( 0 );
		}

		if ( opcode < FTYC_COMMANDOK )
		{
			start = cursor;

			while ( ( *cursor ) && ( *cursor <= FTYC_ENDLIMIT ) )
			{
				++cursor;
			}

			length = cursor - start;

			if ( length >= sizeof(operand) )
			{
				return( 0 );
			}

			memcpy(operand, start, length);
			operand[length] = 0;
		}
		else
		{
			strlcpy(operand, " ", sizeof(operand));
		}

		classlist[count] = getcopy(operand, -1, NULL);

		if ( ! classlist[count] )
		{
			return( 0 );
		}

		classtype[count++] = operation + 1;
	}

	return( 1 );
}

void dispclasslist(STRPTR *classlist, STRPTR classtype, STRPTR *displist)
{
	char buf[80];
	char *ptr;
	int a;

	for(a = 0; a < MAXFUNCS; a++)
	{
		if(!classlist[a])
		{
			break;
		}

		strlcpy(buf, classopslist[classtype[a] - 1], sizeof(buf));
		ptr = strchr(buf, ' ');

		if ( ptr )
		{
			*ptr = 0;
		}

//		IDOpus->Str Combine(displist[a], buf, spacestring, 15);
		strlcpy(displist[a], buf, 15);
		strlcat(displist[a], spacestring, 15);

		if(classopvals[classtype[a] - 1] < FTYC_COMMANDOK)
		{
			strlcat(displist[a], classlist[a], 75);
		}
	}
	for(; a < MAXFUNCS; a++)
	{
		displist[a][0] = 0;
	}
}

void seteditclassgads(int on)
{
	int a;

	if(on)
	{
		for(a = 3; a < 6; a++)
		{
			IDOpus->EnableGadget(&editclassgadgets[a], rp, 4, 2);
		}

		IDOpus->EnableGadget(&editclassgadgets[6], rp, 4, 2);
		IDOpus->EnableGadget(&editclassgadgets[7], rp, 0, 0);
	}
	else
	{
		for(a = 3; a < 6; a++)
		{
			IDOpus->DisableGadget(&editclassgadgets[a], rp, 4, 2);
		}

		IDOpus->DisableGadget(&editclassgadgets[6], rp, 4, 2);
		IDOpus->DisableGadget(&editclassgadgets[7], rp, 0, 0);
	}
}

void removeclassentry(STRPTR *classlist, STRPTR classtype, int entry)
{
	if(entry < MAXFUNCS - 1)
	{
		IExec->CopyMem(&classlist[entry + 1], &classlist[entry], (MAXFUNCS - 1 - entry) * 4);
		IExec->CopyMem(&classtype[entry + 1], &classtype[entry], (MAXFUNCS - 1 - entry));
	}
	classlist[MAXFUNCS - 1] = NULL;
}

void insertnewclass(STRPTR *classlist, STRPTR classtype, int entry, STRPTR *displist, STRPTR string, int type)
{
	char *templist[MAXFUNCS];
	char temptype[MAXFUNCS];
	int a;

	a = MAXFUNCS - entry - 1;
	IExec->CopyMem(&classlist[entry], templist, a * 4);
	IExec->CopyMem(templist, &classlist[entry + 1], a * 4);
	classlist[entry] = getcopy(string, -1, NULL);
	IExec->CopyMem(&classtype[entry], temptype, a);
	IExec->CopyMem(temptype, &classtype[entry + 1], a);
	classtype[entry] = type;
	dispclasslist(classlist, classtype, displist);

	if(entry < editclasslist.topitem || entry >= editclasslist.topitem + editclasslist.lines)
	{
		editclasslist.topitem = entry;
	}

	editclasslist.itemselected = entry;
	IDOpus->RefreshListView(&editclasslist, 1);

	if(string[0] == ' ' && string[1] == 0)
	{
		edit_funcbuf[0] = 0;
	}
	else
	{
		strlcpy(edit_funcbuf, string, sizeof(edit_funcbuf));
	}

	IDOpus->RefreshStrGad(&editclassgadgets[7], Window);
	showclassop(type);
	IDOpus->ActivateStrGad(&editclassgadgets[7], Window);
}

static int endclassedit(int item, STRPTR *classlist, STRPTR classtype, STRPTR *displist)
{
	int needs_operand;
	char *updated;

	needs_operand = ( classtype[item] < 1 ) || ( classopvals[classtype[item] - 1] < FTYC_COMMANDOK );

	if ( ( needs_operand ) && ( ! edit_funcbuf[0] ) )
	{
		freestring(classlist[item]);
		removeclassentry(classlist, classtype, item);
	}
	else
	{
		updated = getcopy(needs_operand ? edit_funcbuf : (STR)" ", -1, NULL);

		if ( ! updated )
		{
			return( 0 );
		}

		freestring(classlist[item]);
		classlist[item] = updated;
	}

	dispclasslist(classlist, classtype, displist);
	IDOpus->RefreshListView(&editclasslist, 1);
	edit_funcbuf[0] = 0;
	IDOpus->RefreshStrGad(&editclassgadgets[7], Window);
	showclassop(0);

	return( 1 );
}

static int makeclassrecog(struct fileclass *fclass, STRPTR *classlist, STRPTR classtype)
{
	unsigned char *recognition;
	unsigned char *cursor;
	size_t length;
	size_t size;
	int opcode;
	int count;
	int entry;

	size = 1;

	for ( count = 0; ( count < MAXFUNCS ) && ( classlist[count] ); count++ )
	{
		size += strlen(classlist[count]) + 2;
	}

	recognition = NULL;

	if ( count )
	{
		recognition = doAllocVec(size, MEMF_ANY);

		if ( ! recognition )
		{
			return( 0 );
		}

		cursor = recognition;

		for ( entry = 0; entry < count; entry++ )
		{
			opcode = classopvals[classtype[entry] - 1];
			*cursor++ = opcode;

			if ( opcode < FTYC_COMMANDOK )
			{
				length = strlen(classlist[entry]);
				memcpy(cursor, classlist[entry], length);
				cursor += length;

				if ( ( entry + 1 == count ) || ( classopvals[classtype[entry + 1] - 1] < FTYC_COMMANDOK ) )
				{
					*cursor++ = FTYC_ENDSECTION;
				}
			}
		}

		*cursor = 0;
	}

	freestring((STR)fclass->recognition);
	fclass->recognition = recognition;

	return( 1 );
}

void checkclassswap()
{
	if(editclassgadgets[4].Flags & GFLG_SELECTED)
	{
		editclassgadgets[4].Flags &= ~GFLG_SELECTED;
		select_gadget(&editclassgadgets[4], 0);
	}
}

void showclassop(int op)
{
	char str[80];
	char *ptr;
	int x;
	int a;

	IGraphics->SetAPen(rp, screen_pens[0].pen);
	IGraphics->RectFill(rp, x_off + 37, y_off + 140, x_off + 152, y_off + 151);
	IGraphics->SetAPen(rp, screen_pens[1].pen);

	if(op < 1)
	{
		ptr = (STR)"----";
	}
	else
	{
		strlcpy(str, classopslist[op - 1], sizeof(str));
		ptr = strchr(str, ' ');

		if ( ptr )
		{
			*ptr = 0;
		}

		ptr = str;
	}
	a = strlen(ptr);
	x = ((116 - (a * 8)) / 2) + x_off + 37;
	IGraphics->Move(rp, x, y_off + 148);
	IGraphics->Text(rp, ptr, a);
}

struct fileclass *getfileclasslist(int type)
{
	struct DOpusRemember *key;
	struct fileclass *fclass;

	int a;

	key = NULL;
	fclass = NULL;

	fileclasslist = makeclasslist(&key);
	if((a = funcrequester(FREQ_FILECLASS, NULL, fileclasstype[type], 0)))
	{
		fclass = firstclass;

		while((--a) && fclass && fclass->next)
		{
			fclass = fclass->next;
		}
	}
	IDOpus->LFreeRemember(&key);
	return (fclass);
}

void draw_file_view()
{
	int a;

	IGraphics->SetAPen(rp, screen_pens[0].pen);
	IGraphics->RectFill(rp, x_off + 7, y_off + 21, x_off + 511, y_off + 68);
	do3dbox(x_off + 7, y_off + 21, 505, 48);
	IDOpus->Do3DBox(rp, x_off + 534, y_off + 31, 91, 12, screen_pens[config->gadgetbotcol].pen, screen_pens[config->gadgettopcol].pen);
	IDOpus->Do3DBox(rp, x_off + 534, y_off + 57, 91, 12, screen_pens[config->gadgetbotcol].pen, screen_pens[config->gadgettopcol].pen);
	IGraphics->SetAPen(rp, screen_pens[1].pen);
	IDOpus->UScoreText(rp, cfg_string[STR_POSITION], x_off + 535, y_off + 27, -1);
	IDOpus->UScoreText(rp, cfg_string[STR_OFFSET], x_off + 535, y_off + 53, -1);

	for(a = 0; a < 2; a++)
	{
		IDOpus->DoArrow(rp, editclassgadgets[12 + a].LeftEdge + 2, editclassgadgets[12 + a].TopEdge + 1, 12, 6, screen_pens[1].pen, screen_pens[0].pen, a);
	}

	fix_slider(&editclassgadgets[11]);
	IDOpus->FixSliderBody(Window, &editclassgadgets[11], fileview_lines, 6, 0);
	IDOpus->FixSliderPot(Window, &editclassgadgets[11], fileview_topline, fileview_lines, 6, 0);
	IDOpus->ShowSlider(Window, &editclassgadgets[11]);
	IDOpus->DoCycleGadget(&editclassgadgets[10], Window, fileview_types, fileview_type);
}

void free_file_view()
{
	int a;

	if(fileview_buf)
	{
		IExec->FreeVec(fileview_buf);
		fileview_buf = NULL;
	}
	fileview_size = fileview_lines = fileview_topline = 0;
	fileview_oldtop = fileview_offset = fileview_position = -1;

	for(a = 0; a < 2; a++)
	{
		show_view_number(-1, a);
	}
}

void load_file_view()
{
	int reported_size;
	LONG actual_size;
	BPTR file;

	free_file_view();
	busy();

	if ( ( IDOpus->CheckExist(edit_pathbuf, &reported_size) < 0 ) && ( reported_size >= 0 ) )
	{
		file = IDOS->Open(edit_pathbuf, MODE_OLDFILE);

		if ( file )
		{
			if ( reported_size > 4096 )
			{
				reported_size = 4096;
			}

			fileview_buf = doAllocVec(reported_size ? (reported_size + 15) & ~15 : 16, MEMF_CLEAR);

			if ( fileview_buf )
			{
				actual_size = IDOS->Read(file, fileview_buf, reported_size);

				if ( actual_size >= 0 )
				{
					fileview_size = actual_size;
					fileview_lines = (fileview_size + 15) / 16;
				}
				else
				{
					free_file_view();
				}
			}

			IDOS->Close(file);
		}
	}

	draw_file_view();

	if ( ! fileview_buf )
	{
		IIntuition->DisplayBeep(NULL);
		file_view_text(cfg_string[STR_FILE_NOT_FOUND], 0);
	}
	else
	{
		show_file_view();
	}

	unbusy();
}

void file_view_text(STRPTR txt, int line)
{
	int len;

	IGraphics->SetAPen(rp, screen_pens[1].pen);
	IGraphics->SetBPen(rp, screen_pens[0].pen);
	IGraphics->Move(rp, x_off + 9, y_off + 27 + (line * 8));

	if(txt)
	{
		IGraphics->Text(rp, txt, (len = strlen(txt)));
	}
	else
	{
		len = 0;
	}

	if(len < 62)
	{
		IGraphics->Text(rp, spacestring, 62 - len);
	}
}

void show_file_view(void)
{
	char buf2[30];
	char buf[80];
	int bottom;
	int scroll;
	int char_w;
	int line;
	int off;
	int old;
	int top;
	int aox;
	int apx;
	int ox;
	int px;
	int a;
	int b;

	aox = 0;
	apx = 0;

	top = 0;
	bottom = 5;
	scroll = 0;
	if(fileview_oldtop > -1)
	{
		if((a = fileview_topline - fileview_oldtop) > 0 && a < 6)
		{
			top = 6 - a;
			scroll = a * 8;
		}
		else if(a < 0 && a > -6)
		{
			bottom = -a - 1;
			scroll = a * 8;
		}
	}
	char_w = rp->Font->tf_XSize;
	IGraphics->SetDrMd(rp, JAM2);

	for(line = 0; line < 6; line++)
	{
		if(line >= top && line <= bottom)
		{
			if(scroll)
			{
				IGraphics->ScrollRaster(rp, 0, scroll, x_off + 7, y_off + 21, x_off + 511, y_off + 68);
				scroll = 0;
			}
			if(fileview_lines <= line + fileview_topline)
			{
				file_view_text(NULL, line);
			}
			else
			{
				off = (fileview_topline + line) * 16;
				snprintf(buf, sizeof(buf), "%08lx: ", (long)off);
				old = off;
				ox = px = -1;
				for(a = 0; a < 4; a++)
				{
					for ( b = 0; b < 4; b++, off++ )
					{
						if ( off < fileview_size )
						{
							snprintf(buf2, sizeof(buf2), "%02x", (unsigned int)fileview_buf[off]);
							strlcat(buf, buf2, sizeof(buf));
						}
						else
						{
							strlcat(buf, "  ", sizeof(buf));
						}
					}

					strlcat(buf, " ", sizeof(buf));
					if(px == -1 && fileview_position >= off - 4 && fileview_position < off)
					{
						apx = fileview_position - (off - 4);
						px = (a * 9) + (apx * 2);
						apx += (a * 4) + 36;
					}
					if(ox == -1 && fileview_offset >= off - 4 && fileview_offset < off)
					{
						aox = fileview_offset - (off - 4);
						ox = (a * 9) + (aox * 2);
						aox += (a * 4) + 36;
					}
				}
				off = old;
				for ( a = 0; a < 16; a++, off++ )
				{
					if ( off >= fileview_size )
					{
						buf[46 + a] = ' ';
					}
					else
					{
						buf[46 + a] = isprint(fileview_buf[off]) ? fileview_buf[off] : '.';
					}
				}
				buf[62] = 0;
				file_view_text(buf, line);
				if(px > -1 && px != ox)
				{
					IGraphics->SetDrMd(rp, COMPLEMENT);
					IGraphics->RectFill(rp, x_off + 9 + (10 + px) * char_w, y_off + 21 + (line * 8), x_off + 8 + (12 + px) * char_w, y_off + 28 + (line * 8));
					IGraphics->RectFill(rp, x_off + 9 + (10 + apx) * char_w, y_off + 21 + (line * 8), x_off + 8 + (11 + apx) * char_w, y_off + 28 + (line * 8));
					IGraphics->SetDrMd(rp, JAM2);
				}
				if(ox > -1)
				{
					IGraphics->SetAPen(rp, screen_pens[2].pen);
					snprintf(buf2, sizeof(buf2), "%02lx", (long)fileview_buf[fileview_offset]);
					IGraphics->Move(rp, x_off + 9 + (10 + ox) * char_w, y_off + 27 + (line * 8));
					IGraphics->Text(rp, buf2, 2);
					buf2[0] = (isprint(fileview_buf[fileview_offset]) ? fileview_buf[fileview_offset] : '.');
					IGraphics->Move(rp, x_off + 9 + (10 + aox) * char_w, y_off + 27 + (line * 8));
					IGraphics->Text(rp, buf2, 1);
					IGraphics->SetAPen(rp, screen_pens[1].pen);
				}
			}
		}
	}
	fileview_oldtop = fileview_topline;
}

void show_view_number(int num, int pos)
{
	char buf[20];
	int y;

	if(num < 0)
	{
		IGraphics->SetAPen(rp, screen_pens[0].pen);
		IGraphics->RectFill(rp, x_off + 534, y_off + 31 + (26 * pos), x_off + 624, y_off + 42 + (26 * pos));
		IGraphics->SetAPen(rp, screen_pens[1].pen);
	}
	else
	{
		y = y_off + 39 + (26 * pos);

		if(fileview_type == 0)
		{
			snprintf(buf, sizeof(buf), "$%08lx", (long)num);
		}
		else
		{
			snprintf(buf, sizeof(buf), "%09ld", (long)num);
		}

		IDOpus->UScoreText(rp, buf, x_off + 543, y, -1);
	}
}

void cursor_fileview(int delta)
{
	int ups;

	ups = 0;

	if ( ! fileview_size )
	{
		return;
	}

	fileview_position += delta;

	if(fileview_position < 0)
	{
		fileview_position = 0;
	}
	else if(fileview_position >= fileview_size)
	{
		fileview_position = fileview_size - 1;
	}

	if(fileview_position < (fileview_topline * 16))
	{
		fileview_oldtop = -1;
		while(fileview_position < (fileview_topline * 16))
		{
			if(!fileview_topline)
			{
				break;
			}

			--fileview_topline;
		}
		ups = 1;
	}
	else if(fileview_position >= ((fileview_topline + 6) * 16))
	{
		fileview_oldtop = -1;
		while(fileview_position >= ((fileview_topline + 6) * 16))
		{
			if(fileview_topline >= fileview_lines - 6)
			{
				break;
			}

			++fileview_topline;
		}
		ups = 1;
	}
	show_file_view();
	show_view_number(fileview_position, 0);

	if(fileview_offset > fileview_position)
	{
		show_view_number(-1, 1);
	}
	else if(fileview_offset > -1)
	{
		show_view_number(fileview_position - fileview_offset, 1);
	}

	if(ups)
	{
		IDOpus->FixSliderPot(Window, &editclassgadgets[11], fileview_topline, fileview_lines, 6, 1);
	}
}
