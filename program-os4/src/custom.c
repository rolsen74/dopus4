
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

#define MAXCOMMANDLEN 510

static BOOL
parserunline ( const char * input, char * output, size_t capacity )
{
	static const unsigned char codes[]
		= { FUNC_ONEFILE,	  FUNC_ALLFILES,   FUNC_ONEPATH,	 FUNC_ALLPATHS,	   FUNC_ONEFILE_NO,
			FUNC_ALLFILES_NO, FUNC_ONEPATH_NO, FUNC_ALLPATHS_NO, FUNC_SOURCE,	   FUNC_DEST,
			FUNC_SCREENNAME,  FUNC_SOURCE_RR,  FUNC_DEST_RR,	 FUNC_NOSOURCE_RR, FUNC_NODEST_RR };
	static const char * const  markers[] = { "o", "O", "f", "F", "ou", "Ou", "fu", "Fu", "s", "d", "p", "sr", "dr", "Sr", "Dr" };
	const char *argument;
	unsigned char token;
	BOOL		  argumentToken;
	const char *  end;
	size_t		  length;
	size_t		  used;
	size_t		  i;

	used = 0;

	while ( *input )
	{
		if ( used + 1 >= capacity )
		{
			return ( FALSE );
		}

		if ( *input != '{' )
		{
			output[used++] = *input++;
			continue;
		}

		if ( input[1] == '{' )
		{
			output[used++] = '{';
			input += 2;
			continue;
		}

		end = strchr ( input + 1, '}' );

		if ( ( ! end ) || ( end == input + 1 ) )
		{
			output[used++] = *input++;
			continue;
		}

		argument	  = input + 2;
		argumentToken = TRUE;
		token		  = 0;

		switch ( input[1] )
		{
			case 'a':
			{
				token = FUNC_GETARG;
				break;
			}

			case 'A':
			{
				token = FUNC_STDARG;
				break;
			}

			case 'v':
			{
				token = FUNC_VARIABLE;
				break;
			}

			case 'R':
			{
				if ( ( argument < end ) && ( ( *argument == 's' ) || ( *argument == 'S' ) ) )
				{
					token = *argument++ == 's' ? FUNC_GETARG : FUNC_STDARG;
				}
				else
				{
					token = FUNC_REQUESTER;
				}

				break;
			}

			case 'Q':
			{
				if ( end == argument + 1 )
				{
					token		  = FUNC_QUERYINFO;
					argumentToken = FALSE;
				}

				break;
			}

			default:
			{
				argumentToken = FALSE;
				length		  = end - input - 1;

				for ( i = 0; i < sizeof ( markers ) / sizeof ( markers[0] ); ++i )
				{
					if ( ( length == strlen ( markers[i] ) ) && ( memcmp ( input + 1, markers[i], length ) == 0 ) )
					{
						token = codes[i];
						break;
					}
				}

				break;
			}
		}

		if ( ! token )
		{
			output[used++] = *input++;
			continue;
		}

		output[used++] = token;

		if ( ( argumentToken ) || ( token == FUNC_QUERYINFO ) )
		{
			length = end - argument;

			if ( length + argumentToken >= capacity - used )
			{
				return ( FALSE );
			}

			memcpy ( output + used, argument, length );
			used += length;

			if ( argumentToken )
			{
				output[used++] = FUNC_ENDARG;
			}
		}

		input = end + 1;
	}

	output[used] = 0;

	return ( TRUE );
}

int
returntype ( struct ExamineData * data )
{
	if ( EXD_IS_FILE ( data ) )
	{
		return ENTRY_FILE;
	}

	if ( EXD_IS_DIRECTORY ( data ) )
	{
		return ENTRY_DIRECTORY;
	}

	return CUSTOMENTRY_USER;
}

void
defaultpar ( struct dopusfuncpar * par )
{
	par->which = FLAG_DOPUSF | FLAG_CDSOURCE;
	par->delay = 2;
	par->key = par->qual = par->type = 0;
	par->pri						 = config->priority;
	par->stack						 = 65536; // 8192;
}

void
dofunctionstring ( char * func, char * name, char * title, struct dopusfuncpar * pars )
{
	struct function_data * funcdata;
	struct dopusfuncpar	   defaults;
	struct Directory *	   curcf;

	char fbuf[MAXCOMMANDLEN];
	int	 noloop;
	char *ptr;
	int	 norm;
	int	 run;
	int	 lb;
	int	 ls;
	int	 a;
	int	 b;
	int	 c;

	if ( ! func || ! func[0] || ! ( funcdata = IExec->AllocPooled ( general_memory_pool, sizeof ( struct function_data ) ) ) )
	{
		return;
	}

	memset ( funcdata, 0, sizeof ( *funcdata ) );
	run	   = 1;
	noloop = 0;
	norm   = 1;

	if ( ! pars )
	{
		defaultpar ( &defaults );
		pars = &defaults;
	}

	a = strlen ( func );
	status_flags &= ~STATUS_VERIFYFAIL;

	if ( Window && ! ( status_flags & STATUS_FROMHOTKEY ) )
	{
		busy ();
	}

	funcdata->activewin	  = data_active_window;
	funcdata->inactivewin = 1 - data_active_window;

	funcdata->file_request.window = Window;
	funcdata->file_request.lines  = 15;

	if ( func_external_file[0] )
	{
		noloop = 1;

		if ( ( ptr = (STR)IDOS->FilePart ( func_external_file ) ) )
		{
			strlcpy ( func_single_file, ptr, sizeof ( func_single_file ) );
		}

		strlcpy ( funcdata->source_path, func_external_file, sizeof ( funcdata->source_path ) );

		if ( ( ptr = (STR)IDOS->FilePart ( funcdata->source_path ) ) )
		{
			*ptr = 0;
		}

		norm = 0;

		if ( ! status_iconified )
		{
			strlcpy ( funcdata->dest_path, str_pathbuffer[data_active_window], sizeof ( funcdata->dest_path ) );
		}

		funcdata->activewin	  = 1 - data_active_window;
		funcdata->inactivewin = data_active_window;
	}
	else if ( func_single_file[0] )
	{
		noloop = 1;
	}
	else if ( status_iconified )
	{
		norm = 0;
	}
	else
	{
		funcdata->entry_first = checkalltot ( dopus_curwin[funcdata->activewin] );
	}

	if ( norm )
	{
		strlcpy ( funcdata->source_path, str_arcorgname[0] ? "T:" : str_pathbuffer[funcdata->activewin],
				  sizeof ( funcdata->source_path ) );
		strlcpy ( funcdata->dest_path, str_pathbuffer[funcdata->inactivewin], sizeof ( funcdata->dest_path ) );
	}

	status_justabort = status_haveaborted = 0;

	FOREVER
	{
		c = lb = 0;
		ls	   = -1;

		curcf = funcdata->entry_first;

		for ( b = 0; b < a; b++ )
		{
			if ( c > 0 && func[b] == '|' && lb )
			{
				fbuf[c - 1] = 0;

				if ( ls > -1 )
				{
					fbuf[ls] = 0;
				}

				c = lb = 0;
				if ( handlefunctionss ( fbuf, name, title, pars, funcdata ) || status_flags & STATUS_VERIFYFAIL )
				{
					run = 0;
					break;
				}
			}
			else
			{
				if ( c > 0 || ! ( isspace ( func[b] ) ) )
				{
					if ( func[b] == '|' && func[b + 1] == '|' )
					{
						lb = 1;
					}
					else if ( isspace ( func[b] ) )
					{
						if ( ls == -1 )
						{
							ls = c;
						}
					}
					else
					{
						ls = -1;
					}

					if ( c >= (int)sizeof ( fbuf ) - 1 )
					{
						doerror ( ERROR_LINE_TOO_LONG );
						run = 0;
						break;
					}

					fbuf[c++] = func[b];
				}
			}
		}
		if ( ( run ) && ( c > 0 ) )
		{
			fbuf[c] = 0;

			if ( ls > -1 )
			{
				fbuf[ls] = 0;
			}

			if ( handlefunctionss ( fbuf, name, title, pars, funcdata ) || status_flags & STATUS_VERIFYFAIL )
			{
				run = 0;
			}
		}
		if ( ! pars || ! ( pars->which & FLAG_DOALL ) || status_justabort || status_haveaborted
			 || status_flags & STATUS_VERIFYFAIL || ! run || func_single_file[0] || noloop || ! funcdata->external_flag )
		{
			break;
		}

		if ( curcf && curcf == funcdata->entry_first )
		{
			funcdata->entry_first = funcdata->entry_first->next;
		}

		while ( funcdata->entry_first )
		{
			if ( funcdata->entry_first->selected )
			{
				break;
			}

			funcdata->entry_first = funcdata->entry_first->next;
		}

		if ( ! funcdata->entry_first )
		{
			break;
		}

		funcdata->arg_use = funcdata->arg_first;
		++funcdata->function_count;
	}
	closescriptfile ( pars, run, funcdata );
	func_single_file[0]	  = 0;
	func_external_file[0] = 0;
	IExec->FreePooled ( general_memory_pool, funcdata, sizeof ( struct function_data ) );

	if ( norm && Window )
	{
		for ( a = 0; a < 2; a++ )
		{
			check_old_buffer ( a );
		}
	}
}

