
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
doassign ( int rexx )
{
	struct Directory *next;
	struct Directory *dev;

	char   buf[FILEBUF_SIZE];
	char   buf1[256];
	BOOL   expanded;
	size_t length;
	int	   blank;
	BPTR   lock;
	int	   tot;
	int	   a;

	a	  = 0;
	blank = 0;
	tot	  = 0;

	if ( status_iconified )
	{
		return;
	}

	buf[0] = 0;
	if ( checkdevtot ( dopus_curwin[data_active_window] ) )
	{
		dev = dopus_curwin[data_active_window]->firstentry;
		while ( dev )
		{
			next = dev->next;
			if ( ( dev->selected ) && ( dev->type == ENTRY_DEVICE )
				 && ( ( dev->size == DLT_DIRECTORY ) || ( dev->size == DLT_LATE ) || ( dev->size == DLT_NONBINDING ) ) )
			{
				tot = 0;
				if ( ! blank )
				{
					expanded = expand_path ( dev->name, buf1 );

					if ( ! expanded )
					{
						strlcpy ( buf1, dev->name, sizeof ( buf1 ) );
					}

					if ( ( ! whatsit ( globstring[STR_ENTER_ASSIGN_NAME], sizeof ( buf1 ) - 1, buf1, (STR)-1 ) ) )
					{
						myabort ();
						return;
					}
					if ( ( ! expanded ) && ( strcmp ( buf1, dev->name ) == 0 ) )
					{
						dev = next;
						continue;
					}

					if ( ! buf1[0] )
					{
						blank = 1;
					}
				}
				strlcpy ( buf, dev->name, sizeof ( buf ) );
				length = strlen ( buf );

				if ( ( length > 0 ) && ( buf[length - 1] == ':' ) )
				{
					buf[length - 1] = 0;
				}
				if ( blank )
				{
					a = IDOS->AssignLock ( buf, 0 );
				}
				else
				{
					switch ( dev->size )
					{
						case DLT_DIRECTORY:
							if ( ( lock = IDOS->Lock ( buf1, ACCESS_READ ) ) )
							{
								if ( ! ( a = IDOS->AssignLock ( buf, lock ) ) )
								{
									IDOS->UnLock ( lock );
								}
							}
							else
							{
								a = 0;
							}

							break;
						case DLT_LATE:
							a = IDOS->AssignLate ( buf, buf1 );
							break;
						case DLT_NONBINDING:
							a = IDOS->AssignPath ( buf, buf1 );
							break;
					}
				}
				if ( ! a )
				{
					dostatustext ( globstring[STR_CANT_CANCEL_ASSIGN] );
				}
				else
				{
					tot = 1;

					if ( blank )
					{
						removefile ( dev, dopus_curwin[data_active_window], data_active_window, TRUE );
					}
					else
					{
						unselect ( data_active_window, dev );
					}
				}
			}
			dev = next;
		}
		if ( tot )
		{
			okay ();
		}

		return;
	}
	if ( str_pathbuffer[data_active_window][0] == 0 )
	{
		return;
	}

	if ( ! rexx )
	{
		if ( ( ! whatsit ( globstring[STR_ENTER_DEVICE_NAME], 31, buf, NULL ) ) )
		{
			myabort ();
			return;
		}
	}
	else
	{
		strlcpy ( buf, rexx_args[0], sizeof ( buf ) );
	}
	for ( U32 a = 0; a < strlen ( buf ); a++ )
	{
		if ( buf[a] == ':' || buf[a] == '/' )
		{
			buf[a] = 0;
		}
	}
	if ( ( IDOS->AssignPath ( buf, str_pathbuffer[data_active_window] ) ) )
	{
		okay ();
	}
	else
	{
		dostatustext ( globstring[STR_ASSIGN_FAILED] );
	}
}

