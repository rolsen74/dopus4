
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

S32
recursive_delete ( STR directory )
{
	struct ExamineData * entry;

	char   error_text[100];
	char   message[300];
	char   choices[100];
	S32	   child_result;
	BOOL   incomplete;
	size_t capacity;
	BOOL   unprotect;
	BOOL   deleted;
	PTR	   context;
	S32	   result;
	S32	   choice;
	S32	   error;
	STR	   path;

	context = IDOS->ObtainDirContextTags ( EX_StringName, directory, TAG_END );

	if ( ! context )
	{
		doerror ( IDOS->IoErr () );

		return ( -1 );
	}

	result	   = 0;
	incomplete = FALSE;

	while ( ( entry = IDOS->ExamineDir ( context ) ) )
	{
		if ( status_haveaborted )
		{
			result = -10;
			break;
		}

		capacity = strlen ( directory ) + strlen ( entry->Name ) + 2;
		path	 = doAllocVec ( capacity, MEMF_ANY );

		if ( ! path )
		{
			doerror ( ERROR_NO_FREE_STORE );
			result = -1;
			break;
		}

		strlcpy ( path, directory, capacity );

		if ( ! IDOS->AddPart ( path, entry->Name, capacity ) )
		{
			IExec->FreeVec ( path );
			doerror ( IDOS->IoErr () );
			result = -1;
			break;
		}

		if ( ( EXD_IS_DIRECTORY ( entry ) ) && ( ! EXD_IS_LINK ( entry ) ) )
		{
			child_result = recursive_delete ( path );

			if ( child_result )
			{
				IExec->FreeVec ( path );

				if ( child_result == -10 )
				{
					result = child_result;
					break;
				}

				incomplete = TRUE;
				continue;
			}
		}

		if ( ( str_filter_parsed[0] ) && ( ! IDOS->MatchPatternNoCase ( str_filter_parsed, entry->Name ) ) )
		{
			IExec->FreeVec ( path );
			incomplete = TRUE;
			continue;
		}

		dofilename ( entry->Name );
		unprotect = FALSE;

		while ( ! ( deleted = IDOS->Delete ( path ) ) )
		{
			error = IDOS->IoErr ();

			if ( error == ERROR_OBJECT_NOT_FOUND )
			{
				break;
			}

			if ( ( error == ERROR_DELETE_PROTECTED ) && ( ! unprotect ) )
			{
				if ( ( config->deleteflags & DELETE_SET ) || ( glob_unprotect_all ) )
				{
					choice = 1;
				}
				else
				{
					doerror ( error );
					geterrorstring ( error_text, error, sizeof ( error_text ) );
					snprintf ( message, sizeof ( message ), globstring[STR_ERROR_OCCURED], globstring[STR_DELETING], entry->Name,
							   error_text );
					strlcat ( message, globstring[STR_SELECT_UNPROTECT], sizeof ( message ) );
					snprintf ( choices, sizeof ( choices ), "%s|%s|%s|%s", globstring[STR_UNPROTECT],
							   globstring[STR_UNPROTECT_ALL], globstring[STR_SKIP], globstring[STR_ABORT] );
					choice = ra_simplerequest ( message, choices, REQIMAGE_WARNING );
				}

				if ( choice == 2 )
				{
					glob_unprotect_all = 1;
				}

				if ( ( choice == 1 ) || ( choice == 2 ) )
				{
					unprotect = TRUE;

					if ( IDOS->SetProtection ( path, 0 ) )
					{
						continue;
					}

					error = IDOS->IoErr ();
					doerror ( error );
					choice = checkerror ( globstring[STR_DELETING], entry->Name, error );
				}
			}
			else
			{
				doerror ( error );
				choice = checkerror ( globstring[STR_DELETING], entry->Name, error );
			}

			if ( choice == 1 )
			{
				continue;
			}

			if ( ! choice )
			{
				result = -10;
			}

			incomplete = TRUE;
			break;
		}

		if ( deleted )
		{
			if ( ( EXD_IS_FILE ( entry ) ) && ( ! EXD_IS_LINK ( entry ) ) )
			{
				dos_global_deletedbytes += entry->FileSize;
			}
		}

		IExec->FreeVec ( path );

		if ( result )
		{
			break;
		}
	}

	if ( ( ! result ) && ( IDOS->IoErr () != ERROR_NO_MORE_ENTRIES ) )
	{
		doerror ( IDOS->IoErr () );
		result = -1;
	}

	IDOS->ReleaseDirContext ( context );

	if ( result == -10 )
	{
		myabort ();
	}

	return ( result ? result : incomplete ? -1 : 0 );
}