int
handlefunctionss ( char * funcbuf, char * name, char * title, struct dopusfuncpar * pars, struct function_data * funcdata )
{
	struct Directory *	didselect;
	struct dopusfuncpar par;

	char				newfunc[MAXCOMMANDLEN];
	char				buf2[MAXCOMMANDLEN];
	char *				funcptr;
	int					function;
	int					abort;
	int					a;
	int					b;

	abort = 0;
	didselect = NULL;

	func_single_entry = NULL;

	if ( funcbuf[0] == FC_INTERNAL )
	{
		b = strlen ( funcbuf );

		for ( a = 0; a < b; a++ )
		{
			if ( funcbuf[a] == '{' )
			{
				break;
			}
		}

		if ( a < b )
		{
			if ( ( ! parserunline ( funcbuf, buf2, sizeof ( buf2 ) ) )
				 || ( ! buildcustfunc ( buf2, strlen ( buf2 ), newfunc, NULL, 0, 0, 0, funcdata ) ) )
			{
				return ( 1 );
			}

			funcbuf = newfunc;
		}
		if ( ( function = getfunction ( funcbuf, &funcptr ) ) != -1 )
		{
			if ( function != FUNC_HELP && status_flags & STATUS_HELP )
			{
				dohelp ( name, funcbuf, pars ? pars->key : 0, pars ? pars->qual : 0, NULL );
				abort = 1;
			}
			else if ( function == FUNC_ENDFUNCTION )
			{
				abort = ! closescriptfile ( pars, 1, funcdata );
			}
			else
			{
				func_entry_deleted = 0;
				if ( func_single_file[0] )
				{
					if ( func_external_file[0] )
					{
						if ( filloutdummy ( func_external_file, &funcdata->entry_external ) )
						{
							funcdata->entry_external.selected = 0;
							func_single_entry				  = &funcdata->entry_external;
						}
					}
					else if ( ( func_single_entry = findfile ( dopus_curwin[funcdata->activewin], func_single_file, NULL ) ) )
					{
						func_single_entry->selected = 1;
						updateselectinfo ( func_single_entry, funcdata->activewin, 0 );
						didselect = func_single_entry;
					}
				}

				global_swap_window = FALSE;

				if ( funcptr )
				{
					func_global_function = function;
					rexxdisp ( NULL, NULL, funcptr );

					if ( func_global_function )
					{
						abort = internal_function ( func_global_function, rexx_global_flag, funcdata->source_path,
													funcdata->dest_path );
					}

					func_global_function = 0;
				}
				else
				{
					abort = internal_function ( function, 0, funcdata->source_path, funcdata->dest_path );
				}

				if ( global_swap_window )
				{
					funcdata->activewin	  = data_active_window;
					funcdata->inactivewin = 1 - data_active_window;

					strlcpy ( funcdata->source_path, str_pathbuffer[funcdata->activewin], sizeof ( funcdata->source_path ) );
					strlcpy ( funcdata->dest_path, str_pathbuffer[funcdata->inactivewin], sizeof ( funcdata->dest_path ) );

					funcdata->entry_first = checkalltot ( dopus_curwin[funcdata->activewin] );
				}

				if ( didselect && ! func_entry_deleted && didselect->selected )
				{
					didselect->selected = 0;
					updateselectinfo ( didselect, funcdata->activewin, 0 );
				}
				func_single_entry  = NULL;
				func_entry_deleted = 0;
			}
		}
	}
	else
	{
		funcdata->external_flag = 1;
		if ( status_flags & STATUS_HELP )
		{
			dohelp ( name, funcbuf, pars ? pars->key : 0, pars ? pars->qual : 0, NULL );
			abort = 1;
		}
		else
		{
			if ( pars )
			{
				IExec->CopyMem ( (STR)pars, (STR)&par, sizeof ( struct dopusfuncpar ) );
			}
			else
			{
				defaultpar ( &par );
			}

			switch ( funcbuf[0] )
			{
				case FC_WORKBENCH:
					par.type = FT_WORKBENCH;
					++funcbuf;
					break;
				case FC_BATCH:
					par.type = FT_BATCH;
					++funcbuf;
					break;
				case FC_AREXX:
					par.type = FT_AREXX;
					++funcbuf;
					break;
				case FC_CHDIR:
					par.type = FT_CHDIR;
					++funcbuf;
					break;
				default:
					par.type = FT_EXECUTABLE;
					break;
			}
			if ( ! ( customthing ( name, title, funcbuf, &par, funcdata ) ) )
			{
				abort = 1;
			}
		}
	}
	return ( abort );
}

int
getfunction ( char * func, char ** funcptr )
{
	int a;
	int b;

	if ( funcptr )
	{
		*funcptr = NULL;
	}

	if ( ! func )
	{
		return ( -1 );
	}

	if ( func[0] == FC_INTERNAL )
	{
		b = 0;
		FOREVER
		{
			if ( commandlist[b].name == NULL )
			{
				break;
			}

			a = strlen ( commandlist[b].name );
			if ( IUtility->Strnicmp ( commandlist[b].name, &func[1], a ) == 0
				 && ( isspace ( func[a + 1] ) || func[a + 1] == 0 ) )
			{
				if ( funcptr && func[a + 1] )
				{
					*funcptr = &func[a + 1];
				}

				return ( (int)commandlist[b].function );
			}
			++b;
		}
	}
	return ( -1 );
}

static BOOL
write_script ( BPTR file, const char * text )
{
	LONG length;

	length = strlen ( text );

	if ( IDOS->Write ( file, text, length ) != length )
	{
		doerror ( -1 );

		return ( FALSE );
	}

	return ( TRUE );
}

int
customthing ( char * name, char * title, char * function, struct dopusfuncpar * par, struct function_data * funcdata )
{
	struct args *usearg;
	struct args *endarg;

	char   tbuf[MAXCOMMANDLEN + 32];
	char   buf2[MAXCOMMANDLEN];
	char   buf[MAXCOMMANDLEN];
	int	   moretodo;
	int	   retval;
	char * ptr;
	int	   count;
	int	   type;
	int	   len;

	if ( ( ! name || ! name[0] ) && ( ! function || ! function[0] ) )
	{
		return ( 1 );
	}

	if ( Window && ! status_iconified && ! ( status_flags & STATUS_FROMHOTKEY ) )
	{
		if ( title )
		{
			dostatustext ( title );
		}
		else if ( name )
		{
			dostatustext ( name );
		}
	}

	type = par->type;

	if ( type != FT_AREXX )
	{
		if ( ! ( openscriptfile ( par, funcdata ) ) )
		{
			return ( 0 );
		}

		if ( type == FT_CHDIR )
		{
			len = strcspn ( function, "!" );

			if ( ( len == 0 ) || ( len >= MAXCOMMANDLEN ) )
			{
				doerror ( ERROR_LINE_TOO_LONG );

				return ( 0 );
			}

			snprintf ( tbuf, sizeof ( tbuf ), "CD %.*s\n", len, function );

			return ( write_script ( funcdata->output_file, tbuf ) );
		}
	}
	retval = 1;

	if ( ! function[0] )
	{
		if ( type != FT_AREXX )
		{
			if ( ( ! name ) || ( strlcpy ( buf, name, sizeof ( buf ) ) >= sizeof ( buf ) ) )
			{
				doerror ( ERROR_LINE_TOO_LONG );

				return ( 0 );
			}

			ptr = buf;

			while ( *ptr )
			{
				if ( *ptr == ';' )
				{
					*ptr = '\n';
				}

				++ptr;
			}
			snprintf ( tbuf, sizeof ( tbuf ), "%s\n", buf );
			retval = write_script ( funcdata->output_file, tbuf );
		}
	}
	else
	{
		if ( ! parserunline ( function, buf, sizeof ( buf ) ) )
		{
			doerror ( ERROR_LINE_TOO_LONG );

			return ( 0 );
		}

		ptr = buf;
		while ( *ptr )
		{
			if ( *ptr == ';' )
			{
				*ptr = '\n';
			}

			++ptr;
		}
		len	   = strlen ( (STR)buf );
		count  = funcdata->function_count;
		endarg = usearg = funcdata->arg_use;

		FOREVER
		{
			if ( status_haveaborted )
			{
				if ( type != FT_AREXX )
				{
					closescriptfile ( NULL, 0, funcdata );
				}

				myabort ();
				retval = 0;
				break;
			}
			moretodo = 0;
			if ( ! ( buildcustfunc ( (STR)buf, len, buf2, &moretodo, par->which & FLAG_RECURSE, par->which & FLAG_RELOAD,
									 ( ( par->which & FLAG_NOQUOTE ) ? 0 : 1 ), funcdata ) ) )
			{
				if ( type != FT_AREXX )
				{
					closescriptfile ( NULL, 0, funcdata );
				}

				retval = 0;
				break;
			}
			if ( type == FT_AREXX )
			{
				rexx_command ( buf2, NULL );
			}
			else
			{
				if ( type == FT_BATCH )
				{
					strlcpy ( tbuf, "Execute ", sizeof ( tbuf ) );
				}
				else if ( type == FT_WORKBENCH )
				{
					snprintf ( tbuf, sizeof ( tbuf ), "\"%s\" -r ", str_dopusrt_path );
				}
				else
				{
					tbuf[0] = 0;
				}

				if ( ! write_script ( funcdata->output_file, tbuf ) )
				{
					retval = 0;
					break;
				}

				snprintf ( tbuf, sizeof ( tbuf ), "%s\n", buf2 );

				if ( ! write_script ( funcdata->output_file, tbuf ) )
				{
					retval = 0;
					break;
				}
			}
			if ( moretodo && ( funcdata->entry_first || funcdata->file_request.filearray ) )
			{
				goto domorestuff;
			}

			if ( ! funcdata->recursive_path )
			{
				break;
			}

		domorestuff:
			funcdata->function_count = -1;
			endarg					 = funcdata->arg_use;

			if ( usearg )
			{
				funcdata->arg_use = usearg->next;
			}

			if ( ! funcdata->arg_use )
			{
				funcdata->arg_use = usearg ? usearg : funcdata->arg_first;
			}
		}
		funcdata->function_count = count;
		funcdata->arg_use		 = endarg;

		if ( funcdata->activewin > -1 )
		{
			funcdata->entry_first = checkalltot ( dopus_curwin[funcdata->activewin] );
		}
	}
	if ( funcdata->file_request.filearray )
	{
		IDOpus->LFreeRemember ( &funcdata->file_request.filearraykey );
		funcdata->file_request.filearray = NULL;
	}
	return ( retval );
}

