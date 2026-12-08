/*
 *  $VER: FindSystemFile.c $Revision$ (01-Feb-2006)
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
#include <proto/dos.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "extras.h"

/****** dopus/main/FindSystemFile ******************************************
*
*   NAME
*      FindSystemFile -- Description
*
*   SYNOPSIS
*      int FindSystemFile(char * name, char * buffer, int size, int type);
*
*   FUNCTION
*
*   INPUTS
*       name - 
*       buffer - 
*       size - 
*       type - 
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

const static char *look_dirs[] =
{
	"PROGDIR:C/",

	"PROGDIR:S/",

	"PROGDIR:Libs/",

	"PROGDIR:Rexx/",

	"PROGDIR:Modules/",

	"PROGDIR:Requesters/",
};


int _DOpus_FindSystemFile(struct DOpusIFace *Self, const char *name, char *buf, int size, int type)
{
	struct DOpusSimpleRequest req;

	char request_text[300];
	char *labels[3];
	char path[256];
	int answers[2];
	BPTR lock;

	if ( ( ! name ) || ( ! name[0] ) || ( ! buf ) || ( size <= 0 ) ||
	     ( type < 0 ) || ( (size_t)type >= sizeof(look_dirs) / sizeof(look_dirs[0]) ) )
	{
		return( 0 );
	}

	for ( ;; )
	{
		if ( IDOS->FindSegment(name, NULL, 0) )
		{
			return( strlcpy(buf, name, size) < (size_t)size );
		}

		if ( Self->CheckExist(name, NULL) < 0 )
		{
			lock = IDOS->Lock(name, ACCESS_READ);
		}
		else if ( ( snprintf(path, sizeof(path), "%s%s", look_dirs[type], name) < sizeof(path) ) &&
		          ( Self->CheckExist(path, NULL) < 0 ) )
		{
			lock = IDOS->Lock(path, ACCESS_READ);
		}
		else
		{
			lock = 0;
		}

		if ( lock )
		{
			if ( IDOS->NameFromLock(lock, buf, size) )
			{
				IDOS->UnLock(lock);

				return( 1 );
			}

			IDOS->UnLock(lock);
		}

		if ( type != SYSFILE_MODULE )
		{
			break;
		}

		labels[0] = (char *)library_strings[STR_TRY_AGAIN];
		labels[1] = (char *)library_strings[STR_CANCEL];
		labels[2] = NULL;
		answers[0] = 1;
		answers[1] = 0;
		snprintf(request_text, sizeof(request_text), library_strings[STR_CANNOT_FIND_FILE_REQ], name, labels[0], labels[1]);
		memset(&req, 0, sizeof(req));
		req.text = request_text;
		req.gads = labels;
		req.rets = answers;
		req.hi = -1;
		req.lo = -1;
		req.fg = -1;
		req.bg = -1;

		if ( ! Self->DoSimpleRequest(NULL, &req) )
		{
			break;
		}
	}

	strlcpy(buf, name, size);

	return( 0 );
}
