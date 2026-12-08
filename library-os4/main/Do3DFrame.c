/*
 *  $VER: Do3DFrame.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/Do3DFrame ******************************************
*
*   NAME
*      Do3DFrame -- Description
*
*   SYNOPSIS
*      void Do3DFrame(struct RastPort * a0arg, int x, int y, int w, int h, 
*          char * title, int tp, int bp);
*
*   FUNCTION
*
*   INPUTS
*       a0arg - 
*       x - 
*       y - 
*       w - 
*       h - 
*       title - 
*       tp - 
*       bp - 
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

void _DOpus_Do3DFrame(struct DOpusIFace *Self, struct RastPort *rp, int x, int y, int w, int h, char *title, int hi, int lo)
{
	struct TextExtent extent;

	ULONG foreground;
	ULONG background;
	int title_width;
	int available;
	size_t length;
	int margin;

	if ( ( ! rp ) || ( w < 8 ) || ( h < 4 ) )
	{
		return;
	}

	foreground = IGraphics->GetAPen(rp);
	background = IGraphics->GetBPen(rp);
	Self->Do3DBox(rp, x + 2, y + 1, w - 4, h - 2, lo, hi);
	Self->Do3DBox(rp, x + 4, y + 2, w - 8, h - 4, hi, lo);
	IGraphics->SetAPen(rp, foreground);

	if ( ( ! title ) || ( ! rp->Font ) )
	{
		return;
	}

	margin = rp->Font->tf_XSize / 2;
	available = w - 2 * margin;

	if ( available <= 0 )
	{
		return;
	}

	length = strnlen(title, 0xffff);
	length = IGraphics->TextFit(rp, title, length, &extent, NULL, 1, available, rp->Font->tf_YSize);

	if ( ! length )
	{
		return;
	}

	title_width = extent.te_Extent.MaxX - extent.te_Extent.MinX + 1;
	x += (w - title_width) / 2;
	IGraphics->SetAPen(rp, background);
	IGraphics->RectFill(rp, x - margin, y + 2 - rp->Font->tf_Baseline,
		x + title_width + margin - 1, y + 2 - rp->Font->tf_Baseline + rp->Font->tf_YSize);
	IGraphics->SetAPen(rp, foreground);
	IGraphics->Move(rp, x - extent.te_Extent.MinX, y + 2);
	IGraphics->Text(rp, title, length);
}
