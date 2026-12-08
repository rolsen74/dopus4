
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
makereselect ( struct DirWindowPars * winpar, int win )
{
	struct Directory * dir;
	struct Directory * top;

	U32 selected;
	U32 offset;
	int num;

	if ( winpar->reselection_list )
	{
		IExec->FreeVec ( winpar->reselection_list );
		winpar->reselection_list = NULL;
	}

	if ( ( win < 0 ) || ( win > 1 )
		 || ( ( dopus_curwin[win]->firstentry ) && ( dopus_curwin[win]->firstentry->type == ENTRY_CUSTOM ) ) )
	{
		return;
	}

	winpar->reselection_dir = dopus_curwin[win];
	winpar->reselection_win = win;
	selected				= 0;
	num						= 0;
	top						= NULL;

	for ( dir = winpar->reselection_dir->firstentry; dir; dir = dir->next, ++num )
	{
		if ( dir->selected )
		{
			++selected;
		}

		if ( num == dopus_curwin[win]->offset )
		{
			top = dir;
		}
	}

	if ( selected >= UINT32_MAX / FILEBUF_SIZE )
	{
		return;
	}

	winpar->reselection_size = ( selected + 1 ) * FILEBUF_SIZE;
	winpar->reselection_list = doAllocVec ( winpar->reselection_size, MEMF_CLEAR );

	if ( ! winpar->reselection_list )
	{
		return;
	}

	offset = 0;

	for ( dir = winpar->reselection_dir->firstentry; ( dir ) && ( selected > 0 ); dir = dir->next )
	{
		if ( dir->selected )
		{
			strlcpy ( &winpar->reselection_list[offset], dir->name, FILEBUF_SIZE );
			offset += FILEBUF_SIZE;
			--selected;
		}
	}

	if ( top )
	{
		strlcpy ( winpar->top_name, top->name, sizeof ( winpar->top_name ) );
	}
	else
	{
		winpar->top_name[0] = 0;
	}

	winpar->offset	= dopus_curwin[win]->offset;
	winpar->hoffset = dopus_curwin[win]->hoffset;
}

void
doreselect ( struct DirWindowPars * winpar, int moveold )
{
	struct Directory * dir;

	int				   num;
	int				   top;

	num = 0;
	top = -1;

	if ( winpar->reselection_list && winpar->reselection_dir == dopus_curwin[winpar->reselection_win] )
	{
		dir = dopus_curwin[winpar->reselection_win]->firstentry;
		while ( dir )
		{
			if ( dir->selected )
			{
				dir->selected = 0;
				updateselectinfo ( dir, winpar->reselection_win, 0 );
			}
			if ( top == -1 && winpar->top_name[0] && ( strcmp ( dir->name, winpar->top_name ) ) == 0 )
			{
				top = num;
			}

			++num;
			dir = dir->next;
		}
		for ( U32 a = 0; a < winpar->reselection_size; a += FILEBUF_SIZE )
		{
			if ( winpar->reselection_list[a] )
			{
				dir = dopus_curwin[winpar->reselection_win]->firstentry;
				while ( dir )
				{
					if ( strcmp ( &winpar->reselection_list[a], dir->name ) == 0 )
					{
						dir->selected = 1;
						updateselectinfo ( dir, winpar->reselection_win, 0 );
						break;
					}
					dir = dir->next;
				}
			}
		}
		if ( ! moveold )
		{
			if ( top < 0 )
			{
				top = winpar->offset;
			}

			dopus_curwin[winpar->reselection_win]->offset  = top;
			dopus_curwin[winpar->reselection_win]->hoffset = winpar->hoffset;
		}
		refreshwindow ( winpar->reselection_win, 1 );
		doselinfo ( winpar->reselection_win );
	}
}

