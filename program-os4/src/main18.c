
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

struct makedirlist
{
	struct makedirlist *last;
	struct makedirlist *next;
	STR					path;
};

struct recurse
{
	struct recurse *	   last;
	STR					   dir;
	STR					   dest;
	int					   data;
	PTR					   data2;
	PTR					   data3;
	BPTR				   lock;
	struct FileInfoBlock   info;
	struct Directory *	   entry;
	struct DirectoryWindow lister;
};

int copymakedir ( struct DOpusRemember **, struct makedirlist **, char *, struct FileInfoBlock * );

struct recurse * current_recurse;

static void
free_archive_entries ( struct DirectoryWindow * lister )
{
	struct Directory *entry;
	struct Directory *next;

	entry = lister->firstentry;

	while ( entry )
	{
		next = entry->next;
		free_file_memory ( entry );
		entry = next;
	}

	lister->firstentry = NULL;
}

static BOOL
read_archive_folder ( struct DirectoryWindow * lister, const char * path )
{
	lister->firstentry = NULL;
	lister->firstfile  = NULL;
	lister->firstdir   = NULL;
	lister->total	   = 0;
	lister->filesel	   = 0;
	lister->dirsel	   = 0;
	lister->dirtot	   = 0;
	lister->filetot	   = 0;
	lister->bytessel   = 0;
	lister->bytestot   = 0;

	if ( ( strlcpy ( lister->directory, path, sizeof ( lister->directory ) ) >= sizeof ( lister->directory ) )
		 || ( strlcat ( lister->directory, "/", sizeof ( lister->directory ) ) >= sizeof ( lister->directory ) ) )
	{
		return ( FALSE );
	}

	return ( readarchive ( lister, 0 ) );
}

