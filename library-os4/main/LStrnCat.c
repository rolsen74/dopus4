/*
 *  $VER: LStrnCat.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/LStrnCat ******************************************
*
*   NAME
*      LStrnCat -- Description
*
*   SYNOPSIS
*      void LStrnCat(char * s1, char * s2, int len);
*
*   FUNCTION
*
*   INPUTS
*       s1 - 
*       s2 - 
*       len - 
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

void _DOpus_LStrnCat(struct DOpusIFace *Self, char *s1, char *s2, int len)
{
	s1 += strlen(s1);

	while ( ( len > 0 ) && ( *s2 ) )
	{
		*s1++ = *s2++;
		len--;
	}

	*s1 = '\0';
}
