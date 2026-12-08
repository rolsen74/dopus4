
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

int
checkisfont ( STR pathname, STR fontname, int fontname_size )
{
	char		 fontpath[256];
	unsigned int size;
	char		 *sizePart;
	char		 *digit;

	if ( ( fontname_size <= 0 ) || ( strlcpy ( fontpath, pathname, sizeof ( fontpath ) ) >= sizeof ( fontpath ) ) )
	{
		return ( FALSE );
	}

	sizePart = (STR)IDOS->FilePart ( fontpath );

	if ( ( ! sizePart ) || ( sizePart == fontpath ) || ( sizePart[-1] != '/' ) || ( ! *sizePart ) )
	{
		return ( FALSE );
	}

	size = 0;

	for ( digit = sizePart; *digit; digit++ )
	{
		if ( ! isdigit ( (unsigned char)*digit ) )
		{
			return ( FALSE );
		}

		size = size * 10 + *digit - '0';

		if ( size > UINT16_MAX )
		{
			return ( FALSE );
		}
	}

	if ( ! size )
	{
		return ( FALSE );
	}

	sizePart[-1] = 0;

	if ( ( strlcat ( fontpath, ".font", sizeof ( fontpath ) ) >= sizeof ( fontpath ) )
		 || ( IDOpus->CheckExist ( fontpath, NULL ) >= 0 ) )
	{
		return ( FALSE );
	}

	return ( strlcpy ( fontname, fontpath, fontname_size ) < (size_t)fontname_size );
}

int
showfont ( char * name, int size, int np UNUSED )
{
	struct RastPort * font_rp;
	struct TextAttr	  sfattr;
	struct TextFont * font;

	char fontbuf[256];
	int	 glyphWidth;
	int	 rowHeight;
	char *fontptr;
	int	 glyph;
	int	 base;
	int	 fred;
	int	 len;
	char a;
	int	 y;
	int	 t;

	if ( ( size <= 0 ) || ( size > UINT16_MAX ) )
	{
		return ( 0 );
	}

	memset ( &sfattr, 0, sizeof ( sfattr ) );
	sfattr.ta_Name	= name;
	sfattr.ta_YSize = size;
	font			= IDiskfont->OpenDiskFont ( &sfattr );

	if ( ! font )
	{
		doerror ( -1 );
		return ( 0 );
	}

	if ( MainScreen )
	{
		fontscreen = MainScreen;
	}
	else
	{
		fontscreen = IIntuition->LockPubScreen ( NULL );
	}

	if ( ! fontscreen )
	{
		IGraphics->CloseFont ( font );

		return ( 0 );
	}

	fontwindow = IIntuition->OpenWindowTags ( NULL, WA_CustomScreen, fontscreen, WA_Left, 128, WA_Top, 128, WA_Width, 1024,
											  WA_Height, 768, WA_Flags, WFLG_GIMMEZEROZERO | WFLG_ACTIVATE | WFLG_RMBTRAP,
											  WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_VANILLAKEY, TAG_END );
	if ( ! fontwindow )
	{
		IGraphics->CloseFont ( font );

		if ( fontscreen != MainScreen )
		{
			IIntuition->UnlockPubScreen ( NULL, fontscreen );
		}

		doerror ( -1 );
		return ( 0 );
	}

	base = font->tf_Baseline;

	IGraphics->SetRPAttrs ( font_rp = fontwindow->RPort, RPTAG_Font, font, RPTAG_APen, 1, RPTAG_DrMd, JAM1, TAG_END );

	y		  = base;
	rowHeight = font->tf_YSize > 0 ? font->tf_YSize : 1;
	glyph	  = font->tf_LoChar;
	len = t = 0;

	IGraphics->Move ( font_rp, 0, y );
	fontptr = fontbuf;

	for ( ;; )
	{
		a		   = (char)glyph;
		glyphWidth = IGraphics->TextLength ( font_rp, &a, 1 );

		if ( ( len + glyphWidth > fontwindow->GZZWidth ) || ( t > 254 ) )
		{
			IGraphics->Text ( font_rp, fontbuf, t );
			y += rowHeight;
			IGraphics->Move ( font_rp, 0, y );
			len = t = 0;
			fontptr = fontbuf;

			if ( y - base > fontwindow->GZZHeight )
			{
				break;
			}
		}
		len += glyphWidth;
		*( fontptr++ ) = a;
		++t;
		if ( ++glyph > font->tf_HiChar )
		{
			glyph = font->tf_LoChar;
		}
	}

	IIntuition->ActivateWindow ( fontwindow );

	fred = WaitForMouseClick ( fontwindow );

	cleanup_fontdisplay ();
	IGraphics->CloseFont ( font );

	if ( fontscreen != MainScreen )
	{
		IIntuition->UnlockPubScreen ( NULL, fontscreen );
	}

	return ( ( fred == 0 ) ? 1 : -1 );
}

