/*

Directory Opus 4
Original GPL release version 4.12
Copyright 1993-2000 Jonathan Potter

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

All users of Directory Opus 4 distributed under the GPL may be entitled
to upgrade to the latest versions of Directory Opus at a reduced price.
Please see http://www.gpsoft.com.au for more information.

The release of Directory Opus 4 under the GPL in NO WAY affects
the existing commercial status of Directory Opus 5.

*/

#include "config.h"

int initscreenmodes()
{
	struct DimensionInfo dimensionInfo;
	struct PubScreenNode *pubscreen;
	struct Screen *workbenchScreen;
	struct List *pubscreenlist;
	struct NameInfo nameInfo;

	DisplayInfoHandle handle;
	int workbenchMaxDepth;
	int workbenchHeight;
	int workbenchWidth;
	int workbenchDepth;
	int physicalCount;
	char namebuf[180];
	uint32 modeid;
	int height;
	int count;
	int width;
	int depth;
	int added;

	count = 0;
	workbenchWidth = 0;
	workbenchHeight = 0;
	workbenchDepth = 0;
	workbenchMaxDepth = 8;
	workbenchScreen = IIntuition->LockPubScreen("Workbench");

	if ( workbenchScreen )
	{
		workbenchWidth = workbenchScreen->Width;
		workbenchHeight = workbenchScreen->Height;
		workbenchDepth = IGraphics->GetBitMapAttr(workbenchScreen->RastPort.BitMap, BMA_DEPTH);
		modeid = IGraphics->GetVPModeID(&workbenchScreen->ViewPort);
		handle = IGraphics->FindDisplayInfo(modeid);

		if ( ( handle ) && ( IGraphics->GetDisplayInfoData(handle, &dimensionInfo, sizeof(dimensionInfo), DTAG_DIMS, modeid) >= offsetof(struct DimensionInfo, MaxDepth) + sizeof(dimensionInfo.MaxDepth) ) )
		{
			workbenchMaxDepth = dimensionInfo.MaxDepth;
		}

		IIntuition->UnlockPubScreen(NULL, workbenchScreen);
	}

	modeid = INVALID_ID;

	while ( (modeid = IGraphics->NextDisplayInfo(modeid)) != INVALID_ID )
	{
		handle = IGraphics->FindDisplayInfo(modeid);

		if ( ( ! IGraphics->ModeNotAvailable(modeid) ) && ( handle ) &&
		     ( IGraphics->GetDisplayInfoData(handle, &nameInfo, sizeof(nameInfo), DTAG_NAME, modeid) >= offsetof(struct NameInfo, Name) + sizeof(nameInfo.Name) ) &&
		     ( IGraphics->GetDisplayInfoData(handle, &dimensionInfo, sizeof(dimensionInfo), DTAG_DIMS, modeid) >= offsetof(struct DimensionInfo, Nominal) + sizeof(dimensionInfo.Nominal) ) )
		{
			width = dimensionInfo.Nominal.MaxX + 1;
			height = dimensionInfo.Nominal.MaxY + 1;

			if ( ( width >= 640 ) && ( height >= 480 ) && ( dimensionInfo.MaxDepth >= 2 ) )
			{
				added = addscreenmode(nameInfo.Name, width, height, width, height, width, height, dimensionInfo.MaxDepth, modeid);

				if ( added < 0 )
				{
					return( -1 );
				}

				count += added;
			}
		}
	}

	sortscreenmodes(count, 0);
	physicalCount = count;
	pubscreenlist = IIntuition->LockPubScreenList();

	if ( pubscreenlist )
	{
		pubscreen = (struct PubScreenNode *)pubscreenlist->lh_Head;

		while ( pubscreen->psn_Node.ln_Succ )
		{
			width = pubscreen->psn_Screen->Width;
			height = pubscreen->psn_Screen->Height;
			depth = IGraphics->GetBitMapAttr(pubscreen->psn_Screen->RastPort.BitMap, BMA_DEPTH);

			if ( ( width >= 640 ) && ( height >= 480 ) && ( depth >= 2 ) &&
			     ( strcasecmp(pubscreen->psn_Node.ln_Name, "Workbench") != 0 ) &&
			     ( strncasecmp(pubscreen->psn_Node.ln_Name, "DOPUS.", 6) != 0 ) &&
			     ( strlen(pubscreen->psn_Node.ln_Name) < sizeof(config->pubscreen_name) ) )
			{
				snprintf(namebuf, sizeof(namebuf), "%s:%s", pubscreen->psn_Node.ln_Name, cfg_string[STR_SCREEN_MODE_USE]);

				added = addscreenmode(namebuf, 640, 480, width, height, width, height, depth, MODE_PUBLICSCREENUSE);

				if ( added < 0 )
				{
					IIntuition->UnlockPubScreenList();

					return( -1 );
				}

				if ( added )
				{
					strlcpy(screenmode->publicScreenName, pubscreen->psn_Node.ln_Name, sizeof(screenmode->publicScreenName));
					++count;
				}
			}

			pubscreen = (struct PubScreenNode *)pubscreen->psn_Node.ln_Succ;
		}

		IIntuition->UnlockPubScreenList();
	}

	if ( ( workbenchWidth >= 640 ) && ( workbenchHeight >= 480 ) && ( workbenchDepth >= 2 ) )
	{
		added = addscreenmode(cfg_string[STR_MODE_WORKBENCH_USE], 640, 480, workbenchWidth, workbenchHeight, workbenchWidth, workbenchHeight, workbenchDepth, MODE_WORKBENCHUSE);

		if ( added < 0 )
		{
			return( -1 );
		}

		count += added;
	}

	if ( ( workbenchWidth ) && ( workbenchHeight ) && ( workbenchMaxDepth >= 2 ) )
	{
		added = addscreenmode(cfg_string[STR_MODE_WORKBENCH_CLONE], workbenchWidth, workbenchHeight, 0, 0, 0, 0, workbenchMaxDepth, MODE_WORKBENCHCLONE);

		if ( added < 0 )
		{
			return( -1 );
		}

		count += added;
	}

	sortscreenmodes(count - physicalCount, physicalCount);

	return( count );
}

