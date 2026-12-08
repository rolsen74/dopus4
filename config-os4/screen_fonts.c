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

#include <ctype.h>
#include "config.h"

int initfontlist(int num, int move, int flags)
{
	char name[sizeof(config->fontbufs[0]) + sizeof(".font")];
	char ***sizeLists;
	char *extension;
	int family;
	int size;
	int row;

	fontlistview.itemselected = -1;
	fontsizelistview.itemselected = -1;
	fontsizelistview.items = NULL;
	fontlistview.items = fontlist;
	sizeLists = fontsizelist;

	if ( flags == FFLAG_8ONLY )
	{
		fontlistview.items = only8list;
	}
	else if ( flags == FFLAG_NOPROP )
	{
		fontlistview.items = noproplist;
		sizeLists = nopropsizelist;
	}

	strlcpy(name, config->fontbufs[num], sizeof(name));
	extension = strstri(name, ".font");

	if ( extension )
	{
		*extension = 0;
	}

	size = config->fontsizes[num];

	for ( family = 0; ( fontlistview.items ) && ( fontlistview.items[family] ); ++family )
	{
		if ( strcasecmp(name, fontlistview.items[family]) == 0 )
		{
			fontlistview.itemselected = family;

			if ( ( move ) && ( ( family < fontlistview.topitem ) || ( family >= fontlistview.topitem + fontlistview.lines ) ) )
			{
				fontlistview.topitem = family;
			}

			if ( flags == FFLAG_8ONLY )
			{
				fontsizelistview.items = only8sizelist;
			}
			else
			{
				fontsizelistview.items = sizeLists[family];
			}

			break;
		}
	}

	if ( fontsizelistview.items )
	{
		for ( row = 0; fontsizelistview.items[row]; ++row )
		{
			if ( atoi(fontsizelistview.items[row]) == size )
			{
				fontsizelistview.itemselected = row;

				if ( ( move ) && ( ( row < fontsizelistview.topitem ) || ( row >= fontsizelistview.topitem + fontsizelistview.lines ) ) )
				{
					fontsizelistview.topitem = row;
				}

				break;
			}
		}
	}

	if ( ( fontsizelistview.itemselected < 0 ) && ( size > 0 ) )
	{
		snprintf(fontsize_buf, sizeof(fontsize_buf), "%d", size);
	}
	else
	{
		fontsize_buf[0] = 0;
	}

	IDOpus->RefreshStrGad(&fontsizegadget, Window);
	IDOpus->RefreshListView(&fontlistview, 2);
	strlcat(name, ".font", sizeof(name));
	dofontdemo(name, size, sizeof(name));

	return( size );
}

void sortfontlist(struct AvailFonts *avail, int num, int type)
{
	int gap;
	int i;
	int j;
	int k;

	for(gap = num / 2; gap > 0; gap /= 2)
	{
		for(i = gap; i < num; i++)
		{
			for(j = i - gap; j >= 0; j -= gap)
			{
				k = j + gap;
				if(type == 0)
				{
					if(strcasecmp((STR)avail[j].af_Attr.ta_Name, (STR)avail[k].af_Attr.ta_Name) <= 0)
					{
						break;
					}
				}
				else
				{
					if(strcasecmp((STR)avail[j].af_Attr.ta_Name, (STR)avail[k].af_Attr.ta_Name))
					{
						break;
					}

					if(avail[j].af_Attr.ta_YSize <= avail[k].af_Attr.ta_YSize)
					{
						break;
					}
				}
				SwapMem((STR)&avail[j], (STR)&avail[k], sizeof(struct AvailFonts));
			}
		}
	}
}

