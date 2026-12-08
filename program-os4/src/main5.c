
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
copyfile ( STR src, STR dst, int * err, STR password, S32 encryptstate )
{
	struct ExamineData *existing;
	struct ExamineData *data;
	struct DateStamp	*dsp;
	struct DateStamp	ds;

	static S64 buffer_size = 512 * 16384;
	size_t		 directory_size;
	unsigned int seed;
	int			 parent_length;
	char *		 directory;
	S64			 transferred;
	int			 have_backup;
	S64			 size_total;
	BPTR		 outhandle;
	S64			 remaining;
	BPTR		 inhandle;
	S64			 readsize;
	char *staged;
	char *backup;
	int			 progress;
	int			 attempt;
	U8 *		 buffer;
	S64			 length;
	int			 result;
	BPTR		 lock;
	int			 i;

	*err		= 0;
	result		= 0;
	have_backup = FALSE;
	inhandle	= 0;
	outhandle	= 0;
	directory	= NULL;
	staged		= NULL;
	backup		= NULL;
	lock		= 0;
	progress	= config->dynamicflags & UPDATE_PROGRESSIND_COPY;
	data		= IDOS->ExamineObjectTags ( EX_StringName, src, TAG_END );

	if ( ! data )
	{
		goto done;
	}

	if ( ( ! EXD_IS_FILE ( data ) ) || ( data->FileSize < 0 ) )
	{
		*err = ERROR_OBJECT_WRONG_TYPE;
		goto done;
	}

	if ( data->Protection & EXDF_READ )
	{
		*err = ERROR_READ_PROTECTED;
		goto done;
	}

	if ( ( data->FileSize > 0 ) && ( ! copybuffer ) )
	{
		while ( buffer_size > 512 )
		{
			copybuffer = doAllocVec ( buffer_size + 512, MEMF_ANY );

			if ( copybuffer )
			{
				break;
			}

			buffer_size /= 2;
		}

		if ( ! copybuffer )
		{
			*err = ERROR_NO_FREE_STORE;
			goto done;
		}
	}

	inhandle = IDOS->Open ( src, MODE_OLDFILE );

	if ( ! inhandle )
	{
		goto done;
	}

	/* A private directory makes opening the temporary file exclusive. */
	parent_length  = IDOS->FilePart ( dst ) - dst;
	directory_size = parent_length + sizeof ( ".dopus-00000000" );
	directory	   = doAllocVec ( directory_size, MEMF_ANY );

	if ( ! directory )
	{
		*err = ERROR_NO_FREE_STORE;
		goto done;
	}

	for ( attempt = 0; attempt < 8; ++attempt )
	{
		snprintf ( directory, directory_size, "%.*s.dopus-%08lx", parent_length, dst, (unsigned long)IUtility->GetUniqueID () );
		lock = IDOS->CreateDir ( directory );

		if ( lock )
		{
			IDOS->UnLock ( lock );
			break;
		}

		*err = IDOS->IoErr ();

		if ( *err != ERROR_OBJECT_EXISTS )
		{
			break;
		}
	}

	if ( ! lock )
	{
		IExec->FreeVec ( directory );
		directory = NULL;
		goto done;
	}

	*err   = 0;
	staged = IUtility->ASPrintf ( "%s/new", directory );
	backup = IUtility->ASPrintf ( "%s/previous", directory );

	if ( ( ! staged ) || ( ! backup ) )
	{
		*err = ERROR_NO_FREE_STORE;
		goto done;
	}

	outhandle = IDOS->Open ( staged, MODE_NEWFILE );

	if ( ! outhandle )
	{
		goto done;
	}

	if ( password )
	{
		seed = 1;

		for ( i = 0; password[i]; ++i )
		{
			seed *= (unsigned int)password[i];
		}

		srand ( seed );
	}

	remaining	= data->FileSize;
	size_total	= remaining > INT64_MAX / 2 ? INT64_MAX : remaining * 2;
	transferred = 0;
	buffer		= (U8 *)copybuffer;
	arbiter_command ( ARBITER_PROGRESS_UPDATE, 0, 0, 0, size_total, data->Name, 0 );

	while ( remaining > 0 )
	{
		if ( status_haveaborted )
		{
			result = -1;
			goto done;
		}

		readsize = remaining > buffer_size ? buffer_size : remaining;
		length	 = IDOS->Read ( inhandle, buffer, readsize );

		if ( length != readsize )
		{
			*err = length < 0 ? IDOS->IoErr () : ERROR_SEEK_ERROR;
			goto done;
		}

		if ( password )
		{
			for ( i = 0; i < length; ++i )
			{
				U8 mask;

				mask	  = rand ();
				buffer[i] = encryptstate ? buffer[i] + mask : buffer[i] - mask;
			}
		}

		length = IDOS->Write ( outhandle, buffer, readsize );

		if ( length != readsize )
		{
			*err = length < 0 ? IDOS->IoErr () : ERROR_DISK_FULL;
			goto done;
		}

		remaining -= readsize;

		if ( progress )
		{
			transferred = transferred > INT64_MAX - readsize * 2 ? INT64_MAX : transferred + readsize * 2;
			arbiter_command ( ARBITER_PROGRESS_UPDATE, 0, 0, transferred, size_total, data->Name, 0 );
		}
	}

	if ( status_haveaborted )
	{
		result = -1;
		goto done;
	}

	length = IDOS->GetFileSize ( inhandle );

	if ( length != data->FileSize )
	{
		*err = length < 0 ? IDOS->IoErr () : ERROR_OBJECT_IN_USE;
		goto done;
	}

	IDOS->Close ( inhandle );
	inhandle = 0;

	if ( ! IDOS->Close ( outhandle ) )
	{
		outhandle = 0;
		goto done;
	}

	outhandle = 0;
	existing  = IDOS->ExamineObjectTags ( EX_StringName, dst, TAG_END );

	if ( existing )
	{
		if ( ! EXD_IS_FILE ( existing ) )
		{
			*err = ERROR_OBJECT_WRONG_TYPE;
		}
		else if ( existing->Protection & EXDF_WRITE )
		{
			*err = ERROR_WRITE_PROTECTED;
		}
		else if ( existing->Protection & EXDF_DELETE )
		{
			*err = ERROR_DELETE_PROTECTED;
		}

		IDOS->FreeDosObject ( DOS_EXAMINEDATA, existing );

		if ( *err )
		{
			goto done;
		}

		if ( ! IDOS->Rename ( dst, backup ) )
		{
			goto done;
		}

		have_backup = TRUE;
	}
	else if ( IDOS->IoErr () != ERROR_OBJECT_NOT_FOUND )
	{
		goto done;
	}

	if ( ! IDOS->Rename ( staged, dst ) )
	{
		*err = IDOS->IoErr ();

		if ( have_backup )
		{
			/* Keep the backup if a concurrent operation blocks restoration. */
			IDOS->Rename ( backup, dst );
		}

		goto done;
	}

	if ( have_backup )
	{
		IDOS->Delete ( backup );
	}

	if ( config->copyflags & COPY_DATE )
	{
		IDOS->SetFileDate ( dst, &data->Date );
		dsp = &data->Date;
	}
	else
	{
		IDOS->DateStamp ( &ds );
		dsp = &ds;
	}

	copy_datestamp ( dsp, &dos_copy_date );

	dos_copy_protection = data->Protection;
	dos_copy_comment[0] = 0;

	if ( ( config->copyflags & COPY_NOTE ) && ( data->Comment ) )
	{
		IDOS->SetComment ( dst, data->Comment );
		strlcpy ( dos_copy_comment, data->Comment, sizeof ( dos_copy_comment ) );
	}

	if ( config->copyflags & COPY_PROT )
	{
		IDOS->SetProtection ( dst, data->Protection & ( ( config->copyflags & COPY_COPYARC ) ? ~0 : ~FIBF_ARCHIVE ) );
	}

	result = 1;

done:
	if ( ( ! result ) && ( ! *err ) )
	{
		*err = IDOS->IoErr ();

		if ( ! *err )
		{
			*err = ERROR_OBJECT_IN_USE;
		}
	}

	if ( inhandle )
	{
		IDOS->Close ( inhandle );
	}

	if ( outhandle )
	{
		IDOS->Close ( outhandle );
	}

	if ( staged )
	{
		if ( result != 1 )
		{
			IDOS->Delete ( staged );
		}

		IExec->FreeVec ( staged );
	}

	if ( backup )
	{
		IExec->FreeVec ( backup );
	}

	if ( directory )
	{
		IDOS->Delete ( directory );
		IExec->FreeVec ( directory );
	}

	if ( data )
	{
		IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );
	}

	return ( result );
}

