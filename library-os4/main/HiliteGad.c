/*
 *  $VER: HiliteGad.c $Revision$ (01-Feb-2006)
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
#include <proto/graphics.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/HiliteGad ******************************************
*
*   NAME
*      HiliteGad -- Description
*
*   SYNOPSIS
*      void HiliteGad(struct Gadget * gadget, struct RastPort * a1arg);
*
*   FUNCTION
*
*   INPUTS
*       gadget - 
*       a1arg - 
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

void _DOpus_HiliteGad(struct DOpusIFace *Self, struct Gadget *gad, struct RastPort *rp)
{
	UWORD *old_pattern;
	ULONG old_drmd;
	BYTE old_size;

	if ( ( gad->Width <= 0 ) || ( gad->Height <= 0 ) )
	{
		return;
	}

	old_drmd = IGraphics->GetDrMd(rp);
	old_pattern = rp->AreaPtrn;
	old_size = rp->AreaPtSz;
	rp->AreaPtrn = NULL;
	rp->AreaPtSz = 0;
	IGraphics->SetDrMd(rp, COMPLEMENT);
	IGraphics->RectFill(rp, gad->LeftEdge, gad->TopEdge, gad->LeftEdge + gad->Width - 1, gad->TopEdge + gad->Height - 1);
	IGraphics->SetDrMd(rp, old_drmd);
	rp->AreaPtrn = old_pattern;
	rp->AreaPtSz = old_size;
}
