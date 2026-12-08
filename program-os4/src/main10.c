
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
initdatetime ( struct DateTime * datetime, STR datebuf, STR timebuf, int foo )
{
	datetime->dat_Format  = dateformat ( config->dateformat );
	datetime->dat_StrDay  = NULL;
	datetime->dat_StrDate = datebuf;
	datetime->dat_StrTime = timebuf;

	if ( foo == -1 || ( foo && config->dateformat & DATE_SUBST ) )
	{
		datetime->dat_Flags = DDTF_SUBST;
	}
	else
	{
		datetime->dat_Flags = 0;
	}
	if ( foo > 0 && config->dateformat & DATE_12HOUR )
	{
		datetime->dat_Flags |= DDTF_12HOUR;
	}

	IDOS->DateToStr ( datetime );
	//	IDOpus->StampToStr(datetime);
}

void
doarexx ( int rexx )
{
	char buf[256];

	buf[0] = 0;

	if ( rexx )
	{
		strlcpy ( buf, rexx_args[0], sizeof ( buf ) );
	}
	else
	{
		strlcpy ( buf, str_arexx_command, sizeof ( buf ) );

		if ( ! ( whatsit ( globstring[STR_ENTER_AREXX_COMMAND], 256, buf, (STR)-2 ) ) )
		{
			return;
		}
	}
	if ( ! buf[0] )
	{
		return;
	}

	if ( ! ( strstri ( buf, "address" ) ) && buf[0] != '\"' )
	{
		strlcpy ( str_arexx_command, buf, REXXARG_SIZE );
		strlcpy ( &buf[1], str_arexx_command, sizeof ( buf ) - 1 );
		buf[0] = '*';
		if ( getfunction ( buf, NULL ) != -1 )
		{
			dofunctionstring ( buf, NULL, NULL, NULL );
			return;
		}
		strlcpy ( buf, str_arexx_command, sizeof ( buf ) );
	}
	if ( ! ( IExec->FindPort ( "REXX" ) ) )
	{
		simplerequest ( TDRIMAGE_WARNING, globstring[STR_AREXX_NOT_RUNNING], str_okaystring, NULL );
		return;
	}
	strlcpy ( str_arexx_command, buf, REXXARG_SIZE );
	status_flags |= STATUS_DONEREXX;
	rexx_command ( buf, NULL );
}

void
setcurdir ( int rexx )
{
	static int time_through;
	char	   dir[256];
	BPTR	   lock;

	if ( ! rexx )
	{
		expand_path ( "", dir );
		if ( ! ( whatsit ( globstring[STR_ENTER_NEW_CD], 256, dir, (STR)-1 ) ) )
		{
			myabort ();
			return;
		}
	}
	else
	{
		strlcpy ( dir, rexx_args[0], sizeof ( dir ) );
	}

	if ( ! ( lock = IDOS->Lock ( dir, ACCESS_READ ) ) )
	{
		doerror ( -1 );
		return;
	}
	if ( ( lock = IDOS->SetCurrentDir ( lock ) ) )
	{
		if ( time_through )
		{
			IDOS->UnLock ( lock );
		}

		++time_through;
	}
	okay ();
}

