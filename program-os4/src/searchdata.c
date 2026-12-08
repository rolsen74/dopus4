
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

enum
{
	SEARCH_TEXT,
	SEARCH_CASE,
	SEARCH_WILD,
	SEARCH_ONLYWORD,
	SEARCH_OKAY,
	SEARCH_CANCEL
};

static struct TagItem search_title[]		   = { { RO_Type, OBJECT_BORDER },
												   { RO_BorderType, BORDER_NONE },
												   { RO_LeftFine, 4 },
												   { RO_Width, 38 },
												   { RO_WidthFine, 32 },
												   { RO_TopFine, -4 },
												   { RO_Height, 1 },
												   { RO_TextPos, TEXTPOS_CENTER },
												   { RO_TextNum, STR_ENTER_SEARCH_STRING },
												   { TAG_END, 0 } };
static struct TagItem search_text_gadget[]	   = { { RO_Type, OBJECT_GADGET },
												   { RO_GadgetType, GADGET_STRING },
												   { RO_GadgetID, SEARCH_TEXT },
												   { RO_Top, 1 },
												   { RO_LeftFine, 4 },
												   { RO_Width, 38 },
												   { RO_WidthFine, 32 },
												   { RO_Height, 1 },
												   { RO_StringLen, 80 },
												   { RO_StringBuf, 0 },
												   { RO_StringUndo, (U32)str_undobuffer },
												   { TAG_END, 0 } };
static struct TagItem search_case_gadget[]	   = { { RO_Type, OBJECT_GADGET },
												   { RO_GadgetType, GADGET_CHECK },
												   { RO_GadgetID, SEARCH_CASE },
												   { RO_Top, 2 },
												   { RO_TopFine, 6 },
												   { RO_TextNum, STR_SEARCH_NO_CASE },
												   { RO_TextPos, TEXTPOS_RIGHT },
												   { RO_ChkCenter, TRUE },
												   { RO_BoolOn, FALSE },
												   { TAG_END, 0 } };
static struct TagItem search_wild_gadget[]	   = { { RO_Type, OBJECT_GADGET },
												   { RO_GadgetType, GADGET_CHECK },
												   { RO_GadgetID, SEARCH_WILD },
												   { RO_Top, 3 },
												   { RO_TopFine, 11 },
												   { RO_TextNum, STR_SEARCH_WILD },
												   { RO_TextPos, TEXTPOS_RIGHT },
												   { RO_ChkCenter, TRUE },
												   { RO_BoolOn, FALSE },
												   { TAG_END, 0 } };
static struct TagItem search_onlyword_gadget[] = { { RO_Type, OBJECT_GADGET },
												   { RO_GadgetType, GADGET_CHECK },
												   { RO_GadgetID, SEARCH_ONLYWORD },
												   { RO_Top, 4 },
												   { RO_TopFine, 16 },
												   { RO_TextNum, STR_SEARCH_ONLYWORD },
												   { RO_TextPos, TEXTPOS_RIGHT },
												   { RO_ChkCenter, TRUE },
												   { RO_BoolOn, FALSE },
												   { TAG_END, 0 } };
static struct TagItem search_okay_gadget[]	   = { { RO_Type, OBJECT_GADGET },	 { RO_GadgetType, GADGET_BOOLEAN },
												   { RO_GadgetID, SEARCH_OKAY }, { RO_Top, 5 },
												   { RO_TopFine, 22 },			 { RO_Height, 1 },
												   { RO_HeightFine, 6 },		 { RO_Width, 10 },
												   { RO_TextNum, STR_OKAY },	 { RO_TextPos, TEXTPOS_CENTER },
												   { RO_HighRecess, TRUE },		 { TAG_END, 0 } };
