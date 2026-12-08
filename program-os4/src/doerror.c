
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
doerror ( int err )
{
	char buf[80];

	if ( err == -1 )
	{
		err = IDOS->IoErr ();
	}

	if ( err )
	{
		geterrorstring ( buf, err, sizeof ( buf ) );
		dostatustext ( buf );
		rexx_result_code = err;
		return ( 1 );
	}
	return ( 0 );
}

void
geterrorstring ( char * buf, S32 err, S32 bufsize )
{
	char buf2[80];

	IDOS->Fault ( err, NULL, buf2, 80 );
	snprintf ( buf, bufsize, globstring[STR_DOS_ERROR_CODE], err );
	strlcat ( buf, " - ", bufsize );
	strlcat ( buf, buf2, bufsize );
}

void
dostatustext ( char * text )
{
	struct RastPort * r;

	int len;
	int x;
	int l;

	if ( status_iconified )
	{
		if ( status_flags & STATUS_ISINBUTTONS )
		{
			iconstatustext ( text, 1 );
		}

		return;
	}
	if ( status_flags & STATUS_FROMHOTKEY )
	{
		return;
	}

	strlcpy ( str_last_statustext, text, STATUSTEXT_SIZE );
	if ( scrdata_status_height > 0 )
	{
		r = main_rp;
		SetDrawModes ( r, config->statusfg, config->statusbg, JAM2 );
		IGraphics->SetFont ( r, scr_font[FONT_STATUS] );
		len = 0;
		l	= dotextlength ( r, text, &len, scrdata_status_width - 4 );
		switch ( scrdata_statustext_pos )
		{
			case TOPTEXT_CENTER:
				x = ( ( scrdata_status_width - l ) / 2 ) + scrdata_status_xpos;
				break;
			case TOPTEXT_RIGHT:
				x = ( scrdata_status_width - l ) + scrdata_status_xpos;
				break;
			default /*case TOPTEXT_LEFT */:
				x = scrdata_status_xpos + 2;
				break;
		}
		if ( x < scrdata_status_xpos )
		{
			x = scrdata_status_xpos;
		}

		IGraphics->Move ( r, x, scr_font[FONT_STATUS]->tf_Baseline + 2 + scrdata_yoffset );
		IGraphics->Text ( r, text, len );
		//		IGraphics->SetFont(r, scr_font[FONT_GENERAL]);
		//		IGraphics->SetAPen(r, screen_pens[config->statusbg].pen);
		IGraphics->SetRPAttrs ( r, RPTAG_Font, scr_font[FONT_GENERAL], RPTAG_APen, screen_pens[config->statusbg].pen, TAG_DONE );

		if ( x > scrdata_status_xpos )
		{
			IGraphics->RectFill ( r, scrdata_status_xpos, scrdata_status_ypos + 1, x - 1,
								  scrdata_yoffset + scrdata_status_height - 2 );
		}

		if ( x + l < scrdata_status_xpos + scrdata_status_width )
		{
			IGraphics->RectFill ( r, x + l, scrdata_status_ypos + 1, scrdata_status_xpos + scrdata_status_width - 1,
								  scrdata_yoffset + scrdata_status_height - 2 );
		}
	}
	else
	{
		if ( status_publicscreen )
		{
			IIntuition->SetWindowTitles ( Window, str_last_statustext, (STR)-1 );
		}
		else
		{
			IIntuition->SetWindowTitles ( Window, (STR)-1, str_last_statustext );

			if ( ( (struct IntuitionBase *)( IIntuition->Data.LibBase ) )->ActiveScreen == MainScreen
				 && ( (struct IntuitionBase *)( IIntuition->Data.LibBase ) )->ActiveWindow != Window )
			{
				IIntuition->SetWindowTitles ( ( (struct IntuitionBase *)( IIntuition->Data.LibBase ) )->ActiveWindow, (STR)-1,
											  str_last_statustext );
			}

			MainScreen->DefaultTitle = str_last_statustext; // Why write statustext in both window and screen title?
		}
	}
}