int
recursedir ( STR fdir, STR fdest, S32 dowhat, int fdata )
{
	struct FileInfoBlock * const myfinfo = IDOS->AllocDosObject ( DOS_FIB, NULL );
	struct FileInfoBlock * const enfinfo = IDOS->AllocDosObject ( DOS_FIB, NULL );
	struct RecursiveDirectory *addparent_recurse;
	struct RecursiveDirectory *cur_lastparent;
	struct RecursiveDirectory *	 cur_recurse;
	struct RecursiveDirectory *cur_parent;
	struct DirectoryWindow lister		 = { 0 };
	struct RecursiveDirectory *new_rec;
	struct RecursiveDirectory *pos_rec;
	struct makedirlist *   first_makedir;
	struct DOpusRemember * memkey;
	struct Directory *	   entry;
	struct recpath *			 crec;
	struct recpath *trec;

	BOOL						 archiveEntries;
	int							 incomplete;
	S64							 entrySize;
	BPTR						 mylock;
	char *						 name;
	char *dname;
	char *						 adir;
	char *adest;
	char *ndest;
	int							 skipall;
	int							 *pstuff;
	char *dest;
	char *ddir;
	char *ndir;
	int							 askall;
	PTR					   adata2;
	PTR					   adata3;
	char *dir;
	int							 to_do;
	int							 adata;
	int							 depth;
	PTR					   data2;
	PTR					   data3;
	int							 rtry;
	int							 data;
	int							 suc;
	int							 ret;
	int							 err;
	int							 a;
	int							 b;

	mylock = 0;
	name = NULL;
	dir = NULL;
	dest = NULL;
	dname = NULL;
	ddir = NULL;
	adir = NULL;
	adest = NULL;
	ndir = NULL;
	ndest = NULL;
	suc = 0;
	ret = 0;
	adata = 0;
	depth = 0;
	incomplete = 0;
	archiveEntries = FALSE;
	skipall = 0;
	askall = askeach;
	data = fdata;
	crec = NULL;
	trec = NULL;
	cur_recurse = NULL;
	addparent_recurse = NULL;
	new_rec = NULL;
	pos_rec = NULL;
	cur_parent = NULL;
	cur_lastparent = NULL;
	data2 = NULL;
	adata2 = NULL;
	data3 = NULL;
	adata3 = NULL;
	memkey = NULL;
	first_makedir = NULL;
	entry = NULL;

	if ( dowhat & R_STARDIR )
	{
		rec_firstpath = NULL;
		rec_pathkey	  = NULL;
	}

	if ( dowhat & R_GETNAMES )
	{
		first_recurse	  = NULL;
		recurse_dir_key	  = NULL;
		cur_recurse		  = NULL;
		addparent_recurse = NULL;
	}

	current_recurse = NULL;

	recurse_max_depth = 0;

	dos_global_bytecount	= 0;
	dos_global_copiedbytes	= 0;
	dos_global_deletedbytes = 0;
	dos_global_blocksneeded = 0;
	dos_global_files		= 0;

	if ( ! myfinfo || ! enfinfo )
	{
		doerror ( ERROR_NO_FREE_STORE );
		ret = -1;
		goto goaway;
	}

	if ( ( mylock = IDOS->Lock ( fdir, ACCESS_READ ) ) )
	{
		if ( ! IDOS->Examine ( mylock, myfinfo ) )
		{
			doerror ( -1 );
			ret = -1;
			goto goaway;
		}
	}
	else if ( ! ( dowhat & R_DELETE ) && dopus_curwin[data_active_window]->xai )
	{
		lister = *dopus_curwin[data_active_window];
		entry  = findfile ( &lister, (STR)IDOS->FilePart ( fdir ), NULL );
		if ( ! entry )
		{
			doerror ( ERROR_OBJECT_NOT_FOUND );
			ret = -1;
			goto goaway;
		}
		arcfillfib ( myfinfo, entry );
	}
	else
	{
		doerror ( -1 );
		ret = -1;
		goto goaway;
	}

	if ( ! ( name = IDOpus->LAllocRemember ( &memkey, 5 * PATHBUF_SIZE, MEMF_CLEAR ) ) )
	{
		doerror ( ERROR_NO_FREE_STORE );
		ret = -1;
		goto goaway;
	}
	dir	  = name + PATHBUF_SIZE;
	dest  = dir + PATHBUF_SIZE;
	dname = dest + PATHBUF_SIZE;
	ddir  = dname + PATHBUF_SIZE;

	if ( fdir ) // temp fix for relative link copy failure
	{
		if ( ( mylock ) && ( dowhat & R_COPY ) )
		{
			if ( ! ( IDOS->DevNameFromLock ( mylock, dir, PATHBUF_SIZE, DN_FULLPATH ) ) )
			{
				strlcpy ( dir, fdir, PATHBUF_SIZE );
			}
		}
		else
		{
			strlcpy ( dir, fdir, PATHBUF_SIZE );
		}
	}

	if ( fdest )
	{
		strlcpy ( dest, fdest, PATHBUF_SIZE );
	}

	if ( dowhat & R_COPY )
	{
		strlcpy ( ddir, dest, PATHBUF_SIZE );
		if ( ! ( a = copymakedir ( &memkey, &first_makedir, dest, myfinfo ) ) || a == -1 )
		{
			ret = a ? -10 : -3;
			goto goaway;
		}
	}
	if ( mylock )
	{
		to_do = IDOS->ExNext ( mylock, myfinfo );
		if ( ! to_do && IDOS->IoErr () != ERROR_NO_MORE_ENTRIES )
		{
			doerror ( -1 );
			ret = -1;
			goto goaway;
		}
	}
	else
	{
		archiveEntries = TRUE;

		if ( ! read_archive_folder ( &lister, dir ) )
		{
			doerror ( ERROR_OBJECT_NOT_FOUND );
			ret = -1;
			goto goaway;
		}

		arcfillfib ( myfinfo, entry = lister.firstentry );
		to_do = lister.total;
	}

	for ( ;; )
	{
		if ( status_haveaborted )
		{
			myabort ();
			ret = -10;
			break;
		}
		if ( ! to_do )
		{
			if ( current_recurse )
			{
				if ( mylock )
				{
					IDOS->UnLock ( mylock );
				}

				strlcpy ( dname, dir, PATHBUF_SIZE );
				mylock = current_recurse->lock;
				if ( ( entry = current_recurse->entry ) )
				{
					struct Directory * t_entry;

					free_archive_entries ( &lister );
					lister = current_recurse->lister;

					for ( to_do = lister.total, t_entry = lister.firstentry; t_entry != entry; to_do--, t_entry = t_entry->next )
					{
						;
					}
				}
				IExec->CopyMemQuick ( &current_recurse->info, myfinfo, sizeof ( struct FileInfoBlock ) );
				strlcpy ( dir, current_recurse->dir, PATHBUF_SIZE );
				strlcpy ( dest, current_recurse->dest, PATHBUF_SIZE );
				data			= current_recurse->data;
				data2			= current_recurse->data2;
				data3			= current_recurse->data3;
				current_recurse = current_recurse->last;

				strlcpy ( name, dir, PATHBUF_SIZE );
				IDOS->AddPart ( name, myfinfo->fib_FileName, PATHBUF_SIZE );

				if ( dowhat & R_GETNAMES )
				{
					cur_recurse		  = (struct RecursiveDirectory *)data2;
					cur_lastparent	  = (struct RecursiveDirectory *)data3;
					addparent_recurse = NULL;
				}

				else if ( dowhat & R_COPY )
				{
					strlcpy ( ddir, dest, PATHBUF_SIZE );
					if ( config->copyflags & COPY_DATE )
					{
						IDOS->AddPart ( ddir, myfinfo->fib_FileName, PATHBUF_SIZE );
						IDOS->SetFileDate ( ddir, &myfinfo->fib_Date );
						strlcpy ( ddir, dest, PATHBUF_SIZE );
					}
				}

				a = 0;
				if ( dowhat & R_COMMENT )
				{
					for ( ;; )
					{
						if ( ! ( IDOS->SetComment ( name, dest ) ) )
						{
							doerror ( err = IDOS->IoErr () );
							a = checkerror ( globstring[STR_COMMENTING], myfinfo->fib_FileName, err );

							if ( a == 1 )
							{
								continue;
							}
						}
						break;
					}
					if ( a == 3 )
					{
						break;
					}
				}

				else if ( dowhat & R_PROTECT )
				{
					pstuff = (int *)data;
					b	   = getnewprot ( myfinfo->fib_Protection, pstuff[0], pstuff[1] );
					for ( ;; )
					{
						if ( ! ( IDOS->SetProtection ( name, b ) ) )
						{
							doerror ( err = IDOS->IoErr () );
							a = checkerror ( globstring[STR_PROTECTING], myfinfo->fib_FileName, err );

							if ( a == 1 )
							{
								continue;
							}
						}
						break;
					}
					if ( a == 3 )
					{
						break;
					}
				}

				else if ( dowhat & R_DATESTAMP )
				{
					for ( ;; )
					{
						if ( ( err = setdate ( name, (struct DateStamp *)data ) ) != 1 )
						{
							doerror ( err );
							a = checkerror ( globstring[STR_DATESTAMPING], myfinfo->fib_FileName, err );

							if ( a == 1 )
							{
								continue;
							}
						}
						break;
					}
					if ( a == 3 )
					{
						break;
					}
				}

				if ( mylock )
				{
					to_do = IDOS->ExNext ( mylock, myfinfo );
					if ( ! to_do && IDOS->IoErr () != ERROR_NO_MORE_ENTRIES )
					{
						doerror ( -1 );
						ret = -1;
						break;
					}
				}
				else
				{
					arcfillfib ( myfinfo, entry = entry->next );
					to_do--;
				}
				if ( dowhat & R_DELETE && depth > 0 )
				{
					a = strlen ( dname );
					if ( a > 0 && dname[a - 1] == '/' )
					{
						dname[a - 1] = 0;
					}
					if ( ( a
						   = delfile ( dname, (STR)IDOS->FilePart ( dname ), globstring[STR_DELETING], glob_unprotect_all, 1 ) )
						 == -1 )
					{
						myabort ();
						ret = -10;
						break;
					}
					if ( a <= 0 )
					{
						incomplete = 1;
					}
					else if ( a == 2 )
					{
						glob_unprotect_all = 1;
					}
				}
				--depth;
				continue;
			}
			else
			{
				break;
			}
		}
		IExec->CopyMemQuick ( (STR)myfinfo, (STR)enfinfo, sizeof ( struct FileInfoBlock ) );

		strlcpy ( name, dir, PATHBUF_SIZE );
		if ( ! IDOS->AddPart ( name, enfinfo->fib_FileName, PATHBUF_SIZE ) )
		{
			doerror ( -1 );
			ret = -1;
			break;
		}

		if ( FIB_IS_DRAWER ( enfinfo ) )
		{
			++dos_global_blocksneeded;
			if ( ! FIB_IS_LINKDIR ( enfinfo ) )
			{
				adir = NULL;
				dofilename ( name );
				if ( dowhat & R_GETNAMES )
				{
					if ( ( new_rec
						   = IDOpus->LAllocRemember ( &recurse_dir_key, sizeof ( struct RecursiveDirectory ), MEMF_CLEAR ) ) )
					{
						strlcpy ( new_rec->name, enfinfo->fib_FileName, sizeof ( new_rec->name ) );
						IExec->CopyMem ( (STR)&enfinfo->fib_Date, (STR)&new_rec->date, sizeof ( struct DateStamp ) );
						if ( addparent_recurse )
						{
							addparent_recurse->child = new_rec;
							cur_lastparent			 = addparent_recurse;
							cur_recurse				 = new_rec;
						}
						else if ( ! first_recurse )
						{
							first_recurse = new_rec;
							cur_recurse	  = new_rec;
						}
						else if ( cur_recurse )
						{
							if ( strcmp ( new_rec->name, cur_recurse->name ) < 0 )
							{
								if ( first_recurse == cur_recurse )
								{
									first_recurse = new_rec;
								}

								if ( cur_lastparent && cur_lastparent->child == cur_recurse )
								{
									cur_lastparent->child = new_rec;
								}

								new_rec->next = cur_recurse;
								cur_recurse	  = new_rec;
							}
							else
							{
								pos_rec = cur_recurse;
								for ( ;; )
								{
									if ( ! pos_rec->next || ( strcmp ( new_rec->name, pos_rec->next->name ) < 0 ) )
									{
										new_rec->next = pos_rec->next;
										pos_rec->next = new_rec;
										break;
									}
									pos_rec = pos_rec->next;
								}
							}
						}
						else
						{
							cur_recurse = new_rec;
						}

						cur_parent = new_rec;
					}
					adir			  = dir;
					adest			  = dest;
					ndir			  = name;
					ndest			  = dest;
					adata2			  = (PTR)cur_recurse;
					adata3			  = (PTR)cur_lastparent;
					addparent_recurse = cur_parent;
				}
				strlcpy ( dname, dest, PATHBUF_SIZE );
				if ( dowhat & R_COPY )
				{
					if ( ! IDOS->AddPart ( dname, enfinfo->fib_FileName, PATHBUF_SIZE ) )
					{
						doerror ( -1 );
						ret = -1;
						break;
					}
					adir  = dir;
					adest = dest;
					adata = data;
					ndir  = name;
					ndest = dname;
					strlcpy ( ddir, dname, PATHBUF_SIZE );
					if ( ( a = copymakedir ( &memkey, &first_makedir, ddir, enfinfo ) ) == -1 )
					{
						ret = -10;
						break;
					}
					else if ( a == 0 )
					{
						incomplete = 1;
						adir	   = NULL;
					}
				}
				if ( ( dowhat & R_DELETE ) && ! ( dowhat & R_COPY ) )
				{
					rtry = 1;
				delloop:
					if ( ! IDOS->Delete ( name ) )
					{
						if ( config->deleteflags & 8 && rtry == 1 && IDOS->IoErr () == 222 )
						{
							rtry = 0;
							IDOS->SetProtection ( name, 0 );
							goto delloop;
						}
						adir  = dir;
						adest = dest;
						adata = data;
						ndir  = name;
						ndest = dname;
					}
					else
					{
						if ( config->dynamicflags & UPDATE_FREE )
						{
							seename ( data_active_window );
						}
						adir = NULL;
					}
				}
				else if ( dowhat & ( R_SEARCH | R_COMMENT | R_PROTECT | R_DATESTAMP | R_STARDIR ) )
				{
					adir   = dir;
					adest  = dest;
					adata  = data;
					ndir   = name;
					ndest  = dest;
					adata2 = data2;
					adata3 = data3;
				}
				if ( adir )
				{
					if ( ! ( addrecurse ( &memkey, adir, adest, adata, adata2, adata3, mylock, enfinfo, mylock ? NULL : entry,
										  &lister ) ) )
					{
						doerror ( ERROR_NO_FREE_STORE );
						ret = -1;
						break;
					}
					strlcpy ( dir, ndir, PATHBUF_SIZE );
					strlcpy ( dest, ndest, PATHBUF_SIZE );
					if ( mylock )
					{
						if ( ! ( mylock = IDOS->Lock ( dir, ACCESS_READ ) ) || ! IDOS->Examine ( mylock, myfinfo ) )
						{
							doerror ( -1 );
							ret = -1;
							break;
						}
						to_do = IDOS->ExNext ( mylock, myfinfo );
						if ( ! to_do && IDOS->IoErr () != ERROR_NO_MORE_ENTRIES )
						{
							doerror ( -1 );
							ret = -1;
							break;
						}
					}
					else
					{
						if ( ! read_archive_folder ( &lister, dir ) )
						{
							doerror ( ERROR_OBJECT_NOT_FOUND );
							ret = -1;
							break;
						}

						arcfillfib ( myfinfo, entry = lister.firstentry );
						to_do = lister.total;
					}
					++depth;

					if ( depth > recurse_max_depth )
					{
						recurse_max_depth = depth;
					}

					continue;
				}
			}
		}
		if ( FIB_IS_FILE ( enfinfo ) || ( FIB_IS_LINK ( enfinfo ) && ! FIB_IS_LINKDIR ( enfinfo ) ) )
		{
			S32 copied;

			a		  = 0;
			entrySize = ( ! mylock && entry ) ? entry->size : enfinfo->fib_Size;

			if ( entrySize < 0 )
			{
				entrySize = 0;
			}

			dos_global_bytecount += entrySize;
			dos_global_files++;
			copied = FALSE;

			if ( dowhat & R_GETNAMES )
			{
				goto skipgetnam;
			}
			else if ( dowhat & R_STARDIR )
			{
				if ( data >= 0 && (size_t)data <= strlen ( name )
					 && ( trec = IDOpus->LAllocRemember ( &rec_pathkey, sizeof ( struct recpath ), MEMF_CLEAR ) )
					 && ( trec->path = IDOpus->LAllocRemember ( &rec_pathkey, ( strlen ( name ) + 1 ) - data, MEMF_CLEAR ) ) )
				{
					trec->next = NULL;
					strlcpy ( trec->path, &name[data], ( strlen ( name ) + 1 ) - data );

					if ( crec )
					{
						crec->next = trec;
					}

					crec = trec;

					if ( ! rec_firstpath )
					{
						rec_firstpath = trec;
					}
				}
			}
			if ( ! str_filter_parsed[0] || IDOS->MatchPatternNoCase ( str_filter_parsed, enfinfo->fib_FileName ) )
			{
				if ( dowhat & R_COPY )
				{
					strlcpy ( dname, ddir, PATHBUF_SIZE );
					if ( ! IDOS->AddPart ( dname, enfinfo->fib_FileName, PATHBUF_SIZE ) )
					{
						doerror ( -1 );
						ret = -1;
						break;
					}

					if ( ! mylock )
					{
						char tempname[FILEBUF_SIZE];

						strlcpy ( name, "T:", PATHBUF_SIZE );
						if ( ! unarcfiledir ( &lister, name, tempname, enfinfo->fib_FileName ) )
						{
							incomplete = 1;
							goto next_entry;
						}
						IDOS->AddPart ( name, tempname, PATHBUF_SIZE );
					}
					if ( askall )
					{
						a = 0;
						if ( ( a = checkexistreplace ( name, dname, PATHBUF_SIZE, &enfinfo->fib_Date, 1, 0 ) ) == REPLACE_ABORT )
						{
							if ( ! mylock )
							{
								removetemparcfile ( name );
							}

							myabort ();
							ret = -10;
							break;
						}
						if ( a == REPLACE_ALL )
						{
							askall = 0;
						}
						else if ( a == REPLACE_SKIPALL )
						{
							askall	= 0;
							skipall = 1;
						}
					}
					if ( ! skipall && ( a != REPLACE_SKIP ) )
					{
						a = 0;
						for ( ;; )
						{
							if ( ! ( a = copyfile ( name, dname, &err, NULL, 0 ) ) )
							{
								doerror ( err );
								a = checkerror ( globstring[STR_COPYING], enfinfo->fib_FileName, err );

								if ( a == 1 )
								{
									continue;
								}

								if ( a != 3 )
								{
									seename ( data_active_window );
								}
							}
							else if ( a == -1 )
							{
								myabort ();
								a = 3;
								break;
							}
							else
							{
								copied = TRUE;
								if ( dowhat == R_COPY )
								{
									if ( config->copyflags & COPY_ARC && ! ( enfinfo->fib_Protection & FIBF_ARCHIVE ) )
									{
										IDOS->SetProtection ( name, enfinfo->fib_Protection | FIBF_ARCHIVE );
									}
								}
								dos_global_copiedbytes += entrySize;
							}
							if ( config->dynamicflags & UPDATE_FREE )
							{
								seename ( data_active_window );
							}
							break;
						}
						if ( ! mylock )
						{
							removetemparcfile ( name );
						}
						if ( a == 3 )
						{
							ret = -10;
							break;
						}
						else if ( config->dynamicflags & UPDATE_FREE )
						{
							seename ( data_active_window );
							seename ( 1 - data_active_window );
						}
					}
					else if ( ! mylock )
					{
						removetemparcfile ( name );
					}
				}
				if ( ( dowhat & R_COPY ) && ! copied )
				{
					incomplete = 1;
				}

				if ( dowhat & R_DELETE )
				{
					if ( ! ( ( dowhat & R_COPY ) && ( copied == FALSE ) ) )
					{
						copied = FALSE;
						if ( ( a = delfile ( name, enfinfo->fib_FileName, globstring[STR_DELETING], glob_unprotect_all, 1 ) )
							 == -1 )
						{
							myabort ();
							ret = -10;
							break;
						}
						if ( a == 2 )
						{
							glob_unprotect_all = 1;
						}

						if ( config->dynamicflags & UPDATE_FREE )
						{
							seename ( data_active_window );
						}

						if ( a > 0 )
						{
							dos_global_deletedbytes += entrySize;
						}
						else
						{
							incomplete = 1;
						}
					}
				}
				else if ( dowhat & R_COMMENT )
				{
					FOREVER
					{
						if ( ! ( IDOS->SetComment ( name, dest ) ) )
						{
							doerror ( err = IDOS->IoErr () );
							a = checkerror ( globstring[STR_COMMENTING], enfinfo->fib_FileName, err );

							if ( a == 1 )
							{
								continue;
							}
						}
						break;
					}
					if ( a == 3 )
					{
						ret = -10;
						break;
					}
				}
				else if ( dowhat & R_PROTECT )
				{
					pstuff = (int *)data;
					b	   = getnewprot ( enfinfo->fib_Protection, pstuff[0], pstuff[1] );
					FOREVER
					{
						if ( ! ( IDOS->SetProtection ( name, b ) ) )
						{
							doerror ( err = IDOS->IoErr () );
							a = checkerror ( globstring[STR_PROTECTING], enfinfo->fib_FileName, err );

							if ( a == 1 )
							{
								continue;
							}
						}
						break;
					}
					if ( a == 3 )
					{
						ret = -10;
						break;
					}
				}
				else if ( dowhat & R_DATESTAMP )
				{
					for ( ;; )
					{
						if ( ( err = setdate ( name, (struct DateStamp *)data ) ) != 1 )
						{
							doerror ( err = IDOS->IoErr () );
							a = checkerror ( globstring[STR_DATESTAMPING], enfinfo->fib_FileName, err );

							if ( a == 1 )
							{
								continue;
							}
						}
						break;
					}
					if ( a == 3 )
					{
						ret = -10;
						break;
					}
				}
				else if ( dowhat & R_SEARCH )
				{
					if ( ! mylock )
					{
						char tempname[FILEBUF_SIZE];

						strlcpy ( name, "T:", PATHBUF_SIZE );

						if ( ! unarcfiledir ( &lister, name, tempname, enfinfo->fib_FileName ) )
						{
							goto next_entry;
						}

						IDOS->AddPart ( name, tempname, PATHBUF_SIZE );
					}
					suc = filesearch ( name, &a, 0 );

					if ( ! mylock )
					{
						removetemparcfile ( name );
					}

					ret += a;
					busy ();
					if ( suc == 2 )
					{
						if ( ! simplerequest ( TDRIMAGE_QUESTION, globstring[STR_CONTINUE_WITH_SEARCH], globstring[STR_CONTINUE],
											   str_cancelstring, NULL ) )
						{
							okay ();
							ret = -2;
							break;
						}
					}
				skipgetnam:
					if ( suc == -1 )
					{
						myabort ();
						ret = -10;
						break;
					}
				}
			}
		}
	next_entry:
		if ( mylock )
		{
			to_do = IDOS->ExNext ( mylock, myfinfo );
			if ( ! to_do && IDOS->IoErr () != ERROR_NO_MORE_ENTRIES )
			{
				doerror ( -1 );
				ret = -1;
				break;
			}
		}
		else
		{
			arcfillfib ( myfinfo, entry = entry->next );
			to_do--;
		}
	}
	if ( first_makedir && dowhat == R_COPY && str_filter_parsed[0] )
	{
		struct makedirlist * last;

		last = first_makedir;

		while ( last->next )
		{
			last = last->next;
		}

		while ( last )
		{
			IDOS->Delete ( last->path );
			last = last->last;
		}
	}
goaway:
	if ( archiveEntries )
	{
		free_archive_entries ( &lister );
	}

	if ( mylock )
	{
		IDOS->UnLock ( mylock );
	}

	while ( current_recurse )
	{
		if ( current_recurse->lock )
		{
			IDOS->UnLock ( current_recurse->lock );
		}
		else if ( current_recurse->entry )
		{
			free_archive_entries ( &current_recurse->lister );
		}

		current_recurse = current_recurse->last;
	}
	if ( incomplete && ! ret )
	{
		ret = -3;
	}

	if ( memkey )
	{
		IDOpus->LFreeRemember ( &memkey );
	}

	if ( myfinfo )
	{
		IDOS->FreeDosObject ( DOS_FIB, myfinfo );
	}

	if ( enfinfo )
	{
		IDOS->FreeDosObject ( DOS_FIB, enfinfo );
	}

	return ( ret );
}