int addscreenmode(STRPTR name, UWORD minw, UWORD minh, UWORD maxw, UWORD maxh, UWORD defw, UWORD defh, UWORD depth, uint32 mode)
{
	struct ScreenMode *lastMode;
	struct ScreenMode *newMode;

	lastMode = firstmode;

	while ( lastMode )
	{
		if ( strncasecmp(lastMode->name, name, sizeof(lastMode->name)) == 0 )
		{
			return( 0 );
		}

		if ( ! lastMode->next )
		{
			break;
		}

		lastMode = lastMode->next;
	}

	newMode = IDOpus->LAllocRemember(&screenkey, sizeof(*newMode), MEMF_CLEAR);

	if ( ! newMode )
	{
		return( -1 );
	}

	if ( lastMode )
	{
		lastMode->next = newMode;
	}
	else
	{
		firstmode = newMode;
	}

	strlcpy(newMode->name, name, sizeof(newMode->name));
	newMode->minw = minw;
	newMode->minh = minh;
	newMode->maxw = maxw ? maxw : minw;
	newMode->maxh = maxh ? maxh : minh;
	newMode->defw = defw ? defw : minw;
	newMode->defh = defh ? defh : minh;
	newMode->maxdepth = depth > 8 ? 8 : depth;
	newMode->mode = mode;
	screenmode = newMode;

	return( 1 );
}

struct ScreenMode *showdisplaydesc()
{
	struct ScreenMode *mode;

	char modebuf[80] = { 0, };

