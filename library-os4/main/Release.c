/*
 *  $VER: Release.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/Release ******************************************
*
*   NAME
*      Release -- Description
*
*   SYNOPSIS
*      ULONG Release(void);
*
*   FUNCTION
*
*   INPUTS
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

ULONG _DOpus_Release(struct DOpusIFace *Self)
{
	ULONG count;

	count = __atomic_load_n(&Self->Data.RefCount, __ATOMIC_RELAXED);

	while ( count )
	{
		if ( __atomic_compare_exchange_n(&Self->Data.RefCount, &count, count - 1,
			FALSE, __ATOMIC_RELAXED, __ATOMIC_RELAXED) )
		{
			return( count - 1 );
		}
	}

	return( 0 );
}
