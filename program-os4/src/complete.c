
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
do_path_completion ( int win, U16 qual )
{
	struct complete_entry *curentry;
	struct complete_entry *addpos;
	struct complete_entry *entry;

	char				   match[FILEBUF_SIZE];
	char				   path[256];
	char				   completed[sizeof ( path )];
	char				   *ptr;
	int new;
	int a;

	new = 0;

	if ( strlcpy ( path, str_pathbuffer[win], sizeof ( path ) ) >= sizeof ( path ) )
	{
		goto failed;
	}

	a = strlen ( path );

	if ( a > 0 && ( path[a - 1] == '/' || path[a - 1] == ':' ) )
	{
		match[0] = 0;
	}
	else if ( ( ptr = (STR)IDOS->FilePart ( path ) ) )
	{
		if ( strlcpy ( match, ptr, sizeof ( match ) ) >= sizeof ( match ) )
		{
			goto failed;
		}
		*ptr = 0;
	}
	else
	{
		return;
	}

	if ( ( ! completion[win].firstentry ) || ( strcmp ( completion[win].path, path ) != 0 ) )
	{
		new = 1;
	}
	else if ( strcmp ( completion[win].match, match ) != 0 )
	{
		entry = completion[win].firstentry;
		while ( entry )
		{
			if ( strcmp ( match, entry->name ) == 0 )
			{
				break;
			}

			entry = entry->next;
		}
		if ( ! entry )
		{
			new = 1;
		}
		else if ( entry != completion[win].currententry )
		{
			completion[win].currententry = entry;
			goto docomplete;
		}
	}

	if ( new )
	{
		PTR context;

		context = NULL;

		strlcpy ( completion[win].match, match, sizeof ( completion[win].match ) );
		strlcpy ( completion[win].path, path, sizeof ( completion[win].path ) );
		IDOpus->LFreeRemember ( &completion[win].memory );
		completion[win].firstentry	 = NULL;
		completion[win].currententry = NULL;

		busy ();

		if ( ( context = IDOS->ObtainDirContextTags ( EX_StringName, path, TAG_END ) ) )
		{
			struct ExamineData * data;

			data = NULL;

			while ( ( data = IDOS->ExamineDir ( context ) ) )
			{
				if ( status_haveaborted )
				{
					break;
				}

				if ( EXD_IS_DIRECTORY ( data )
					 && ( ! match[0] || IUtility->Strnicmp ( data->Name, match, strlen ( match ) ) == 0 ) )
				{
					strlcpy ( completed, path, sizeof ( completed ) );

					if ( ( strlen ( data->Name ) >= sizeof ( entry->name ) )
						 || ( ! IDOS->AddPart ( completed, data->Name, sizeof ( completed ) ) ) )
					{
						continue;
					}

					if ( ( entry
						   = IDOpus->LAllocRemember ( &completion[win].memory, sizeof ( struct complete_entry ), MEMF_CLEAR ) ) )
					{
						strlcpy ( entry->name, data->Name, sizeof ( entry->name ) );
						addpos	 = completion[win].firstentry;
						curentry = NULL;
						while ( addpos )
						{
							curentry = addpos;

							if ( strcmp ( addpos->name, entry->name ) > 0 )
							{
								break;
							}

							addpos = addpos->next;
						}
						if ( addpos )
						{
							entry->next	 = addpos;
							entry->last	 = addpos->last;
							addpos->last = entry;
							if ( entry->last )
							{
								entry->last->next = entry;
							}
							if ( addpos == completion[win].firstentry )
							{
								completion[win].firstentry = entry;
							}
						}
						else
						{
							if ( curentry )
							{
								curentry->next = entry;
								entry->last	   = curentry;
							}
							else
							{
								completion[win].firstentry = entry;
							}
						}
					}
				}
			}
			IDOS->ReleaseDirContext ( context );
		}

		unbusy ();

		if ( status_haveaborted )
		{
			IDOpus->LFreeRemember ( &completion[win].memory );
			completion[win].firstentry = NULL;
			myabort ();

			goto failed;
		}
	}

	if ( completion[win].currententry )
	{
		if ( qual & IEQUALIFIER_ANYSHIFT )
		{
			completion[win].currententry = completion[win].currententry->last;
		}
		else
		{
			completion[win].currententry = completion[win].currententry->next;
		}
	}

	if ( ! completion[win].currententry )
	{
		if ( qual & IEQUALIFIER_ANYSHIFT )
		{
			entry = completion[win].firstentry;

			while ( entry && entry->next )
			{
				entry = entry->next;
			}

			completion[win].currententry = entry;
		}
		else
		{
			completion[win].currententry = completion[win].firstentry;
		}

		if ( ! completion[win].currententry )
		{
			goto failed;
		}
	}
docomplete:
	strlcpy ( completed, path, sizeof ( completed ) );

	if ( ! IDOS->AddPart ( completed, completion[win].currententry->name, sizeof ( completed ) ) )
	{
		goto failed;
	}

	strlcpy ( str_pathbuffer[win], completed, sizeof ( str_pathbuffer[win] ) );
	IDOpus->RefreshStrGad ( &path_strgadget[win], Window );
	IDOpus->ActivateStrGad ( &path_strgadget[win], Window );

	return;

failed:
	IIntuition->DisplayBeep ( NULL );
	IDOpus->ActivateStrGad ( &path_strgadget[win], Window );
}