int
checkdest ( int w )
{
	if ( ! status_iconified && w > -1 && str_pathbuffer[w][0] == 0 )
	{
		dostatustext ( globstring[STR_NO_DESTINATION_SELECTED] );
		simplerequest ( TDRIMAGE_INFO, globstring[STR_NO_DESTINATION_SELECTED], globstring[STR_CONTINUE], NULL );
		return ( 0 );
	}
	return ( 1 );
}

int
checksame ( char * src, char * dst, int type )
{
	BPTR lk1;
	BPTR lk2;
	int	 ret;

	lk1 = IDOS->Lock ( src, ACCESS_READ );
	lk2 = IDOS->Lock ( dst, ACCESS_READ );
	if ( ! ( lk1 ) || ! ( lk2 ) )
	{
		IDOS->UnLock ( lk1 );
		IDOS->UnLock ( lk2 );
		return ( LOCK_DIFFERENT );
	}
	ret = IDOS->SameLock ( lk1, lk2 );
	if ( ( ret == LOCK_SAME ) && ( type < 2 ) )
	{
		int a;

		a = ( type ? STR_CANT_OVERCOPY_FILES : STR_CANT_COPY_DIR_TO_ITSELF );

		dostatustext ( globstring[a] );
		simplerequest ( TDRIMAGE_WARNING, globstring[a], globstring[STR_CONTINUE], NULL );
	}
	IDOS->UnLock ( lk1 );
	IDOS->UnLock ( lk2 );
	return ( ret );
}

S32
getreal ( char * name, STR realname, int size )
{ // Returns complete path of file in primary assignment of multi-assigns
	struct DevProc * devproc;

	BOOL resolved;
	PTR	 wsave;
	STR	 file;

	if ( ! name )
	{
		return ( FALSE );
	}

	file = strchr ( name, ':' );

	if ( ( ! file ) || ( file == name ) )
	{
		return ( FALSE );
	}

	resolved = FALSE;
	wsave	 = IDOS->SetProcWindow ( (PTR)-1L );
	devproc	 = IDOS->GetDeviceProc ( name, NULL );

	if ( devproc )
	{
		if ( ( devproc->dvp_Flags & DVPF_ASSIGN )
			 && ( IDOS->DevNameFromLock ( devproc->dvp_Lock, realname, size, DN_FULLPATH ) ) )
		{
			resolved = IDOS->AddPart ( realname, file + 1, size );
		}

		IDOS->FreeDeviceProc ( devproc );
	}

	IDOS->SetProcWindow ( wsave );

	return ( resolved );
}

int
checkexist ( char * name, int * size )
{ // Checks existence in primary assignment of multi-assign directories
	char buffer[PATHBUF_SIZE];

	if ( ! name )
	{
		return 0;
	}

	if ( getreal ( name, buffer, sizeof ( buffer ) ) )
	{
		return IDOpus->CheckExist ( buffer, size );
	}

	return IDOpus->CheckExist ( name, size );
}

struct ExamineData *
examineobject ( char * name )
{ // Returns object in primary assignment of multi-assign directories
	char buffer[PATHBUF_SIZE];

	if ( ! name )
	{
		IDOS->SetIoErr ( ERROR_REQUIRED_ARG_MISSING );
		return NULL;
	}
	if ( getreal ( name, buffer, sizeof ( buffer ) ) )
	{
		return IDOS->ExamineObjectTags ( EX_StringName, buffer, TAG_END );
	}

	return IDOS->ExamineObjectTags ( EX_StringName, name, TAG_END );
}

S32
expand_path ( STR path, STR buffer )
{
	BPTR lock;
	PTR	 save;
	int	 suc;

	save	  = IDOS->SetProcWindow ( (PTR)-1L );
	buffer[0] = 0;
	if ( ( lock = IDOS->Lock ( path, ACCESS_READ ) ) )
	{
		suc = IDOS->NameFromLock ( lock, buffer, 256 );
		IDOS->UnLock ( lock );

		if ( ! suc )
		{
			buffer[0] = 0;
		}
	}
	else
	{
		suc = 0;
	}

	IDOS->SetProcWindow ( save );
	return ( suc );
}
