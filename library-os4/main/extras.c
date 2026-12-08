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

/* The "From" comment lines indicate which OS3 DirectoryOpus4 library
 * source file contained the functions declared below the comment line.
*/

#include <string.h>
#include <limits.h>
#include <stdarg.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/errors.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dopus.h>
#include <libraries/dopus.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <clib/alib_stdio_protos.h>

#include "extras.h"


/* Same as in program-os4/main12.c ***********************/

void * doAllocVec(uint32 byteSize, uint32 attributes)
{
	APTR memory;

	memory = IExec->AllocVecTags(byteSize,
	                             AVT_Type, MEMF_SHARED,
	                             AVT_ClearWithValue, 0,
	                             TAG_END);

	return(memory);
}

/* From borders.c ****************************************/

void fill_out_border_data(short *shine, short *shadow, int w, int h)
{
	shine[0] = w - 1;     /* w-1,0  -> 0,0  -> 0,h  -> 1,h-1  -> 1,0 */
	shine[5] = h;
	shine[6] = 1;
	shine[7] = h - 1;
	shine[8] = 1;

	shadow[0] = 1;      /* 1,h  -> w,h  -> w,0  -> w-1,1  -> w-1,h */
	shadow[1] = h;
	shadow[2] = w;
	shadow[3] = h;
	shadow[4] = w;
	shadow[6] = w - 1;
	shadow[7] = 1;
	shadow[8] = w - 1;
	shadow[9] = h;
}

void fill_out_border(struct Border *border, int fpen, int bpen, short *shine, short *shadow)
{
	border[0].FrontPen = fpen;
	border[0].DrawMode = JAM1;
	border[0].Count = 5;
	border[0].XY = shine;
	border[0].NextBorder = &border[1];
	border[1].FrontPen = bpen;
	border[1].DrawMode = JAM1;
	border[1].Count = 5;
	border[1].XY = shadow;
}

/* From dopus_stuff.c ************************************/

char *getstringcopy(const char *str)
{
	char *newstr;

	newstr = NULL;

	if(str && (newstr = doAllocVec(strlen(str) + 1, 0)))
	{
		IUtility->Strlcpy(newstr, str, strlen(str) + 1);
	}

	return (newstr);
}

void freestring(char *str)
{
	if(str)
	{
		IExec->FreeVec(str);
	}
}

int writestring(int file, const char *string)
{
	size_t size;

	if ( ! string )
	{
		string = "";
	}

	size = strlen(string) + 1;

	if ( size > CONFIG_STRING_SIZE )
	{
		IDOS->SetIoErr(ERROR_LINE_TOO_LONG);

		return( 0 );
	}

	return( IDOS->Write(file, string, size) == (LONG)size );
}

int read_config_string(const char *input, int input_size, int position, char *output, int output_size)
{
	int length;

	if ( output_size <= 0 )
	{
		return( -1 );
	}

	output[0] = 0;

	if ( ( position < 0 ) || ( position >= input_size ) )
	{
		return( -1 );
	}

	for ( length = 0; ( length < output_size ) && ( length < input_size - position ); ++length )
	{
		if ( ! input[position + length] )
		{
			memcpy(output, input + position, length + 1);

			return( position + length + 1 );
		}
	}

	return( -1 );
}

int assign_config_strings(char **old_name, char **old_function, const char *name, const char *function)
{
	char *new_function;
	char *new_name;

	new_name = NULL;
	new_function = NULL;

	if ( ( name != (const char *)-1 ) && ( name ) && ( name[0] ) )
	{
		new_name = getstringcopy(name);

		if ( ! new_name )
		{
			return( 0 );
		}
	}

	if ( ( function != (const char *)-1 ) && ( function ) && ( function[0] ) )
	{
		new_function = getstringcopy(function);

		if ( ! new_function )
		{
			freestring(new_name);

			return( 0 );
		}
	}

	if ( name != (const char *)-1 )
	{
		freestring(*old_name);
		*old_name = new_name;
	}

	if ( function != (const char *)-1 )
	{
		freestring(*old_function);
		*old_function = new_function;
	}

	return( 1 );
}

