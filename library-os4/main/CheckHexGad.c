/*
 *  $VER: CheckHexGad.c $Revision$ (01-Feb-2006)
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
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/CheckHexGad ******************************************
*
*   NAME
*      CheckHexGad -- Description
*
*   SYNOPSIS
*      int CheckHexGad(struct Gadget * gadget, struct Window * window, 
*          int min, int max);
*
*   FUNCTION
*
*   INPUTS
*       gadget - 
*       window - 
*       min - 
*       max - 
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

int _DOpus_CheckHexGad(struct DOpusIFace *Self, struct Gadget *gad, struct Window *win, int min, int max)
{
	struct StringInfo *sinfo;

	char formatted[sizeof("ffffffff")];
	unsigned long parsed;
	const char *number;
	BOOL corrected;
	char *end;
	int value;

	sinfo = (struct StringInfo *)gad->SpecialInfo;
	number = sinfo->Buffer;
	corrected = FALSE;
	value = 0;

	if ( *number )
	{
		while ( isspace((unsigned char)*number) )
		{
			number++;
		}

		if ( *number == '$' )
		{
			number++;
		}

		errno = 0;
		parsed = strtoul(number, &end, 16);
		corrected = errno == ERANGE;

		if ( ( end == number ) || ( *number == '-' ) )
		{
			parsed = 0;
			corrected = TRUE;
		}
		else
		{
			while ( isspace((unsigned char)*end) )
			{
				end++;
			}

			corrected = corrected || *end;
		}

		if ( ( min > 0 ) && ( parsed < (unsigned long)min ) )
		{
			value = min;
			corrected = TRUE;
		}
		else if ( ( max < 0 ) || ( parsed > (unsigned long)max ) )
		{
			value = max;
			corrected = TRUE;
		}
		else
		{
			value = parsed;
		}
	}

	if ( snprintf(formatted, sizeof(formatted), "%x", (unsigned int)value) >= sinfo->MaxChars )
	{
		return( 1 );
	}

	if ( strcmp(sinfo->Buffer, formatted) != 0 )
	{
		strlcpy(sinfo->Buffer, formatted, sinfo->MaxChars);

		if ( win )
		{
			Self->RefreshStrGad(gad, win);
		}
	}

	return( corrected );
}
