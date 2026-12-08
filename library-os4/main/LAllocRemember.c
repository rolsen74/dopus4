/*
 *  $VER: LAllocRemember.c $Revision$ (01-Feb-2006)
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


#include <stdint.h>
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

/****** dopus/main/LAllocRemember ******************************************
*
*   NAME
*      LAllocRemember -- Description
*
*   SYNOPSIS
*      void * LAllocRemember(struct DOpusRemember ** key, ULONG size, 
*          ULONG type);
*
*   FUNCTION
*
*   INPUTS
*       key - 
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

void * _DOpus_LAllocRemember(struct DOpusIFace *Self, struct DOpusRemember **key, ULONG size, ULONG type)
{
	struct RememberEntry *entry;
	struct RememberPool *pool;

	ULONG allocation_size;
	ULONG flags;

	if ( ( ! key ) || ( size > UINT32_MAX - sizeof(*entry) ) )
	{
		return( NULL );
	}

	allocation_size = size + sizeof(*entry);
	flags = type | MEMF_CLEAR;

	for ( pool = (struct RememberPool *)*key; pool; pool = pool->next )
	{
		if ( pool->flags == flags )
		{
			break;
		}
	}

	if ( pool )
	{
		entry = IExec->AllocPooled(pool->handle, allocation_size);
	}
	else
	{
		pool = IExec->AllocVecTags(sizeof(*pool), AVT_Type, MEMF_SHARED, TAG_END);

		if ( ! pool )
		{
			return( NULL );
		}

		pool->handle = IExec->AllocSysObjectTags(ASOT_MEMPOOL,
		                                         ASOPOOL_MFlags, flags,
		                                         ASOPOOL_Puddle, 1024,
		                                         ASOPOOL_Threshold, 1024,
		                                         TAG_END);

		if ( ! pool->handle )
		{
			IExec->FreeVec(pool);

			return( NULL );
		}

		entry = IExec->AllocPooled(pool->handle, allocation_size);

		if ( ! entry )
		{
			IExec->FreeSysObject(ASOT_MEMPOOL, pool->handle);
			IExec->FreeVec(pool);

			return( NULL );
		}

		pool->flags = flags;
		pool->next = (struct RememberPool *)*key;
		*key = (struct DOpusRemember *)pool;
	}

	if ( ! entry )
	{
		return( NULL );
	}

	entry->pool = pool;
	entry->size = allocation_size;

	return( entry + 1 );
}
