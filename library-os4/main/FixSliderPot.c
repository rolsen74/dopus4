/*
 *  $VER: FixSliderPot.c $Revision$ (01-Feb-2006)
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
#include <proto/intuition.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/FixSliderPot ******************************************
*
*   NAME
*      FixSliderPot -- Description
*
*   SYNOPSIS
*      void FixSliderPot(struct Window * window, struct Gadget * gadget, 
*          int offset, int count, int lines, int show);
*
*   FUNCTION
*
*   INPUTS
*       window - 
*       gadget - 
*       offset - 
*       count - 
*       lines - 
*       show - 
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

void _DOpus_FixSliderPot(struct DOpusIFace *Self, struct Window *win, struct Gadget *gad, int off, int count, int lines, int show)
{
	struct PropInfo *property;
	struct Image *image;

	BOOL vertical;
	int position;
	int previous;
	int64 range;
	USHORT pot;
	int track;
	int knob;

	if ( ( ! gad ) || ( ! gad->SpecialInfo ) )
	{
		return;
	}

	property = (struct PropInfo *)gad->SpecialInfo;
	range = (int64)count - (lines > 0 ? lines : 0);
	pot = 0;
	vertical = ( property->Flags & FREEVERT ) != 0;

	if ( ( range > 0 ) && ( off > 0 ) )
	{
		pot = off >= range ? 0xffff : (uint64)off * 0xffff / range;
	}

	if ( vertical )
	{
		property->VertPot = pot;
	}
	else
	{
		property->HorizPot = pot;
	}

	if ( property->Flags & AUTOKNOB )
	{
		if ( ( show ) && ( win ) )
		{
			IIntuition->NewModifyProp(gad, win, NULL, property->Flags, property->HorizPot,
				property->VertPot, property->HorizBody, property->VertBody, 1);
		}

		return;
	}

	image = (struct Image *)gad->GadgetRender;

	if ( ! image )
	{
		return;
	}

	track = vertical ? gad->Height : gad->Width;
	knob = vertical ? image->Height : image->Width;
	position = 0;

	if ( ( knob >= 0 ) && ( track > knob ) )
	{
		position = (uint32)(track - knob) * pot / 0xffff;
	}

	if ( vertical )
	{
		previous = image->TopEdge;
		image->TopEdge = position;
	}
	else
	{
		previous = image->LeftEdge;
		image->LeftEdge = position;
	}

	if ( ( show ) && ( win ) && ( ( previous != position ) || ( show == 2 ) ) )
	{
		Self->ShowSlider(win, gad);
	}
}
