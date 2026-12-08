/*
 *  $VER: AssignMenu.c $Revision$ (01-Feb-2006)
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

#include "extras.h"

/****** dopus/main/AssignMenu ******************************************
*
*   NAME
*      AssignMenu -- Description
*
*   SYNOPSIS
*      int AssignMenu(struct ConfigStuff * cstuff, int itemnum, char * name, 
*          char * func);
*
*   FUNCTION
*
*   INPUTS
*       cstuff - 
*       itemnum - 
*       name - 
*       func - 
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

int _DOpus_AssignMenu(struct DOpusIFace *Self, struct ConfigStuff *cstuff, int men, char *name, char *func)
{
	struct newdopusfunction *item;

	if ( ( ! cstuff ) || ( ! cstuff->config ) || ( men < 0 ) || ( men >= MENUCOUNT ) )
	{
		return( 0 );
	}

	item = &cstuff->config->menu[men];

	return( assign_config_strings(&item->name, &item->function, name, func) );
}