struct Directory *
checktot ( struct DirectoryWindow * dir )
{
	struct Directory * first;

	if ( ! dir )
	{
		return ( NULL );
	}

	first = dir->firstentry;
	while ( first )
	{
		if ( first->selected && first->type <= ENTRY_FILE )
		{
			break;
		}

		first = first->next;
	}
	return ( first );
}

struct Directory *
checkdirtot ( struct DirectoryWindow * dir )
{
	struct Directory * first;

	if ( ! dir )
	{
		return ( NULL );
	}

	first = dir->firstentry;
	while ( first )
	{
		if ( first->selected && ENTRYTYPE ( first->type ) == ENTRY_DIRECTORY )
		{
			break;
		}

		first = first->next;
	}
	return ( first );
}

struct Directory *
checkdevtot ( struct DirectoryWindow * dir )
{
	struct Directory * first;

	if ( ! dir )
	{
		return ( NULL );
	}

	first = dir->firstentry;
	while ( first )
	{
		if ( first->selected && first->type == ENTRY_DEVICE )
		{
			break;
		}

		first = first->next;
	}
	return ( first );
}

struct Directory *
checkalltot ( struct DirectoryWindow * dir )
{
	struct Directory * first;

	if ( ! dir )
	{
		return ( NULL );
	}

	first = dir->firstentry;
	while ( first )
	{
		if ( first->selected && first->type != ENTRY_DEVICE && first->type != ENTRY_CUSTOM )
		{
			break;
		}

		first = first->next;
	}
	return ( first );
}

