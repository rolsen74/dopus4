
/*
**
** Directory Opus 4
** Original GPL release version 4.12
** Copyright 1993-2000 Jonathan Potter
**
** This program is free software; you can redistribute it and/or
** modify it under the terms of the GNU General Public License
** as published by the Free Software Foundation; either version 2
** of the License, or (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
**
** All users of Directory Opus 4 distributed under the GPL may be entitled
** to upgrade to the latest versions of Directory Opus at a reduced price.
** Please see http://www.gpsoft.com.au for more information.
**
** The release of Directory Opus 4 under the GPL in NO WAY affects
** the existing commercial status of Directory Opus 5.
**
*/

// --

#include "GlobalData.h"

// --

void
makedir ( int rexx )
{
	struct ExamineData * data;

	char				 dirname[FILEBUF_SIZE];
	char				 new_directory[256];
	char				 icon_path[256];
	int					 addicon;
	BPTR				 lock;
	int					 win;
	int					 err;
	int					 a;

	data = NULL;

	win = data_active_window;
	if ( ( dopus_curwin[win]->directory[0] == 0 ) )
	{
		return;
	}
	dirname[0] = new_directory[0] = 0;
	addicon						  = 0;

	FOREVER
	{
		if ( rexx )
		{
			for ( a = 0; a < 256; a++ )
			{
				if ( ! rexx_args[0][a] || rexx_args[0][a] == '/' || rexx_args[0][a] == ':' )
				{
					break;
				}
			}
			if ( ( a < 256 ) && ( ! rexx_args[0][a] ) )
			{
				if ( ! ( isvalidwindow ( data_active_window ) ) )
				{
					return;
				}
				if ( ( strlcpy ( new_directory, str_pathbuffer[data_active_window], sizeof ( new_directory ) )
					   >= sizeof ( new_directory ) )
					 || ( ! IDOS->AddPart ( new_directory, rexx_args[0], sizeof ( new_directory ) ) ) )
				{
					doerror ( ERROR_LINE_TOO_LONG );

					return;
				}
				if ( rexx_args[1][0] && ( rexx_args[1][0] == '1' ) )
				{
					addicon = 1;
				}
			}
			else
			{
				if ( strlcpy ( new_directory, rexx_args[0], sizeof ( new_directory ) ) >= sizeof ( new_directory ) )
				{
					doerror ( ERROR_LINE_TOO_LONG );

					return;
				}

				win = -1;
			}
		}
		else if ( status_iconified )
		{
			if ( ! ( status_flags & STATUS_ISINBUTTONS )
				 || ( ! ( getdummypath ( new_directory, STR_ENTER_DIRECTORY_NAME, sizeof ( new_directory ) ) ) ) )
			{
				return;
			}
			win = -1;
		}
		else
		{
			if ( ! ( isvalidwindow ( data_active_window ) ) )
			{
				return;
			}
			if ( strlcpy ( new_directory, str_pathbuffer[data_active_window], sizeof ( new_directory ) )
				 >= sizeof ( new_directory ) )
			{
				doerror ( ERROR_LINE_TOO_LONG );

				return;
			}

			if ( ! ( whatsit ( globstring[STR_ENTER_DIRECTORY_NAME],
							   config->iconflags & ICONFLAG_MAKEDIRICON ? FILEBUF_SIZE - 7 : FILEBUF_SIZE - 2, dirname, NULL ) )
				 || ! dirname[0] )
			{
				myabort ();
				return;
			}
			for ( a = 0; dirname[a]; a++ )
			{
				if ( dirname[a] == '/' || dirname[a] == ':' )
				{
					dirname[a] = 0;
					break;
				}
			}
			if ( ! dirname[0] )
			{
				myabort ();
				return;
			}
			if ( ! IDOS->AddPart ( new_directory, dirname, sizeof ( new_directory ) ) )
			{
				doerror ( ERROR_LINE_TOO_LONG );

				return;
			}
		}

		if ( ! ( lock = IDOS->CreateDir ( new_directory ) ) )
		{
			doerror ( ( err = IDOS->IoErr () ) );
			if ( rexx
				 || ( a = checkerror ( globstring[STR_CREATING_DIRECTORY], (STR)IDOS->FilePart ( new_directory ), -err ) ) == 3 )
			{
				myabort ();
				return;
			}
			continue;
		}
		IDOS->UnLock ( lock );

		if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, new_directory, TAG_END ) ) )
		{
			if ( win > -1 )
			{
				addfile ( dopus_curwin[win], win, data->Name, -1, ENTRY_DIRECTORY, &data->Date, NULL, data->Protection,
						  ENTRY_DIRECTORY, TRUE, NULL, NULL, data->OwnerUID, data->OwnerGID );
				seename ( win );
				update_buffer_stamp ( win, 1 );
			}
			IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );
		}

		dostatustext ( globstring[STR_DIRECTORY_CREATED] );

		if ( ( config->iconflags & ICONFLAG_MAKEDIRICON ) || ( addicon ) )
		{
			if ( snprintf ( icon_path, sizeof ( icon_path ), "%s.info", new_directory ) >= (int)sizeof ( icon_path ) )
			{
				doerror ( ERROR_LINE_TOO_LONG );
			}
			else if ( ( iconwrite ( ICONTYPE_DRAWER, icon_path ) == 1 )
					  && ( data = IDOS->ExamineObjectTags ( EX_StringName, icon_path, TAG_END ) ) )
			{
				if ( win > -1 )
				{
					addfile ( dopus_curwin[win], win, data->Name, data->FileSize, ENTRY_FILE, &data->Date, data->Comment,
							  data->Protection, ENTRY_FILE, TRUE, NULL, NULL, data->OwnerUID, data->OwnerGID );
					seename ( win );
					update_buffer_stamp ( win, 1 );
				}

				IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );
			}
		}

		break;
	}
}

