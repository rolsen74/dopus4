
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
readarchive ( struct DirectoryWindow * dir, int win )
{
	struct xadFileInfo * xfi;
	struct DateStamp	 ds;

	char arcname[PATHBUF_SIZE] = { 0, };
	char arcdir[PATHBUF_SIZE] = { 0, };
	char buf[FILEBUF_SIZE] = { 0, };
	size_t				 len;
	BPTR				 lock;
	size_t				 i;
	int type;
	char *c;

	c = NULL;

	strlcpy ( arcdir, "", sizeof ( arcdir ) );
	strlcpy ( arcname, dir->directory, sizeof ( arcname ) );
	if ( ( len = strlen ( arcname ) ) )
	{
		if ( arcname[len - 1] == '/' )
		{
			arcname[len - 1] = 0;
		}
	}
	while ( ! ( lock = IDOS->Lock ( arcname, ACCESS_READ ) ) )
	{
		c = (STR)IDOS->FilePart ( arcname );
		if ( c == arcname )
		{
			return 0;
		}
		if ( c > arcname )
		{
			*( c - 1 ) = 0;
		}
		strlcpy ( arcdir, dir->directory + ( c - arcname ), sizeof ( arcdir ) );
	}
	len = strlen ( arcdir );
	IDOS->UnLock ( lock );
	if ( ! dir->xai )
	{
		dostatustext ( globstring[STR_OPENING_ARCHIVE] );
		if ( ( dir->arcname = doAllocVec ( strlen ( arcname ) + 1, MEMF_ANY ) ) )
		{
			strlcpy ( dir->arcname, arcname, strlen ( arcname ) + 1 );
			if ( ( dir->xai = IXadMaster->xadAllocObjectA ( XADOBJ_ARCHIVEINFO, NULL ) ) )
			{
				struct TagItem ti[2] = { { XAD_INFILENAME, (Tag)arcname }, { TAG_END, 0 } };

				if ( ! ( IXadMaster->xadGetInfoA ( dir->xai, ti ) ) )
				{
					if ( dir->xai->xai_DiskInfo )
					{
						struct xadArchiveInfo * xai2;

						int						err;

						if ( ( xai2 = IXadMaster->xadAllocObjectA ( XADOBJ_ARCHIVEINFO, NULL ) ) )
						{
							struct TagItem ti2[2];

							ti2[0].ti_Tag  = XAD_ENTRYNUMBER;
							ti2[0].ti_Data = dir->xai->xai_DiskInfo->xdi_EntryNumber;
							ti2[1].ti_Tag  = TAG_MORE;
							ti2[1].ti_Data = (U32)ti;

							if ( ! ( err = IXadMaster->xadGetDiskInfo ( xai2, XAD_NOEMPTYERROR, 1, XAD_INDISKARCHIVE, (U32)ti2,
																		TAG_DONE ) ) )
							{
								if ( xai2->xai_FileInfo )
								{
									IXadMaster->xadFreeInfo ( dir->xai );
									IXadMaster->xadFreeObjectA ( dir->xai, NULL );
									dir->xai = xai2;
									xai2	 = NULL;
								}
								else
								{
									IXadMaster->xadFreeInfo ( xai2 );
								}
							}
							if ( xai2 )
							{
								IXadMaster->xadFreeObjectA ( xai2, NULL );
							}
						}
					}
					dir->flags |= DWF_ARCHIVE;
				}
				else
				{
					IXadMaster->xadFreeObjectA ( dir->xai, NULL );
					dir->xai = NULL;
					IExec->FreeVec ( dir->arcname );
					dir->arcname = NULL;
					return ( 0 );
				}
			}
			else
			{
				IExec->FreeVec ( dir->arcname );
				dir->arcname = NULL;
				return ( 0 );
			}
		}
		else
		{
			return ( 0 );
		}
	}

	if ( ( xfi = dir->xai->xai_FileInfo ) )
	{
		while ( xfi )
		{
			c = xfi->xfi_FileName;

			if ( ( c ) && ( IUtility->Strnicmp ( arcdir, c, len ) == 0 ) && ( strlen ( c ) > len ) )
			{
				c += len;
				for ( i = 0; *c && ( *c != '/' ) && ( i < ( FILEBUF_SIZE - 1 ) ); i++, c++ )
				{
					buf[i] = *c;
				}
				buf[i] = 0;

				if ( ( i > 0 ) && ( ( ! *c ) || ( *c == '/' ) ) && ( ! findfile ( dir, buf, NULL ) ) )
				{
					if ( *c == '/' )
					{
						type = ENTRY_DIRECTORY;
					}
					else
					{
						type = ENTRY_FILE;
					}

					if ( ( xfi->xfi_Flags & XADFIF_DIRECTORY ) == XADFIF_DIRECTORY )
					{
						type = ENTRY_DIRECTORY;
					}

					IXadMaster->xadConvertDates ( XAD_DATEXADDATE, (Tag)&xfi->xfi_Date, XAD_GETDATEDATESTAMP, (Tag)&ds,
												  TAG_END );

					addfile ( dir, win, buf, ( type > 0 ) ? -1LL : xfi->xfi_Size, type, &ds, xfi->xfi_Comment,
							  xfi->xfi_Protection, 0, FALSE, NULL, NULL, xfi->xfi_OwnerUID, xfi->xfi_OwnerGID );
				}
			}
			xfi = xfi->xfi_Next;
		}
		dostatustext ( globstring[STR_OKAY_TITLE] );
		return ( 1 );
	}
	return ( 0 );
}

