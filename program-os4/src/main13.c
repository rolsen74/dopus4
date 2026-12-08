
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
seedate ( struct DateStamp * ds, char * date, int pad UNUSED, S32 datesize )
{
	struct DateTime dt;

	char			timebuf[16];
	char			datebuf[16];

	copy_datestamp ( ds, &dt.dat_Stamp );
	initdatetime ( &dt, datebuf, timebuf, 1 );

	snprintf ( date, datesize, "%s %s", datebuf, timebuf );
}

int
setdate ( char * name, struct DateStamp * date )
{
	int rc;

	rc = IDOS->SetFileDate ( name, date );

	return ( rc ? 1 : IDOS->IoErr () );
}

void
seename ( int win )
{
	static char buf[256];
	S64			tot;
	int			bl;
	int			a;

	a = 0;

	if ( ( win < 0 ) || ( win > 1 ) || ( status_iconified ) )
	{
		return;
	}

	if ( ! dopus_curwin[win]->firstentry
		 || ( dopus_curwin[win]->firstentry->type != ENTRY_DEVICE && dopus_curwin[win]->firstentry->type != ENTRY_CUSTOM ) )
	{
		if ( str_pathbuffer[win][0] == 0 )
		{
			if ( win == data_active_window )
			{
				IGraphics->SetAPen ( main_rp, screen_pens[config->disknameselbg].pen );
			}
			else
			{
				IGraphics->SetAPen ( main_rp, screen_pens[config->disknamebg].pen );
			}

			rectfill ( main_rp, scrdata_diskname_xpos[win] + 2, scrdata_diskname_ypos, scrdata_diskname_width[win],
					   scrdata_diskname_height - 2 );
			IGraphics->SetAPen ( main_rp, screen_pens[1].pen );
			return;
		}
		else
		{
			if ( dopus_curwin[win]->flags & DWF_ARCHIVE )
			{
				if ( dopus_curwin[win]->arcname )
				{
					char * c;

					c = strstr ( dopus_curwin[win]->directory, IDOS->FilePart ( dopus_curwin[win]->arcname ) );
					if ( c )
					{
						for ( a = 0; ( *c ) && ( *c != '/' ) && ( a < 31 ); c++ )
						{
							dopus_curwin[win]->diskname[a++] = *c;
						}
					}
					dopus_curwin[win]->diskname[a] = 0;
					displayname ( win, 1 );
					return;
				}
			}
			strlcpy ( buf, str_pathbuffer[win], sizeof ( buf ) );
			dopus_curwin[win]->diskname[0] = 0;
			IDOS->SetProcWindow ( (PTR)-1L );
			if ( ! ( a = getroot ( buf, NULL ) ) )
			{
				strlcpy ( dopus_curwin[win]->diskname, globstring[STR_DIR_NOT_AVAILABLE_TITLE],
						  sizeof ( dopus_curwin[win]->diskname ) );
				dopus_curwin[win]->disktot = dopus_curwin[win]->diskfree = dopus_curwin[win]->diskblock = -1;
				displayname ( win, 1 );

				if ( config->errorflags & ERROR_ENABLE_DOS )
				{
					IDOS->SetProcWindow ( Window );
				}

				return;
			}
			strlcpy ( dopus_curwin[win]->diskname, buf, sizeof ( dopus_curwin[win]->diskname ) );
			strlcpy ( dopus_curwin[win]->volumename, buf, sizeof ( dopus_curwin[win]->volumename ) );

			dopus_curwin[win]->diskfree	 = bytes ( str_pathbuffer[win], &tot, &bl );
			dopus_curwin[win]->disktot	 = tot;
			dopus_curwin[win]->diskblock = bl;

			if ( a == ID_WRITE_PROTECTED )
			{
				dopus_curwin[win]->flags |= DWF_READONLY;
			}
			else
			{
				dopus_curwin[win]->flags &= ~DWF_READONLY;
			}

			if ( config->errorflags & ERROR_ENABLE_DOS )
			{
				IDOS->SetProcWindow ( Window );
			}
		}
	}
	displayname ( win, 0 );
}