int
iconwrite ( int type, STR name )
{
	struct dopusfiletype * ftype;
	struct DiskObject *	   diskobj;

	char   sourcebuf[256];
	char *originalicon;
	char * defaulttool;
	char   namebuf[256];
	char * ptr;
	int	   suc;
	int	   err;

	if ( ! IIcon )
	{
		return ( 0 );
	}

	if ( strlcpy ( namebuf, name, sizeof ( namebuf ) ) >= sizeof ( namebuf ) )
	{
		doerror ( ERROR_LINE_TOO_LONG );

		return ( 0 );
	}

	ptr = isicon ( namebuf );

	if ( ptr )
	{
		*ptr = 0;
	}

	if ( type == ICONTYPE_DRAWER )
	{
		originalicon = config->drawericon;
	}
	else if ( type == ICONTYPE_TRASH )
	{
		originalicon = NULL;
	}
	else
	{
		ftype = checkfiletype ( namebuf, -2, 0 );

		if ( ( ftype ) && ( ftype->iconpath ) )
		{
			originalicon = ftype->iconpath;
		}
		else if ( type == ICONTYPE_TOOL )
		{
			originalicon = config->toolicon;
		}
		else
		{
			originalicon = config->projecticon;
		}
	}

	sourcebuf[0] = 0;

	if ( ( originalicon ) && ( originalicon[0] ) )
	{
		if ( snprintf ( sourcebuf, sizeof ( sourcebuf ), "%s%s", originalicon, isicon ( originalicon ) ? "" : ".info" )
			 >= (int)sizeof ( sourcebuf ) )
		{
			doerror ( ERROR_LINE_TOO_LONG );

			return ( 0 );
		}
	}

	for ( ;; )
	{
		if ( ( sourcebuf[0] ) && ( IDOpus->CheckExist ( sourcebuf, NULL ) < 0 ) )
		{
			if ( copyicon ( originalicon, namebuf, &err ) > 0 )
			{
				return ( 1 );
			}
		}
		else
		{
			diskobj = IIcon->GetDefDiskObject ( type + 2 );

			if ( diskobj )
			{
				defaulttool = diskobj->do_DefaultTool;

				if ( ( diskobj->do_Type == WBPROJECT ) && ( config->defaulttool[0] ) )
				{
					diskobj->do_DefaultTool = config->defaulttool;
				}

				suc						= IIcon->PutDiskObject ( namebuf, diskobj );
				err						= suc ? 0 : IDOS->IoErr ();
				diskobj->do_DefaultTool = defaulttool;
				IIcon->FreeDiskObject ( diskobj );
			}
			else
			{
				if ( type == ICONTYPE_PROJECT )
				{
					icontable[ICONTYPE_PROJECT]->do_DefaultTool = config->defaulttool;
				}

				suc = IIcon->PutDiskObject ( namebuf, icontable[type] );
				err = suc ? 0 : IDOS->IoErr ();
			}

			if ( suc )
			{
				return ( 1 );
			}
		}

		suc = checkerror ( globstring[STR_ADDING_ICON], (STR)IDOS->FilePart ( namebuf ), err );

		if ( suc == 3 )
		{
			return ( -1 );
		}

		if ( ( suc == 0 ) || ( suc == 2 ) )
		{
			return ( 0 );
		}
	}
}