int
buildcustfunc ( STR function, int line_len, char * buffer, int * moretodo, int star, int reload, int quote,
				struct function_data * funcdata )
{
	struct Directory *cust;
	struct Directory dummy;
	struct args *	  arg;

	char			  requestTitle[MAXCOMMANDLEN];
	char filebuf[FILEBUF_SIZE];
	char dirbuf[2048] = {
			0,
		};
	char			  titlebuf[80];
	char			  defbuf[256];
	char buf3[256];
	int				  buftitpos;
	char			  *spath;
	int				  bufpos;
	char			  *ptr;
	int				  pos;
	int				  qad;
	int				  def;
	int				  tit;
	int				  a;
	int				  d;
	int				  f;
	int				  h;

	bufpos = 0;
	qad = quote * 2;
	cust = NULL;

	memset ( buffer, 0, MAXCOMMANDLEN );
	memset ( buf3, 0, 256 );

	for ( pos = 0; pos < line_len; pos++ )
	{
		switch ( function[pos] )
		{
			case FUNC_ONEFILE:
			case FUNC_ONEFILE_NO:
				if ( ! func_single_file[0] )
				{
					if ( status_iconified || status_flags & STATUS_FROMHOTKEY )
					{
						if ( getdummyfile ( &dummy, dirbuf, sizeof ( dirbuf ) ) )
						{
							cust = &dummy;
						}
						else
						{
							return ( 0 );
						}
					}
					else
					{
						cust = custgetfirst ( funcdata );
					}

					if ( cust )
					{
						strlcpy ( funcdata->last_file, funcdata->source_path, sizeof ( funcdata->last_file ) );
						IDOS->AddPart ( funcdata->last_file, cust->name, 256 );
						if ( ! funcdata->recursive_path && cust->type > 0 )
						{
							if ( star )
							{
								IDOpus->LFreeRemember ( &rec_pathkey );
								funcdata->entry_current = cust;
								strlcpy ( buf3, funcdata->source_path, 256 );
								strlcat ( buf3, cust->name, 256 );

								if ( recursedir ( buf3, NULL, R_STARDIR, strlen ( funcdata->source_path ) ) )
								{
									return ( 0 );
								}

								setdirsize ( cust, dos_global_bytecount, funcdata->activewin );
								funcdata->recursive_path = rec_firstpath;
								goto addfile1;
							}
							else
							{
								if ( addfilename ( buffer, cust->name, NULL, quote ) < 0 )
								{
									return ( 0 );
								}
								if ( function[pos] != FUNC_ONEFILE_NO )
								{
									custunselect ( cust, reload, funcdata );
									custnextsel ( &funcdata->entry_first );
								}
							}
						}
						else
						{
						addfile1:
							if ( funcdata->recursive_path )
							{
								if ( addfilename ( buffer, funcdata->recursive_path->path, NULL, quote ) < 0 )
								{
									return ( 0 );
								}
								if ( ! ( funcdata->recursive_path = funcdata->recursive_path->next )
									 && function[pos] != FUNC_ONEFILE_NO )
								{
									custunselect ( funcdata->entry_current, reload, funcdata );
								}
							}
							else
							{
								if ( addfilename ( buffer, cust->name, NULL, quote ) < 0 )
								{
									return ( 0 );
								}
								if ( function[pos] != FUNC_ONEFILE_NO )
								{
									custunselect ( cust, reload, funcdata );
									custnextsel ( &funcdata->entry_first );
								}
							}
						}
					}
				}
				else
				{
					strlcpy ( funcdata->last_file, func_single_file, sizeof ( funcdata->last_file ) );
					if ( addfilename ( buffer, func_single_file, NULL, quote ) < 0 )
					{
						return ( 0 );
					}
				}
				break;

			case FUNC_ALLFILES:
			case FUNC_ALLFILES_NO:
				if ( ! func_single_file[0] )
				{
					a = d = strlen ( buffer );
					if ( status_iconified || status_flags & STATUS_FROMHOTKEY )
					{
						if ( getdummyfile ( &dummy, dirbuf, sizeof ( dirbuf ) ) )
						{
							cust = &dummy;
						}
						else
						{
							return ( 0 );
						}
					}
					else
					{
						cust = custgetfirst ( funcdata );
					}

					while ( a < ( MAXCOMMANDLEN - 1 ) && ( cust || funcdata->recursive_path ) )
					{
						if ( funcdata->recursive_path || ( cust->selected && cust->type != 0 ) )
						{
							if ( ! funcdata->recursive_path && cust->type > 0 )
							{
								if ( star )
								{
									IDOpus->LFreeRemember ( &rec_pathkey );
									funcdata->entry_current = cust;
									strlcpy ( buf3, funcdata->source_path, 256 );
									strlcat ( buf3, cust->name, 256 );

									if ( recursedir ( buf3, NULL, R_STARDIR, strlen ( funcdata->source_path ) ) )
									{
										return ( 0 );
									}

									setdirsize ( cust, dos_global_bytecount, funcdata->activewin );
									funcdata->recursive_path = rec_firstpath;
									goto addfile2;
								}
								else
								{
									if ( ( a + strlen ( cust->name ) + qad ) >= ( MAXCOMMANDLEN - 1 ) )
									{
										break;
									}

									addfilename ( buffer, cust->name, NULL, quote );

									if ( function[pos] != FUNC_ALLFILES_NO )
									{
										custunselect ( cust, reload, funcdata );
									}
								}
							}
							else
							{
							addfile2:
								if ( funcdata->recursive_path )
								{
									if ( ( a + strlen ( funcdata->recursive_path->path ) + qad ) >= ( MAXCOMMANDLEN - 1 ) )
									{
										break;
									}

									addfilename ( buffer, funcdata->recursive_path->path, NULL, quote );
									if ( ! ( funcdata->recursive_path = funcdata->recursive_path->next ) )
									{
										if ( function[pos] != FUNC_ALLFILES_NO )
										{
											custunselect ( funcdata->entry_current, reload, funcdata );
										}
									}
								}
								else
								{
									if ( ( a + strlen ( cust->name ) + qad ) >= ( MAXCOMMANDLEN - 1 ) )
									{
										break;
									}

									addfilename ( buffer, cust->name, NULL, quote );

									if ( function[pos] != FUNC_ALLFILES_NO )
									{
										custunselect ( cust, reload, funcdata );
									}
								}
							}
							if ( strlcat ( buffer, " ", MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
							{
								return ( 0 );
							}
							a = strlen ( buffer );
						}
						if ( ! funcdata->recursive_path )
						{
							if ( cust )
							{
								cust = cust->next;
							}
						}
					}
					if ( ! funcdata->recursive_path )
					{
						custnextsel ( &funcdata->entry_first );
					}
					if ( moretodo )
					{
						*moretodo = 1;
					}
				}
				else
				{
					if ( addfilename ( buffer, func_single_file, NULL, quote ) < 0 )
					{
						return ( 0 );
					}
					if ( strlcat ( buffer, " ", MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
					{
						return ( 0 );
					}
				}
				break;

			case FUNC_ONEPATH:
			case FUNC_ONEPATH_NO:
				if ( ! func_single_file[0] )
				{
					if ( status_iconified || status_flags & STATUS_FROMHOTKEY )
					{
						if ( getdummyfile ( &dummy, dirbuf, sizeof ( dirbuf ) ) )
						{
							cust = &dummy;
						}
						else
						{
							return ( 0 );
						}

						IDOpus->TackOn ( dirbuf, NULL, 256 );
						spath = dirbuf;
					}
					else
					{
						cust  = custgetfirst ( funcdata );
						spath = funcdata->source_path;
					}
					if ( cust )
					{
						strlcpy ( funcdata->last_file, spath, sizeof ( funcdata->last_file ) );
						IDOS->AddPart ( funcdata->last_file, cust->name, 256 );
						if ( ! funcdata->recursive_path && cust->type > 0 )
						{
							if ( star )
							{
								IDOpus->LFreeRemember ( &rec_pathkey );
								funcdata->entry_current = cust;
								strlcpy ( buf3, spath, 256 );
								strlcat ( buf3, cust->name, 256 );

								if ( recursedir ( buf3, NULL, R_STARDIR, 0 ) )
								{
									return ( 0 );
								}

								setdirsize ( cust, dos_global_bytecount, funcdata->activewin );
								funcdata->recursive_path = rec_firstpath;
								goto addfile3;
							}
							else
							{
								if ( addfilename ( buffer, spath, cust->name, quote ) < 0 )
								{
									return ( 0 );
								}
								if ( function[pos] != FUNC_ONEPATH_NO )
								{
									custunselect ( cust, reload, funcdata );
									custnextsel ( &funcdata->entry_first );
								}
							}
						}
						else
						{
						addfile3:
							if ( funcdata->recursive_path )
							{
								if ( addfilename ( buffer, funcdata->recursive_path->path, NULL, quote ) < 0 )
								{
									return ( 0 );
								}
								funcdata->recursive_path = funcdata->recursive_path->next;

								if ( ( funcdata->recursive_path == NULL ) && ( function[pos] != FUNC_ONEPATH_NO ) )
								{
									custunselect ( funcdata->entry_current, reload, funcdata );
								}
							}
							else
							{
								if ( addfilename ( buffer, spath, cust->name, quote ) < 0 )
								{
									return ( 0 );
								}
								if ( function[pos] != FUNC_ONEPATH_NO )
								{
									custunselect ( cust, reload, funcdata );
									custnextsel ( &funcdata->entry_first );
								}
							}
						}
					}
				}
				else
				{
					if ( addfilename ( buffer, funcdata->source_path, func_single_file, quote ) < 0 )
					{
						return ( 0 );
					}
					strlcpy ( funcdata->last_file, funcdata->source_path, sizeof ( funcdata->last_file ) );
					IDOS->AddPart ( funcdata->last_file, func_single_file, 256 );
				}
				break;

			case FUNC_ALLPATHS:
			case FUNC_ALLPATHS_NO:
				if ( ! func_single_file[0] )
				{
					a = d = strlen ( buffer );
					if ( status_iconified || status_flags & STATUS_FROMHOTKEY )
					{
						if ( getdummyfile ( &dummy, dirbuf, sizeof ( dirbuf ) ) )
						{
							cust = &dummy;
						}
						else
						{
							return ( 0 );
						}

						IDOpus->TackOn ( dirbuf, NULL, 256 );
						spath = dirbuf;
					}
					else
					{
						cust  = custgetfirst ( funcdata );
						spath = funcdata->source_path;
					}
					while ( ( a < MAXCOMMANDLEN - 1 ) && ( ( cust ) || ( funcdata->recursive_path ) ) )
					{
						if ( funcdata->recursive_path || ( cust->selected && cust->type != 0 ) )
						{
							if ( ! funcdata->recursive_path && cust->type > 0 )
							{
								if ( star )
								{
									IDOpus->LFreeRemember ( &rec_pathkey );
									funcdata->entry_current = cust;
									strlcpy ( buf3, spath, 256 );
									strlcat ( buf3, cust->name, 256 );

									if ( recursedir ( buf3, NULL, R_STARDIR, 0 ) )
									{
										return ( 0 );
									}

									setdirsize ( cust, dos_global_bytecount, funcdata->activewin );
									funcdata->recursive_path = rec_firstpath;
									goto addfile4;
								}
								else
								{
									if ( ( a + strlen ( cust->name ) + strlen ( spath ) + qad ) >= ( MAXCOMMANDLEN - 1 ) )
									{
										break;
									}

									addfilename ( buffer, spath, cust->name, quote );

									if ( function[pos] != FUNC_ALLPATHS_NO )
									{
										custunselect ( cust, reload, funcdata );
									}
								}
							}
							else
							{
							addfile4:
								if ( funcdata->recursive_path )
								{
									if ( ( a + strlen ( funcdata->recursive_path->path ) + qad ) >= ( MAXCOMMANDLEN - 1 ) )
									{
										break;
									}

									addfilename ( buffer, funcdata->recursive_path->path, NULL, quote );
									if ( ! ( funcdata->recursive_path = funcdata->recursive_path->next ) )
									{
										if ( function[pos] != FUNC_ALLPATHS_NO )
										{
											custunselect ( funcdata->entry_current, reload, funcdata );
										}
									}
								}
								else
								{
									if ( ( a + strlen ( cust->name ) + strlen ( spath ) + qad ) >= ( MAXCOMMANDLEN - 1 ) )
									{
										break;
									}

									addfilename ( buffer, spath, cust->name, quote );

									if ( function[pos] != FUNC_ALLPATHS_NO )
									{
										custunselect ( cust, reload, funcdata );
									}
								}
							}
							if ( strlcat ( buffer, " ", MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
							{
								return ( 0 );
							}
							a = strlen ( buffer );
						}
						if ( ! funcdata->recursive_path )
						{
							if ( cust )
							{
								cust = cust->next;
							}
						}
					}
					if ( ! funcdata->recursive_path )
					{
						custnextsel ( &funcdata->entry_first );
					}
					if ( moretodo )
					{
						*moretodo = 1;
					}
				}
				else
				{
					if ( addfilename ( buffer, funcdata->source_path, func_single_file, quote ) < 0 )
					{
						return ( 0 );
					}
					if ( strlcat ( buffer, " ", MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
					{
						return ( 0 );
					}
				}
				break;

			case FUNC_SOURCE:
			case FUNC_SOURCE_RR:
			{
				strlcpy ( buf3, funcdata->source_path, sizeof ( buf3 ) );
				if ( ( status_iconified || status_flags & STATUS_FROMHOTKEY ) )
				{
					if ( ! getdummypath ( buf3, STR_SELECT_SOURCE_DIR, sizeof ( buf3 ) ) )
					{
						myabort ();
						return ( 0 );
					}
					if ( strlcat ( buffer, buf3, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
					{
						return ( 0 );
					}
					bufpos = strlen ( buffer );
				}
				else
				{
					if ( strlcat ( buffer, funcdata->source_path, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
					{
						return ( 0 );
					}
				}
			}

			/* fall through */
			case FUNC_NOSOURCE_RR:
				if ( function[pos] != FUNC_SOURCE )
				{
					funcdata->rereadsource = 1;
				}

				break;

			case FUNC_DEST:
			case FUNC_DEST_RR:
			{
				if ( ! ( check_dest_path ( funcdata ) ) )
				{
					return ( 0 );
				}

				if ( strlcat ( buffer, funcdata->dest_path, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
				{
					return ( 0 );
				}
			}

			/* fall through */
			case FUNC_NODEST_RR:
				if ( function[pos] != FUNC_DEST )
				{
					funcdata->rereaddest = 1;
				}

				break;

			case FUNC_SCREENNAME:
				if ( strlcat ( buffer, str_arexx_portname, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
				{
					return ( 0 );
				}
				break;

			case FUNC_QUERYINFO:
				++pos;
				{
					char * data;

					data = NULL;

					switch ( function[pos] )
					{

							/* Public screen name */
						case 's':
							data = get_our_pubscreen ();
							break;

							/* ARexx port name */
						case 'p':
							data = str_arexx_portname;
							break;

							/* Last result */
						case 'r':
							data = str_last_rexx_result;
							break;
					}

					if ( data && data[0] )
					{
						if ( strlcat ( buffer, data, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
						{
							return ( 0 );
						}
					}
				}
				break;

			case FUNC_VARIABLE:
				tit = 0;

				for ( pos++; pos < line_len; pos++ )
				{
					if ( function[pos] == FUNC_ENDARG )
					{
						break;
					}

					if ( tit < 79 )
					{
						titlebuf[tit++] = function[pos];
					}
				}
				titlebuf[tit] = 0;

				if ( ( a = IDOS->GetVar ( titlebuf, buf3, 256, 0 ) ) > 0 )
				{
					if ( strlcat ( buffer, buf3, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
					{
						return ( 0 );
					}
				}
				break;

			case FUNC_GETARG:
			{
				if ( funcdata->function_count && funcdata->arg_use )
				{
				use_old_arg:
					if ( strlcat ( buffer, funcdata->arg_use->argstring, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
					{
						return ( 0 );
					}
					funcdata->arg_use = funcdata->arg_use->next;

					for ( f = pos + 1; f < line_len && function[f] != FUNC_ENDARG; f++ )
					{
						;
					}

					pos = f;
					break;
				}
			}

			/* fall through */
			case FUNC_STDARG:
				if ( funcdata->function_count == -1 && funcdata->arg_use )
				{
					goto use_old_arg;
				}

				buftitpos = -1;
				def		  = 0;
				tit		  = 0;

				for ( f = pos + 1; f < line_len; f++ )
				{
					if ( function[f] == FUNC_ENDARG )
					{
						break;
					}
					else if ( buftitpos == -1 )
					{
						if ( function[f] == ':' )
						{
							buftitpos = f + 1;
						}
						else if ( tit < 79 )
						{
							titlebuf[tit++] = function[f];
						}
					}
					else if ( def < 255 )
					{
						defbuf[def++] = function[f];
					}
				}
				titlebuf[tit] = 0;
				defbuf[def]	  = 0;

				if ( ! titlebuf[0] )
				{
					ptr = globstring[STR_ENTER_ARGUMENTS];
				}
				else
				{
					ptr = titlebuf;
				}

				buf3[0] = 0;

				if ( buftitpos > -1 )
				{
					build_default_string ( defbuf, buf3, funcdata->last_file, funcdata->source_path, funcdata->dest_path,
										   sizeof ( buf3 ) );
				}

				if ( ! ( whatsit ( ptr, sizeof ( buf3 ) - 1, buf3, NULL ) ) )
				{
					myabort ();
					return ( 0 );
				}

				if ( function[pos] == FUNC_GETARG )
				{
					if ( ! ( arg = IDOpus->LAllocRemember ( &funcdata->arg_memkey, sizeof ( struct args ), MEMF_CLEAR ) ) )
					{
						return ( 0 );
					}

					if ( ! funcdata->arg_first )
					{
						funcdata->arg_first = arg;
					}
					else
					{
						funcdata->arg_current->next = arg;
					}

					funcdata->arg_current = arg;
					strlcpy ( funcdata->arg_current->argstring, buf3, sizeof ( funcdata->arg_current->argstring ) );
				}
				if ( strlcat ( buffer, buf3, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
				{
					return ( 0 );
				}
				pos = f;
				break;

			case FUNC_REQUESTER:
				if ( funcdata->file_request.filearray )
				{
				domultifiles:
					d	   = strlen ( buffer );
					bufpos = d;

					while ( bufpos < MAXCOMMANDLEN - 1 )
					{
						if ( ( funcdata->file_request.filearray[funcdata->fileargpos] ) &&
					     ( funcdata->file_request.filearray[funcdata->fileargpos][0] ) )
						{
							if ( ( bufpos + strlen ( funcdata->file_request.filearray[funcdata->fileargpos] ) + qad )
								 < MAXCOMMANDLEN - 1 )
							{
								if ( addfilename ( buffer, funcdata->file_request.filearray[funcdata->fileargpos], NULL, quote )
									 < 0 )
								{
									return ( 0 );
								}
								if ( strlcat ( buffer, " ", MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
								{
									return ( 0 );
								}
								++funcdata->fileargpos;
								bufpos = strlen ( buffer );
							}
							else
							{
								if ( ( bufpos == d ) || ( ! moretodo ) )
								{
									return ( 0 );
								}

								if ( moretodo )
								{
									*moretodo = 1;
								}

								break;
							}
						}
						if ( ( ! funcdata->file_request.filearray[funcdata->fileargpos] ) ||
					     ( ! funcdata->file_request.filearray[funcdata->fileargpos][0] ) )
						{
							IDOpus->LFreeRemember ( &funcdata->file_request.filearraykey );
							funcdata->file_request.filearray = NULL;
							break;
						}
					}
					for ( f = pos + 1; f < line_len; f++ )
					{
						if ( function[f] == FUNC_ENDARG || function[f] == 0 )
						{
							break;
						}
					}

					pos = f;
					break;
				}
				h = -1;
				switch ( function[pos + 1] )
				{
					case 'f':
						h = 0;
						break;
					case 'F':
						h = DFRF_MULTI | DFRF_MULTIPATH;
						break;
					case 'd':
						h = DFRF_DIRREQ;
						break;
					case 'o':
						h = DFRF_FONT;
						break;
				}
				if ( h == -1 )
				{
					break;
				}

				++pos;
				buftitpos = -1;

				for ( f = pos + 1; f < line_len; f++ )
				{
					if ( ( function[f] == ':' ) && ( buftitpos < 0 ) )
					{
						buftitpos = f + 1;
					}

					if ( (unsigned char)function[f] == FUNC_ENDARG )
					{
						break;
					}
				}

				a = buftitpos >= 0 ? buftitpos - 1 : f;
				snprintf ( requestTitle, sizeof ( requestTitle ), "%.*s", a - pos - 1, function + pos + 1 );
				funcdata->file_request.title = requestTitle[0] ? requestTitle : globstring[STR_FILE_REQUEST];
				buf3[0]						 = 0;

				if ( buftitpos >= 0 )
				{
					snprintf ( defbuf, sizeof ( defbuf ), "%.*s", f - buftitpos, function + buftitpos );
					build_default_string ( defbuf, buf3, funcdata->last_file, funcdata->source_path, funcdata->dest_path,
										   sizeof ( buf3 ) );
				}
				else if ( h & DFRF_FONT )
				{
					strlcpy ( buf3, "FONTS:", sizeof ( buf3 ) );
				}

				funcdata->file_request.dirbuf  = buf3;
				funcdata->file_request.filebuf = filebuf;
				filebuf[0]					   = 0;
				if ( ! ( h & DFRF_DIRREQ ) )
				{
					ptr = (STR)IDOS->FilePart ( buf3 );
					if ( ptr > buf3 )
					{
						if ( *ptr )
						{
							strlcpy ( filebuf, ptr, sizeof ( filebuf ) );
							*ptr = 0;
						}
					}
				}
				funcdata->file_request.flags = h;
				if ( IDOpus->FileRequest ( &funcdata->file_request ) )
				{
					if ( h & DFRF_MULTI )
					{
						funcdata->fileargpos = 0;
						goto domultifiles;
					}
					if ( ! funcdata->file_request.dirbuf[0] )
					{
						expand_path ( "", funcdata->file_request.dirbuf );
					}

					if ( ! ( h & DFRF_DIRREQ ) )
					{
						if ( ( ! IDOS->AddPart ( buf3, filebuf, sizeof ( buf3 ) ) )
							 || ( addfilename ( buffer, buf3, NULL, quote ) < 0 ) )
						{
							return ( 0 );
						}
					}
					else if ( strlcat ( buffer, buf3, MAXCOMMANDLEN ) >= MAXCOMMANDLEN )
					{
						return ( 0 );
					}
				}
				else
				{
					myabort ();
					return ( 0 );
				}
				pos = f;
				break;
			default:
				if ( bufpos >= MAXCOMMANDLEN - 1 )
				{
					return ( 0 );
				}

				buffer[bufpos++] = function[pos];
				buffer[bufpos]	 = 0;
				break;
		}

		bufpos = strlen ( buffer );
	}
	buffer[MAXCOMMANDLEN - 1] = 0;
	return ( 1 );
}

int
addfilename ( char * buf, char * part1, char * part2, int quote )
{
	size_t length;
	size_t used;

	used = strlen ( buf );

	if ( ( used > 0 ) && ( ! isspace ( (unsigned char)buf[used - 1] ) ) )
	{
		quote = 0;
	}

	length = ( part1 ? strlen ( part1 ) : 0 ) + ( part2 ? strlen ( part2 ) : 0 ) + ( quote ? 2 : 0 );

	if ( length >= MAXCOMMANDLEN - used )
	{
		return ( -1 );
	}

	if ( quote )
	{
		strlcat ( buf, "\"", MAXCOMMANDLEN );
	}

	if ( part1 )
	{
		strlcat ( buf, part1, MAXCOMMANDLEN );
	}

	if ( part2 )
	{
		strlcat ( buf, part2, MAXCOMMANDLEN );
	}

	if ( quote )
	{
		strlcat ( buf, "\"", MAXCOMMANDLEN );
	}

	return ( length );
}

void
custunselect ( struct Directory * dir, int rel, struct function_data * funcdata )
{
	struct recpath * temp;

	int				 win;

	win = funcdata->activewin;

	if ( ! status_iconified && ! ( status_flags & STATUS_FROMHOTKEY ) && ! func_external_file[0] )
	{
		if ( rel && dir->name[0] )
		{
			if ( ( temp = IDOpus->LAllocRemember ( &funcdata->reload_memkey, sizeof ( struct recpath ), MEMF_CLEAR ) )
				 && ( temp->path = IDOpus->LAllocRemember ( &funcdata->reload_memkey, FILEBUF_SIZE, MEMF_CLEAR ) ) )
			{
				strlcpy ( temp->path, dir->name, FILEBUF_SIZE );

				if ( funcdata->reload_current )
				{
					funcdata->reload_current->next = temp;
				}

				funcdata->reload_current = temp;

				if ( ! funcdata->reload_first )
				{
					funcdata->reload_first = temp;
				}

				temp->next = NULL;
			}
		}
		unselect ( win, dir );
	}
}

void
doreloadfiles ( struct function_data * funcdata )
{
	struct recpath * rel;

	char			 buf[256];
	int				 off;

	rel = funcdata->reload_first;
	off = dopus_curwin[funcdata->activewin]->offset;
	while ( rel )
	{
		strlcpy ( buf, funcdata->source_path, 256 );
		strlcat ( buf, rel->path, 256 );
		reload_file ( funcdata->activewin, buf );
		rel = rel->next;
	}
	dopus_curwin[funcdata->activewin]->offset = off;
	refreshwindow ( funcdata->activewin, 0 );
}

struct Directory *
reload_file ( int win, char * name )
{
	struct ExamineData * data;
	struct Directory *	 cust;
	struct Directory *ret;

	data = NULL;
	ret = NULL;

	if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, name, TAG_END ) ) )
	{
		if ( ( cust = findfile ( dopus_curwin[win], data->Name, NULL ) ) )
		{
			removefile ( cust, dopus_curwin[win], win, FALSE );
		}
		ret = (struct Directory *)addfile ( dopus_curwin[win], win, data->Name, data->FileSize, returntype ( data ),
											&( data->Date ), data->Comment, data->Protection, returntype ( data ), FALSE, NULL,
											NULL, data->OwnerUID, data->OwnerGID );
		IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );
	}
	else
	{
		if ( ( cust = findfile ( dopus_curwin[win], (STR)IDOS->FilePart ( name ), NULL ) ) )
		{
			removefile ( cust, dopus_curwin[win], win, FALSE );
		}
	}

	return ( ret );
}

int
openscriptfile ( struct dopusfuncpar * par, struct function_data * funcdata )
{
	struct ExamineData * data;

	char		 buf2[PATHBUF_SIZE + 16];
	const char * tempVolume;
	char		 buf[PATHBUF_SIZE];
	char		 workspace[44];
	BPTR		 tlock;
	U32			 unique;

	if ( funcdata->output_file )
	{
		return ( 1 );
	}

	if ( par->which & FLAG_CDSOURCE && ! funcdata->source_path[0] )
	{
		if ( ! ( simplerequest ( TDRIMAGE_QUESTION, globstring[STR_NO_SOURCE_SELECTED], globstring[STR_CONTINUE],
								 str_cancelstring, NULL ) ) )
		{
			myabort ();
			return ( 0 );
		}
	}
	else if ( par->which & FLAG_CDDEST && ! funcdata->dest_path[0] )
	{
		if ( ! ( simplerequest ( TDRIMAGE_QUESTION, globstring[STR_NO_DESTINATION_SELECTED], globstring[STR_CONTINUE],
								 str_cancelstring, NULL ) ) )
		{
			myabort ();
			return ( 0 );
		}
	}

	makereselect ( &func_reselection, funcdata->activewin );

	IDOS->SetProcWindow ( (PTR)-1L );

	tlock	   = IDOS->Lock ( "T:", SHARED_LOCK );
	tempVolume = tlock ? "T:" : "RAM:";

	if ( tlock )
	{
		IDOS->UnLock ( tlock );
	}

	if ( config->errorflags & ERROR_ENABLE_DOS )
	{
		IDOS->SetProcWindow ( Window );
	}

	unique = IUtility->GetUniqueID ();
	snprintf ( workspace, sizeof ( workspace ), "%sdopus-command-%08lx", tempVolume, (unsigned long)unique );
	tlock = IDOS->CreateDir ( workspace );

	if ( ! tlock )
	{
		doerror ( -1 );

		return ( 0 );
	}

	IDOS->UnLock ( tlock );
	snprintf ( funcdata->scriptname, sizeof ( funcdata->scriptname ), "%s/script", workspace );
	funcdata->output_file = IDOS->Open ( funcdata->scriptname, MODE_NEWFILE );

	if ( ! funcdata->output_file )
	{
		doerror ( -1 );
		funcdata->scriptname[0] = 0;
		IDOS->Delete ( workspace );

		return ( 0 );
	}

	snprintf ( funcdata->tempfile, sizeof ( funcdata->tempfile ), "%s/output", workspace );

	rec_pathkey = NULL;

	snprintf ( buf, sizeof ( buf ), "\"%s\" -s\n", str_dopusrt_path );
	if ( ! write_script ( funcdata->output_file, buf ) )
	{
		return ( 0 );
	}

	if ( par->which & FLAG_SHELLUP )
	{
		if ( config->shellstartup[0] )
		{
			strlcpy ( buf, "S:", 40 );				   // sizeof(buf) ??
			strlcat ( buf, config->shellstartup, 40 ); // sizeof(buf) ??
		}
		else
		{
			strlcpy ( buf, "S:Shell-Startup", sizeof ( buf ) );
		}

		if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, buf, TAG_END ) ) )
		{
			snprintf ( buf2, sizeof ( buf2 ), "Execute %s\n", buf );
			IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );

			if ( ! write_script ( funcdata->output_file, buf2 ) )
			{
				return ( 0 );
			}
		}
	}
	if ( par->which & FLAG_DOPUSUP )
	{
		if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, "S:DOpus-Startup", TAG_END ) ) )
		{
			IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );

			if ( ! write_script ( funcdata->output_file, "Execute S:DOpus-Startup\n" ) )
			{
				return ( 0 );
			}
		}
		else if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, "S:DOpusShell-Startup", TAG_END ) ) )
		{
			IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );

			if ( ! write_script ( funcdata->output_file, "Execute S:DOpusShell-Startup\n" ) )
			{
				return ( 0 );
			}
		}
	}
	if ( ! write_script ( funcdata->output_file, "FailAt 999999\n" ) )
	{
		return ( 0 );
	}

	buf[0] = 0;
	if ( status_flags & STATUS_FROMHOTKEY )
	{
		expand_path ( "", buf2 );
		snprintf ( buf, sizeof ( buf ), "CD \"%s\"\n", buf2 );
	}
	else
	{
		if ( par->which & FLAG_CDSOURCE && funcdata->source_path[0] )
		{
			snprintf ( buf, sizeof ( buf ), "CD \"%s\"\n", funcdata->source_path );
		}
		else if ( par->which & FLAG_CDDEST )
		{
			if ( ! ( check_dest_path ( funcdata ) ) )
			{
				return ( 0 );
			}
			snprintf ( buf, sizeof ( buf ), "CD \"%s\"\n", funcdata->dest_path );
		}
	}
	if ( ( buf[0] ) && ( ! write_script ( funcdata->output_file, buf ) ) )
	{
		return ( 0 );
	}

	snprintf ( buf, sizeof ( buf ), "Stack %d\n", ( par->stack < 4000 ) ? 4000 : par->stack );
	if ( ! write_script ( funcdata->output_file, buf ) )
	{
		return ( 0 );
	}

	if ( par->pri != 0 )
	{
		snprintf ( buf, sizeof ( buf ), "ChangeTaskPri %d\n", par->pri );
		if ( ! write_script ( funcdata->output_file, buf ) )
		{
			return ( 0 );
		}
	}
	return ( 1 );
}

int
closescriptfile ( struct dopusfuncpar * par, int run, struct function_data * funcdata )
{
	struct MsgPort * msgport;
	struct Message * msg;

	BOOL   notificationsStopped;
	char   portname[50];
	char   pubname[140];
	int	   launchResult;
	char   buf2[1024];
	char * filePart;
	BOOL   keepScript;
	BOOL   haveScript;
	char   buf[512];
	BOOL   okayflag;
	int	   oldmodes;
	BPTR   output;
	BOOL   otemp;
	BPTR   input;
	int	   flags;
	int	   wb2f;
	int	   bit;

	msgport				 = NULL;
	flags				 = 0;
	otemp				 = FALSE;
	okayflag			 = FALSE;
	notificationsStopped = FALSE;
	keepScript			 = FALSE;
	haveScript			 = funcdata->scriptname[0] != 0;

	if ( run > 0 && par && funcdata->output_file )
	{
		flags = par->which;
		if ( flags & FLAG_OUTFILE && status_flags & STATUS_FROMHOTKEY )
		{
			flags &= ~FLAG_OUTFILE;
			flags |= FLAG_OUTWIND;
		}

		wb2f = flags & FLAG_WB2F;

		if ( flags & FLAG_OUTWIND )
		{
			snprintf ( buf2, sizeof ( buf2 ), "%s \"%s\" from %s", config->outputcmd, config->output, funcdata->scriptname );
			if ( ! ( flags & FLAG_ASYNC ) )
			{
				snprintf ( portname, sizeof ( portname ), "dopus_run%08lx", (unsigned long)IUtility->GetUniqueID () );
				if ( ! ( msgport
						 = IExec->AllocSysObjectTags ( ASOT_PORT, ASOPORT_Name, portname, ASOPORT_Public, TRUE, TAG_DONE ) ) )
				{
					goto freeargs;
				}
			}
			else
			{
				wb2f = 1;
			}
		}
		else if ( flags & FLAG_ASYNC )
		{
			filePart = (STR)IDOS->FilePart ( funcdata->scriptname );
			/* DOpusRT owns the script until the asynchronous command has exited. */
			snprintf ( buf2, sizeof ( buf2 ), "\"%s\" -x %.*s", str_dopusrt_path, (int)( filePart - funcdata->scriptname - 1 ),
					   funcdata->scriptname );
		}
		else
		{
			snprintf ( buf2, sizeof ( buf2 ), "Execute %s", funcdata->scriptname );
		}

		if ( str_arcorgname[0] )
		{
			snprintf ( buf, sizeof ( buf ), "Delete \"%s\"\n", funcdata->last_file );

			if ( ! write_script ( funcdata->output_file, buf ) )
			{
				goto freeargs;
			}
			str_arcorgname[0] = 0;
		}

		if ( flags & FLAG_OUTWIND )
		{
			if ( par->delay != 0 )
			{
				snprintf ( buf, sizeof ( buf ), "\"%s\" -w %d \"%s\"\n", str_dopusrt_path, par->delay,
						   globstring[STR_PRESS_MOUSE_BUTTON] );
				if ( ! write_script ( funcdata->output_file, buf ) )
				{
					goto freeargs;
				}
			}
			if ( msgport )
			{
				snprintf ( buf, sizeof ( buf ), "\"%s\" -p %s\n", str_dopusrt_path, portname );
				if ( ! write_script ( funcdata->output_file, buf ) )
				{
					goto freeargs;
				}
			}
			if ( ! write_script ( funcdata->output_file, "EndCLI >NIL:\n" ) )
			{
				goto freeargs;
			}
		}

		if ( ! IDOS->Close ( funcdata->output_file ) )
		{
			funcdata->output_file = 0;
			doerror ( -1 );
			goto freeargs;
		}

		funcdata->output_file = 0;
		input				  = IDOS->Open ( "NIL:", MODE_OLDFILE );
		output				  = 0;

		if ( flags & FLAG_OUTFILE )
		{
			output = IDOS->Open ( funcdata->tempfile, MODE_NEWFILE );
			otemp  = output != 0;
		}

		if ( ! output )
		{
			output = IDOS->Open ( "NIL:", MODE_NEWFILE );
		}

		if ( ( ! input ) || ( ! output ) )
		{
			doerror ( -1 );

			if ( input )
			{
				IDOS->Close ( input );
			}

			if ( output )
			{
				IDOS->Close ( output );
			}

			goto freeargs;
		}

		endnotifies ();
		notificationsStopped = TRUE;

		if ( ( wb2f ) && ( ( ! ( flags & FLAG_ASYNC ) ) || ( ! ( flags & FLAG_DOPUSF ) ) ) )
		{
			IIntuition->WBenchToFront ();
		}

		oldmodes   = 0;
		pubname[0] = 0;

		if ( ( flags & FLAG_OUTWIND ) && ( ! wb2f ) && ( MainScreen ) )
		{
			oldmodes = IIntuition->SetPubScreenModes ( SHANGHAI );
			IIntuition->GetDefaultPubScreen ( pubname );
			IIntuition->SetDefaultPubScreen ( str_arexx_portname );
		}

		launchResult
			= IDOS->SystemTags ( buf2, SYS_Input, input, SYS_Output, output, SYS_Asynch, ( flags & FLAG_ASYNC ) != 0, TAG_END );

		if ( ( flags & FLAG_OUTWIND ) && ( ! wb2f ) && ( MainScreen ) )
		{
			IIntuition->SetDefaultPubScreen ( pubname[0] ? pubname : NULL );
			IIntuition->SetPubScreenModes ( oldmodes );
		}

		if ( ( launchResult == -1 ) || ( ! ( flags & FLAG_ASYNC ) ) )
		{
			if ( launchResult == -1 )
			{
				doerror ( -1 );
			}

			IDOS->Close ( input );
			IDOS->Close ( output );
		}

		if ( ( launchResult == -1 ) || ( ( msgport ) && ( launchResult != 0 ) ) )
		{
			goto freeargs;
		}

		keepScript = ( flags & FLAG_ASYNC ) != 0;

		if ( msgport )
		{
			IExec->SetSignal ( 0, SIGBREAKF_CTRL_C );

			FOREVER
			{
				msg = IExec->GetMsg ( msgport );

				if ( msg )
				{
					IExec->ReplyMsg ( msg );
					break;
				}

				bit = IExec->Wait ( ( 1UL << msgport->mp_SigBit ) | rexx_signalbit | SIGBREAKF_CTRL_C );

				if ( bit & SIGBREAKF_CTRL_C )
				{
					keepScript = TRUE;
					goto freeargs;
				}

				if ( bit & rexx_signalbit )
				{
					rexx_dispatch ( 0 );
				}
			}
		}

		okayflag = TRUE;

		if ( flags & FLAG_DOPUSF )
		{
			if ( MainScreen )
			{
				IIntuition->ScreenToFront ( MainScreen );
			}

			if ( ( Window ) && ! ( Window->Flags & WFLG_BACKDROP ) )
			{
				IIntuition->WindowToFront ( Window );
			}
		}

		if ( ! status_iconified && ! ( status_flags & STATUS_FROMHOTKEY ) )
		{
			if ( funcdata->rereadsource || flags & FLAG_SCANSRCE )
			{
				startgetdir ( funcdata->activewin, 0 );
				funcdata->reload_first = NULL;
			}
			if ( funcdata->rereaddest || flags & FLAG_SCANDEST )
			{
				startgetdir ( funcdata->inactivewin, 0 );
			}

			if ( flags & FLAG_RELOAD && funcdata->reload_first )
			{
				doreloadfiles ( funcdata );
			}
		}
	}

freeargs:
	if ( msgport )
	{
		IExec->Forbid ();

		while ( ( msg = IExec->GetMsg ( msgport ) ) )
		{
			IExec->ReplyMsg ( msg );
		}

		IExec->FreeSysObject ( ASOT_PORT, msgport );
		IExec->Permit ();
	}

	if ( funcdata->output_file )
	{
		IDOS->Close ( funcdata->output_file );
	}

	if ( ( funcdata->scriptname[0] ) && ( ! keepScript ) )
	{
		IDOS->Delete ( funcdata->scriptname );
	}

	funcdata->output_file = 0;
	funcdata->rereaddest = funcdata->rereadsource = 0;

	IDOpus->LFreeRemember ( &funcdata->arg_memkey );
	funcdata->arg_first	  = NULL;
	funcdata->arg_current = NULL;
	funcdata->arg_use	  = NULL;
	if ( ( otemp ) && ( ! keepScript ) )
	{
		if ( okayflag )
		{
			viewfile ( funcdata->tempfile, globstring[STR_TEMPORARY_OUTPUT_FILE], FUNC_SMARTREAD, NULL, 1, 0 );
		}

		IDOS->Delete ( funcdata->tempfile );
	}
	if ( ( haveScript ) && ( ! keepScript ) )
	{
		filePart	 = (STR)IDOS->FilePart ( funcdata->scriptname );
		filePart[-1] = 0;
		IDOS->Delete ( funcdata->scriptname );
	}

	funcdata->scriptname[0] = 0;
	IDOpus->LFreeRemember ( &rec_pathkey );
	funcdata->recursive_path = NULL;
	IDOpus->LFreeRemember ( &funcdata->reload_memkey );
	funcdata->reload_first	 = NULL;
	funcdata->reload_current = NULL;

	if ( Window && ! ( status_flags & STATUS_FROMHOTKEY ) )
	{
		unbusy ();
	}

	if ( status_flags & STATUS_VERIFYFAIL )
	{
		myabort ();
	}
	else if ( okayflag )
	{
		if ( ( Window ) && ( ! status_iconified ) && ( ! ( status_flags & STATUS_FROMHOTKEY ) ) )
		{
			if ( ( keepScript ) && ( otemp ) )
			{
				dostatustext ( funcdata->tempfile );
			}
			else
			{
				okay ();
			}
		}
		if ( flags & FLAG_ICONIFY && checkwindowquit () )
		{
			iconify ( 2, 0, 0 );
		}
	}

	if ( notificationsStopped )
	{
		startnotifies ();
	}

	return ( run && ( ! haveScript || okayflag ) );
}

int
getdummyfile ( struct Directory * fbuf, STR dirbuf, S32 dirbufsize )
{
	struct FileRequester * request;

	char path[PATHBUF_SIZE];
	BOOL result;

	if ( ! dirbuf[0] )
	{
		expand_path ( "", dirbuf );
	}

	request = IAsl->AllocAslRequestTags ( ASL_FileRequest, ASLFR_Window, Window, ASLFR_TitleText, globstring[STR_SELECT_A_FILE],
										  ASLFR_InitialFile, "", ASLFR_InitialDrawer, dirbuf, TAG_END );

	if ( ! request )
	{
		myabort ();

		return ( FALSE );
	}

	result = FALSE;

	if ( ( IAsl->AslRequestTags ( request, TAG_END ) ) && ( request->fr_File ) && ( request->fr_File[0] ) )
	{
		if ( ( request->fr_Drawer ) && ( request->fr_Drawer[0] ) )
		{
			result = strlcpy ( dirbuf, request->fr_Drawer, dirbufsize ) < (size_t)dirbufsize;
		}
		else
		{
			result = expand_path ( "", dirbuf );
		}

		if ( result )
		{
			result = ( strlcpy ( path, dirbuf, sizeof ( path ) ) < sizeof ( path ) )
					 && IDOS->AddPart ( path, request->fr_File, sizeof ( path ) ) && filloutdummy ( path, fbuf );
		}
	}

	IAsl->FreeAslRequest ( request );

	if ( ! result )
	{
		myabort ();
	}

	return ( result );
}

int
filloutdummy ( char * name, struct Directory * fbuf )
{
	struct ExamineData * data;

	data = NULL;

	if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, name, TAG_END ) ) )
	{
		fbuf->last = fbuf->next = NULL;
		strlcpy ( fbuf->name, data->Name, sizeof ( fbuf->name ) );
		fbuf->type = returntype ( data );
		if ( EXD_IS_FILE ( data ) )
		{
			fbuf->size = data->FileSize;
		}
		else
		{
			fbuf->size = -1;
		}
		fbuf->subtype	 = 0;
		fbuf->protection = data->Protection;
		fbuf->owner_id	 = data->OwnerUID;
		fbuf->group_id	 = data->OwnerGID;
		fbuf->comment = fbuf->dispstr = NULL;
		getprot ( fbuf->protection, fbuf->protbuf );
		seedate ( &data->Date, fbuf->datebuf, 1, sizeof ( fbuf->datebuf ) );
		IExec->CopyMem ( &data->Date, &fbuf->date, sizeof ( struct DateStamp ) );
		fbuf->selected = 1;

		IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );
		return 1;
	}

	return 0;
}

void
do_title_string ( char * string, char * buf, int ml, char * name, S32 bufsize )
{
	int a;
	int b;
	int c;

	if ( bufsize <= 0 )
	{
		return;
	}

	a = strlen ( string );
	c = 0;
	for ( b = 0; ( b < a ) && ( c < bufsize - 1 ); b++ )
	{
		if ( string[b] == '%' )
		{
			buf[c] = 0;

			if ( name )
			{
				strlcat ( buf, name, bufsize );
			}
			else
			{
				addreqfilename ( buf, data_active_window, bufsize );
			}

			c = strlen ( buf );
		}
		else
		{
			if ( ml && string[b] == '\\' )
			{
				buf[c] = '\n';
			}
			else
			{
				buf[c] = string[b];
			}

			++c;
		}
	}
	buf[c] = 0;
}

void
addreqfilename ( char * buf, int win, S32 bufsize )
{
	struct Directory * dir;

	if ( func_single_file[0] )
	{
		strlcat ( buf, func_single_file, bufsize );
	}
	else
	{
		dir = dopus_curwin[win]->firstentry;
		while ( dir )
		{
			if ( dir->selected && dir->type < 0 )
			{
				break;
			}

			dir = dir->next;
		}
		if ( dir && dir->selected && dir->type < 0 )
		{
			strlcat ( buf, dir->name, bufsize );
		}
	}
}

struct Directory *
custgetfirst ( struct function_data * funcdata )
{
	struct Directory * file;

	file = funcdata->entry_first;
	while ( file )
	{
		if ( ( file->type != 0 ) && ( file->selected ) && ( file->type != ENTRY_CUSTOM ) )
		{
			return ( file );
		}

		file = file->next;
	}
	return ( NULL );
}

void
custnextsel ( struct Directory ** dir )
{
	while ( *dir )
	{
		if ( ! ( *dir = ( *dir )->next ) )
		{
			break;
		}

		if ( ( *dir )->selected )
		{
			break;
		}
	}
}

int
check_dest_path ( struct function_data * funcdata )
{
	if ( funcdata->dest_path[0] )
	{
		return ( 1 );
	}

	if ( ( status_iconified || status_flags & STATUS_FROMHOTKEY )
		 && ( ( ! getdummypath ( funcdata->dest_path, STR_SELECT_DESTINATION_DIR, sizeof ( funcdata->dest_path ) ) )
			  || ! funcdata->dest_path[0] ) )
	{
		myabort ();
		return ( 0 );
	}
	if ( ! funcdata->dest_path[0] )
	{
		dostatustext ( globstring[STR_NO_DESTINATION_SELECTED] );
		simplerequest ( TDRIMAGE_ERROR, globstring[STR_NO_DESTINATION_SELECTED], globstring[STR_CONTINUE], NULL );
		return ( 0 );
	}
	return ( 1 );
}

S32
getdummypath ( STR dir, int title, S32 dirsize )
{
	struct FileRequester * asldreq;

	S32					   ret;

	ret = FALSE;

	if ( ! dir[0] )
	{
		expand_path ( "", dir );
	}

	if ( ( asldreq = IAsl->AllocAslRequestTags ( ASL_FileRequest, ASLFR_Window, Window, ASLFR_TitleText, globstring[title],
												 ASLFR_InitialDrawer, dir, ASLFR_DrawersOnly, TRUE, TAG_END ) ) )
	{
		if ( ( ret = IAsl->AslRequestTags ( asldreq, TAG_END ) ) )
		{
			if ( ! asldreq->fr_Drawer[0] )
			{
				ret = expand_path ( "", dir );
			}
			else
			{
				ret = strlcpy ( dir, asldreq->fr_Drawer, dirsize ) < (size_t)dirsize;
			}
		}
		IAsl->FreeAslRequest ( asldreq );
	}

	return ret;
}

void
build_default_string ( char * string, char * buffer, char * filename, char * sourcepath, char * destpath, S32 bufsize )
{
	const char * replacement;
	size_t		 pos;

	if ( bufsize <= 0 )
	{
		return;
	}

	pos		  = 0;
	buffer[0] = 0;

	while ( ( *string ) && ( pos < (size_t)bufsize - 1 ) )
	{
		replacement = NULL;

		if ( ( string[0] == '[' ) && ( string[1] ) && ( string[2] == ']' ) )
		{
			switch ( string[1] )
			{
				case 'f':
				{
					replacement = filename;
					break;
				}

				case 'o':
				{
					replacement = IDOS->FilePart ( filename );
					break;
				}

				case 's':
				{
					replacement = sourcepath;
					break;
				}

				case 'd':
				{
					replacement = destpath;
					break;
				}
			}
		}

		if ( replacement )
		{
			strlcpy ( buffer + pos, replacement, bufsize - pos );
			pos = strlen ( buffer );
			string += 3;
		}
		else
		{
			buffer[pos++] = *string++;
			buffer[pos]	  = 0;
		}
	}
}