int AssignDrive(struct ConfigStuff *cstuff, int drv, char *name, char *path)
{
	struct Config *config;

	if ( ( ! cstuff ) || ( ! cstuff->config ) || ( drv < 0 ) || ( drv >= DRIVECOUNT ) )
	{
		return( 0 );
	}

	config = cstuff->config;

	if ( ! assign_config_strings(NULL, &config->drive[drv].function, (const char *)-1, path) )
	{
		return( 0 );
	}

	if(name != (STRPTR)-1)
	{
		if(!name)
		{
			config->drive[drv].name[0] = 0;
		}
		else
		{
			IUtility->Strlcpy(config->drive[drv].name, name, 16);
		}
	}

	return( 1 );
}

void linkinnewfiletype(struct ConfigStuff *cstuff, struct dopusfiletype *temp)
{
	struct dopusfiletype *pos;

	temp->next = NULL;
	pos = cstuff->firsttype;

	if ( ( ! pos ) || ( IUtility->Stricmp(pos->type, "Default") == 0 ) )
	{
		temp->next = pos;
		cstuff->firsttype = temp;
	}
	else
	{
		while (pos->next)
		{
			if(IUtility->Stricmp(pos->next->type, "Default") == 0)
			{
				temp->next = pos->next;
				break;
			}
			pos = pos->next;
		}
		pos->next = temp;
	}
}

/* From gui.c ********************************************/

int makeusstring(char *from, char *to, int *uspos, int size)
{
	int len;
	int c;

	*uspos = -1;
	for(c = 0, len = 0; len < size; c++)
	{
		if(!from[c])
		{
			break;
		}
		else if(from[c] == '_' && *uspos == -1)
		{
			*uspos = len;
		}
		else
		{
			to[len++] = from[c];
		}
	}
	to[len] = 0;
	return(len);
}

void ShowRMBGadName(struct DOpusIFace *IDOpus, struct RastPort *rp, struct RMBGadget *gad, int a)
{
	struct RMBGadgetText *text;

	char buf[100];
	int uspos;
	int len;
	int old;
	int l;

	if((text=&gad->txt[a]))
	{
		old=rp->DrawMode;
		IGraphics->SetDrMd(rp, JAM2);
		IGraphics->SetAPen(rp, text->bg);
		IGraphics->RectFill(rp, gad->x + text->x, gad->y + text->y, gad->x + text->x + text->w - 1, gad->y + text->y + text->h - 1);
		IGraphics->SetAPen(rp, text->fg);
		IGraphics->SetBPen(rp, text->bg);
		if(text->text)
		{
			len = makeusstring(text->text, buf, &uspos, 99);
			while((l = IGraphics->TextLength(rp, buf, len)) > text->w)
			{
				if((--len) == 0)
				{
					break;
				}
			}
			buf[len] = 0;
			IDOpus->UScoreText(rp, buf, gad->x + text->x + ((text->w - l) / 2), gad->y + text->y + ((text->h - rp->Font->tf_YSize) / 2) + rp->Font->tf_Baseline, uspos);
		}
		IGraphics->SetDrMd(rp, old);
	}
}

void HighlightRMBGad(struct RastPort *rp, struct RMBGadget *gad, int state)
{
	if(gad->flags & RGF_ALTBORD)
	{
		IIntuition->DrawBorder(rp,gad->high_bord[state],gad->x,gad->y);
	}
	else
	{
		int old;

		old = rp->DrawMode;
		IGraphics->SetDrMd(rp, COMPLEMENT);
		IGraphics->RectFill(rp, gad->x, gad->y, gad->x + gad->w - 1, gad->y + gad->h - 1);
		IGraphics->SetDrMd(rp, old);
	}
}

/* From function.c ***************************************/

void SwapMem(char *src, char *dst, int size)
{
	char tmp;

	for(; size; size--)
	{
		tmp = *dst;
		*dst++ = *src;
		*src++ = tmp;
	}
}

/* From imagery.c ****************************************/

struct Image *get_image_data(struct DOpusIFace *IDOpus, struct DOpusRemember **key, int width, int height, int depth, struct BitMap *bm, struct RastPort *rp)
{
	struct Image *image;

	ULONG words_per_plane;
	USHORT *data;
	ULONG flags;
	int plane;

	if ( ( ! key ) || ( width <= 0 ) || ( height <= 0 ) || ( depth <= 0 ) ||
	     ( width > SHRT_MAX ) || ( height > SHRT_MAX ) ||
	     ( (size_t)depth > sizeof(bm->Planes) / sizeof(bm->Planes[0]) ) )
	{
		return( NULL );
	}