int
addrecurse ( struct DOpusRemember ** key, char * dir, char * dest, S32 data, PTR data2, PTR data3, BPTR lock,
			 struct FileInfoBlock * info, struct Directory * entry, struct DirectoryWindow * lister )
{
	struct recurse * rec;

	if ( ! ( rec = IDOpus->LAllocRemember ( key, sizeof ( struct recurse ), MEMF_ANY | MEMF_CLEAR ) ) )
	{
		return ( 0 );
	}

	rec->last = current_recurse;

	if ( ! ( rec->dir = IDOpus->LAllocRemember ( key, strlen ( dir ) + 1, MEMF_ANY | MEMF_CLEAR ) )
		 || ! ( rec->dest = IDOpus->LAllocRemember ( key, strlen ( dest ) + 1, MEMF_ANY | MEMF_CLEAR ) ) )
	{
		return ( 0 );
	}

	strlcpy ( rec->dir, dir, strlen ( dir ) + 1 );
	strlcpy ( rec->dest, dest, strlen ( dest ) + 1 );
	rec->data  = data;
	rec->data2 = data2;
	rec->data3 = data3;
	rec->lock  = lock;
	rec->info  = *info;
	rec->entry = entry;

	if ( entry )
	{
		rec->lister = *lister;
	}

	current_recurse = rec;
	return ( 1 );
}