/*
int setupfontdisplay(int depth, U16 *coltab)
{
	struct DimensionInfo dims;
	struct RastPort *font_rp;

	font_scr.Width = ((struct GfxBase *)(IGraphics->Data.LibBase))->NormalDisplayColumns;
	font_scr.Height = STDSCREENHEIGHT;
	font_scr.Depth = depth;
	{
		font_scr.Extension[0].ti_Data = IGraphics->BestModeID(BIDTAG_DesiredWidth, font_scr.Width, BIDTAG_DesiredHeight,
font_scr.Height, BIDTAG_Depth, font_scr.Depth, BIDTAG_MonitorID, IGraphics->GetVPModeID(&Window->WScreen->ViewPort) &
MONITOR_ID_MASK, TAG_END); if(font_scr.Extension[0].ti_Data == INVALID_ID) font_scr.Extension[0].ti_Data = HIRES_KEY;
		if(IGraphics->GetDisplayInfoData(NULL, (U8 *) & dims, sizeof(struct DimensionInfo), DTAG_DIMS,
font_scr.Extension[0].ti_Data))
		{
			font_scr.Width = dims.Nominal.MaxX - dims.Nominal.MinX + 1;
			font_scr.Height = dims.Nominal.MaxY - dims.Nominal.MinY + 1;
		}
	}
	if(!(fontscreen = IIntuition->OpenScreenTags(NULL, SA_LikeWorkbench, TRUE, TAG_DONE)))
		return (0);
	font_win.Width = fontscreen->Width;
	font_win.Height = fontscreen->Height;
	font_win.Screen = fontscreen;
	if(!(fontwindow = IIntuition->OpenWindow(&font_win)))
	{
		IIntuition->CloseScreen(fontscreen);
		return (0);
	}
	font_rp = fontwindow->RPort;
	if(coltab)
	{
		int a, num;

		num = 1 << depth;
		for(a = 0; a < num; a++)
		{
			coltab[a] = IGraphics->GetRGB4(fontscreen->ViewPort.ColorMap, a);
		}
	}
	IGraphics->LoadRGB4(&fontscreen->ViewPort, nullpalette, 1 << depth);
	return (1);
}
*/

void
cleanup_fontdisplay ( void )
{
	if ( Window )
	{
		IIntuition->ScreenToFront ( Window->WScreen );
	}

	if ( fontwindow )
	{
		IIntuition->CloseWindow ( fontwindow );
		fontwindow = NULL;
	}
	if ( Window )
	{
		IIntuition->ActivateWindow ( Window );
	}
}

void
readhelp ( char * file )
{
	if ( file )
	{
		doreadhelp ( file );
	}

	if ( dopus_firsthelp )
	{
		screen_gadgets[SCRGAD_TINYHELP].Flags &= ~GFLG_DISABLED;
	}
	else
	{
		screen_gadgets[SCRGAD_TINYHELP].Flags |= GFLG_DISABLED;
	}

	if ( Window && config->generalscreenflags & SCR_GENERAL_TINYGADS )
	{
		dolittlegads ( &screen_gadgets[SCRGAD_TINYHELP], &globstring[STR_TINY_BUTTONS][4], 1 );
	}
}