int
copyicon ( STR srce, STR dest, int * err )
{
	struct DiskObject * diskobj;

	char buf[256];
	char *suffix;
	int	 suc;

	if ( strlcpy ( buf, srce, sizeof ( buf ) ) >= sizeof ( buf ) )
	{
		*err = ERROR_LINE_TOO_LONG;

		return ( 0 );
	}

	suffix = isicon ( buf );

	if ( suffix )
	{
		*suffix = 0;
	}

	diskobj = IIcon->GetDiskObject ( buf );

	if ( ! diskobj )
	{
		*err = IDOS->IoErr ();

		if ( ! *err )
		{
			*err = ERROR_OBJECT_NOT_FOUND;
		}

		return ( 0 );
	}

	suc	 = IIcon->PutDiskObject ( dest, diskobj );
	*err = suc ? 0 : IDOS->IoErr ();
	IIcon->FreeDiskObject ( diskobj );

	return ( suc );
}

char *
isicon ( STR name )
{
	size_t length;

	length = strlen ( name );

	if ( ( length >= sizeof ( ".info" ) - 1 )
		 && ( IUtility->Stricmp ( name + length - ( sizeof ( ".info" ) - 1 ), ".info" ) == 0 ) )
	{
		return ( name + length - ( sizeof ( ".info" ) - 1 ) );
	}

	return ( NULL );
}

char *
getarexxpath ( int rexx, int win, int num, S32 argnum )
{
	char * ptr;
	PTR	   save;
	int	   a;
	int	   b;

	if ( ! rexx || ! rexx_argcount )
	{
		return ( str_pathbuffer[win] );
	}
	if ( ( strchr ( rexx_args[argnum], ':' ) || strchr ( rexx_args[argnum], '/' ) )
		 && ( a = IDOpus->CheckExist ( rexx_args[argnum], &b ) ) )
	{
		if ( ! num )
		{
			struct ExamineData * data;

			data = NULL;

			save					 = IDOS->SetProcWindow ( (PTR)-1L );
			dos_global_entry.subtype = 0;
			if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, rexx_args[argnum], TAG_END ) ) )
			{
				dos_global_entry.protection = data->Protection;
				dos_global_entry.comment	= dos_copy_comment;
				strlcpy ( dos_copy_comment, data->Comment, sizeof ( dos_copy_comment ) );
				dos_global_entry.dispstr = NULL;
				getprot ( dos_global_entry.protection, dos_global_entry.protbuf );
				IExec->CopyMem ( &data->Date, &dos_global_entry.date, sizeof ( struct DateStamp ) );
				seedate ( &dos_global_entry.date, dos_global_entry.datebuf, 1, sizeof ( dos_global_entry.datebuf ) );
				dos_global_entry.selected = 0;

				IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );
			}
			IDOS->SetProcWindow ( save );
			ptr = (STR)IDOS->FilePart ( rexx_args[argnum] );
			strlcpy ( dos_global_entry.name, ptr, sizeof ( dos_global_entry.name ) );
			if ( ptr > rexx_args[argnum] )
			{
				*ptr = 0;
				strlcpy ( rexx_pathbuffer[win], rexx_args[argnum], REXXARG_SIZE );
				IDOpus->TackOn ( rexx_pathbuffer[win], NULL, REXXARG_SIZE );
			}
			else
			{
				rexx_pathbuffer[win][argnum] = 0;
			}
			dos_global_entry.last = dos_global_entry.next = NULL;
			dos_global_entry.type						  = a;
			dos_global_entry.size						  = b;
			func_single_entry							  = &dos_global_entry;
			removeargstring ( argnum );
			return ( rexx_pathbuffer[win] );
		}
		else
		{
			strlcpy ( rexx_pathbuffer[win], rexx_args[argnum], REXXARG_SIZE );
			IDOpus->TackOn ( rexx_pathbuffer[win], NULL, REXXARG_SIZE );
			removeargstring ( argnum );
			return ( rexx_pathbuffer[win] );
		}
	}
	return ( str_pathbuffer[win] );
}