void
dodevicelist ( int win )
{
	struct Directory * addafter;
	struct DosList * dl;

	char			 devname[32] = {
		0,
	};

	dl = NULL;
	addafter = NULL;

	if ( status_iconified )
	{
		return;
	}

	makespecialdir ( win, globstring[STR_DEVICE_LIST_TITLE] );

	dostatustext ( globstring[STR_SCANNING_DEVICE_LIST] );
	busy ();

	dl = IDOS->LockDosList ( LDF_DEVICES | LDF_READ );
	while ( ( dl = IDOS->NextDosEntry ( dl, LDF_DEVICES ) ) )
	{
		if ( dl->dol_Type != DLT_DEVICE || dl->dol_Task )
		{
			IDOS->CopyStringBSTRToC ( dl->dol_Name, devname, sizeof ( devname ) );
			strlcat ( devname, ":", sizeof ( devname ) );

			if ( ! ( addfile ( dopus_curwin[win], win, devname, dl->dol_Type, 0, NULL, NULL, 0, 0, FALSE, NULL, addafter, 0,
							   0 ) ) )
			{
				break;
			}
		}
	}
	if ( ( addafter = dopus_curwin[win]->firstentry ) )
	{
		while ( addafter->next )
		{
			addafter = addafter->next;
		}
	}

	IDOS->UnLockDosList ( LDF_DEVICES | LDF_READ );

	dl = IDOS->LockDosList ( LDF_VOLUMES | LDF_READ );
	while ( ( dl = IDOS->NextDosEntry ( dl, LDF_VOLUMES ) ) )
	{
		if ( dl->dol_Type != DLT_DEVICE || dl->dol_Task )
		{
			IDOS->CopyStringBSTRToC ( dl->dol_Name, devname, sizeof ( devname ) );
			strlcat ( devname, ":", sizeof ( devname ) );

			if ( ! ( addfile ( dopus_curwin[win], win, devname, dl->dol_Type, 0, NULL, NULL, 0, 0, FALSE, NULL, addafter, 0,
							   0 ) ) )
			{
				break;
			}
		}
	}
	if ( ( addafter = dopus_curwin[win]->firstentry ) )
	{
		while ( addafter->next )
		{
			addafter = addafter->next;
		}
	}

	IDOS->UnLockDosList ( LDF_VOLUMES | LDF_READ );

	dl = IDOS->LockDosList ( LDF_ASSIGNS | LDF_READ );
	while ( ( dl = IDOS->NextDosEntry ( dl, LDF_ASSIGNS ) ) )
	{
		if ( dl->dol_Type != DLT_DEVICE || dl->dol_Task )
		{
			IDOS->CopyStringBSTRToC ( dl->dol_Name, devname, sizeof ( devname ) );
			strlcat ( devname, ":", sizeof ( devname ) );

			if ( ! ( addfile ( dopus_curwin[win], win, devname, dl->dol_Type, 0, NULL, NULL, 0, 0, FALSE, NULL, addafter, 0,
							   0 ) ) )
			{
				break;
			}
		}
	}
	if ( ( addafter = dopus_curwin[win]->firstentry ) )
	{
		while ( addafter->next )
		{
			addafter = addafter->next;
		}
	}

	IDOS->UnLockDosList ( LDF_ASSIGNS | LDF_READ );

	refreshwindow ( win, 3 );
	unbusy ();
	okay ();
}

/* Unused
** Added _ (underscore) to string functions to avoid search matches
** in this unused function. Remove this function if not needed.
int huntfile(char *name, char *completename, int *aa)
{
	char buf[FILEBUF_SIZE];
	int rec;

	IDOpus->StrToUpper(name, buf);
	if(IDOS->MatchPatternNoCase(str_hunt_name_parsed, buf))
	{
		char mesbuf[300], *ptr;

		if((ptr = IDOS->FilePart(completename)))
		{
			str_ncpy(buf, IDOS->FilePart(completename), 300);
			*ptr = 0;
		}
		else
		{
			buf[0] = 0;
		}

		*aa = 1;
		sn_printf(mesbuf, 300, globstring[STR_FOUND_A_MATCH], buf, completename);
		if((rec = simplerequest(TDRIMAGE_QUESTION, mesbuf, globstring[STR_OKAY], globstring[STR_ABORT], globstring[STR_SKIP],
NULL)) == 1)
		{
			if(!status_iconified)
			{
				unbusy();
				advancebuf(data_active_window, 1);
				str_cpy(str_pathbuffer[data_active_window], completename);
				startgetdir(data_active_window, 3);
				busy();
			}
			return (-3);
		}
		else if(rec == 2)
		{
			return (0);
		}
		else if(rec == 0)
		{
			return (-1);
		}
	}
	else
	{
		*aa = 0;
	}

	return (0);
}
*/

void
checksize ( int win )
{
	BPTR mylock;

	IDOS->SetProcWindow ( (PTR)-1L );
	if ( ( mylock = IDOS->Lock ( str_pathbuffer[win], ACCESS_READ ) ) )
	{
		IDOS->UnLock ( mylock );
		seename ( win );
	}
	else
	{
		displayname ( win, 1 );
	}

	if ( config->errorflags & ERROR_ENABLE_DOS )
	{
		IDOS->SetProcWindow ( Window );
	}
}

