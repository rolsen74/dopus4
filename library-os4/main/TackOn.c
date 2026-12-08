/*
 *  $VER: TackOn.c $Revision$ (01-Feb-2006)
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


#include <string.h>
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

/****** dopus/main/TackOn ******************************************
*
*   NAME
*      TackOn -- Description
*
*   SYNOPSIS
*      int TackOn(char * path, char * name, int len);
*
*   FUNCTION
*
*   INPUTS
*       path - 
*       name - 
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

int _DOpus_TackOn(struct DOpusIFace *Self, char *path, char *file, int len)
{
	size_t path_length;

	if ( len <= 0 )
	{
		return( 0 );
	}

	path_length = strnlen(path, len);

	if ( path_length == (size_t)len )
	{
		path[len - 1] = '\0';

		return( len - 1 );
	}

	if ( ( path_length > 0 ) && ( path[path_length - 1] != ':' ) && ( path[path_length - 1] != '/' ) )
	{
		strlcat(path, "/", len);
	}

	if ( file )
	{
		strlcat(path, file, len);
	}

	return( strlen(path) );
}