	IGraphics->SetAPen(rp, screen_pens[0].pen);
	IGraphics->RectFill(rp, x_off + 238, y_off + 140, x_off + 509, y_off + 179);
	IGraphics->SetAPen(rp, screen_pens[1].pen);

	if(!(mode = getscreenmode(screenmodeview.itemselected)))
	{
		return (NULL);
	}

	snprintf(modebuf, sizeof(modebuf), "%16s: %d %s %d", cfg_string[STR_MINIMUM_SIZE], mode->minw, cfg_string[STR_BY], mode->minh);
	IDOpus->UScoreText(rp, modebuf, x_off + 240, y_off + 147, -1);
	snprintf(modebuf, sizeof(modebuf), "%16s: %d %s %d", cfg_string[STR_MAXIMUM_SIZE], mode->maxw, cfg_string[STR_BY], mode->maxh);
	IDOpus->UScoreText(rp, modebuf, x_off + 240, y_off + 155, -1);
	snprintf(modebuf, sizeof(modebuf), "%16s: %d %s %d", cfg_string[STR_DEFAULT_SIZE], mode->defw, cfg_string[STR_BY], mode->defh);
	IDOpus->UScoreText(rp, modebuf, x_off + 240, y_off + 163, -1);
	snprintf(modebuf, sizeof(modebuf), "%16s: %d", cfg_string[STR_MAXIMUM_COLORS], (1 << mode->maxdepth));
	IDOpus->UScoreText(rp, modebuf, x_off + 240, y_off + 171, -1);

	return( mode );
}

void fixmodegads(struct ScreenMode *mode)
{
	int height;
	int depth;
	int width;

	if ( ! mode )
	{
		return;
	}

	depth = config->scrdepth;

	if ( depth < 2 )
	{
		depth = 2;
	}
	else if ( depth > mode->maxdepth )
	{
		depth = mode->maxdepth;
	}

	width = screenmodegads[SCREENMODE_WIDTH - 300].Flags & GFLG_DISABLED ? mode->defw : config->scrw;
	height = screenmodegads[SCREENMODE_HEIGHT - 300].Flags & GFLG_DISABLED ? mode->defh : config->scrh;
	snprintf(screenwidth_buf, sizeof(screenwidth_buf), "%d", width);
	snprintf(screenheight_buf, sizeof(screenheight_buf), "%d", height);
	snprintf(screendepth_buf, sizeof(screendepth_buf), "%d", 1 << depth);

	if ( ( screenmodegads[SCREENMODE_WIDTH - 300].Flags & GFLG_DISABLED ) ||
	     ( ! IDOpus->CheckNumGad(&screenmodegads[SCREENMODE_WIDTH - 300], Window, mode->minw, mode->maxw) ) )
	{
		IDOpus->RefreshStrGad(&screenmodegads[SCREENMODE_WIDTH - 300], Window);
	}

	if ( ( screenmodegads[SCREENMODE_HEIGHT - 300].Flags & GFLG_DISABLED ) ||
	     ( ! IDOpus->CheckNumGad(&screenmodegads[SCREENMODE_HEIGHT - 300], Window, mode->minh, mode->maxh) ) )
	{
		IDOpus->RefreshStrGad(&screenmodegads[SCREENMODE_HEIGHT - 300], Window);
	}

	IDOpus->RefreshStrGad(&screenmodegads[SCREENMODE_DEPTH - 300], Window);

	if ( mode->maxdepth == 2 )
	{
		IDOpus->DisableGadget(&screenmodegads[SCREENMODE_DEPTH - 300], rp, 0, 0);
		IDOpus->DisableGadget(&screenmodegads[SCREENMODE_SLIDER - 300], rp, 0, 0);
	}
	else
	{
		IDOpus->EnableGadget(&screenmodegads[SCREENMODE_DEPTH - 300], rp, 0, 0);
		IDOpus->EnableGadget(&screenmodegads[SCREENMODE_SLIDER - 300], rp, 0, 0);
	}

	IDOpus->FixSliderBody(Window, &screenmodegads[SCREENMODE_SLIDER - 300], mode->maxdepth - 1, 1, 0);
	IDOpus->FixSliderPot(Window, &screenmodegads[SCREENMODE_SLIDER - 300], depth - 2, mode->maxdepth - 1, 1, 2);
}

