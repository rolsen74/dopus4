/*
 *  $VER: AddRequesterObject.c $Revision$ (01-Feb-2006)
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
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/****** dopus/main/AddRequesterObject ******************************************
*
*   NAME
*      AddRequesterObject -- Description
*
*   SYNOPSIS
*      APTR AddRequesterObject(struct RequesterBase * reqbase, 
*          struct TagItem * taglist);
*
*   FUNCTION
*
*   INPUTS
*       reqbase - 
*       taglist - 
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

struct PrivateData
{
	struct Image *check_off_image;
	struct Image *check_on_image;
	struct Image *button_off_image;
	struct Image *button_on_image;
};

APTR _DOpus_AddRequesterObject(struct DOpusIFace *Self, struct RequesterBase *reqbase, struct TagItem *taglist)
{
	struct RequesterObject *object;
	struct RequesterObject **link;
	struct StringInfo *stringinfo;
	struct PrivateData *private;
	struct PropInfo *propinfo;
	struct Image *propimage;
	struct Gadget *gadget;
	struct TagItem *tag;

	size_t text_length;
	char **string;
	int xoffset;
	int yoffset;
	size_t size;
	BOOL recess;
	ULONG data;
	char *text;
	int type;

	if ( ( ! taglist ) || ( ! reqbase ) || ( ! reqbase->rb_window ) || ( ! reqbase->rb_font ) )
	{
		return( NULL );
	}

	object = NULL;
	stringinfo = NULL;
	propinfo = NULL;
	propimage = NULL;
	gadget = NULL;
	string = NULL;
	text = NULL;
	recess = FALSE;

	private = (struct PrivateData *)reqbase->rb_privatedata;

	if(reqbase->rb_flags & RBF_BORDERS)
	{
		xoffset = reqbase->rb_window->BorderLeft;
		yoffset = reqbase->rb_window->BorderTop;
	}
	else
	{
		xoffset = 0;
		yoffset = 0;
	}

	while ( ( tag = IUtility->NextTagItem(&taglist) ) )
	{
		data = tag->ti_Data;
		switch (tag->ti_Tag)
		{
			/* Object type */

		case RO_Type:
			if ( object )
			{
				break;
			}

			switch (data)
			{
			case OBJECT_TEXT:
				size = sizeof(Object_Text);
				break;
			case OBJECT_BORDER:
				size = sizeof(Object_Border);
				break;
			case OBJECT_GADGET:
				size = sizeof(Object_Gadget);
				break;
			case OBJECT_LISTVIEW:
				size = sizeof(Object_ListView);
				break;

			default:
			{
				return( NULL );
			}
			}

			object = Self->LAllocRemember(&reqbase->rb_memory, sizeof(struct RequesterObject), MEMF_CLEAR);

			if ( ! object )
			{
				return( NULL );
			}

			object->ro_type = data;
			object->ro_data = Self->LAllocRemember(&reqbase->rb_memory, size, MEMF_CLEAR);

			if ( ! object->ro_data )
			{
				goto failed;
			}

			switch (object->ro_type)
			{
			case OBJECT_TEXT:
			case OBJECT_BORDER:
				((Object_Text *) object->ro_data)->ot_left = reqbase->rb_leftoffset + xoffset;
				((Object_Text *) object->ro_data)->ot_top = reqbase->rb_topoffset + yoffset;
				break;
			case OBJECT_GADGET:
				((Object_Gadget *) object->ro_data)->og_gadget.LeftEdge = reqbase->rb_leftoffset + xoffset;
				((Object_Gadget *) object->ro_data)->og_gadget.TopEdge = reqbase->rb_topoffset + yoffset;
				break;
			case OBJECT_LISTVIEW:
				((Object_ListView *) object->ro_data)->ol_listview.x = reqbase->rb_leftoffset + xoffset;
				((Object_ListView *) object->ro_data)->ol_listview.y = reqbase->rb_topoffset + yoffset;
				break;
			}

			break;

			/* Gadget type (object->ro_Type==OBJECT_GADGET) */

		case RO_GadgetType:
			if(!object || object->ro_type != OBJECT_GADGET)
			{
				break;
			}

			if ( gadget )
			{
				goto failed;
			}

			gadget = &((Object_Gadget *) object->ro_data)->og_gadget;
			((Object_Gadget *) object->ro_data)->og_type = data;
			switch (data)
			{
			case GADGET_CYCLE:
			case GADGET_GLASS:
			case GADGET_TINYGLASS:
			case GADGET_BOOLEAN:
			{
				type = GTYP_BOOLGADGET;
				gadget->Flags = GFLG_GADGHCOMP;
				gadget->Activation = GACT_RELVERIFY;

				if ( data == GADGET_CYCLE )
				{
					gadget->MutualExclude = GAD_CYCLE;
				}
				else if ( data == GADGET_GLASS )
				{
					gadget->MutualExclude = GAD_GLASS;
				}

				break;
			}

			case GADGET_INTEGER:
			case GADGET_STRING:
			{
				if ( data == GADGET_INTEGER )
				{
					gadget->Activation |= GACT_LONGINT;
				}

				type = GTYP_STRGADGET;
				if(!(stringinfo = (struct StringInfo *)Self->LAllocRemember(&reqbase->rb_memory, sizeof(struct StringInfo), MEMF_CLEAR)))
				{
					goto failed;
				}
				gadget->SpecialInfo = (APTR) stringinfo;
				gadget->Flags = GFLG_GADGHCOMP|GFLG_TABCYCLE;
				if(reqbase->rb_extend)
				{
					gadget->Flags |= GFLG_STRINGEXTEND;
					stringinfo->Extension = reqbase->rb_extend;
				}
				gadget->Activation |= GACT_RELVERIFY | GACT_TOGGLESELECT;
				break;
			}

			case GADGET_PROP:
				type = GTYP_PROPGADGET;
				if(!(propinfo = (struct PropInfo *)Self->LAllocRemember(&reqbase->rb_memory, sizeof(struct PropInfo), MEMF_CLEAR)))
				{
					goto failed;
				}

				gadget->SpecialInfo = (APTR) propinfo;
				if(!(propimage = (struct Image *)Self->LAllocRemember(&reqbase->rb_memory, sizeof(struct Image), MEMF_CLEAR)))
				{
					goto failed;
				}

				gadget->GadgetRender = propimage;
				break;

			case GADGET_CHECK:
				type = GTYP_BOOLGADGET;
				gadget->Width = 26;
				gadget->Height = 11;
				gadget->Flags = GFLG_GADGIMAGE|GFLG_GADGHIMAGE;
				gadget->Activation = GACT_RELVERIFY|GACT_TOGGLESELECT;
				if(private)
				{
					if(!private->check_off_image)
					{
						private->check_off_image = Self->GetCheckImage(reqbase->rb_shadow, reqbase->rb_bg, 0, &reqbase->rb_memory);
					}

					if(!private->check_on_image)
					{
						private->check_on_image = Self->GetCheckImage(reqbase->rb_shadow, reqbase->rb_bg, 1, &reqbase->rb_memory);
					}

					gadget->GadgetRender = (APTR)private->check_off_image;
					gadget->SelectRender = (APTR)private->check_on_image;
				}

				if ( ( ! gadget->GadgetRender ) || ( ! gadget->SelectRender ) )
				{
					goto failed;
				}

				gadget->MutualExclude = GAD_CHECK;
				break;

			case GADGET_RADIO:
				type = GTYP_BOOLGADGET;
				gadget->Width = 15;
				gadget->Height = 7;
				gadget->Flags = GFLG_GADGIMAGE|GFLG_GADGHIMAGE;
				gadget->Activation = GACT_IMMEDIATE|GACT_TOGGLESELECT;
				if(private)
				{
					if(!private->button_off_image)
					{
						private->button_off_image = Self->GetButtonImage(15, 9, reqbase->rb_shine, reqbase->rb_shadow, reqbase->rb_bg, reqbase->rb_bg, &reqbase->rb_memory);
					}

					if(!private->button_on_image)
					{
						private->button_on_image = Self->GetButtonImage(15, 9, reqbase->rb_shine, reqbase->rb_shadow, reqbase->rb_fg, reqbase->rb_bg, &reqbase->rb_memory);
					}

					gadget->GadgetRender = (APTR)private->button_off_image;
					gadget->SelectRender = (APTR)private->button_on_image;
				}

				if ( ( ! gadget->GadgetRender ) || ( ! gadget->SelectRender ) )
				{
					goto failed;
				}

				gadget->MutualExclude = GAD_RADIO;
				break;

			default:
			{
				goto failed;
			}
			}
			gadget->GadgetType = type;
			break;

			/* Gadget ID (object->ro_type==OBJECT_GADGET) */

		case RO_GadgetID:
			if(!object || object->ro_type != OBJECT_GADGET)
			{
				break;
			}

			((Object_Gadget *) object->ro_data)->og_gadget.GadgetID = data;
			break;

			/* Border type (object->ro_type==OBJECT_BORDER) */

		case RO_BorderType:
			if(!object || object->ro_type != OBJECT_BORDER)
			{
				break;
			}

			((Object_Border *) object->ro_data)->ob_type = data;
			break;

			/* ListView ID (object->ro_type==OBJECT_LISTVIEW) */

		case RO_ListViewID:
			if(!object || object->ro_type != OBJECT_LISTVIEW)
			{
				break;
			}

			((Object_ListView *) object->ro_data)->ol_listview.listid = data;
			break;

			/* Left edge positioning */

		case RO_Left:
			data *= reqbase->rb_font->tf_XSize;
			/* fall through */
		case RO_LeftFine:
			if(!object)
			{
				break;
			}

			switch (object->ro_type)
			{
			case OBJECT_TEXT:
			case OBJECT_BORDER:
				((Object_Text *) object->ro_data)->ot_left += data;
				break;

			case OBJECT_GADGET:
				((Object_Gadget *) object->ro_data)->og_gadget.LeftEdge += data;
				break;

			case OBJECT_LISTVIEW:
				((Object_ListView *) object->ro_data)->ol_listview.x += data;
				break;
			}
			break;

			/* Top edge positioning */

		case RO_Top:
			data *= reqbase->rb_font->tf_YSize;
			/* fall through */
		case RO_TopFine:
			if(!object)
			{
				break;
			}

			switch (object->ro_type)
			{
			case OBJECT_TEXT:
			case OBJECT_BORDER:
				((Object_Text *) object->ro_data)->ot_top += data;
				break;

			case OBJECT_GADGET:
				((Object_Gadget *) object->ro_data)->og_gadget.TopEdge += data;
				break;

			case OBJECT_LISTVIEW:
				((Object_ListView *) object->ro_data)->ol_listview.y += data;
				break;
			}
			break;

			/* Width adjustment */

		case RO_Width:
			data *= reqbase->rb_font->tf_XSize;
			/* fall through */
		case RO_WidthFine:
			if(!object)
			{
				break;
			}

			switch (object->ro_type)
			{
			case OBJECT_BORDER:
				((Object_Border *) object->ro_data)->ob_width += data;
				break;

			case OBJECT_GADGET:
				((Object_Gadget *) object->ro_data)->og_gadget.Width += data;
				break;

			case OBJECT_LISTVIEW:
				((Object_ListView *) object->ro_data)->ol_listview.w += data;
				break;
			}
			break;

			/* Height adjustment */

		case RO_Height:
			data *= reqbase->rb_font->tf_YSize;
			/* fall through */
		case RO_HeightFine:
			if(!object)
			{
				break;
			}

			switch (object->ro_type)
			{
			case OBJECT_BORDER:
				((Object_Border *) object->ro_data)->ob_height += data;
				break;

			case OBJECT_GADGET:
				((Object_Gadget *) object->ro_data)->og_gadget.Height += data;
				break;

			case OBJECT_LISTVIEW:
				((Object_ListView *) object->ro_data)->ol_listview.h += data;
				break;
			}
			break;

			/* Object text */

		case RO_TextNum:
			if(!(reqbase->rb_flags & RBF_STRINGS) || !reqbase->rb_string_table)
			{
				break;
			}

			data = (ULONG) reqbase->rb_string_table[data];

			/* fall through */
		case RO_Text:
			if(!object || !data)
			{
				break;
			}

			string = NULL;
			switch (object->ro_type)
			{
			case OBJECT_TEXT:
				string = &((Object_Text *) object->ro_data)->ot_text;
				break;

			case OBJECT_GADGET:
				string = &((Object_Gadget *) object->ro_data)->og_text;
				break;

			case OBJECT_BORDER:
				string = &((Object_Border *) object->ro_data)->ob_text;
				break;

			case OBJECT_LISTVIEW:
				string = &((Object_ListView *) object->ro_data)->ol_listview.title;
				break;
			}
			text = (char *)data;
			break;

			/* Text positioning */

		case RO_TextPos:
			if(!object)
			{
				break;
			}

			switch (object->ro_type)
			{
			case OBJECT_GADGET:
				((Object_Gadget *) object->ro_data)->og_textpos = data;
				break;

			case OBJECT_BORDER:
				((Object_Border *) object->ro_data)->ob_textpos = data;
				break;

			case OBJECT_LISTVIEW:
				if(data == TEXTPOS_ABOVE)
				{
					((Object_ListView *) object->ro_data)->ol_listview.flags |=
		    DLVF_TTOP;
				}

				break;
			}
			break;

			/* String gadget settings (gadgettype==GTYP_STRGADGET) */

		case RO_StringBuf:
			if(!stringinfo)
			{
				break;
			}

			stringinfo->Buffer = (STRPTR)data;
			break;

		case RO_StringLen:
			if(!stringinfo)
			{
				break;
			}

			if ( ( data == 0 ) || ( data > 32767 ) )
			{
				goto failed;
			}

			stringinfo->MaxChars = data;
			break;

		case RO_StringUndo:
			if(!stringinfo)
			{
				break;
			}

			stringinfo->UndoBuffer = (STRPTR)data;
			break;

			/* Boolean gadget setting */

		case RO_BoolOn:
			if(data && object && object->ro_type == OBJECT_GADGET)
			{
				((Object_Gadget *) object->ro_data)->og_gadget.Flags |= GFLG_SELECTED;
			}

			break;

			/* Various other tags */

		case RO_ChkCenter:
			if(data && object && (object->ro_type == OBJECT_GADGET) && gadget && ((gadget->MutualExclude == GAD_CHECK) || (gadget->MutualExclude == GAD_RADIO)) && (reqbase->rb_font->tf_YSize > gadget->Height))
			{
				gadget->TopEdge += (reqbase->rb_font->tf_YSize - gadget->Height) / 2;
			}

			break;

		case RO_HighRecess:
			if(data && object)
			{
				if((object->ro_type == OBJECT_GADGET) && gadget && (gadget->GadgetType == GTYP_BOOLGADGET))
				{
						recess = TRUE;
				}
				else if(object->ro_type == OBJECT_LISTVIEW)
				{
					((Object_ListView *) object->ro_data)->ol_listview.flags |= DLVF_HIREC;
				}
			}
			break;
		}
	}

	if ( ! object )
	{
		return( NULL );
	}

	if ( ( object->ro_type == OBJECT_GADGET ) && ( ! gadget ) )
	{
		goto failed;
	}

	if ( ( string ) && ( text ) )
	{
		text_length = strlen(text) + 1;
		*string = Self->LAllocRemember(&reqbase->rb_memory, text_length, 0);

		if ( ! *string )
		{
			goto failed;
		}

		memcpy(*string, text, text_length);
	}

	if ( stringinfo )
	{
		if ( stringinfo->MaxChars <= 0 )
		{
			goto failed;
		}

		if ( ! stringinfo->Buffer )
		{
			stringinfo->Buffer = Self->LAllocRemember(&reqbase->rb_memory, stringinfo->MaxChars + 1, MEMF_CLEAR);

			if ( ! stringinfo->Buffer )
			{
				goto failed;
			}
		}
	}

	if ( recess )
	{
		Self->AddGadgetBorders(&reqbase->rb_memory, gadget, 1, reqbase->rb_shine, reqbase->rb_shadow);
	}

	link = &reqbase->rb_objects;

	while ( *link )
	{
		link = &(*link)->ro_next;
	}

	*link = object;

	return( object->ro_data );

failed:
	if ( ( string ) && ( *string ) )
	{
		Self->LFreeRemEntry(&reqbase->rb_memory, *string);
	}

	if ( stringinfo )
	{
		Self->LFreeRemEntry(&reqbase->rb_memory, (char *)stringinfo);
	}

	if ( propimage )
	{
		Self->LFreeRemEntry(&reqbase->rb_memory, (char *)propimage);
	}

	if ( propinfo )
	{
		Self->LFreeRemEntry(&reqbase->rb_memory, (char *)propinfo);
	}

	if ( object->ro_data )
	{
		Self->LFreeRemEntry(&reqbase->rb_memory, object->ro_data);
	}

	Self->LFreeRemEntry(&reqbase->rb_memory, (char *)object);

	return( NULL );
}