void
centerwindow ( struct NewWindow * wind )
{
	struct Screen scrbuf;

	int pw;
	int ph;
	int h;
	int w;

	if ( ! status_iconified && Window )
	{
		w  = Window->WScreen->Width;
		h  = Window->WScreen->Height;
		pw = Window->Width;
		ph = Window->Height;
	}
	else
	{
		memset ( &scrbuf, 0, sizeof ( scrbuf ) );
		IDOpus->GetWBScreen ( &scrbuf );
		pw = w = scrbuf.Width;
		ph = h = scrbuf.Height;

		if ( w <= 0 )
		{
			pw = w = scrdata_norm_width > 0 ? scrdata_norm_width : wind->Width;
		}

		if ( h <= 0 )
		{
			ph = h = scrdata_norm_height > 0 ? scrdata_norm_height : wind->Height;
		}
	}

	if ( wind->Width > w )
	{
		wind->Width = w;
	}

	if ( wind->Height > h )
	{
		wind->Height = h;
	}

	wind->LeftEdge = ( pw - wind->Width ) / 2;
	wind->TopEdge  = ( ph - wind->Height ) / 2;
	wind->Type	   = CUSTOMSCREEN;

	if ( ! status_publicscreen )
	{
		wind->Screen = MainScreen;
	}
	else
	{
		if ( Window )
		{
			wind->Screen = Window->WScreen;
		}
		else
		{
			wind->Type = WBENCHSCREEN;
		}

		if ( ! status_iconified && Window )
		{
			wind->LeftEdge += Window->LeftEdge;
			wind->TopEdge += Window->TopEdge;
		}
	}
}

char *
parsedatetime ( char * buf, char * dbuf, char * tbuf, int * dis, S32 bufsize )
{
	struct DateTime datetime;

	char			dbuffer[80];
	char			mydtbuf[20];
	char			mytmbuf[20];
	STR				datebuf;
	STR				timebuf;
	STR				temp;
	int				swap;
	STR				ptr;
	int				a;
	int				b;
	int				c;

	swap = 0;

	timebuf = datebuf = NULL;
	*dis			  = 0;
	strlcpy ( dbuffer, buf, sizeof ( dbuffer ) );
	b = strlen ( dbuffer );

	for ( a = 0; a < b; a++ )
	{
		if ( ! ( isspace ( dbuffer[a] ) ) )
		{
			break;
		}
	}

	if ( a == b )
	{
		goto getout;
	}

	if ( dbuffer[a] == '>' )
	{
		++a;
		*dis = 2;
		goto getout;
	}
	datebuf = &dbuffer[a];

	for ( ++a; a < b; a++ )
	{
		if ( isspace ( dbuffer[a] ) )
		{
			dbuffer[a] = 0;
			break;
		}
		if ( dbuffer[a] == ':' )
		{
			swap = 1;
		}
	}
	if ( a >= b )
	{
		goto getout;
	}

	for ( ++a; a < b; a++ )
	{
		if ( ! ( isspace ( dbuffer[a] ) ) )
		{
			break;
		}
	}

	if ( a >= b )
	{
		goto getout;
	}

	if ( dbuffer[a] == '>' )
	{
		++a;
		*dis = 1;
		goto getout;
	}

	timebuf = &dbuffer[a];
	for ( ++a; a < b; a++ )
	{
		if ( isspace ( dbuffer[a] ) )
		{
			dbuffer[a] = 0;
			break;
		}
	}
	if ( a == b )
	{
		goto getout;
	}

	c = a;
	for ( ++a; a < b; a++ )
	{
		if ( dbuffer[a] == '>' )
		{
			c	 = a + 1;
			*dis = 1;
			break;
		}
	}
	a = c;
getout:
	ptr = &buf[a];
	if ( swap )
	{
		temp	= datebuf;
		datebuf = timebuf;
		timebuf = temp;
	}
	IDOS->DateStamp ( &( datetime.dat_Stamp ) );
	initdatetime ( &datetime, mydtbuf, mytmbuf, -1 );

	c = 0;

	if ( datebuf && ( a = strlen ( datebuf ) ) < 16 && a > 2 )
	{
		strlcpy ( dbuf, datebuf, bufsize );
	}
	else
	{
		if ( ( *dis ) != 2 )
		{
			c = 1;
			strlcpy ( dbuf, mydtbuf, bufsize );
		}
		else
		{
			STR fptr;

			switch ( dateformat ( config->dateformat ) )
			{
				case FORMAT_INT:
					fptr = "78-01-01";
					break;
				default:
					fptr = "1-Jan-78";
					break;
			}
			strlcpy ( dbuf, fptr, bufsize );
		}
	}
	if ( timebuf && ( a = strlen ( timebuf ) ) < 9 && a > 2 )
	{
		strlcpy ( tbuf, timebuf, bufsize );

		if ( ! ( *dis ) )
		{
			*dis = -1;
		}
	}
	else
	{
		strlcpy ( tbuf, c ? (STR)mytmbuf : ( STR ) "00:00:00", bufsize );
	}

	return ( ptr );
}