void
displayname ( int win, S32 clear )
{
	int	   suffixWidth;
	char   buf2[80];
	char   buf[32];
	double pct;
	int	   width;
	S64	   free;
	int	   len2;
	S64	   tot;
	int	   len;
	int	   cx1;
	int	   cx2;
	int	   nn;
	int	   x1;
	int	   b;
	int	   x;

	if ( ( status_iconified ) || ( win < 0 ) || ( win > 1 ) )
	{
		return;
	}

	nn	 = 0;
	x	 = 0;
	len2 = 0;

	if ( str_pathbuffer[win][0] == 0 )
	{
		if ( dopus_curwin[win]->disktot != -1
			 && ( ! dopus_curwin[win]->firstentry || dopus_curwin[win]->firstentry->type != ENTRY_DEVICE ) )
		{
			nn = 2;
		}
		else
		{
			nn = 1;
		}
	}
	if ( nn != 2 )
	{
		free = dopus_curwin[win]->diskfree;
		tot	 = dopus_curwin[win]->disktot;
		IGraphics->SetDrMd ( main_rp, JAM2 );

		strlcpy ( buf2, dopus_curwin[win]->diskname, sizeof ( buf2 ) );
		strlcat ( buf2, str_space_string, sizeof ( buf2 ) );
		IGraphics->SetFont ( main_rp, scr_font[FONT_NAMES] );

		width  = scrdata_diskname_width[win] - 4;
		buf[0] = 0;

		if ( ! nn && tot > -1 )
		{
			if ( config->showfree & SHOWFREE_BYTES || config->showfree == 0 )
			{
				if ( dopus_curwin[win]->flags & DWF_READONLY )
				{
					snprintf ( buf, sizeof ( buf ), " (%qd)", free );
				}
				else
				{
					snprintf ( buf, sizeof ( buf ), " %qd", free );
				}
			}
			else if ( config->showfree & SHOWFREE_KILO )
			{
				getsizestring ( buf, free, sizeof ( buf ) );
				if ( dopus_curwin[win]->flags & DWF_READONLY )
				{
					char buf1[32];

					snprintf ( buf1, sizeof ( buf1 ), "(%s)", buf );
					strlcpy ( buf, buf1, sizeof ( buf ) );
				}
			}
			else if ( config->showfree & SHOWFREE_BLOCKS )
			{
				if ( dopus_curwin[win]->flags & DWF_READONLY )
				{
					snprintf ( buf, sizeof ( buf ), " (%d)", dopus_curwin[win]->diskblock );
				}
				else
				{
					snprintf ( buf, sizeof ( buf ), " %d", dopus_curwin[win]->diskblock );
				}
			}
			else if ( config->showfree & SHOWFREE_PERCENT )
			{
				if ( tot == 0 )
				{
					b = 100;
				}
				else
				{
					pct = free;
					pct *= 100;
					b = (int)( pct / (double)tot );
				}
				if ( b > 100 )
				{
					b = 100;
				}

				if ( dopus_curwin[win]->flags & DWF_READONLY )
				{
					snprintf ( buf, sizeof ( buf ), " (%d%%)", b );
				}
				else
				{
					snprintf ( buf, sizeof ( buf ), " %d%%", b );
				}
			}
		}

		len2 = strlen ( buf );

		if ( ( len2 > 0 ) && ( width > 0 ) )
		{
			suffixWidth = IGraphics->TextLength ( main_rp, buf, len2 );

			if ( suffixWidth <= width )
			{
				x = suffixWidth;
				width -= x;
			}
		}

		len = 0;

		if ( width > 0 )
		{
			dotextlength ( main_rp, buf2, &len, width );
		}
	}

	if ( clear )
	{
		if ( win == data_active_window )
		{
			IGraphics->SetAPen ( main_rp, screen_pens[config->disknameselbg].pen );
		}
		else
		{
			IGraphics->SetAPen ( main_rp, screen_pens[config->disknamebg].pen );
		}

		rectfill ( main_rp, scrdata_diskname_xpos[win] + 2, scrdata_diskname_ypos, scrdata_diskname_width[win],
				   scrdata_diskname_height - 2 );
	}

	if ( nn != 2 )
	{
		if ( win == data_active_window )
		{
			IGraphics->SetAPen ( main_rp, screen_pens[config->disknameselfg].pen );
			IGraphics->SetBPen ( main_rp, screen_pens[config->disknameselbg].pen );
		}
		else
		{
			IGraphics->SetAPen ( main_rp, screen_pens[config->disknamefg].pen );
			IGraphics->SetBPen ( main_rp, screen_pens[config->disknamebg].pen );
		}

		IGraphics->Move ( main_rp, scrdata_diskname_xpos[win] + 4, scrdata_diskname_ypos + scr_font[FONT_NAMES]->tf_Baseline );
		IGraphics->Text ( main_rp, buf2, len );

		cx1 = main_rp->cp_x;
		if ( x )
		{
			x1 = ( scrdata_diskname_xpos[win] + scrdata_diskname_width[win] ) - x;

			if ( x1 < scrdata_diskname_xpos[win] + 2 )
			{
				x1 = scrdata_diskname_xpos[win] + 2;
			}

			cx2 = x1 - 1;
			IGraphics->Move ( main_rp, x1, scrdata_diskname_ypos + scr_font[FONT_NAMES]->tf_Baseline );
			IGraphics->Text ( main_rp, buf, len2 );
		}
		else
		{
			cx2 = scrdata_diskname_xpos[win] + scrdata_diskname_width[win] + 1;
		}

		if ( ! clear && cx1 <= cx2 )
		{
			IGraphics->SetAPen ( main_rp, main_rp->BgPen );
			IGraphics->RectFill ( main_rp, cx1, scrdata_diskname_ypos, cx2,
								  scrdata_diskname_height + scrdata_diskname_ypos - 3 );
		}
		IGraphics->SetFont ( main_rp, scr_font[FONT_GENERAL] );
	}
}

