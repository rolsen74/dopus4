/*
 *  $VER: GetSliderPos.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/GetSliderPos ******************************************
*
*   NAME
*      GetSliderPos -- Description
*
*   SYNOPSIS
*      int GetSliderPos(struct Gadget * gadget, int count, int lines);
*
*   FUNCTION
*
*   INPUTS
*       gadget - 
*       count - 
*       lines - 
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

int _DOpus_GetSliderPos(struct DOpusIFace *Self, struct Gadget *gad, int count, int lines)
{
	struct PropInfo *property;

	int64 position;
	int64 range;
	USHORT pot;

	range = (int64)count - (lines > 0 ? lines : 0);

	if ( ( ! gad ) || ( ! gad->SpecialInfo ) || ( range <= 0 ) )
	{
		return( 0 );
	}

	property = (struct PropInfo *)gad->SpecialInfo;
	pot = ( property->Flags & FREEVERT ) ? property->VertPot : property->HorizPot;

	if ( pot == 0xffff )
	{
		return( range );
	}

	position = ((range + 1) * pot) >> 16;

	return( position > range ? range : position );
}
