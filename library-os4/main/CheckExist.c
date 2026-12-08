/*
 *  $VER: CheckExist.c $Revision$ (01-Feb-2006)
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


#include <limits.h>

#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/CheckExist ******************************************
*
*   NAME
*      CheckExist -- Description
*
*   SYNOPSIS
*      int CheckExist(const char * name, int * size);
*
*   FUNCTION
*
*   INPUTS
*       name - 
*       size - 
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

int _DOpus_CheckExist(struct DOpusIFace *Self, const char *name, int *size)
{
	struct ExamineData *data;

	APTR saved_window;
	int result;

	if ( size )
	{
		*size = -1;
	}

	if ( ! name )
	{
		return( 0 );
	}

	result = 0;
	saved_window = IDOS->SetProcWindow((APTR)-1L);
	data = IDOS->ExamineObjectTags(EX_StringName, name, TAG_END);

	if ( data )
	{
		if ( ( size ) && ( data->FileSize >= 0 ) && ( data->FileSize <= INT_MAX ) )
		{
			*size = (int)data->FileSize;
		}

		if ( EXD_IS_FILE(data) )
		{
			result = -1;
		}
		else if ( EXD_IS_DIRECTORY(data) )
		{
			result = 1;
		}

		IDOS->FreeDosObject(DOS_EXAMINEDATA, data);
	}

	IDOS->SetProcWindow(saved_window);

	return( result );
}