void
freearchive ( struct DirectoryWindow * dir )
{
	if ( dir->xai )
	{
		IXadMaster->xadFreeInfo ( dir->xai );

		if ( dir->arcname )
		{
			IExec->FreeVec ( dir->arcname );
		}

		dir->arcname = NULL;
		IXadMaster->xadFreeObject ( dir->xai, TAG_END );
		dir->xai			= NULL;
		dir->arcpassword[0] = 0;
	}
}

S32
getsourcefromarc ( struct DirectoryWindow * dir, char * buf, char * file, S32 bufsize )
{
	char tempname[FILEBUF_SIZE];
	char srcdir[PATHBUF_SIZE];

	if ( ( dir ) && ( dir->flags & DWF_ARCHIVE ) )
	{
		strlcpy ( srcdir, "T:", sizeof ( srcdir ) );

		if ( unarcfiledir ( dir, srcdir, tempname, file ) )
		{
			IDOS->AddPart ( srcdir, tempname, sizeof ( srcdir ) );

			if ( ( bufsize <= 0 ) || ( strlen ( srcdir ) >= (size_t)bufsize ) )
			{
				removetemparcfile ( srcdir );

				return ( FALSE );
			}

			strlcpy ( buf, srcdir, bufsize );

			return ( TRUE );
		}
	}

	return ( FALSE );
}

S32
unarcfiledir ( struct DirectoryWindow * dir, STR path, char * namebuf, STR file )
{
	if ( dir->xai )
	{
		if ( dir->arcname )
		{
			struct xadFileInfo * xfi;

			char				 arcname[PATHBUF_SIZE];
			char				 arcdir[PATHBUF_SIZE];
			size_t				 prefixlen;
			char				 unique[16];
			char				 *c;
			int					 err;

			if ( dir->xai->xai_Flags & XADAIF_CRYPTED )
			{
				if ( dir->arcpassword[0] == 0 )
				{
					whatsit ( globstring[STR_ENTER_PASSWORD], 32, dir->arcpassword, NULL );
				}
			}

			prefixlen = strlen ( dir->arcname );

			if ( IUtility->Strnicmp ( dir->directory, dir->arcname, prefixlen ) != 0 )
			{
				return ( FALSE );
			}

			c = dir->directory + prefixlen;

			if ( *c == '/' )
			{
				c++;
			}
			else if ( *c )
			{
				return ( FALSE );
			}

			if ( ( strlcpy ( arcdir, c, sizeof ( arcdir ) ) >= sizeof ( arcdir ) )
				 || ( ! IDOS->AddPart ( arcdir, file, sizeof ( arcdir ) ) ) )
			{
				return ( FALSE );
			}

			snprintf ( unique, sizeof ( unique ), "%04lx", IUtility->GetUniqueID () );
			snprintf ( namebuf, FILEBUF_SIZE, "dopustmp%s", unique );
			c = strchr ( file, '.' );

			if ( c )
			{
				strlcat ( namebuf, c, FILEBUF_SIZE );
			}

			if ( ( strlcpy ( arcname, path, sizeof ( arcname ) ) >= sizeof ( arcname ) )
				 || ( ! IDOS->AddPart ( arcname, namebuf, sizeof ( arcname ) ) ) )
			{
				return ( FALSE );
			}

			err = XADERR_UNKNOWN;

			for ( xfi = dir->xai->xai_FileInfo; xfi; xfi = xfi->xfi_Next )
			{
				if ( ( xfi->xfi_FileName ) && ( strcmp ( xfi->xfi_FileName, arcdir ) == 0 ) )
				{
					break;
				}
			}

			if ( ( xfi ) && ( ! ( xfi->xfi_Flags & XADFIF_LINK ) ) )
			{
				while ( err != XADERR_OK )
				{
					err = IXadMaster->xadFileUnArc ( dir->xai, XAD_ENTRYNUMBER, xfi->xfi_EntryNumber, XAD_OUTFILENAME,
													 (U32)arcname, dir->arcpassword[0] ? XAD_PASSWORD : TAG_IGNORE,
													 dir->arcpassword, TAG_END );
					switch ( err )
					{
						case XADERR_OK:
						{
							struct DateStamp ds;

							IXadMaster->xadConvertDates ( XAD_DATEXADDATE, (Tag)&xfi->xfi_Date, XAD_GETDATEDATESTAMP, (Tag)&ds,
														  TAG_END );
							IDOS->SetDate ( arcname, &ds );
							IDOS->SetProtection ( arcname, xfi->xfi_Protection );
							if ( xfi->xfi_Comment )
							{
								IDOS->SetComment ( arcname, xfi->xfi_Comment );
							}

							strlcpy ( str_arcorgname, file, sizeof ( str_arcorgname ) );
							return TRUE;
						}
						case XADERR_PASSWORD:
							if ( ! ( whatsit ( globstring[STR_ENTER_PASSWORD], 32, dir->arcpassword, NULL ) ) )
							{
								return FALSE;
							}

							break;
						default:
							err = XADERR_OK;
					}
				}
			}
		}
	}
	return FALSE;
}