	words_per_plane = ((width + 15) / 16) * (ULONG)height;
	image = IDOpus->LAllocRemember(key, sizeof(*image), MEMF_CLEAR);

	if ( ! image )
	{
		return( NULL );
	}

	flags = MEMF_CLEAR;

	if ( IExec->AvailMem(MEMF_CHIP | MEMF_TOTAL) )
	{
		flags |= MEMF_CHIP;
	}

	data = IDOpus->LAllocRemember(key, words_per_plane * sizeof(*data) * depth, flags);

	if ( ! data )
	{
		IDOpus->LFreeRemEntry(key, (char *)image);

		return( NULL );
	}

	IGraphics->InitBitMap(bm, depth, width, height);

	for ( plane = 0; plane < depth; ++plane )
	{
		bm->Planes[plane] = (PLANEPTR)&data[words_per_plane * plane];
	}

	IGraphics->InitRastPort(rp);
	rp->BitMap = bm;
	image->Width = width;
	image->Height = height;
	image->Depth = depth;
	image->ImageData = data;
	image->PlanePick = (1U << depth) - 1;

	return( image );
}

/* From language.c ***************************************/

const char *const library_strings[STR_STRING_COUNT] =
{
	[STR_CONFIG_TOO_OLD] = "Pre-3.32 configuration files not recognised!",
	[STR_CONTINUE] = "Continue",
	[STR_REQUEST] = "Request",
	[STR_TRY_AGAIN] = "Try Again",
	[STR_CANCEL] = "Cancel",
	[STR_CANNOT_FIND_FILE_REQ] = "Unable to find the file \"%s\".\n"
		"Select %s to look again, or %s to cancel."
};

/* From listview.c ***************************************/

const char nullstring[] = "                                                                                                                                ";

void dohilite(struct DOpusListView *view, int a)
{
	int mode;
	int x;
	int y;

	mode = view->window->RPort->DrawMode;
	IGraphics->SetDrMd(view->window->RPort, COMPLEMENT);

	if(view->flags & DLVF_CHECK)
	{
		x = view->xo - 22;
	}
	else
	{
		x = view->xo;
	}

	y = view->yo + (view->fh * a);
	IGraphics->RectFill(view->window->RPort, x, y, view->mx, y + view->fh - 1);
	IGraphics->SetDrMd(view->window->RPort, mode);
}

void savepens(struct DOpusListView *view)
{
	view->ofg = view->window->RPort->FgPen;
	view->obg = view->window->RPort->BgPen;
	view->odm = view->window->RPort->DrawMode;
}

void restorepens(struct DOpusListView *view)
{
	IGraphics->SetAPen(view->window->RPort, view->ofg);
	IGraphics->SetBPen(view->window->RPort, view->obg);
	IGraphics->SetDrMd(view->window->RPort, view->odm);
}