int
readfile ( STR name, STR * buf, S64 * size )
{
	S64	 filesize;
	BPTR in;
	int	 err;

	*buf  = NULL;
	*size = 0;
	in	  = IDOS->Open ( name, MODE_OLDFILE );

	if ( ! in )
	{
		return ( -1 );
	}

	filesize = IDOS->GetFileSize ( in );

	if ( ( filesize < 0 ) || ( filesize > 0x7fffffff ) )
	{
		err = filesize < 0 ? IDOS->IoErr () : ERROR_OBJECT_TOO_LARGE;
		IDOS->Close ( in );
		IDOS->SetIoErr ( err );

		return ( -1 );
	}

	*buf = doAllocVec ( filesize ? filesize : 1, MEMF_ANY );

	if ( ! *buf )
	{
		IDOS->Close ( in );
		IDOS->SetIoErr ( ERROR_NO_FREE_STORE );

		return ( -2 );
	}

	if ( ( filesize ) && ( IDOS->Read ( in, *buf, filesize ) != filesize ) )
	{
		err = IDOS->IoErr ();
		IDOS->Close ( in );
		IExec->FreeVec ( *buf );
		*buf = NULL;
		IDOS->SetIoErr ( err ? err : ERROR_OBJECT_WRONG_TYPE );

		return ( -1 );
	}

	IDOS->Close ( in );
	*size = filesize;

	return ( 0 );
}

int
getnewprot ( int old, int new, int mask )
{
	int val;
	int a;

	if ( ! mask )
	{
		return ( new );
	}

	val = old & ( ~255 );
	for ( a = 0; a < 8; a++ )
	{
		if ( mask & ( 1 << a ) )
		{
			if ( old & ( 1 << a ) )
			{
				val |= ( 1 << a );
			}
		}
		else if ( new & ( 1 << a ) )
		{
			val |= ( 1 << a );
		}
	}
	return ( val );
}

int
dateformat ( int flag )
{
	int a;

	for ( a = 0; a < 4; a++ )
	{
		if ( flag & ( 1 << a ) )
		{
			return ( a );
		}
	}
	return ( a );
}

int
checkscreenmode ( U32 mode )
{
	struct DimensionInfo * dimension;

	DisplayInfoHandle *	   handle;
	char				   buf[256];
	int					   flags;
	int					   minw;
	int					   defw;

	if ( mode == MODE_WORKBENCHUSE || mode == MODE_WORKBENCHCLONE || mode == MODE_PUBLICSCREEN )
	{
		return ( mode );
	}

	if ( ! ( handle = IGraphics->FindDisplayInfo ( mode ) )
		 || ! ( IGraphics->GetDisplayInfoData ( handle, buf, 256, DTAG_DISP, 0 ) )
		 || ( (struct DisplayInfo *)buf )->NotAvailable )
	{
		return ( MODE_WORKBENCHCLONE );
	}

	flags = ( (struct DisplayInfo *)buf )->PropertyFlags;

	if ( flags & DIPF_IS_DUALPF || flags & DIPF_IS_PF2PRI || flags & DIPF_IS_HAM
		 || ! ( IGraphics->GetDisplayInfoData ( handle, buf, 256, DTAG_DIMS, 0 ) ) )
	{
		return ( MODE_WORKBENCHCLONE );
	}

	dimension = (struct DimensionInfo *)buf;

	if ( mode & HIRES_KEY || mode & HIRESLACE_KEY )
	{
		minw = 640;
	}
	else
	{
		minw = dimension->Nominal.MaxX + 1;

		if ( minw < 160 )
		{
			minw *= 10;
		}
	}

	defw = ( dimension->Nominal.MaxX ) + 1;

	if ( ( minw < 640 || defw < 640 ) && dimension->MaxDepth >= 5 )
	{
		return ( MODE_WORKBENCHCLONE );
	}

	return ( mode );
}