static struct TagItem search_cancel_gadget[]   = { { RO_Type, OBJECT_GADGET },
												   { RO_GadgetType, GADGET_BOOLEAN },
												   { RO_GadgetID, SEARCH_CANCEL },
												   { RO_Left, 28 },
												   { RO_LeftFine, 38 },
												   { RO_Top, 5 },
												   { RO_TopFine, 22 },
												   { RO_Height, 1 },
												   { RO_HeightFine, 6 },
												   { RO_Width, 10 },
												   { RO_TextNum, STR_CANCEL },
												   { RO_TextPos, TEXTPOS_CENTER },
												   { RO_HighRecess, TRUE },
												   { TAG_END, 0 } };

int
get_search_data ( STR buffer, int * flagptr, struct Window * window, struct TextFont * font )
{
	struct TagItem		  text_tags[sizeof ( search_text_gadget ) / sizeof ( *search_text_gadget )];
	struct TagItem		  case_tags[sizeof ( search_case_gadget ) / sizeof ( *search_case_gadget )];
	struct TagItem		  wild_tags[sizeof ( search_wild_gadget ) / sizeof ( *search_wild_gadget )];
	struct TagItem		  word_tags[sizeof ( search_onlyword_gadget ) / sizeof ( *search_onlyword_gadget )];
	struct RequesterBase  search_req;
	struct IntuiMessage * message;
	struct TagItem *	  gadgets[7];
	struct StringExtend	  extend;
	struct Window *		  swindow;
	struct Gadget *		  gadlist;

	char search_text[80];
	char search_undo[80];
	U16					  gadgetid;
	U32 class;
	int	 flags;
	int	 a;

	gadgetid = 0;
	swindow = NULL;
	gadlist = NULL;

	flags = *flagptr;
	strlcpy ( search_text, buffer, sizeof ( search_text ) );

	search_req.rb_width		 = 38;
	search_req.rb_height	 = 6;
	search_req.rb_widthfine	 = 68;
	search_req.rb_heightfine = 40;
	search_req.rb_leftoffset = 14;
	search_req.rb_topoffset	 = 8;

	search_req.rb_fg	 = ( window->UserData ) ? window->UserData[SEARCH_COL_FG] : screen_pens[config->requestfg].pen;
	search_req.rb_bg	 = ( window->UserData ) ? window->UserData[SEARCH_COL_BG] : screen_pens[config->requestbg].pen;
	search_req.rb_shine	 = ( window->UserData ) ? window->UserData[SEARCH_COL_SHINE] : screen_pens[config->gadgettopcol].pen;
	search_req.rb_shadow = ( window->UserData ) ? window->UserData[SEARCH_COL_SHADOW] : screen_pens[config->gadgetbotcol].pen;

	search_req.rb_font	 = font;
	search_req.rb_screen = window->WScreen;
	search_req.rb_extend = &extend;

	extend.Font	   = font;
	extend.Pens[0] = ( window->UserData ) ? window->UserData[SEARCH_COL_STRINGFG] : screen_pens[config->stringfgcol].pen;
	extend.Pens[1] = ( window->UserData ) ? window->UserData[SEARCH_COL_STRINGBG] : screen_pens[config->stringbgcol].pen;
	extend.ActivePens[0]
		= ( window->UserData ) ? window->UserData[SEARCH_COL_STRINGSELFG] : screen_pens[config->stringselfgcol].pen;
	extend.ActivePens[1]
		= ( window->UserData ) ? window->UserData[SEARCH_COL_STRINGSELBG] : screen_pens[config->stringselbgcol].pen;
	extend.InitialModes = 0;
	extend.EditHook		= NULL;
	extend.WorkBuffer	= NULL;

	for ( a = 0; a < 4; a++ )
	{
		extend.Reserved[a] = 0;
	}

	search_req.rb_idcmpflags = IDCMP_GADGETUP | IDCMP_MOUSEBUTTONS;

	search_req.rb_screenname   = NULL;
	search_req.rb_memory	   = NULL;
	search_req.rb_objects	   = NULL;
	search_req.rb_privateflags = 0;
	search_req.rb_privatedata  = NULL;

	if ( config->generalscreenflags & SCR_GENERAL_REQDRAG )
	{
		search_req.rb_title = globstring[STR_ENTER_SEARCH_STRING];
		search_req.rb_flags = RBF_BORDERS | RBF_STRINGS;
	}
	else
	{
		search_req.rb_title = NULL;
		search_req.rb_flags = RBF_STRINGS;
	}

	search_req.rb_flags |= RBF_WINDOWCENTER;
	search_req.rb_window = window;

	search_req.rb_string_table = globstring;

	memcpy ( text_tags, search_text_gadget, sizeof ( text_tags ) );
	memcpy ( case_tags, search_case_gadget, sizeof ( case_tags ) );
	memcpy ( wild_tags, search_wild_gadget, sizeof ( wild_tags ) );
	memcpy ( word_tags, search_onlyword_gadget, sizeof ( word_tags ) );
	gadgets[0] = text_tags;
	gadgets[1] = case_tags;
	gadgets[2] = wild_tags;
	gadgets[3] = word_tags;
	gadgets[4] = search_okay_gadget;
	gadgets[5] = search_cancel_gadget;
	gadgets[6] = NULL;

	set_reqobject ( text_tags, RO_StringBuf, (U32)search_text );
	set_reqobject ( text_tags, RO_StringUndo, (U32)search_undo );
	set_reqobject ( case_tags, RO_BoolOn, ( flags & SEARCH_NOCASE ) ? TRUE : FALSE );
	set_reqobject ( wild_tags, RO_BoolOn, ( flags & SEARCH_WILDCARD ) ? TRUE : FALSE );
	set_reqobject ( word_tags, RO_BoolOn, ( flags & SEARCH_ONLYWORDS ) ? TRUE : FALSE );

	if ( ! ( swindow = IDOpus->OpenDORequester ( &search_req ) )
		 || ! ( gadlist = addreqgadgets ( &search_req, gadgets, 0, NULL ) ) )
	{
		IDOpus->CloseRequester ( &search_req );
		return ( 0 );
	}
	IDOpus->AddRequesterObject ( &search_req, search_title );
	IDOpus->RefreshRequesterObject ( &search_req, NULL );

	IDOpus->ActivateStrGad ( gadlist, swindow );

	FOREVER
	{
		while ( ( message = (struct IntuiMessage *)IExec->GetMsg ( swindow->UserPort ) ) )
		{
			class = message->Class;

			if ( class == IDCMP_GADGETUP )
			{
				gadgetid = ( (struct Gadget *)message->IAddress )->GadgetID;
			}

			IExec->ReplyMsg ( (struct Message *)message );

			switch ( class )
			{
				case IDCMP_MOUSEBUTTONS:
					IDOpus->ActivateStrGad ( gadlist, swindow );
					break;

				case IDCMP_GADGETUP:
					switch ( gadgetid )
					{
						case SEARCH_CASE:
							flags ^= SEARCH_NOCASE;
							IDOpus->ActivateStrGad ( gadlist, swindow );
							break;
						case SEARCH_WILD:
							flags ^= SEARCH_WILDCARD;
							IDOpus->ActivateStrGad ( gadlist, swindow );
							break;
						case SEARCH_ONLYWORD:
							flags ^= SEARCH_ONLYWORDS;
							IDOpus->ActivateStrGad ( gadlist, swindow );
							break;

						case SEARCH_TEXT:
						case SEARCH_OKAY:
						case SEARCH_CANCEL:
						{
							IDOpus->CloseRequester ( &search_req );

							if ( gadgetid == SEARCH_CANCEL )
							{
								return ( 0 );
							}

							strlcpy ( buffer, search_text, sizeof ( search_text ) );
							*flagptr = flags;

							return ( 1 );
						}
					}
					break;
			}
		}
		if ( IExec->Wait ( ( 1UL << swindow->UserPort->mp_SigBit ) | SIGBREAKF_CTRL_C ) & SIGBREAKF_CTRL_C )
		{
			IDOpus->CloseRequester ( &search_req );

			if ( window != Window )
			{
				IExec->SetSignal ( SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C );
			}

			return ( 0 );
		}
	}
}