struct Directory *
findfile ( struct DirectoryWindow * dir, STR name, int * count )
{
	struct Directory * find;

	if ( dir )
	{
		//		Reinstated - Was Moved to dofindfile() in main 15.c
		if ( str_arcorgname[0] ) /* required for double-click */
		{
			name = str_arcorgname;
		}

		find = dir->firstentry;

		if ( count )
		{
			*count = 0;
		}

		while ( find )
		{
			if ( IUtility->Stricmp ( name, find->name ) == 0 )
			{
				return ( find );
			}

			find = find->next;

			if ( count )
			{
				++( *count );
			}
		}
	}
	return ( NULL );
}

int
delfile ( STR name, STR nam, STR errs, int unprotect, S32 errcheck )
{
	int recplus;
	int suc;
	int err;
	int try;
	int a;

	try = 0;
	recplus = 0;

loop:
	if ( ( suc = IDOS->Delete ( name ) ) == 0 )
	{
		if ( ( err = IDOS->IoErr () ) == ERROR_OBJECT_NOT_FOUND )
		{
			suc = 1;
		}
		else
		{
			if ( err == ERROR_DIRECTORY_NOT_EMPTY )
			{
				return ( -2 );
			}
			else if ( err == ERROR_DELETE_PROTECTED && try == 0 )
			{
				if ( ! ( config->deleteflags & DELETE_SET ) )
				{
					if ( unprotect == 0 )
					{
						char textformat[400];
						char gadformat[100];
						char errortext[100];

						doerror ( ERROR_DELETE_PROTECTED );
						geterrorstring ( errortext, ERROR_DELETE_PROTECTED, sizeof ( errortext ) );
						snprintf ( textformat, sizeof ( textformat ), globstring[STR_ERROR_OCCURED], globstring[STR_DELETING],
								   nam, errortext );
						strlcat ( textformat, globstring[STR_SELECT_UNPROTECT], sizeof ( textformat ) );
						snprintf ( gadformat, sizeof ( gadformat ), "%s|%s|%s|%s", globstring[STR_UNPROTECT],
								   globstring[STR_UNPROTECT_ALL], globstring[STR_SKIP], globstring[STR_ABORT] );
						if ( ! ( a = ra_simplerequest ( textformat, gadformat, REQIMAGE_WARNING ) ) )
						{
							return ( -1 );
						}
						if ( a == 3 )
						{
							return ( 0 );
						}
						if ( a == 2 )
						{
							glob_unprotect_all = 1;
							recplus			   = 1;
							//							unprotect = 1;
						}
					}
				}
				try
					= 1;
				IDOS->SetProtection ( name, 0 );
				goto loop;
			}
			else if ( ! errcheck )
			{
				return ( -2 );
			}
			doerror ( err );
			if ( ( a = checkerror ( errs, nam, err ) ) == 3 )
			{
				return ( -1 );
			}
			if ( a == 1 )
			{
				goto loop;
			}
		}
	}
	else
	{
		if ( recplus )
		{
			suc = 2;
		}
		else
		{
			suc = 1;
		}
	}
	return ( suc );
}