void fixdefaultgads(struct ScreenMode *mode)
{
	if ( ! mode )
	{
		return;
	}

	if ( ( config->screenflags & SCRFLAGS_DEFWIDTH ) || ( mode->mode == MODE_WORKBENCHCLONE ) || ( mode->mode == MODE_PUBLICSCREENCLONE ) )
	{
		screenmodegads[SCREENMODE_DEFWIDTH - 300].Flags |= GFLG_SELECTED;
		IDOpus->DisableGadget(&screenmodegads[SCREENMODE_WIDTH - 300], rp, 0, 0);
	}
	else
	{
		screenmodegads[SCREENMODE_DEFWIDTH - 300].Flags &= ~GFLG_SELECTED;
		IDOpus->EnableGadget(&screenmodegads[SCREENMODE_WIDTH - 300], rp, 0, 0);
	}

	if ( ( config->screenflags & SCRFLAGS_DEFHEIGHT ) || ( mode->mode == MODE_WORKBENCHCLONE ) || ( mode->mode == MODE_PUBLICSCREENCLONE ) )
	{
		screenmodegads[SCREENMODE_DEFHEIGHT - 300].Flags |= GFLG_SELECTED;
		IDOpus->DisableGadget(&screenmodegads[SCREENMODE_HEIGHT - 300], rp, 0, 0);
	}
	else
	{
		screenmodegads[SCREENMODE_DEFHEIGHT - 300].Flags &= ~GFLG_SELECTED;
		IDOpus->EnableGadget(&screenmodegads[SCREENMODE_HEIGHT - 300], rp, 0, 0);
	}

	IDOpus->EnableGadget(&screenmodegads[SCREENMODE_DEFWIDTH - 300], rp, 2, 1);
	IDOpus->EnableGadget(&screenmodegads[SCREENMODE_DEFHEIGHT - 300], rp, 2, 1);
	IIntuition->RefreshGList(&screenmodegads[SCREENMODE_DEFWIDTH - 300], Window, NULL, 2);

	if ( ( mode->mode == MODE_WORKBENCHCLONE ) || ( mode->mode == MODE_PUBLICSCREENCLONE ) )
	{
		IDOpus->DisableGadget(&screenmodegads[SCREENMODE_DEFWIDTH - 300], rp, 2, 1);
		IDOpus->DisableGadget(&screenmodegads[SCREENMODE_DEFHEIGHT - 300], rp, 2, 1);
	}
}

void sortscreenmodes(int count, int off)
{
	struct ScreenMode *mode1;
	struct ScreenMode *mode2;

	int gap;
	int i;
	int j;

	for(gap = count / 2; gap > 0; gap /= 2)
	{
		for(i = gap; i < count; i++)
		{
			for(j = i - gap; j >= 0; j -= gap)
			{
				mode1 = getscreenmode(j + off);
				mode2 = getscreenmode(j + gap + off);

				if(!mode1 || !mode2 || strncasecmp(mode1->name, mode2->name, sizeof(mode1->name)) <= 0)
				{
					break;
				}

				SwapMem((STR)mode1->name, (STR)mode2->name, sizeof(struct ScreenMode) - offsetof(struct ScreenMode, name));
			}
		}
	}
}

struct ScreenMode *getscreenmode(int m)
{
	struct ScreenMode *mode;

	int a;

	if ( m < 0 )
	{
		return( NULL );
	}

	mode = firstmode;

	for ( a = 0; a < m; a++ )
	{
		if(!mode)
		{
			break;
		}

		mode = mode->next;
	}
	return( mode );
}