void
shutthingsdown ( int louise )
{
	remclock ();

	IDOS->SetProcWindow ( windowptr_save );
	if ( ! status_iconified && status_publicscreen && Window )
	{
		if ( MainScreen )
		{
			config->scr_winx = Window->LeftEdge;
			config->scr_winy = Window->TopEdge;
		}
		else
		{
			config->wbwinx = Window->LeftEdge;
			config->wbwiny = Window->TopEdge;
		}
	}
	if ( louise < 1 )
	{
		closedisplay ();
	}
}

void
setupwindreq ( struct Window * wind )
{
	IGraphics->SetFont ( wind->RPort, scr_font[FONT_GENERAL] );
	IGraphics->SetAPen ( wind->RPort, screen_pens[config->requestbg].pen );
	IGraphics->RectFill ( wind->RPort, wind->BorderLeft + 2, wind->BorderTop + 1, wind->Width - wind->BorderRight - 3,
						  wind->Height - wind->BorderBottom - 2 );

	if ( ! ( wind->Flags & WFLG_DRAGBAR ) )
	{
		do3dbox ( wind->RPort, 2, 1, wind->Width - 4, wind->Height - 2 );
	}

	SetDrawModes ( wind->RPort, config->requestfg, config->requestbg, JAM2 );
}

void
hilite_req_gadget ( struct Window * win, U16 gadid )
{
	struct Gadget * gad;

	gad = win->FirstGadget;
	while ( gad )
	{
		if ( gad->GadgetID == gadid && gad->GadgetType == GTYP_BOOLGADGET )
		{
			IDOpus->SelectGadget ( win, gad );
			return;
		}
		gad = gad->NextGadget;
	}
}

int
simplerequest ( U32 image, STR txt, ... )
{
	struct EasyStruct easy = { sizeof ( struct EasyStruct ), ( ESF_EVENSIZE | ESF_SCREEN ), NULL, NULL, NULL, MainScreen, NULL };

	char   gadgets[1024] = {
		0,
	};
	char * cancelgad;
	char * gads[11];
	char * gad;
	//	int rets[10], r = 1, rnum = 0;
	va_list			  ap;
	int gnum;
	int a;
	int i;

	cancelgad = NULL;
	gnum = 0;

	va_start ( ap, txt );
	for ( a = 0; a < 10; a++ )
	{
		if ( ! ( gad = (STR)va_arg ( ap, STR ) ) )
		{
			break;
		}
		if ( a == 1 )
		{
			cancelgad = gad;
		}
		else
		{
			if ( gad[0] != '\n' )
			{
				gads[gnum++] = gad;
				//				rets[rnum++] = r++;
			}
		}
	}
	va_end ( ap );

	gads[gnum] = NULL;
	a		   = gnum + 1;

	for ( ; a < 11; a++ )
	{
		gads[a] = NULL;
	}

	if ( cancelgad )
	{
		snprintf ( gadgets, sizeof ( gadgets ), "%s", gads[0] );
		for ( i = 1; gads[i] != NULL; i++ )
		{
			if ( gads[i] )
			{
				strlcat ( gadgets, "|", sizeof ( gadgets ) );
				strlcat ( gadgets, gads[i], sizeof ( gadgets ) );
			}
		}
		strlcat ( gadgets, "|", sizeof ( gadgets ) );
		strlcat ( gadgets, cancelgad, sizeof ( gadgets ) );
	}
	else
	{
		snprintf ( gadgets, sizeof ( gadgets ), "%s", gads[0] );
		for ( i = 1; gads[i] != NULL; i++ )
		{
			if ( gads[i] )
			{
				strlcat ( gadgets, "|", sizeof ( gadgets ) );
				strlcat ( gadgets, gads[i], sizeof ( gadgets ) );
			}
		}
	}

	return ( IDOS->TimedDosRequesterTags ( TDR_Timeout, 0, TDR_EasyStruct, &easy, TDR_TitleString,
										   globstring[STR_DIRECTORY_OPUS_REQUEST], TDR_ImageType, image, // TDRIMAGE number
										   TDR_GadgetString, gadgets, TDR_FormatString, "%s", TDR_Arg1, txt, TAG_DONE ) );
}

