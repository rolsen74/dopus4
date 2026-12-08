/*
 *  $VER: LStrnCmp.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/LStrnCmp ******************************************
*
*   NAME
*      LStrnCmp -- Description
*
*   SYNOPSIS
*      int LStrnCmp(char * s1, char * s2, int len);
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

int _DOpus_LStrnCmp(struct DOpusIFace *Self, char *s1, char *s2, int len)
{
	int difference;

	if ( len <= 0 )
	{
		return( 0 );
	}

	difference = strncmp(s1, s2, len);

	return( ( difference > 0 ) - ( difference < 0 ) );
}