void
doreadhelp ( char * file )
{
	struct Help *record;
	struct Help **tail;

	size_t messageSize;
	size_t lookupSize;
	char *messageEnd;
	char *lookupEnd;
	char * helpbuf;
	char *cursor;
	S64	   helpsize;
	char *end;

	freehelp ();

	if ( ( ! file[0] ) || ( readfile ( file, &helpbuf, &helpsize ) ) )
	{
		return;
	}

	tail   = &dopus_firsthelp;
	cursor = helpbuf;
	end	   = helpbuf + helpsize;

	while ( cursor < end )
	{
		cursor = memchr ( cursor, '*', end - cursor );

		if ( ! cursor )
		{
			break;
		}

		++cursor;
		lookupEnd = memchr ( cursor, '\n', end - cursor );

		if ( ! lookupEnd )
		{
			break;
		}

		messageEnd = memchr ( lookupEnd + 1, '^', end - lookupEnd - 1 );

		if ( ! messageEnd )
		{
			break;
		}

		lookupSize	= lookupEnd - cursor;
		messageSize = messageEnd - lookupEnd - 1;

		if ( ( lookupSize > 9999 ) || ( messageSize > 9999 ) || ( memchr ( cursor, 0, lookupSize ) )
			 || ( memchr ( lookupEnd + 1, 0, messageSize ) ) )
		{
			cursor = messageEnd + 1;
			continue;
		}

		record = IExec->AllocPooled ( help_memory_pool, sizeof ( *record ) );

		if ( ! record )
		{
			break;
		}

		record->lookup	= IExec->AllocPooled ( help_memory_pool, lookupSize + 1 );
		record->message = IExec->AllocPooled ( help_memory_pool, messageSize + 1 );

		if ( ( ! record->lookup ) || ( ! record->message ) )
		{
			if ( record->lookup )
			{
				IExec->FreePooled ( help_memory_pool, record->lookup, lookupSize + 1 );
			}

			if ( record->message )
			{
				IExec->FreePooled ( help_memory_pool, record->message, messageSize + 1 );
			}

			IExec->FreePooled ( help_memory_pool, record, sizeof ( *record ) );
			break;
		}

		memcpy ( record->lookup, cursor, lookupSize );
		record->lookup[lookupSize] = 0;
		memcpy ( record->message, lookupEnd + 1, messageSize );
		record->message[messageSize] = 0;
		record->next				 = NULL;
		*tail						 = record;
		tail						 = &record->next;
		cursor						 = messageEnd + 1;
	}

	IExec->FreeVec ( helpbuf );
}

STR helpcontext[] = { "Main",
					  "About",
					  "AddCustEntry",
					  "AddCustHandler",
					  "AddFile",
					  "AddIcon",
					  "Alarm",
					  "All",
					  "AnsiRead",
					  "ARexx",
					  "Assign",
					  "Beep",
					  "BufferList",
					  "Busy",
					  "ButtonIconify",
					  "CD",
					  "CheckAbort",
					  "CheckFit",
					  "ClearBuffers",
					  "ClearSizes",
					  "ClearWin",
					  "Clone",
					  "Comment",
					  "Configure",
					  "Copy",
					  "CopyAs",
					  "CopyWindow",
					  "DateStamp",
					  "Defaults",
					  "Delete",
					  "DirTree",
					  "DiskInfo",
					  "DisplayDir",
					  "DOpusToBack",
					  "DOpusToFront",
					  "Encrypt",
					  "ErrorHelp",
					  "Execute",
					  "Extract",
					  "FileInfo",
					  "FinishSection",
					  "GetAll",
					  "GetDevices",
					  "GetDirs",
					  "GetEntry",
					  "GetFileType",
					  "GetFiles",
					  "GetNextSelected",
					  "GetSelectedAll",
					  "GetSelectedDirs",
					  "GetSelectedFiles",
					  "GetSizes",
					  "GetString",
					  "HexRead",
					  "Hunt",
					  "Iconify",
					  "IconInfo",
					  "LastSaved",
					  "LoadConfig",
					  "LoopPlay",
					  "LoopPlay8svx",
					  "MakeDir",
					  "Modify",
					  "Move",
					  "MoveAs",
					  "NewCLI",
					  "NextDrives",
					  "None",
					  "notify",
					  "OtherWindow",
					  "Parent",
					  "ParentList",
					  "PatternMatch",
					  "Play",
					  "Play8svx",
					  "Print",
					  "PrintDir",
					  "Protect",
					  "Query",
					  "Quit",
					  "Read",
					  "Redraw",
					  "Relabel",
					  "Remember",
					  "RemoveEntry",
					  "RemoveFile",
					  "Rename",
					  "Request",
					  "Rescan",
					  "Reselect",
					  "Restore",
					  "Root",
					  "Run",
					  "SaveConfig",
					  "ScanDir",
					  "ScrollH",
					  "ScrollToShow",
					  "ScrollV",
					  "Search",
					  "Select",
					  "SelectEntry",
					  "SelectFile",
					  "SetVar",
					  "SetWinTitle",
					  "Show",
					  "SmartRead",
					  "Status",
					  "SwapWindow",
					  "Toggle",
					  "TopText",
					  "Uniconify",
					  "User1",
					  "Verify",
					  "Version",
					  NULL };