void
copy_datestamp ( struct DateStamp * source, struct DateStamp * dest )
{
	dest->ds_Days	= source->ds_Days;
	dest->ds_Minute = source->ds_Minute;
	dest->ds_Tick	= source->ds_Tick;
}

U32
clone_screen ( struct Screen * original, struct ExtNewScreen * clone )
{
	struct Screen *screen;
	struct Screen scrbuf;

	U32 mode;

	screen = NULL;
	mode   = HIRES_KEY;

	if ( ! original )
	{
		screen	 = IIntuition->LockPubScreen ( NULL );
		original = screen;
	}

	if ( original )
	{
		mode = IGraphics->GetVPModeID ( &original->ViewPort );

		if ( mode == INVALID_ID )
		{
			mode = HIRES_KEY;
		}
	}
	else if ( IIntuition->GetScreenData ( &scrbuf, sizeof ( scrbuf ), WBENCHSCREEN, NULL ) )
	{
		original = &scrbuf;
		mode	 = scrbuf.ViewPort.Modes;
	}

	if ( original )
	{
		clone->Width	 = original->Width;
		clone->Height	 = original->Height;
		clone->ViewModes = original->ViewPort.Modes;

		if ( original->RastPort.BitMap )
		{
			clone->Depth = original->RastPort.BitMap->Depth;

			if ( clone->Depth > config->scrdepth )
			{
				clone->Depth = config->scrdepth;
			}
		}
	}
	else
	{
		clone->Width	 = scrdata_norm_width > 0 ? scrdata_norm_width : 640;
		clone->Height	 = scrdata_norm_height > 0 ? scrdata_norm_height : 200;
		clone->ViewModes = 0;
	}

	if ( screen )
	{
		IIntuition->UnlockPubScreen ( NULL, screen );
	}

	return ( mode );
}

struct MsgPort *
CreateUniquePort ( STR base, STR buffer, int * count, S32 bufsize )
{
	struct MsgPort * port;

	int length;
	int a;

	if ( bufsize <= 0 )
	{
		return ( NULL );
	}

	port = NULL;
	IExec->Forbid ();

	for ( a = 0; a < INT_MAX; ++a )
	{
		length = snprintf ( buffer, bufsize, "%s%d", config_replyport_basename, a );

		if ( ( length < 0 ) || ( length >= bufsize ) )
		{
			break;
		}

		if ( IExec->FindPort ( buffer ) )
		{
			continue;
		}

		length = snprintf ( buffer, bufsize, "%s.%d", base, a + 1 );

		if ( ( length < 0 ) || ( length >= bufsize ) )
		{
			break;
		}

		if ( ! IExec->FindPort ( buffer ) )
		{
			port = IExec->AllocSysObjectTags ( ASOT_PORT, ASOPORT_Name, buffer, ASOPORT_Public, TRUE, TAG_DONE );

			if ( ( port ) && ( count ) )
			{
				*count = a;
			}

			break;
		}
	}

	IExec->Permit ();

	return ( port );
}