int
copymakedir ( struct DOpusRemember ** key, struct makedirlist ** first, char * dirname, struct FileInfoBlock * finfo )
{
	BPTR mylock;
	int	 exist;
	int	 err;
	int	 a;

	//	exist = IDOpus->CheckExist(dirname, NULL);
	exist = checkexist ( dirname, NULL );
	if ( exist <= 0 )
	{
	loop:
		if ( exist < 0 || ! ( mylock = IDOS->CreateDir ( dirname ) ) )
		{
			err = ( exist < 0 ) ? 203 : IDOS->IoErr ();
			doerror ( err );
			a = checkerror ( globstring[STR_CREATING], finfo->fib_FileName, err );

			if ( a == 1 )
			{
				goto loop;
			}

			if ( a == 2 )
			{
				return ( 0 );
			}

			return ( -1 );
		}
		if ( mylock )
		{
			struct makedirlist *list;
			struct makedirlist *pos;

			IDOS->UnLock ( mylock );

			if ( config->copyflags & COPY_DATE )
			{
				IDOS->SetFileDate ( dirname, &finfo->fib_Date );
			}

			if ( config->copyflags & COPY_PROT )
			{
				IDOS->SetProtection ( dirname, finfo->fib_Protection & ( ~FIBF_ARCHIVE ) );
			}

			if ( config->copyflags & COPY_NOTE )
			{
				IDOS->SetComment ( dirname, finfo->fib_Comment );
			}

			if ( ( list = IDOpus->LAllocRemember ( key, sizeof ( struct makedirlist ), MEMF_CLEAR ) )
				 && ( list->path = IDOpus->LAllocRemember ( key, strlen ( dirname ) + 1, 0 ) ) )
			{
				strlcpy ( list->path, dirname, strlen ( dirname ) + 1 );

				if ( ! ( pos = *first ) )
				{
					*first = list;
				}
				else
				{
					while ( pos->next )
					{
						pos = pos->next;
					}

					pos->next  = list;
					list->last = pos;
				}
			}
		}
	}
	return ( 1 );
}
