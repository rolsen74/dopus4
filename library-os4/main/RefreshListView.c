/*
 *  $VER: RefreshListView.c $Revision$ (01-Feb-2006)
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

/****** dopus/main/RefreshListView ******************************************
*
*   NAME
*      RefreshListView -- Description
*
*   SYNOPSIS
*      int RefreshListView(struct DOpusListView * listview, int count);
*
*   FUNCTION
*
*   INPUTS
*       listview - 
*       count - 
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

int _DOpus_RefreshListView(struct DOpusIFace *Self, struct DOpusListView *view, int count)
{
	char *selection;
	int item_count;
	int realcount;

	realcount = 0;

	while (view && realcount < count)
	{
		if ( ( ! view->gadadd ) || ( ! view->listgads ) )
		{
			break;
		}

		item_count = 0;

		if ( view->items )
		{
			while ( ( view->items[item_count] ) && ( ( ! ( view->flags & DLVF_ENDNL ) ) || ( view->items[item_count][0] ) ) )
			{
				++item_count;
			}
		}

		if ( item_count > view->count )
		{
			selection = Self->LAllocRemember(&view->key, item_count, MEMF_CLEAR);

			if ( ! selection )
			{
				break;
			}

			if ( view->selected )
			{
				if ( ( ! view->selectarray ) && ( view->count > 0 ) )
				{
					IExec->CopyMem(view->selected, selection, view->count);
				}

				Self->LFreeRemEntry(&view->key, view->selected);
			}

			view->selected = selection;
		}

		if ( ( view->selectarray ) && ( item_count > 0 ) )
		{
			IExec->CopyMem(view->selectarray, view->selected, item_count);
		}

		view->count = item_count;

		if ( view->itemselected >= item_count )
		{
			view->itemselected = -1;
		}

		if(view->topitem > (view->count - view->lines))
		{
			view->topitem = view->count - view->lines;
		}

		if(view->topitem < 0)
		{
			view->topitem = 0;
		}

		view->chk = view->itemselected;
		Self->FixSliderBody(view->window, &view->listgads[0], view->count, view->lines, 0);
		Self->FixSliderPot(view->window, &view->listgads[0], view->topitem, view->count, view->lines, 2);
		view->oldoffset = -1;
		DisplayView(Self, view);
		view = view->next;
		++realcount;
	}

	return( realcount );
}