int
whatsit ( char * txt, int max, char * buffer, char * skiptxt )
{
	struct DOpusSimpleRequest request;

	char *					  gads[4];
	int						  rets[3];
	int						  a;

	a = 1;

	request.strbuf = buffer;
	request.strlen = max;
	request.flags  = 0;

	gads[0] = globstring[STR_OKAY];
	rets[0] = 1;

	if ( skiptxt == (STR)-1 )
	{
		request.flags = SRF_GLASS | SRF_DIRGLASS;
	}
	else if ( skiptxt == (STR)-2 )
	{
		request.flags = SRF_GLASS;
	}
	else if ( skiptxt )
	{
		rets[1]	  = 2;
		gads[a++] = skiptxt;
	}
	rets[a]	  = 0;
	gads[a++] = globstring[STR_CANCEL];

	for ( ; a < 4; a++ )
	{
		gads[a] = NULL;
	}

	return ( dorequest ( &request, txt, gads, rets, NULL ) );
}

int
dorequest ( struct DOpusSimpleRequest * request, char * txt, char ** gads, int * rets, struct Window * window )
{
	struct StringExtend extend;
	struct Window *		win;

	int a;

	win = NULL;
	memset ( &extend, 0, sizeof ( extend ) );

	request->text = txt;
	request->gads = gads;
	request->rets = rets;

	if ( window )
	{
		win			  = window;
		request->font = window->RPort->Font;
	}
	else if ( reqoverride )
	{
		request->font = scr_font[FONT_GENERAL];
		request->hi	  = 2;
		request->lo	  = 1;
		request->fg	  = 1;
		request->bg	  = 0;
		win			  = reqoverride;
	}
	else
	{
		if ( ! status_iconified || status_flags & STATUS_ISINBUTTONS )
		{
			win = Window;
		}

		if ( win )
		{
			request->hi = screen_pens[config->gadgettopcol].pen;
			request->lo = screen_pens[config->gadgetbotcol].pen;
			request->fg = screen_pens[config->requestfg].pen;
			request->bg = screen_pens[config->requestbg].pen;
		}
		else
		{
			request->hi = -1;
			request->lo = -1;
			request->fg = -1;
			request->bg = -1;
		}
		request->font = scr_font[FONT_REQUEST];
	}
	if ( config->generalscreenflags & SCR_GENERAL_REQDRAG )
	{
		request->flags |= SRF_BORDERS;
		request->title = globstring[STR_DIRECTORY_OPUS_REQUEST];
	}
	else
	{
		request->flags &= ~SRF_BORDERS;
	}

	request->flags |= SRF_RECESSHI | SRF_EXTEND;
	request->value = (int)&extend;
	fix_stringex ( &extend );

	a = IDOpus->DoSimpleRequest ( win, request );
	return ( ( ( a == 65535 ) ? 1 : a ) );
}

int
checkfiletypefunc ( char * name, int fn )
{
	struct dopusfiletype * type;
	struct dopusfuncpar	   par;

	if ( ( type = checkfiletype ( name, fn, 1 ) ) )
	{
		char title[256];

		par.which = type->which[fn];
		par.stack = type->stack[fn];
		par.key = par.qual = 0;
		par.pri			   = type->pri[fn];
		par.delay		   = type->delay[fn];

		if ( type->actionstring[fn][0] )
		{
			do_title_string ( type->actionstring[fn], title, 0, (STR)IDOS->FilePart ( name ), sizeof ( title ) );
			dostatustext ( title );
		}
		else
		{
			title[0] = 0;
		}

		dofunctionstring ( type->function[fn], (STR)IDOS->FilePart ( name ), title, &par );
		return ( 1 );
	}
	return ( 0 );
}