void
removetemparcfile ( STR name )
{
	if ( str_arcorgname[0] )
	{
		IDOS->Delete ( name );
		str_arcorgname[0] = 0;
	}
}

void
arcfillfib ( struct FileInfoBlock * fib, struct Directory * entry )
{
	if ( entry == NULL )
	{
		return;
	}

	fib->fib_DirEntryType = entry->type;
	strlcpy ( fib->fib_FileName, entry->name, 108 );
	fib->fib_Protection = entry->protection;
	fib->fib_Size		= (int)entry->size;
	fib->fib_Date		= entry->date;
	if ( entry->comment )
	{
		strlcpy ( fib->fib_Comment, entry->comment, 80 );
	}
	else
	{
		fib->fib_Comment[0] = 0;
	}
}

/* Progress Hook */

U32
ProgressFunc ( struct Hook * hook UNUSED, PTR * Obj UNUSED, struct xadProgressInfo * xadp )
{
	S32 choice;

	if ( ( ! xadp ) || ( status_haveaborted ) )
	{
		return ( 0 );
	}

	if ( ( xadp->xpi_FileInfo ) && ( config->dynamicflags & UPDATE_PROGRESSIND_COPY ) )
	{
		arbiter_command ( ARBITER_PROGRESS_UPDATE, 0, 0, xadp->xpi_CurrentSize, xadp->xpi_FileInfo->xfi_Size,
						  (STR)IDOS->FilePart ( xadp->xpi_FileInfo->xfi_FileName ), 0 );
	}

	if ( xadp->xpi_Mode != XADPMODE_ASK )
	{
		return ( XADPIF_OK );
	}

	if ( xadskipall )
	{
		return ( XADPIF_OK | XADPIF_SKIP );
	}

	if ( xadoverwrite )
	{
		return ( XADPIF_OK | XADPIF_OVERWRITE );
	}

	choice = ra_simplerequest ( formatstring, gadgetstring, REQIMAGE_WARNING );

	if ( ! choice )
	{
		status_haveaborted = 1;

		return ( 0 );
	}

	if ( ( choice == 1 ) || ( choice == 2 ) )
	{
		xadoverwrite = choice == 2;

		return ( XADPIF_OK | XADPIF_OVERWRITE );
	}

	xadskipall = choice == 4;

	return ( XADPIF_OK | XADPIF_SKIP );
}