S32
recursive_getbytes ( STR sourcename, S32 blocksize, S32 ignore )
{
	struct ExamineData * entry;

	PTR context;
	U64 blocks;
	S32 result;
	U64 size;

	if ( ! ignore )
	{
		dos_global_bytecount	= 0;
		dos_global_blocksneeded = 0;
		dos_global_files		= 0;
	}

	context = IDOS->ObtainDirContextTags ( EX_StringName, sourcename, EX_DoCurrentDir, TRUE, TAG_END );

	if ( ! context )
	{
		doerror ( IDOS->IoErr () );

		return ( -10 );
	}

	result = 0;

	while ( ( entry = IDOS->ExamineDir ( context ) ) )
	{
		if ( status_haveaborted )
		{
			result = -10;
			break;
		}

		if ( EXD_IS_LINK ( entry ) )
		{
			continue;
		}

		if ( EXD_IS_DIRECTORY ( entry ) )
		{
			if ( dos_global_blocksneeded >= INT32_MAX - 1 )
			{
				result = -10;
				break;
			}

			++dos_global_blocksneeded;
			result = recursive_getbytes ( entry->Name, blocksize, 1 );

			if ( result )
			{
				break;
			}
		}
		else if ( EXD_IS_FILE ( entry ) )
		{
			size   = entry->FileSize;
			blocks = 0;

			if ( blocksize > 0 )
			{
				blocks = size / blocksize + ( size % blocksize != 0 );

				if ( blocks > INT32_MAX )
				{
					result = -10;
					break;
				}

				blocks += blocks / 72 + 1;
			}

			if ( ( size > INT64_MAX - dos_global_bytecount ) || ( dos_global_files == UINT32_MAX )
				 || ( blocks >= INT32_MAX - dos_global_blocksneeded ) )
			{
				result = -10;
				break;
			}

			dos_global_bytecount += size;
			dos_global_files++;
			dos_global_blocksneeded += blocks;
		}
	}

	if ( ( ! result ) && ( IDOS->IoErr () != ERROR_NO_MORE_ENTRIES ) )
	{
		doerror ( IDOS->IoErr () );
		result = -10;
	}

	IDOS->ReleaseDirContext ( context );

	return ( result );
}

S32
huntfunc ( struct Hook * hook UNUSED, STR matchstring, struct ExamineData * data )
{
	S32 ret;

	ret = TRUE;

	if ( matchstring )
	{
		if ( EXD_IS_FILE ( data ) )
		{
			dos_global_bytecount += data->FileSize;
			ret = IDOS->MatchPatternNoCase ( matchstring, data->Name );
		}
	}

	return ret;
}

S32
recursive_hunt ( STR sourcename )
{
	struct ExamineData * data;
	struct Hook *		 hunthook;

	STR					 newsourcename;
	PTR					 context;
	S32					 ret;
	S32					 y;

	ret = 0;

	if ( ( hunthook = IExec->AllocSysObjectTags ( ASOT_HOOK, ASOHOOK_Entry, huntfunc, TAG_END ) ) )
	{
		if ( ( context = IDOS->ObtainDirContextTags ( EX_StringName, sourcename, EX_MatchString, str_hunt_name_parsed,
													  EX_MatchFunc, hunthook, TAG_END ) ) )
		{
			while ( ( data = IDOS->ExamineDir ( context ) ) )
			{
				if ( status_haveaborted )
				{
					myabort ();
					ret = -10;
					break;
				}

				if ( ( EXD_IS_DIRECTORY ( data ) ) && ( ! EXD_IS_LINK ( data ) ) )
				{
					if ( ( newsourcename = doAllocVec ( strlen ( sourcename ) + strlen ( data->Name ) + 2, MEMF_ANY ) ) )
					{
						strlcpy ( newsourcename, sourcename, strlen ( sourcename ) + strlen ( data->Name ) + 2 );
						if ( IDOS->AddPart ( newsourcename, data->Name, strlen ( sourcename ) + strlen ( data->Name ) + 2 ) )
						{
							y = recursive_hunt ( newsourcename );
						}
						else
						{
							doerror ( IDOS->IoErr () );
							y = -10;
						}
						if ( y > 0 )
						{
							ret += y;
						}
						else if ( y == -10 )
						{
							ret = -10;
						}
						else if ( y == -3 )
						{
							ret = -3;
						}
						IExec->FreeVec ( newsourcename );
					}
					else
					{
						ret = -10;
					}
				}
				if ( EXD_IS_FILE ( data ) )
				{
					char gadfmt[100];
					STR	 textfmt;
					int	 len;
					int	 x;

					len = strlen ( globstring[STR_FOUND_A_MATCH] ) + strlen ( sourcename ) + strlen ( data->Name ) + 4;

					if ( ( textfmt = doAllocVec ( len, MEMF_ANY ) ) )
					{
						snprintf ( textfmt, len, globstring[STR_FOUND_A_MATCH], data->Name, sourcename );
						snprintf ( gadfmt, 100, "%s|%s|%s", globstring[STR_OKAY], globstring[STR_SKIP], globstring[STR_ABORT] );
						if ( ( x = ra_simplerequest ( textfmt, gadfmt, REQIMAGE_INFO ) ) == 1 )
						{
							if ( ! status_iconified )
							{
								unbusy ();
								advancebuf ( data_active_window, 1 );
								strlcpy ( str_pathbuffer[data_active_window], sourcename, sizeof ( str_pathbuffer[0] ) );
								startgetdir ( data_active_window, 3 );
								busy ();
							}
							ret = -3;
						}
						else if ( x == 2 )
						{
							ret++; // = 0;
						}
						else if ( x == 0 )
						{
							ret = -10;
						}
						IExec->FreeVec ( textfmt );
					}
					else
					{
						ret = -3;
					}
				}

				if ( ( ret == -3 ) || ( ret == -10 ) )
				{
					break;
				}
			}
			if ( ( ret >= 0 ) && ( IDOS->IoErr () != ERROR_NO_MORE_ENTRIES ) )
			{
				doerror ( IDOS->IoErr () );
				ret = -10;
			}

			IDOS->ReleaseDirContext ( context );
		}
		else
		{
			doerror ( IDOS->IoErr () );
			ret = -10;
		}

		IExec->FreeSysObject ( ASOT_HOOK, hunthook );
	}
	else
	{
		doerror ( ERROR_NO_FREE_STORE );
		ret = -10;
	}

	return ( ret );
}
