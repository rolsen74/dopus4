/*
 *  $VER: CreateGadgetBorders.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/CreateGadgetBorders ******************************************
*
*   NAME
*      CreateGadgetBorders -- Description
*
*   SYNOPSIS
*      void CreateGadgetBorders(struct DOpusRemember ** key, int w, int h, 
*          struct Border ** selborder, struct Border ** unselborder, 
*          int dogear, int shine, int shadow);
*
*   FUNCTION
*
*   INPUTS
*       key - 
*       w - 
*       h - 
*       selborder - 
*       unselborder - 
*       dogear - 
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

void _DOpus_CreateGadgetBorders(struct DOpusIFace *Self, struct DOpusRemember **key, int w, int h, struct Border **selborder, struct Border **unselborder, int dogear, int shine, int shadow)
{
	struct Border *unselected;
	struct Border *selected;

	short *shadow_data;
	short *shine_data;

	if ( ( ! selborder ) || ( ! unselborder ) )
	{
		return;
	}

	*selborder = NULL;
	*unselborder = NULL;

	if ( ( ! key ) || ( w <= 0 ) || ( h <= 0 ) )
	{
		return;
	}

	shine_data = Self->LAllocRemember(key, 10 * sizeof(*shine_data), MEMF_CLEAR);
	shadow_data = Self->LAllocRemember(key, 10 * sizeof(*shadow_data), MEMF_CLEAR);
	selected = Self->LAllocRemember(key, 2 * sizeof(*selected), MEMF_CLEAR);
	unselected = Self->LAllocRemember(key, 2 * sizeof(*unselected), MEMF_CLEAR);

	if ( ( ! shine_data ) || ( ! shadow_data ) || ( ! selected ) || ( ! unselected ) )
	{
		Self->LFreeRemEntry(key, (char *)shine_data);
		Self->LFreeRemEntry(key, (char *)shadow_data);
		Self->LFreeRemEntry(key, (char *)selected);
		Self->LFreeRemEntry(key, (char *)unselected);

		return;
	}

	fill_out_border_data(shine_data, shadow_data, w - 1, h - 1);

	if ( dogear )
	{
		shine_data[0] = w - 6;
		shadow_data[5] = 4;
		shadow_data[7] = 4;
	}

	fill_out_border(selected, shadow, shine, shine_data, shadow_data);
	fill_out_border(unselected, shine, shadow, shine_data, shadow_data);
	*selborder = selected;
	*unselborder = unselected;
}