void
doarrowgadgets ( struct Gadget * gad, S32 dir )
{
	int a;

	for ( a = 0; a < 2; a++ )
	{
		if ( ! gad )
		{
			break;
		}

		do3dbox ( main_rp, gad->LeftEdge + 2, gad->TopEdge + 1, gad->Width - 4, gad->Height - 2 );
		IDOpus->DoArrow ( main_rp, gad->LeftEdge + 2, gad->TopEdge + 1, gad->Width - 4, gad->Height - 2,
						  screen_pens[config->arrowfg].pen, screen_pens[config->arrowbg].pen, dir );
		gad = gad->NextGadget;
	}
}

void
makermbgad ( struct RMBGadget * rmbgad, struct Gadget * gad, int high )
{
	rmbgad->x = gad->LeftEdge;
	rmbgad->y = gad->TopEdge;
	rmbgad->w = gad->Width;
	rmbgad->h = gad->Height;
	if ( high && gad->GadgetRender )
	{
		rmbgad->flags |= RGF_ALTBORD;
		rmbgad->high_bord[0] = gad->GadgetRender;
		rmbgad->high_bord[1] = gad->SelectRender;
	}
	else
	{
		rmbgad->flags &= ~RGF_ALTBORD;
	}
}

void
dolittlegads ( struct Gadget * gad, STR txt, int num )
{
	struct TextFont * font;

	int				  a;
	int				  y;

	if ( status_iconified || ! Window )
	{
		return;
	}

	font = main_rp->Font;
	IGraphics->SetFont ( main_rp, scr_font[FONT_GENERAL] );
	for ( a = 0; a < num; a++ )
	{
		do3dbox ( main_rp, gad->LeftEdge + 2, gad->TopEdge + 1, gad->Width - 4, gad->Height - 2 );
		IGraphics->SetAPen ( main_rp, screen_pens[config->littlegadbg].pen );
		rectfill ( main_rp, gad->LeftEdge + 2, gad->TopEdge + 1, gad->Width - 4, gad->Height - 2 );
		IGraphics->SetAPen ( main_rp, screen_pens[config->littlegadfg].pen );
		IGraphics->SetBPen ( main_rp, screen_pens[config->littlegadbg].pen );
		y = gad->TopEdge + 1 + ( ( ( gad->Height - 2 ) - scr_font[FONT_GENERAL]->tf_YSize ) / 2 );

		if ( y < gad->TopEdge + 1 )
		{
			y = gad->TopEdge + 1;
		}

		y += scr_font[FONT_GENERAL]->tf_Baseline;
		IGraphics->Move ( main_rp, gad->LeftEdge + ( ( gad->Width - scr_font[FONT_GENERAL]->tf_XSize ) / 2 ), y );
		IGraphics->Text ( main_rp, &txt[a], 1 );
		IIntuition->RefreshGList ( gad, Window, NULL, 1 );

		if ( ! ( gad = gad->NextGadget ) )
		{
			break;
		}
	}
	IGraphics->SetFont ( main_rp, font );
}

void
rectfill ( struct RastPort * r, S32 x, S32 y, int w, int h )
{
	if ( w < 0 || h < 0 )
	{
		return;
	}

	IGraphics->RectFill ( r, x, y, x + w - 1, y + h - 1 );
}

int
isvalidwindow ( int win )
{
	if ( ( win < 0 ) || ( win >= 2 ) || ( ! dopus_curwin[win] ) || ( ! str_pathbuffer[win][0] ) )
	{
		return ( 0 );
	}

	if ( ( dopus_curwin[win]->firstentry ) && ( dopus_curwin[win]->firstentry->type == ENTRY_CUSTOM ) )
	{
		return ( 0 );
	}

	return ( 1 );
}
