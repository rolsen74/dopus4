/*
 *  $VER: FreeStringFile.c $Revision$ (01-Feb-2006)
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


#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/locale.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/FreeStringFile ******************************************
*
*   NAME
*      FreeStringFile -- Description
*
*   SYNOPSIS
*      int FreeStringFile(struct StringData * stringdata);
*
*   FUNCTION
*
*   INPUTS
*       stringdata - 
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

int _DOpus_FreeStringFile(struct DOpusIFace *Self, struct StringData *stringdata)
{
	struct LocaleIFace *locale;

	if ( ! stringdata )
	{
		return( 0 );
	}

	if ( stringdata->catalog )
	{
		if ( ! stringdata->LocaleBase )
		{
			return( 0 );
		}

		locale = (struct LocaleIFace *)IExec->GetInterface(stringdata->LocaleBase, "main", 1, NULL);

		if ( ! locale )
		{
			return( 0 );
		}

		locale->CloseCatalog(stringdata->catalog);
		IExec->DropInterface((struct Interface *)locale);
		stringdata->catalog = NULL;
	}

	if ( stringdata->LocaleBase )
	{
		IExec->CloseLibrary(stringdata->LocaleBase);
		stringdata->LocaleBase = NULL;
	}

	if ( stringdata->string_buffer )
	{
		IExec->FreeVec(stringdata->string_buffer);
		stringdata->string_buffer = NULL;
	}

	if ( stringdata->string_table )
	{
		IExec->FreeVec(stringdata->string_table);
		stringdata->string_table = NULL;
	}

	stringdata->string_size = 0;

	return( 1 );
}