char *
getAGnode ( char * buf, char * func, S32 bufsize )
{
	int i;

	if ( bufsize <= 0 )
	{
		return ( buf );
	}

	for ( i = 0; ( i < bufsize - 1 ) && ( func[i] ) && ( func[i] != ' ' ); i++ )
	{
		buf[i] = func[i];
	}
	buf[i] = 0;

	for ( i = 0; helpcontext[i]; i++ )
	{
		if ( stricmp ( buf, helpcontext[i] ) == 0 )
		{
			break;
		}
	}

	if ( helpcontext[i] == NULL )
	{
		strlcpy ( buf, "Main", bufsize );
	}

	return buf;
}

void
dohelp ( char * name, char * func, int key, int qual, char * defmsg )
{
	if ( dopus_firsthelp )
	{
		struct Help * help;

		char buf1[40];
		char buf2[30];
		char *		  msg;
		char *buf;
		int			  s1;
		int			  s;

		msg = NULL;
		buf = NULL;
		help = dopus_firsthelp;
		s = 0;

		while ( help )
		{
			if ( help->lookup )
			{
				if ( help->lookup[0] == '*' && func )
				{
					if ( strcmp ( help->lookup, func ) == 0 )
					{
						msg = help->message;
						break;
					}
				}
				else if ( name )
				{
					if ( strcmp ( help->lookup, name ) == 0 )
					{
						msg = help->message;
						break;
					}
				}
			}
			help = help->next;
		}
		if ( ! msg )
		{
			msg = ( defmsg ? defmsg : globstring[STR_HELP_NOT_AVAILABLE] );
		}

		if ( key > 0 )
		{
			IDOpus->RawkeyToStr ( key, qual, buf2, NULL, 30 );
			strlcpy ( buf1, globstring[STR_KEY], sizeof ( buf1 ) );
			strlcat ( buf1, buf2, sizeof ( buf1 ) );
			strlcat ( buf1, "\n\n", sizeof ( buf1 ) );
			s1 = strlen ( buf1 );
			s  = strlen ( msg ) + 1;
			if ( ( buf = doAllocVec ( s + s1, MEMF_CLEAR ) ) )
			{
				IExec->CopyMem ( buf1, buf, s1 );
				IExec->CopyMem ( msg, &buf[s1], s );
				s += s1;
				msg = buf;
			}
		}
		simplerequest ( TDRIMAGE_INFO, msg, globstring[STR_CONTINUE], NULL );

		if ( buf )
		{
			IExec->FreeVec ( buf );
		}
	}
	else if ( IAmigaGuide && func )
	{
		struct NewAmigaGuide nag = { 0 };

		AMIGAGUIDECONTEXT	 agc;
		char				 guide[256];
		char				 buf[32];

		if ( ! get_data_file ( guide, "guide", 1 ) )
		{
			simplerequest ( TDRIMAGE_INFO, defmsg ? defmsg : globstring[STR_HELP_NOT_AVAILABLE], globstring[STR_CONTINUE],
							NULL );
			unbusy ();

			return;
		}

		nag.nag_Name	= guide;
		nag.nag_Screen	= Window ? Window->WScreen : NULL;
		nag.nag_Flags	= 0;
		nag.nag_Context = (PTR)helpcontext; //(PTR ) eliminates warning
		nag.nag_Node	= getAGnode ( buf, func[0] == '*' ? func + 1 : func, sizeof ( buf ) );

		if ( ( agc = IAmigaGuide->OpenAmigaGuide ( &nag, NULL ) ) )
		{
			IAmigaGuide->CloseAmigaGuide ( agc );
		}
		else
		{
			simplerequest ( TDRIMAGE_INFO, defmsg ? defmsg : globstring[STR_HELP_NOT_AVAILABLE], globstring[STR_CONTINUE],
							NULL );
		}
	}
	unbusy ();
	return;
}

void
checkstringgads ( int a )
{
	--a;
	checkdir ( str_pathbuffer[a], &path_strgadget[a] );
	strlcpy ( dopus_curwin[a]->directory, str_pathbuffer[a], sizeof ( dopus_curwin[0]->directory ) );
}

void
setdirsize ( struct Directory * dir, S64 byte, int win )
{
	if ( status_iconified || win == -1 )
	{
		return;
	}

	if ( dir->size > 0 )
	{
		dopus_curwin[win]->bytestot -= dir->size;

		if ( dir->selected )
		{
			dopus_curwin[win]->bytessel -= dir->size;
		}
	}
	if ( byte < -1 )
	{
		byte = -1;
	}

	dir->size = byte;
	if ( dir->size != -1 )
	{
		dopus_curwin[win]->bytestot += byte;

		if ( dir->selected )
		{
			dopus_curwin[win]->bytessel += byte;
		}
	}
}