static BOOL
archive_member_path ( const char * name )
{
	const char *part;
	const char *end;
	size_t		length;

	if ( ( ! name ) || ( ! *name ) || ( strchr ( name, ':' ) ) || ( strchr ( name, '\\' ) ) )
	{
		return ( FALSE );
	}

	for ( part = name;; part = end + 1 )
	{
		end	   = strchr ( part, '/' );
		length = end ? (size_t)( end - part ) : strlen ( part );

		if ( ( ! length ) || ( ( length == 1 ) && ( part[0] == '.' ) )
			 || ( ( length == 2 ) && ( part[0] == '.' ) && ( part[1] == '.' ) ) )
		{
			return ( FALSE );
		}

		if ( ! end )
		{
			return ( TRUE );
		}
	}
}

U32
extractarchive ( char * archivename, char * source, char * destination )
{
	struct xadArchiveInfo * xadai;
	struct Hook *			progress_hook;
	struct xadFileInfo *	xadfi;
	struct DateStamp		date;

	char sourcename[PATHBUF_SIZE];
	char destname[PATHBUF_SIZE];
	U32	 success;
	S32	 result;

	if ( ( strlcpy ( sourcename, source, sizeof ( sourcename ) ) >= sizeof ( sourcename ) )
		 || ( ! IDOS->AddPart ( sourcename, archivename, sizeof ( sourcename ) ) ) )
	{
		return ( FALSE );
	}

	progress_hook = IExec->AllocSysObjectTags ( ASOT_HOOK, ASOHOOK_Entry, ProgressFunc, TAG_END );

	if ( ! progress_hook )
	{
		return ( FALSE );
	}

	xadai		 = IXadMaster->xadAllocObject ( XADOBJ_ARCHIVEINFO, TAG_END );
	success		 = FALSE;
	xadoverwrite = 0;
	xadskipall	 = 0;

	snprintf ( gadgetstring, 100, "%s|%s|%s|%s|%s", globstring[STR_REPLACE], globstring[STR_REPLACE_ALL], globstring[STR_SKIP],
			   globstring[STR_SKIP_ALL], globstring[STR_CANCEL] );

	if ( ( xadai ) && ( IXadMaster->xadGetInfo ( xadai, XAD_INFILENAME, (U32)sourcename, TAG_END ) == XADERR_OK ) )
	{
		success = TRUE;

		for ( xadfi = xadai->xai_FileInfo; ( xadfi ) && ( ! status_haveaborted ); xadfi = xadfi->xfi_Next )
		{
			if ( xadfi->xfi_Flags & XADFIF_DIRECTORY )
			{
				continue;
			}

			if ( ( xadfi->xfi_Flags & XADFIF_LINK ) || ( ! archive_member_path ( xadfi->xfi_FileName ) )
				 || ( strlcpy ( destname, destination, sizeof ( destname ) ) >= sizeof ( destname ) )
				 || ( ! IDOS->AddPart ( destname, xadfi->xfi_FileName, sizeof ( destname ) ) ) )
			{
				success = FALSE;
				continue;
			}

			if ( config->dynamicflags & UPDATE_PROGRESSIND_COPY )
			{
				arbiter_command ( ARBITER_PROGRESS_UPDATE, 0, 0, 0, 100, (STR)IDOS->FilePart ( xadfi->xfi_FileName ), 0 );
			}

			snprintf ( formatstring, FORMATSTR_SIZE, globstring[STR_FILE_EXISTS_REPLACE], xadfi->xfi_FileName );
			result = IXadMaster->xadFileUnArc ( xadai, XAD_ENTRYNUMBER, xadfi->xfi_EntryNumber, XAD_OUTFILENAME, (U32)destname,
												XAD_MAKEDIRECTORY, TRUE, XAD_OVERWRITE, xadoverwrite, XAD_PROGRESSHOOK,
												progress_hook, TAG_END );

			if ( result == XADERR_SKIP )
			{
				continue;
			}

			if ( result != XADERR_OK )
			{
				success = FALSE;
				continue;
			}

			if ( IXadMaster->xadConvertDates ( XAD_DATEXADDATE, &xadfi->xfi_Date, XAD_GETDATEDATESTAMP, &date, TAG_DONE )
				 == XADERR_OK )
			{
				IDOS->SetDate ( destname, &date );
			}

			if ( xadfi->xfi_Comment )
			{
				IDOS->SetComment ( destname, xadfi->xfi_Comment );
			}

			IDOS->SetProtection ( destname, xadfi->xfi_Protection );
		}

		IXadMaster->xadFreeInfo ( xadai );
	}

	if ( xadai )
	{
		IXadMaster->xadFreeObject ( xadai, TAG_END );
	}

	IExec->FreeSysObject ( ASOT_HOOK, progress_hook );

	return ( ( success ) && ( ! status_haveaborted ) );
}