void
okay ( void )
{
	dostatustext ( globstring[STR_OKAY_TITLE] );
	rexx_result_code = 0;
}

void
myabort ( void )
{
	dostatustext ( globstring[STR_ABORTED] );
	status_justabort   = 1;
	status_haveaborted = 0;
	rexx_result_code   = -1;
}

void
dofilename ( char * text )
{
	struct TextFont * font;

	int len;
	int pos;
	int old;
	int a;

	if ( status_iconified )
	{
		dostatustext ( text );

		return;
	}

	if ( ! Window )
	{
		return;
	}

	old = scrdata_statustext_pos;
	len = a = strlen ( text );

	if ( scrdata_status_height > 0 )
	{
		font = scr_font[FONT_STATUS];
	}
	else
	{
		font = Window->WScreen->RastPort.Font;
	}

	gettextlength ( font, text, &len, scrdata_status_width );
	pos = a - len;
	if ( config->dynamicflags & UPDATE_LEFTJUSTIFY )
	{
		scrdata_statustext_pos = TOPTEXT_LEFT;
		if ( pos > 0 )
		{
			for ( a = pos; a < len; a++ )
			{
				if ( text[a] == '/' || text[a] == ':' )
				{
					while ( text[a] == '/' || text[a] == ':' )
					{
						++a;
					}

					break;
				}
			}
			pos = a;
		}
	}
	else
	{
		scrdata_statustext_pos = TOPTEXT_CENTER;
	}

	dostatustext ( &text[pos] );
	scrdata_statustext_pos = old;
}

void
geterrorhelp ( int st )
{
	char buf2[30];
	char buf[80];
	int	 err;

	if ( ! st )
	{
		buf[0] = 0;

		if ( ! ( whatsit ( globstring[STR_ENTER_DOS_ERROR_CODE], 4, buf, NULL ) ) || buf[0] == 0 )
		{
			return;
		}

		err = atoi ( buf );
	}
	else
	{
		err = atoi ( rexx_args[0] );
	}

	if ( doerror ( err ) )
	{
		snprintf ( buf2, sizeof ( buf2 ), "!%d", err );
		dohelp ( buf2, NULL, 0, 0, globstring[STR_NO_HELP_FOR_ERROR] );
	}
	else
	{
		dostatustext ( globstring[STR_NO_HELP_FOR_ERROR] );
	}
}

int
checkerror ( char * action, char * name, S32 err )
{
	int	 help_button;
	char buf2[300];
	char buf[300];
	BOOL skip;
	int	 a;

	skip = err >= 0;

	if ( err < 0 )
	{
		err = -err;
	}
	if ( ! ( config->errorflags & ERROR_ENABLE_OPUS ) )
	{
		return ( ( skip ) ? 2 : 3 );
	}

	geterrorstring ( buf2, err, sizeof ( buf2 ) );

	snprintf ( buf, sizeof ( buf ), globstring[STR_ERROR_OCCURED], action, name, buf2 );
	help_button = skip ? 3 : 2;

	for ( ;; )
	{
		if ( skip )
		{
			a = simplerequest ( TDRIMAGE_WARNING, buf, globstring[STR_TRY_AGAIN], globstring[STR_CANCEL], globstring[STR_SKIP],
								dopus_firsthelp ? globstring[STR_ERROR_ERROR_HELP] : NULL, NULL );
		}
		else
		{
			a = simplerequest ( TDRIMAGE_WARNING, buf, globstring[STR_TRY_AGAIN], globstring[STR_CANCEL],
								dopus_firsthelp ? globstring[STR_ERROR_ERROR_HELP] : NULL, NULL );
		}

		if ( ( ! dopus_firsthelp ) || ( a != help_button ) )
		{
			break;
		}

		snprintf ( buf2, sizeof ( buf2 ), "!%d", err );
		dohelp ( buf2, NULL, 0, 0, globstring[STR_NO_HELP_FOR_ERROR] );
		busy ();
	}

	return ( a == 0 ? 3 : a );
}
