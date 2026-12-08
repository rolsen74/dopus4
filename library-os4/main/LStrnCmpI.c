/*
 *  $VER: LStrnCmpI.c $Revision$ (01-Feb-2006)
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
#include <proto/utility.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/LStrnCmpI ******************************************
*
*   NAME
*      LStrnCmpI -- Description
*
*   SYNOPSIS
*      int LStrnCmpI(char * s1, char * s2, int len);
*
*   FUNCTION
*
*   INPUTS
*       s1 - 
*       s2 - 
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

int _DOpus_LStrnCmpI(struct DOpusIFace *Self, char *s1, char *s2, int len)
{
	int difference;

	if ( len <= 0 )
	{
		return( 0 );
	}

	difference = IUtility->Strnicmp(s1, s2, len);

	return( ( difference > 0 ) - ( difference < 0 ) );
}