struct dopusfiletype *
checkfiletype ( char * fullname, int ftype, int funconly )
{
	struct ExamineData *   exadat;
	struct dopusfiletype * type;

	BPTR				   file;

	if ( ( exadat = IDOS->ExamineObjectTags ( EX_StringName, fullname, TAG_END ) ) )
	{
		if ( ( file = IDOS->Open ( fullname, MODE_OLDFILE ) ) )
		{
			type = dopus_firsttype;
			while ( type )
			{
				if ( status_haveaborted )
				{
					break;
				}
				if ( ftype == -2 )
				{
					if ( type->iconpath && type->recognition && ( dochecktype ( type, fullname, file, exadat ) ) )
					{
						break;
					}
				}
				else
				{
					if ( ! funconly || ( type->function[ftype] && type->function[ftype][0] ) )
					{
						if ( type->recognition && dochecktype ( type, fullname, file, exadat )
							 && ( ftype == -1 || ( type->function[ftype] && type->function[ftype][0] ) ) )
						{
							break;
						}
					}
				}
				type = type->next;
			}
			IDOS->Close ( file );
		}
		else
		{
			type = NULL;
		}
		IDOS->FreeDosObject ( DOS_EXAMINEDATA, exadat );
	}
	else
	{
		type = NULL;
	}

	return ( type );
}

