
/*
**
** Directory Opus 4
** Original GPL release version 4.12
** Copyright 1993-2000 Jonathan Potter
**
** This program is free software; you can redistribute it and/or
** modify it under the terms of the GNU General Public License
** as published by the Free Software Foundation; either version 2
** of the License, or (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
**
** All users of Directory Opus 4 distributed under the GPL may be entitled
** to upgrade to the latest versions of Directory Opus at a reduced price.
** Please see http://www.gpsoft.com.au for more information.
**
** The release of Directory Opus 4 under the GPL in NO WAY affects
** the existing commercial status of Directory Opus 5.
**
*/

// --

#include "GlobalData.h"

// --

S64
bytes ( STR name, S64 * total, int * block )
{
	struct InfoData * infodata;

	U64	 totalbytes;
	U32	 freeblocks;
	BPTR testlock;
	U64	 freebytes;
	BPTR mylock;
	int	 ramdisk;

	*total	 = 0;
	*block	 = 0;
	infodata = IDOS->AllocDosObject ( DOS_INFODATA, NULL );

	if ( ! infodata )
	{
		return ( 0 );
	}

	mylock = IDOS->Lock ( name, ACCESS_READ );

	if ( ! mylock )
	{
		IDOS->FreeDosObject ( DOS_INFODATA, infodata );

		return ( 0 );
	}

	if ( ( ! IDOS->Info ( mylock, infodata ) ) || ( ! infodata->id_BytesPerBlock ) )
	{
		IDOS->UnLock ( mylock );
		IDOS->FreeDosObject ( DOS_INFODATA, infodata );

		return ( 0 );
	}

	ramdisk = FALSE;

	if ( ramdisk_lock )
	{
		testlock = IDOS->DupLock ( mylock );

		if ( testlock )
		{
			testlock = getrootlock ( testlock );
			ramdisk	 = IDOS->SameLock ( testlock, ramdisk_lock ) == LOCK_SAME;
			IDOS->UnLock ( testlock );
		}
	}

	if ( ramdisk )
	{
		freebytes  = IExec->AvailMem ( 0 );
		totalbytes = freebytes;
		freeblocks = freebytes / infodata->id_BytesPerBlock;
	}
	else
	{
		freeblocks
			= infodata->id_NumBlocks >= infodata->id_NumBlocksUsed ? infodata->id_NumBlocks - infodata->id_NumBlocksUsed : 0;
		totalbytes = (U64)infodata->id_BytesPerBlock * infodata->id_NumBlocks;
		freebytes  = (U64)infodata->id_BytesPerBlock * freeblocks;
	}

	*total = totalbytes > INT64_MAX ? INT64_MAX : (S64)totalbytes;
	*block = freeblocks > INT_MAX ? INT_MAX : (int)freeblocks;
	IDOS->UnLock ( mylock );
	IDOS->FreeDosObject ( DOS_INFODATA, infodata );

	return ( freebytes > INT64_MAX ? INT64_MAX : (S64)freebytes );
}

struct TagItem obtain_tags[] = { { OBP_Precision, PRECISION_EXACT }, { OBP_FailIfBad, TRUE }, { TAG_DONE, 0 } };

void
get_colour_table ( void )
{
	struct ColorMap * cm;

	int				  pen;
	int				  num;
	int				  a;

	for ( a = 0; a < 16; a++ )
	{
		screen_pens[a].red	 = config->new_palette[( a * 3 )];
		screen_pens[a].green = config->new_palette[( a * 3 ) + 1];
		screen_pens[a].blue	 = config->new_palette[( a * 3 ) + 2];
		screen_pens[a].alloc = 0;
	}

	num = 1 << ( ( config->scrdepth > 4 ) ? 4 : config->scrdepth );
	cm	= Window->WScreen->ViewPort.ColorMap;

	for ( a = 0; a < num; a++ )
	{
		pen = IGraphics->ObtainBestPenA ( cm, screen_pens[a].red, screen_pens[a].green, screen_pens[a].blue,
										  ( MainScreen ) ? obtain_tags : NULL );

		if ( pen == -1 )
		{
			screen_pens[a].pen = IGraphics->FindColor ( cm, screen_pens[a].red, screen_pens[a].green, screen_pens[a].blue, -1 );
		}
		else
		{
			screen_pens[a].pen	 = pen;
			screen_pens[a].alloc = 1;
		}
	}
}

void
free_colour_table ( void )
{
	struct ColorMap * cm;

	int				  a;

	cm = Window->WScreen->ViewPort.ColorMap;

	for ( a = 0; a < 16; a++ )
	{
		if ( screen_pens[a].alloc )
		{
			IGraphics->ReleasePen ( cm, screen_pens[a].pen );
			screen_pens[a].alloc = 0;
		}
	}
}

void
SetDrawModes ( struct RastPort * r, U8 fg, U8 bg, U8 mode )
{
	IGraphics->SetABPenDrMd ( r, screen_pens[fg].pen, screen_pens[bg].pen, mode );
}

void
do3dbox ( struct RastPort * r, S32 x, S32 y, int w, int h )
{
	IDOpus->Do3DBox ( r, x, y, w, h, screen_pens[config->gadgettopcol].pen, screen_pens[config->gadgetbotcol].pen );
}
