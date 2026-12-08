/*
 *  $VER: ReadStringFile.c $Revision$ (01-Feb-2006)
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


#include <stddef.h>
#include <stdint.h>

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

#include "extras.h"

/****** dopus/main/ReadStringFile ******************************************
*
*   NAME
*      ReadStringFile -- Description
*
*   SYNOPSIS
*      int ReadStringFile(struct StringData * stringdata, const char * filename);
*
*   FUNCTION
*
*   INPUTS
*       stringdata - 
*       filename - 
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

int _DOpus_ReadStringFile(struct DOpusIFace *Self, struct StringData *stringdata, const char *filename)
{
	const struct DefaultString *defaults;
	struct LocaleIFace *locale;
	struct Catalog *catalog;
	struct Library *base;

	size_t table_size;
	char **table;
	int i;

	if ( ( ! stringdata ) || ( ! stringdata->default_table ) || ( stringdata->string_count <= 0 ) ||
	     ( (size_t)stringdata->string_count > UINT32_MAX / sizeof(*table) ) )
	{
		return( 0 );
	}

	table_size = (size_t)stringdata->string_count * sizeof(*table);
	table = doAllocVec(table_size, MEMF_CLEAR);

	if ( ! table )
	{
		return( 0 );
	}

	defaults = stringdata->default_table;

	for ( i = 0; ( i < stringdata->string_count ) && ( defaults[i].string ); ++i )
	{
		if ( defaults[i].string_id >= stringdata->string_count )
		{
			IExec->FreeVec(table);

			return( 0 );
		}
	}

	base = stringdata->LocaleBase;

	if ( ( ! base ) && ( filename ) && ( filename[0] ) )
	{
		base = IExec->OpenLibrary("locale.library", 50L);
	}

	locale = base ? (struct LocaleIFace *)IExec->GetInterface(base, "main", 1, NULL) : NULL;

	if ( ( stringdata->catalog ) && ( ! locale ) )
	{
		if ( ( base ) && ( ! stringdata->LocaleBase ) )
		{
			IExec->CloseLibrary(base);
		}

		IExec->FreeVec(table);

		return( 0 );
	}

	catalog = NULL;

	if ( ( locale ) && ( filename ) && ( filename[0] ) )
	{
		catalog = locale->OpenCatalogA(NULL, filename, NULL);

		if ( ( catalog ) && ( catalog->cat_Version < stringdata->min_version ) )
		{
			locale->CloseCatalog(catalog);
			catalog = NULL;
		}
	}

	for ( i = 0; ( i < stringdata->string_count ) && ( defaults[i].string ); ++i )
	{
		table[defaults[i].string_id] = (char *)(catalog
			? locale->GetCatalogStr(catalog, defaults[i].string_id, defaults[i].string)
			: defaults[i].string);
	}

	if ( stringdata->string_table )
	{
		IExec->FreeVec(stringdata->string_table);
	}

	stringdata->string_table = table;

	if ( stringdata->catalog )
	{
		locale->CloseCatalog(stringdata->catalog);
	}

	if ( locale )
	{
		IExec->DropInterface((struct Interface *)locale);
	}

	if ( ( base ) && ( ! catalog ) )
	{
		IExec->CloseLibrary(base);
		base = NULL;
	}

	if ( stringdata->string_buffer )
	{
		IExec->FreeVec(stringdata->string_buffer);
		stringdata->string_buffer = NULL;
	}

	stringdata->string_size = 0;
	stringdata->LocaleBase = base;
	stringdata->catalog = catalog;

	return( 1 );
}
