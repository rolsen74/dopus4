/*
 *  $VER: AssignGadget.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/AssignGadget ******************************************
*
*   NAME
*      AssignGadget -- Description
*
*   SYNOPSIS
*      int AssignGadget(struct ConfigStuff * cstuff, int banknum, 
*          int gadnum, char * name, char * func);
*
*   FUNCTION
*
*   INPUTS
*       cstuff - 
*       banknum - 
*       gadnum - 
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

int _DOpus_AssignGadget(struct DOpusIFace *Self, struct ConfigStuff *cstuff, int bk, int gad, char *name, char *func)
{
	struct dopusgadgetbanks **link;
	struct dopusgadgetbanks *bank;
	struct newdopusfunction *item;

	if ( ( ! cstuff ) || ( bk < 0 ) || ( gad < 0 ) || ( gad >= GADCOUNT ) )
	{
		return( 0 );
	}

	link = &cstuff->firstbank;

	while ( ( *link ) && ( bk > 0 ) )
	{
		link = &(*link)->next;
		--bk;
	}

	if ( bk )
	{
		return( 0 );
	}

	bank = *link;

	if ( ! bank )
	{
		bank = doAllocVec(sizeof(*bank), MEMF_CLEAR);

		if ( ! bank )
		{
			return( 0 );
		}
	}

	item = &bank->gadgets[gad];

	if ( ! assign_config_strings(&item->name, &item->function, name, func) )
	{
		if ( ! *link )
		{
			IExec->FreeVec(bank);
		}

		return( 0 );
	}

	*link = bank;

	return( 1 );
}