void DisplayView(struct DOpusIFace *IDOpus, struct DOpusListView *view)
{
	struct RastPort *rp;

	static UWORD ditherdata[2] = { 0x8888, 0x2222 };
	char buf[128];
	int columns;
	int start;
	int step;
	int top;
	int bot;
	int dif;
	int dir;
	int end;
	int y;
	int a;
	int b;
	int w;

	savepens(view);
	if(view->oldoffset == -1 || (dif = (view->oldoffset - view->topitem)) >= view->lines || dif <= -view->lines)
	{
		top = view->topitem;
		bot = view->topitem + view->lines - 1;
		dir = 0;
	}
	else if(dif < 0)
	{
		top = view->topitem + view->lines + dif;
		bot = view->topitem + view->lines - 1;
		dir = view->fh;
	}
	else if(dif > 0)
	{
		top = view->topitem;
		bot = view->topitem + dif - 1;
		dir = -view->fh;
	}
	else
	{
		return;
	}

	rp = view->window->RPort;
	IGraphics->SetAPen(rp, view->itemfg);
	IGraphics->SetBPen(rp, view->itembg);
	IGraphics->SetDrMd(rp, JAM2);
	start = view->topitem;
	end = view->topitem + view->lines;
	step = 1;

	if(dir > 0)
	{
		y = view->yo + view->fb + (view->fh * (view->lines - 1));
	}
	else
	{
		y = view->yo + view->fb;
		if(dir)
		{
			start = end - 1;
			end = view->topitem - 1;
			step = -1;
		}
	}
	if(!dir && view->flags & DLVF_CHECK)
	{
		IGraphics->ScrollRaster(rp, 0, view->lines * view->fh, view->x, view->yo, view->xo - 1, view->my);
	}

	w = view->w - (view->xo - view->x);
	columns = view->columns;

	if ( columns < 0 )
	{
		columns = 0;
	}
	else if ( columns > sizeof(buf) )
	{
		columns = sizeof(buf);
	}
	for(a = start; a != end; a += step)
	{
		if(a >= top && a <= bot)
		{
			IExec->CopyMem(nullstring, buf, columns);
			if(view->items && a < view->count && view->items[a] && (!(view->flags & DLVF_ENDNL) || view->items[a][0]))
			{
				b = strlen(view->items[a]);

				if(b > columns)
				{
					b = columns;
				}

				IExec->CopyMem(view->items[a], buf, b);
			}
			IGraphics->Move(rp, view->xo, y);
			if(dir)
			{
				if(dir < 0)
				{
					IGraphics->ClipBlit(rp, view->xo, view->yo, rp, view->xo, view->yo + view->fh, w, (view->lines - 1) * view->fh, 0xc0);
				}
				else
				{
					IGraphics->ClipBlit(rp, view->xo, view->yo + view->fh, rp, view->xo, view->yo, w, (view->lines - 1) * view->fh, 0xc0);
				}

				if(view->flags & DLVF_CHECK)
				{
					IGraphics->ScrollRaster(rp, 0, dir, view->x, view->yo, view->xo - 1, view->my);
				}
			}
			IGraphics->Text(rp, buf, columns);
			if ( ( view->selectarray ) && ( a < view->count ) && ( view->selectarray[a] & LVARRAY_DISABLED ) )
			{
				rp->AreaPtrn = ditherdata;
				rp->AreaPtSz = 1;
				IGraphics->SetDrMd(rp, JAM1);
				IGraphics->SetAPen(rp, view->itembg);
				IGraphics->RectFill(rp, view->xo, y - view->fb, rp->cp_x - 1, (y - view->fb) + view->fh - 1);
				IGraphics->SetAPen(rp, view->itemfg);
				IGraphics->SetDrMd(rp, JAM2);
				rp->AreaPtrn = NULL;
				rp->AreaPtSz = 0;
			}
			if(a < view->count)
			{
				if((view->flags & DLVF_MULTI && view->selected[a] & LVARRAY_SELECTED) || (view->flags & DLVF_LEAVE && view->itemselected == a))
				{
					if(!(view->flags & DLVF_TOGGLE) || view->chk == view->itemselected)
					{
						if(view->flags & DLVF_CHECK)
						{
							IDOpus->DrawCheckMark(rp, view->xo - 18, y + view->ty - view->fb, 1);
						}
						else
						{
							IGraphics->SetDrMd(rp, COMPLEMENT);

							if(dir < 0)
							{
								b = 0;
							}
							else if(dir > 0)
							{
								b = view->lines - 1;
							}
							else
							{
								b = a - view->topitem;
							}

							dohilite(view, b);
							IGraphics->SetDrMd(rp, JAM2);
						}
					}
				}
			}
		}
		if(!dir)
		{
			y += view->fh;
		}
	}
	view->oldoffset = view->topitem;
	restorepens(view);
}

int scroll_view(struct DOpusIFace *IDOpus, struct DOpusListView *view, int offset, int *histate, int oldoffset)
{
	int draw;

	draw = 0;

	if(view->count < view->lines && offset >= view->count)
	{
		return (view->count - 1);
	}

	if(offset < 0)
	{
		if(view->topitem > 0)
		{
			--view->topitem;
			draw = 1;
		}
		offset = 0;
	}
	else if(offset >= view->lines)
	{
		if(view->topitem <= view->count - (view->lines + 1))
		{
			++view->topitem;
			draw = 1;
		}
		offset = view->lines - 1;
	}

	if(draw)
	{
		if(*histate)
		{
			*histate = 0;
			dohilite(view, oldoffset);
		}
		IDOpus->FixSliderPot(view->window, &view->listgads[0], view->topitem, view->count, view->lines, 1);
		DisplayView(IDOpus, view);
	}
	return (offset);
}

int view_valid(struct DOpusListView *view, int itemnum)
{
	if(itemnum >= 0 && itemnum < view->count && (!view->selectarray || !(view->selectarray[itemnum] & LVARRAY_DISABLED)))
	{
		return (1);
	}

	return (0);
}