int
getwildrename ( STR sname, STR dname, STR name, STR newn, size_t capacity )
{
	size_t		 destination_stars;
	const char * destination;
	size_t		 source_length;
	size_t		 source_stars;
	size_t		 name_length;
	size_t		 pattern;
	size_t		 written;
	size_t		 stride;
	size_t		 index;
	U8 *		 matches;
	int			 matched;
	char		 ch;

	if ( ! capacity )
	{
		return ( 0 );
	}

	source_stars	  = 0;
	destination_stars = 0;

	for ( pattern = 0; sname[pattern]; ++pattern )
	{
		source_stars += sname[pattern] == '*';
	}

	for ( destination = dname; *destination; ++destination )
	{
		destination_stars += *destination == '*';
	}

	if ( source_stars != destination_stars )
	{
		return ( 0 );
	}

	source_length = pattern;
	name_length	  = strlen ( name );
	stride		  = name_length + 1;

	if ( source_length + 1 > SIZE_MAX / stride )
	{
		return ( 0 );
	}

	matches = doAllocVec ( ( source_length + 1 ) * stride, MEMF_ANY | MEMF_CLEAR );

	if ( ! matches )
	{
		return ( 0 );
	}

	/* Each cell records whether the remaining pattern matches the remaining name. */
	matches[source_length * stride + name_length] = TRUE;

	for ( pattern = source_length; pattern > 0; --pattern )
	{
		ch = sname[pattern - 1];

		for ( index = stride; index > 0; --index )
		{
			if ( ch == '*' )
			{
				matches[( pattern - 1 ) * stride + index - 1]
					= ( matches[pattern * stride + index - 1] )
					  || ( ( index < stride ) && ( matches[( pattern - 1 ) * stride + index] ) );
			}
			else if ( ( index < stride ) && ( tolower ( (U8)ch ) == tolower ( (U8)name[index - 1] ) ) )
			{
				matches[( pattern - 1 ) * stride + index - 1] = matches[pattern * stride + index];
			}
		}
	}

	matched		= matches[0];
	written		= 0;
	destination = dname;
	index		= 0;

	if ( matched )
	{
		for ( pattern = 0; pattern < source_length; ++pattern )
		{
			if ( sname[pattern] == '*' )
			{
				while ( ( *destination != '*' ) && ( written < capacity - 1 ) )
				{
					newn[written++] = *destination++;
				}

				if ( *destination != '*' )
				{
					matched = 0;
					break;
				}

				++destination;

				/* Prefer the earliest capture that allows the rest to match. */
				while ( ( ! matches[( pattern + 1 ) * stride + index] ) && ( written < capacity - 1 ) )
				{
					newn[written++] = name[index++];
				}

				if ( ! matches[( pattern + 1 ) * stride + index] )
				{
					matched = 0;
					break;
				}
			}
			else
			{
				++index;
			}
		}

		if ( ( matched ) && ( strlcpy ( newn + written, destination, capacity - written ) >= capacity - written ) )
		{
			matched = 0;
		}
	}

	IExec->FreeVec ( matches );

	if ( ! matched )
	{
		newn[0] = 0;
	}

	return ( matched );
}

void
update_buffer_stamp ( int win, int true )
{
	struct DirectoryWindow * dirwin;

	char					 dirbuf[2048];

	if ( win == -1 || ! ( config->dirflags & DIRFLAGS_REREADOLD ) )
	{
		return;
	}

	dirwin = dopus_curwin[win];
	strlcpy ( dirbuf, str_pathbuffer[win], sizeof ( dirbuf ) );
	for ( ;; )
	{
		if ( true )
		{
			struct ExamineData * data;

			data = NULL;

			if ( ( data = IDOS->ExamineObjectTags ( EX_StringName, dirbuf, TAG_END ) ) )
			{
				copy_datestamp ( &data->Date, &dirwin->dirstamp );
				IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );
			}
			if ( ! ( doparent ( dirbuf, sizeof ( dirbuf ) ) ) || ! ( dirwin = findbuffer ( dirbuf, win, 0, 1 ) ) )
			{
				break;
			}
		}
		else
		{
			if ( ! ( dirwin = dirwin->next ) || dirwin == dopus_curwin[win] )
			{
				break;
			}

			if ( strncmp ( dirwin->directory, dirbuf, strlen ( dirbuf ) ) == 0 )
			{
				dirwin->dirstamp.ds_Days   = 0;
				dirwin->dirstamp.ds_Minute = 0;
				dirwin->dirstamp.ds_Tick   = 0;
			}
		}
	}
}

int
check_key_press ( struct dopusfunction * func, U16 code, U16 qual )
{
	if ( ! func->function || ! func->function[0] || ( func->key == 0xff && func->qual == 0 ) || func->qual != qual )
	{
		return ( 0 );
	}
	if ( func->key == 0xff || func->key == code )
	{
		return ( 1 );
	}
	return ( 0 );
}
