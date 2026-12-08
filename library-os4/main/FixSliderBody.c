/*
 *  $VER: FixSliderBody.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/FixSliderBody ******************************************
*
*   NAME
*      FixSliderBody -- Description
*
*   SYNOPSIS
*      void FixSliderBody(struct Window * window, struct Gadget * gadget, 
*          int count, int lines, int show);
*
*   FUNCTION
*
*   INPUTS
*       window - 
*       gadget - 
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

void _DOpus_FixSliderBody(struct DOpusIFace *Self, struct Window *win, struct Gadget *gad, int count, int lines, int show)
{
	struct PropInfo *property;
	struct Image *image;

	BOOL vertical;
	int previous;
	int minimum;
	USHORT body;
	int track;
	int knob;

	if ( ( ! gad ) || ( ! gad->SpecialInfo ) )
	{
		return;
	}

	property = (struct PropInfo *)gad->SpecialInfo;
	vertical = ( property->Flags & FREEVERT ) != 0;

	if ( count <= lines )
	{
		body = 0xffff;
	}
	else if ( lines <= 0 )
	{
		body = 0;
	}
	else
	{
		body = ((uint64)0x7fff * lines / count) << 1;
	}

	if ( vertical )
	{
		property->VertBody = body;
	}
	else
	{
		property->HorizBody = body;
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
	minimum = vertical ? KNOBVMIN : KNOBHMIN;
	track = track > 0 ? track : 0;
	knob = (uint32)track * body / 0xffff;
	knob = knob < minimum ? minimum : knob;
	knob = knob > track ? track : knob;

	if ( vertical )
	{
		previous = image->Height;
		image->Height = knob;
	}
	else
	{
		previous = image->Width;
		image->Width = knob;
	}

	if ( ( show ) && ( win ) && ( ( previous != knob ) || ( show == 2 ) ) )
	{
		Self->ShowSlider(win, gad);
	}
}
