/*
 *  $VER: AddGadgetBorders.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/AddGadgetBorders ******************************************
*
*   NAME
*      AddGadgetBorders -- Description
*
*   SYNOPSIS
*      void AddGadgetBorders(struct DOpusRemember ** key, 
*          struct Gadget * gadget, int count, int shine, int shadow);
*
*   FUNCTION
*
*   INPUTS
*       key - 
*       gadget - 
*       count - 
*       shine - 
*       shadow - 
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

void _DOpus_AddGadgetBorders(struct DOpusIFace *Self, struct DOpusRemember **key, struct Gadget *gadget, int count, int shine, int shadow)
{
	struct Border *unselborder;
	struct Border *selborder;

	int height;
	int width;

	if ( ( ! key ) || ( ! gadget ) || ( count <= 0 ) )
	{
		return;
	}

	width = gadget->Width;
	height = gadget->Height;

	Self->CreateGadgetBorders(key, gadget->Width, gadget->Height, &selborder, &unselborder, 0, shine, shadow);

	while ( ( gadget ) && ( count > 0 ) )
	{
		if ( ( unselborder ) && ( gadget->Width == width ) && ( gadget->Height == height ) &&
			( ! ( gadget->Flags & GFLG_GADGIMAGE ) ) &&
			( ( gadget->GadgetType == GTYP_BOOLGADGET ) || ( gadget->GadgetType & GTYP_SYSGADGET ) ) )
		{
			gadget->Flags = (gadget->Flags & ~GFLG_GADGHIGHBITS) | GFLG_GADGHIMAGE;
			gadget->GadgetRender = unselborder;
			gadget->SelectRender = selborder;
		}

		gadget = gadget->NextGadget;
		--count;
	}
}