int
dochecktype ( struct dopusfiletype * type, char * name UNUSED, int file, struct ExamineData * exadat )
{
	struct DateStamp ds1;
	struct DateStamp ds2;

	char			 buf2[1024];
	char			 buf[514];
	int				 operation;
	char *			 recog;
	int				 prot[2];
	int				 gotone;
	S64				 oldpos;
	S64				 offset;
	char *			 end;
	int				 tprot;
	int				 fail;
	int				 test;
	int				 len;
	int				 equ;
	S64				 val;
	int				 a;
	int				 b;
	int				 c;
	int				 d;

	fail = 0;
	gotone = 0;

	len = strlen ( ( recog = type->recognition ) ) + 1;
	b = operation = 0;

	IDOS->ChangeFilePosition ( file, 0, OFFSET_BEGINNING );
	for ( a = 0; a < len; a++ )
	{
		if ( ! operation )
		{
			if ( recog[a] > 0 && recog[a] < FTYC_COMMANDOK )
			{
				operation = recog[a];
			}
		}
		else if ( b == 511 || (unsigned char)recog[a] > FTYC_ENDLIMIT || ! recog[a] )
		{
			buf[b] = 0;
			fail   = 0;
			test   = 1;
			switch ( operation )
			{
				case FTYC_MATCH:
				case FTYC_MATCHI:
					if ( ! ( checktypechars ( file, buf, ( operation == FTYC_MATCHI ) ? 1 : 0 ) ) )
					{
						fail = 1;
					}
					break;
				case FTYC_MATCHNAME:
					if ( ( IDOS->ParsePatternNoCase ( buf, buf2, sizeof ( buf2 ) ) < 0 )
						 || ( ! IDOS->MatchPatternNoCase ( buf2, exadat->Name ) ) )
					{
						fail = 1;
					}

					break;
				case FTYC_MATCHBITS:
					getprotselvals ( buf, prot );
					tprot = ( ( ~exadat->Protection ) & 15 ) + ( exadat->Protection & ~15 );

					if ( ! ( ( tprot & prot[0] ) == prot[0] && ( ( tprot & ~prot[0] ) & prot[1] ) == 0 ) )
					{
						fail = 1;
					}

					break;
				case FTYC_MATCHCOMMENT:
					if ( ( ! exadat->Comment ) || ( IDOS->ParsePatternNoCase ( buf, buf2, sizeof ( buf2 ) ) < 0 )
						 || ( ! IDOS->MatchPatternNoCase ( buf2, exadat->Comment ) ) )
					{
						fail = 1;
					}

					break;
				case FTYC_MATCHSIZE:
					d	= strlen ( buf );
					val = -1;
					equ = 2;
					for ( c = 0; c < d; c++ )
					{
						if ( equ == 2 && ! ( isspace ( buf[c] ) ) )
						{
							if ( buf[c] == '<' )
							{
								equ = -1;
							}
							else if ( buf[c] == '=' )
							{
								equ = 0;
							}
							else if ( buf[c] == '>' )
							{
								equ = 1;
							}
							else
							{
								fail = 1;
								break;
							}
						}
						else if ( equ != 2 && ( isdigit ( buf[c] ) ) )
						{
							errno = 0;
							val	  = strtoll ( &buf[c], &end, 10 );

							while ( isspace ( (unsigned char)*end ) )
							{
								++end;
							}

							if ( ( errno == ERANGE ) || ( *end ) )
							{
								val = -1;
							}
							break;
						}
					}
					if ( ( val < 0 ) || ( equ == 2 ) )
					{
						fail = 1;
					}
					else
					{
						if ( equ == -1 && exadat->FileSize >= val )
						{
							fail = 1;
						}
						else if ( equ == 0 && exadat->FileSize != val )
						{
							fail = 1;
						}
						else if ( equ == 1 && exadat->FileSize <= val )
						{
							fail = 1;
						}
					}
					break;
				case FTYC_MATCHDATE:
				{
					if ( ( ! getseldatestamps ( buf, &ds1, &ds2 ) ) || ( IDOS->CompareDates ( &exadat->Date, &ds1 ) < 0 )
						 || ( IDOS->CompareDates ( &ds2, &exadat->Date ) < 0 ) )
					{
						fail = 1;
					}

					break;
				}

				case FTYC_MOVETO:
				case FTYC_MOVE:
				{
					test  = 0;
					errno = 0;

					if ( buf[0] == '$' )
					{
						offset = strtoll ( buf + 1, &end, 16 );
						if ( end == buf + 1 )
						{
							fail = 1;
						}
					}
					else
					{
						offset = strtoll ( buf, &end, 10 );
						if ( end == buf )
						{
							fail = 1;
						}
					}

					while ( isspace ( (unsigned char)*end ) )
					{
						++end;
					}

					if ( ( fail ) || ( errno == ERANGE ) || ( *end ) || ( ( operation == FTYC_MOVETO ) && ( offset < -1 ) ) )
					{
						fail = 1;
					}
					else if ( operation == FTYC_MOVE )
					{
						fail = IDOS->ChangeFilePosition ( file, offset, OFFSET_CURRENT ) == -1;
					}
					else if ( offset == -1 )
					{
						fail = IDOS->ChangeFilePosition ( file, 0, OFFSET_END ) == -1;
					}
					else
					{
						fail = IDOS->ChangeFilePosition ( file, offset, OFFSET_BEGINNING ) == -1;
					}

					break;
				}
				case FTYC_SEARCHFOR:
					oldpos = IDOS->GetFilePosition ( file );
					if ( ( val = typesearch ( file, buf, SEARCH_NOCASE | SEARCH_WILDCARD ) ) == -1 )
					{
						fail = 1;
						IDOS->ChangeFilePosition ( file, oldpos, OFFSET_BEGINNING );
					}
					else
					{
						IDOS->ChangeFilePosition ( file, val, OFFSET_BEGINNING );
					}
					break;
				default:
					test = 0;
					break;
			}
			if ( ! fail && test && (unsigned char)recog[a] == FTYC_OR )
			{
				gotone = 1;
			}
			else if ( fail )
			{
				while ( (unsigned char)recog[a] != FTYC_OR && (unsigned char)recog[a] != FTYC_AND && recog[a] )
				{
					++a;
				}
				if ( (unsigned char)recog[a] == FTYC_AND )
				{
					break;
				}
			}
			operation = b = 0;
		}
		else
		{
			buf[b++] = recog[a];
		}
	}
	if ( ! fail || gotone )
	{
		return ( 1 );
	}
	return ( 0 );
}

