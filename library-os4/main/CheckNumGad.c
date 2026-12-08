/*
 *  $VER: CheckNumGad.c $Revision$ (01-Feb-2006)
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
#include <proto/dos.h>
#include <proto/exec.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/CheckNumGad ******************************************
*
*   NAME
*      CheckNumGad -- Description
*
*   SYNOPSIS
*      int CheckNumGad(struct Gadget * gadget, struct Window * window, 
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

int _DOpus_CheckNumGad(struct DOpusIFace *Self, struct Gadget *gad, struct Window *win, int min, int max)
{
	struct StringInfo *sinfo;

	char formatted[sizeof("-2147483648")];
	BOOL corrected;
	long parsed;
	char *end;

	sinfo = (struct StringInfo *)gad->SpecialInfo;
	errno = 0;
	parsed = strtol(sinfo->Buffer, &end, 10);
	corrected = errno == ERANGE;

	if ( end == sinfo->Buffer )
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

	if ( parsed < min )
	{
		parsed = min;
		corrected = TRUE;
	}
	else if ( parsed > max )
	{
		parsed = max;
		corrected = TRUE;
	}

	if ( snprintf(formatted, sizeof(formatted), "%ld", parsed) >= sinfo->MaxChars )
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
