/*
 *  $VER: LFreeRemEntry.c $Revision$ (01-Feb-2006)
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
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

#include "remember_pool.h"

/****** dopus/main/LFreeRemEntry ******************************************
*
*   NAME
*      LFreeRemEntry -- Description
*
*   SYNOPSIS
*      void LFreeRemEntry(struct DOpusRemember ** key, char * pointer);
*
*   FUNCTION
*
*   INPUTS
*       key - 
*       pointer - 
*
*   RESULT
*       This function does not return a result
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

void _DOpus_LFreeRemEntry(struct DOpusIFace *Self, struct DOpusRemember **key, char *pointer)
{
	struct RememberEntry *entry;
	struct RememberPool *pool;

	if ( ( ! key ) || ( ! *key ) || ( ! pointer ) )
	{
		return;
	}

	entry = (struct RememberEntry *)pointer - 1;

	for ( pool = (struct RememberPool *)*key; pool; pool = pool->next )
	{
		if ( pool == entry->pool )
		{
			IExec->FreePooled(pool->handle, entry, entry->size);

			return;
		}
	}
}