static int
hexbyte ( const char * text )
{
	unsigned char high;
	unsigned char low;

	high = (unsigned char)text[0];
	low	 = (unsigned char)text[1];

	if ( ( ! isxdigit ( high ) ) || ( ! isxdigit ( low ) ) )
	{
		return ( -1 );
	}

	high = isdigit ( high ) ? high - '0' : toupper ( high ) - 'A' + 10;
	low	 = isdigit ( low ) ? low - '0' : toupper ( low ) - 'A' + 10;

	return ( high * 16 + low );
}

int
checktypechars ( int file, char * match, int nocase )
{
	unsigned char matchbuf[256];
	int			  length;
	int			  count;
	int			  bit;
	int			  i;

	length = strlen ( match );
	count  = length;

	if ( match[0] == '$' )
	{
		if ( ( length - 1 ) % 2 )
		{
			return ( FALSE );
		}

		count = ( length - 1 ) / 2;
	}
	else if ( match[0] == '%' )
	{
		if ( ( length - 1 ) % 8 )
		{
			return ( FALSE );
		}

		count = ( length - 1 ) / 8;
	}

	if ( ( count <= 0 ) || ( count > (int)sizeof ( matchbuf ) ) || ( IDOS->Read ( file, matchbuf, count ) != count ) )
	{
		return ( FALSE );
	}

	if ( match[0] == '$' )
	{
		for ( i = 0; i < count; ++i )
		{
			if ( ( match[1 + i * 2] != '?' ) && ( hexbyte ( match + 1 + i * 2 ) != matchbuf[i] ) )
			{
				return ( FALSE );
			}
		}
	}
	else if ( match[0] == '%' )
	{
		for ( i = 0; i < length - 1; ++i )
		{
			bit = ( matchbuf[i / 8] >> ( i % 8 ) ) & 1;

			if ( ( match[1 + i] != '?' ) && ( match[1 + i] != '0' + bit ) )
			{
				return ( FALSE );
			}
		}
	}
	else
	{
		for ( i = 0; i < count; ++i )
		{
			if ( ( match[i] != '?' ) && ( (unsigned char)match[i] != matchbuf[i] )
				 && ( ( ! nocase ) || ( toupper ( (unsigned char)match[i] ) != toupper ( matchbuf[i] ) ) ) )
			{
				return ( FALSE );
			}
		}
	}

	return ( TRUE );
}

static int
scansearchbuffer ( char * buffer, int size, const char * pattern, int count, int flags, int start, BOOL atEnd,
				   struct SearchResult * result )
{
	unsigned char current;
	int			  candidateCount;
	int			  matched;
	int			  i;

	candidateCount = size - count + ( atEnd ? 1 : 0 );

	for ( i = start; i < candidateCount; ++i )
	{
		if ( status_haveaborted )
		{
			return ( -1 );
		}

		matched = 0;

		if ( ( ! ( flags & SEARCH_ONLYWORDS ) ) || ( i == 0 ) || ( isonlyword ( buffer[i - 1] ) ) )
		{
			while ( matched < count )
			{
				current = (unsigned char)buffer[i + matched];

				if ( flags & SEARCH_NOCASE )
				{
					current = toupper ( current );
				}

				if ( ( current != (unsigned char)pattern[matched] )
					 && ( ( ! ( flags & SEARCH_WILDCARD ) ) || ( pattern[matched] != '?' ) ) )
				{
					break;
				}

				++matched;
			}
		}

		if ( ( matched == count )
			 && ( ( ! ( flags & SEARCH_ONLYWORDS ) ) || ( i + count == size ) || ( isonlyword ( buffer[i + count] ) ) ) )
		{
			result->position = buffer + i;
			result->size	 = count;

			while ( matched > 0 )
			{
				if ( buffer[i] == '\n' )
				{
					++result->lines;
					result->lastLinePosition = i + 1;
				}

				++i;
				--matched;
			}

			return ( 1 );
		}

		if ( buffer[i] == '\n' )
		{
			++result->lines;
			result->lastLinePosition = i + 1;
		}
	}