void
relabel_disk ( int rexx, char * path )
{
	char   oldname[36];
	char   name[36];
	char   buf[256];
	size_t length;

	strlcpy ( buf, rexx ? rexx_args[0] : path, sizeof ( buf ) );
	if ( ! ( getroot ( buf, NULL ) ) )
	{
		doerror ( -1 );
		return;
	}
	strlcat ( buf, ":", sizeof ( buf ) );
	getroot ( buf, NULL );

	strlcpy ( name, buf, sizeof ( name ) );
	strlcpy ( oldname, name, sizeof ( oldname ) );
	if ( ! rexx )
	{
		if ( ! ( whatsit ( globstring[STR_ENTER_NEW_DISK_NAME], 30, name, NULL ) ) )
		{
			return;
		}
	}
	else
	{
		strlcpy ( name, rexx_args[1], sizeof ( name ) );
	}

	length = strlen ( name );

	if ( ( length > 0 ) && ( name[length - 1] == ':' ) )
	{
		name[length - 1] = 0;
	}

	strlcat ( buf, ":", sizeof ( buf ) );
	if ( ! IDOS->Relabel ( buf, name ) )
	{
		doerror ( -1 );
	}
	else if ( ( ! status_iconified ) && ( dopus_curwin[data_active_window] != dopus_specialwin[data_active_window] ) )
	{
		if ( ( strncmp ( str_pathbuffer[data_active_window], oldname, strlen ( oldname ) ) ) == 0
			 && str_pathbuffer[data_active_window][strlen ( oldname )] == ':' )
		{
			strlcpy ( buf, name, sizeof ( buf ) );
			strlcat ( buf, &str_pathbuffer[data_active_window][strlen ( oldname )], sizeof ( buf ) );
			strlcpy ( str_pathbuffer[data_active_window], buf, sizeof ( str_pathbuffer[0] ) );
			checkdir ( str_pathbuffer[data_active_window], &path_strgadget[data_active_window] );
			strlcpy ( dopus_curwin[data_active_window]->directory, str_pathbuffer[data_active_window],
					  sizeof ( dopus_curwin[0]->directory ) );
		}
		seename ( data_active_window );
	}
}

int
getroot ( char * name, struct DateStamp * ds )
{
	struct DeviceList * volume;
	struct FileLock *	fileLock;
	struct InfoData *	info;

	int	 state;
	BPTR lock;

	lock = IDOS->Lock ( name, ACCESS_READ );

	if ( ! lock )
	{
		return ( 0 );
	}

	state = 0;
	info  = IDOS->AllocDosObject ( DOS_INFODATA, NULL );

	if ( info )
	{
		if ( IDOS->Info ( lock, info ) )
		{
			fileLock = (struct FileLock *)BADDR ( lock );
			volume	 = (struct DeviceList *)BADDR ( fileLock->fl_Volume );

			if ( ( volume ) && ( volume->dl_Name ) )
			{
				IDOS->CopyStringBSTRToC ( volume->dl_Name, name, FILEBUF_SIZE );

				if ( ds )
				{
					copy_datestamp ( &volume->dl_VolumeDate, ds );
				}

				state = info->id_DiskState;
			}
		}

		IDOS->FreeDosObject ( DOS_INFODATA, info );
	}

	IDOS->UnLock ( lock );

	return ( state );
}

BPTR
getrootlock ( BPTR lock1 )
{
	BPTR lock2;

	while ( ( lock2 = IDOS->ParentDir ( lock1 ) ) )
	{
		IDOS->UnLock ( lock1 );
		lock1 = lock2;
	}
	return ( lock1 );
}

BOOL
strtostamp ( char * date, char * time, struct DateStamp * ds )
{
	struct DateTime datetime;

	memset ( &datetime, 0, sizeof ( datetime ) );
	datetime.dat_Format	 = dateformat ( config->dateformat );
	datetime.dat_Flags	 = 0;
	datetime.dat_StrDate = date;
	datetime.dat_StrTime = time;
	if ( ! IDOS->StrToDate ( &datetime ) )
	{
		return ( FALSE );
	}

	copy_datestamp ( &datetime.dat_Stamp, ds );

	return ( TRUE );
}