void dofontdemo(STRPTR name, int size, int namesize)
{
	struct Region *previousRegion;
	struct TextExtent textExtent;
	struct Region *region;
	struct TextFont *font;
	struct Rectangle clip;

	char previewName[80];
	char sample[2][256];
	int baseline;
	BOOL hasClip;
	int letter;
	int count;
	int index;
	int row;
	int x;

	clip.MinX = x_off + 146;
	clip.MinY = y_off + 94;
	clip.MaxX = x_off + 611;
	clip.MaxY = y_off + 167;
	IDOpus->Do3DBox(rp, x_off + 146, y_off + 93, 468, 76, screen_pens[config->gadgetbotcol].pen, screen_pens[config->gadgettopcol].pen);
	IGraphics->SetAPen(rp, screen_pens[0].pen);
	IGraphics->RectFill(rp, x_off + 146, y_off + 93, x_off + 613, y_off + 167);
	IGraphics->SetAPen(rp, screen_pens[1].pen);
	busy();
	IDOpus->UScoreText(rp, cfg_string[STR_LOADING_FONT], x_off + 329, y_off + 133, -1);

	strlcpy(previewName, name, namesize < sizeof(previewName) ? namesize : sizeof(previewName));
	font = NULL;

	if ( size > 0 )
	{
		font = getfont(previewName, &size, 0, sizeof(previewName));
	}

	IGraphics->SetAPen(rp, screen_pens[0].pen);
	IGraphics->RectFill(rp, x_off + 146, y_off + 94, x_off + 613, y_off + 167);
	IGraphics->SetAPen(rp, screen_pens[1].pen);

	if ( ( font ) && ( font->tf_YSize ) && ( strcasecmp(previewName, name) == 0 ) )
	{
		IGraphics->SetFont(rp, font);
		region = NULL;
		previousRegion = NULL;
		hasClip = FALSE;

		if ( ( ILayers ) && ( Window->WLayer ) )
		{
			region = IGraphics->NewRegion();

			if ( ( region ) && ( IGraphics->OrRectRegion(region, &clip) ) )
			{
				previousRegion = ILayers->InstallClipRegion(Window->WLayer, region);
				hasClip = TRUE;
			}
		}

		letter = 'a';

		for ( index = 0; index < sizeof(sample[0]); ++index )
		{
			sample[0][index] = letter;
			sample[1][index] = isupper(letter) ? IUtility->ToLower(letter) : IUtility->ToUpper(letter);
			++letter;

			if ( letter == '{' )
			{
				letter = '0';
			}
		}

		row = 0;

		for ( baseline = clip.MinY + font->tf_Baseline; baseline - font->tf_Baseline <= clip.MaxY; baseline += font->tf_YSize )
		{
			x = clip.MinX + 2;
			count = sizeof(sample[row]);

			if ( ! hasClip )
			{
				count = IGraphics->TextFit(rp, sample[row], count, &textExtent, NULL, 1, clip.MaxX - x + 1, clip.MaxY - clip.MinY + 1);

				if ( ( ! count ) || ( baseline + textExtent.te_Extent.MinY < clip.MinY ) || ( baseline + textExtent.te_Extent.MaxY > clip.MaxY ) )
				{
					break;
				}

				if ( x + textExtent.te_Extent.MinX < clip.MinX )
				{
					x = clip.MinX - textExtent.te_Extent.MinX;
				}

				if ( x + textExtent.te_Extent.MaxX > clip.MaxX )
				{
					break;
				}
			}

			IGraphics->Move(rp, x, baseline);
			IGraphics->Text(rp, sample[row], count);
			row ^= 1;
		}

		if ( hasClip )
		{
			ILayers->InstallClipRegion(Window->WLayer, previousRegion);
		}

		if ( region )
		{
			IGraphics->DisposeRegion(region);
		}

		IGraphics->SetFont(rp, tfont);
	}
	else
	{
		IDOpus->UScoreText(rp, cfg_string[STR_FONT_COULD_NOT_BE_LOADED], x_off + 289, y_off + 133, -1);
	}

	if ( font )
	{
		IGraphics->CloseFont(font);
	}

	unbusy();
}