	return ( -1 );
}

static int
compilesearch ( const char * find, int * options, char * matchbuf, size_t capacity )
{
	int	 count;
	int	 value;
	int	 digit;
	int	 flags;
	BOOL hex;
	int	 i;

	flags = *options;
	count = 0;
	i	  = 0;
	hex	  = ( find[0] == '$' && find[1] != '$' );

	if ( find[0] == '$' )
	{
		++i;

		if ( hex )
		{
			flags &= ~( SEARCH_NOCASE | SEARCH_ONLYWORDS );
		}
	}

	while ( find[i] )
	{
		if ( count == (int)capacity )
		{
			return ( -1 );
		}

		if ( hex )
		{
			if ( ! find[i + 1] )
			{
				return ( -1 );
			}

			value = find[i] == '?' ? '?' : hexbyte ( find + i );
			i += 2;
		}
		else if ( find[i] == '\\' )
		{
			++i;
			value = 0;

			if ( find[i] == '\\' )
			{
				value = find[i++];
			}
			else
			{
				for ( digit = 0; digit < 3; ++digit )
				{
					if ( ! isdigit ( (unsigned char)find[i] ) )
					{
						return ( -1 );
					}

					value = value * 10 + find[i++] - '0';
				}
			}
		}
		else
		{
			value = (unsigned char)find[i++];
		}

		if ( ( value < 0 ) || ( value > UINT8_MAX ) )
		{
			return ( -1 );
		}

		matchbuf[count++] = ( flags & SEARCH_NOCASE ) ? toupper ( value ) : value;
	}

	*options = flags;

	return ( count );
}

int
typesearch_buffer ( char * find, int flags, char * buffer, S32 bufsize, struct SearchResult * result )
{
	char matchbuf[256];
	int	 count;

	memset ( result, 0, sizeof ( *result ) );
	count = compilesearch ( find, &flags, matchbuf, sizeof ( matchbuf ) );

	if ( ( count <= 0 ) || ( bufsize <= 0 ) )
	{
		return ( -1 );
	}

	return ( scansearchbuffer ( buffer, bufsize, matchbuf, count, flags, 0, TRUE, result ) );
}

S64
typesearch ( int file, char * find, int flags )
{
	struct SearchResult result;

	char   matchbuf[256];
	char * findbuf;
	int	   readSize;
	S64	   position;
	BOOL   atEnd;
	int	   count;
	int	   start;
	S64	   found;
	int	   size;
	int	   keep;

	count = compilesearch ( find, &flags, matchbuf, sizeof ( matchbuf ) );

	if ( count <= 0 )
	{
		return ( -1 );
	}

	memset ( &result, 0, sizeof ( result ) );

	findbuf = doAllocVec ( 32000, MEMF_ANY );

	if ( ! findbuf )
	{
		return ( -1 );
	}

	position = IDOS->GetFilePosition ( file );
	found	 = -1;
	size	 = 0;
	start	 = 0;
	keep	 = count + 1;

	while ( ( position >= 0 ) && ( ! status_haveaborted ) )
	{
		while ( size < 32000 )
		{
			readSize = IDOS->Read ( file, findbuf + size, 32000 - size );

			if ( readSize <= 0 )
			{
				break;
			}

			size += readSize;
		}

		if ( ( size < 32000 ) && ( readSize < 0 ) )
		{
			break;
		}

		atEnd = size < 32000;

		if ( scansearchbuffer ( findbuf, size, matchbuf, count, flags, start, atEnd, &result ) == 1 )
		{
			found = position + ( result.position - findbuf );
			break;
		}

		if ( atEnd )
		{
			break;
		}

		memmove ( findbuf, findbuf + size - keep, keep );
		position += size - keep;
		size  = keep;
		start = 1;
	}

	if ( status_haveaborted )
	{
		myabort ();
	}

	IExec->FreeVec ( findbuf );

	return ( found );
}
