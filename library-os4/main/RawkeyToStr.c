/*
 *  $VER: RawkeyToStr.c $Revision$ (01-Feb-2006)
 *
 *  This file is part of dopus.
 *
 *  (C) Copyright 2006 Hyperion Entertainment
 *      All rights reserved
 *
 * $Id$
 *
 * $Log$
 *
 *
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/console.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/RawkeyToStr ******************************************
*
*   NAME
*      RawkeyToStr -- Description
*
*   SYNOPSIS
*      int RawkeyToStr(uint16 code, uint16 qual, char * buf, char * kbuf, 
*          int len);
*
*   FUNCTION
*
*   INPUTS
*       code - 
*       qual - 
*       buf - 
*       kbuf - 
*       len - 
*
*   RESULT
*       The result ...
*
*   EXAMPLE
*
*   NOTES
*
*   BUGS
*
*   SEE ALSO
*
*****************************************************************************
*
*/

static const char *RawkeyName(uint16 code)
{
	switch ( code )
	{
	case 0x45:
	{
		return( "ESCAPE" );
	}

	case 0x46:
	{
		return( "DELETE" );
	}

	case 0x41:
	{
		return( "BACKSPACE" );
	}

	case 0x42:
	{
		return( "TAB" );
	}

	case 0x44:
	{
	}

	case 0x2b:
	{
		return( "RETURN" );
	}

	case 0x5f:
	{
		return( "HELP" );
	}

	case 0x60:
	{
	}

	case 0x4c:
	{
		return( "CURSOR-UP" );
	}

	case 0x4d:
	{
		return( "CURSOR-DOWN" );
	}

	case 0x4f:
	{
		return( "CURSOR-LEFT" );
	}

	case 0x4e:
	{
		return( "CURSOR-RIGHT" );
	}

	case 0x43:
	{
		return( "ENTER" );
	}

	case 0x40:
	{
		return( "SPACE" );
	}
	}

	return( NULL );
}

static BOOL ConvertRawkey(uint16 code, uint16 qual, char *character)
{
	struct ConsoleIFace *console;
	struct IOStdReq *request;
	struct InputEvent event;
	struct MsgPort *port;

	char converted[2];
	BOOL available;

	port = IExec->AllocSysObjectTags(ASOT_PORT, TAG_END);

	if ( ! port )
	{
		return( FALSE );
	}

	request = IExec->AllocSysObjectTags(ASOT_IOREQUEST,
	                                    ASOIOR_ReplyPort, port,
	                                    ASOIOR_Size, sizeof(*request),
	                                    TAG_END);

	if ( ! request )
	{
		IExec->FreeSysObject(ASOT_PORT, port);

		return( FALSE );
	}

	available = FALSE;

	if ( IExec->OpenDevice("console.device", -1, (struct IORequest *)request, 0) == 0 )
	{
		console = (struct ConsoleIFace *)IExec->GetInterface((struct Library *)request->io_Device, "main", 1, NULL);

		if ( console )
		{
			available = TRUE;
			memset(&event, 0, sizeof(event));
			event.ie_Class = IECLASS_RAWKEY;
			event.ie_Code = code;
			event.ie_Qualifier = qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT);

			if ( console->RawKeyConvert(&event, converted, sizeof(converted), NULL) > 0 )
			{
				*character = converted[0];
			}

			IExec->DropInterface((struct Interface *)console);
		}

		IExec->CloseDevice((struct IORequest *)request);
	}

	IExec->FreeSysObject(ASOT_IOREQUEST, request);
	IExec->FreeSysObject(ASOT_PORT, port);

	return( available );
}

int _DOpus_RawkeyToStr(struct DOpusIFace *Self, uint16 code, uint16 qual, char *buf, char *kbuf, int len)
{
	static const struct
	{
		uint16 mask;
		const char *name;
	} modifiers[] =
	{
		{ IEQUALIFIER_LCOMMAND, "LAMIGA" },
		{ IEQUALIFIER_RCOMMAND, "RAMIGA" },
		{ IEQUALIFIER_CONTROL, "CONTROL" },
		{ IEQUALIFIER_LSHIFT,   "LSHIFT" },
		{ IEQUALIFIER_RSHIFT,   "RSHIFT" },
		{ IEQUALIFIER_LALT,     "LALT" },
		{ IEQUALIFIER_RALT,     "RALT" }
	};

	char key_name[20];
	const char *name;
	char character;
	size_t index;

	if ( ( buf ) && ( len > 0 ) )
	{
		buf[0] = '\0';
	}

	if ( kbuf )
	{
		*kbuf = '\0';
	}

	name = NULL;
	character = '\0';

	if ( ( code != UINT16_MAX ) && ( code != 0xff ) )
	{
		code &= ~IECODE_UP_PREFIX;

		if ( ( code >= 0x50 ) && ( code <= 0x59 ) )
		{
			snprintf(key_name, sizeof(key_name), "F%d", code - 0x4f);
			name = key_name;
		}
		else
		{
			name = RawkeyName(code);

			if ( ( kbuf ) || ( ( ! name ) && ( buf ) && ( len > 0 ) ) )
			{
				if ( ! ConvertRawkey(code, qual, &character) )
				{
					return( 0 );
				}
			}

			if ( ( ! name ) && ( character ) )
			{
				key_name[0] = character;
				key_name[1] = '\0';
				Self->StrToUpper(key_name, key_name);
				name = key_name;
			}
		}

		if ( kbuf )
		{
			*kbuf = character;
		}
	}

	if ( ( ! buf ) || ( len <= 0 ) )
	{
		return( 1 );
	}

	for ( index = 0; index < sizeof(modifiers) / sizeof(modifiers[0]); index++ )
	{
		if ( qual & modifiers[index].mask )
		{
			if ( *buf )
			{
				strlcat(buf, " + ", len);
			}

			strlcat(buf, modifiers[index].name, len);
		}
	}

	if ( name )
	{
		if ( *buf )
		{
			strlcat(buf, " + ", len);
		}

		strlcat(buf, "'", len);
		strlcat(buf, name, len);
		strlcat(buf, "'", len);
	}

	return( 1 );
}
