/*
 *  $VER: DoCycleGadget.c $Revision$ (01-Feb-2006)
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
#include <proto/graphics.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/DoCycleGadget ******************************************
*
*   NAME
*      DoCycleGadget -- Description
*
*   SYNOPSIS
*      void DoCycleGadget(struct Gadget * gadget, struct Window * window, 
*          char ** choices, int selection);
*
*   FUNCTION
*
*   INPUTS
*       gadget - 
*       window - 
*       choices - 
*       selection - 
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

void _DOpus_DoCycleGadget(struct DOpusIFace *Self, struct Gadget *gad, struct Window *window, char **choices, int select)
{
	struct TextExtent extent;
	struct RastPort *rp;

	const char *label;
	int label_width;
	size_t length;
	ULONG old_pen;
	int height;
	int width;
	int index;

	if ( ( ! gad ) || ( ! window ) || ( ! window->RPort ) )
	{
		return;
	}

	width = gad->Width - 24;
	height = gad->Height - 2;

	if ( ( width <= 0 ) || ( height <= 0 ) )
	{
		return;
	}

	rp = window->RPort;
	old_pen = IGraphics->GetAPen(rp);
	IGraphics->SetAPen(rp, IGraphics->GetBPen(rp));
	IGraphics->RectFill(rp, gad->LeftEdge + 22, gad->TopEdge + 1, gad->LeftEdge + gad->Width - 3, gad->TopEdge + gad->Height - 2);
	IGraphics->SetAPen(rp, old_pen);

	if ( ( ! choices ) || ( select < 0 ) || ( ! rp->Font ) )
	{
		return;
	}

	for ( index = 0; index < select; ++index )
	{
		if ( ! choices[index] )
		{
			return;
		}
	}

	label = choices[select];

	if ( ! label )
	{
		return;
	}

	length = strnlen(label, 0xffff);
	length = IGraphics->TextFit(rp, label, length, &extent, NULL, 1, width, height);

	if ( length )
	{
		label_width = extent.te_Extent.MaxX - extent.te_Extent.MinX + 1;
		IGraphics->Move(rp, gad->LeftEdge + 22 + (width - label_width) / 2 - extent.te_Extent.MinX,
			gad->TopEdge + rp->Font->tf_Baseline + (gad->Height - rp->Font->tf_YSize) / 2);
		IGraphics->Text(rp, label, length);
	}
}
