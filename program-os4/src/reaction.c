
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

/* ReAction Requester */
int
ra_simplerequest ( STR format, STR gadgets, U32 type )
{
	Object * requester;
	U32		 result;

	result = 0;

	requester = RequesterObject, REQ_Type, REQTYPE_INFO, REQ_Image, type, REQ_TitleText, globstring[STR_DIRECTORY_OPUS_REQUEST],
	REQ_BodyText, format, REQ_GadgetText, gadgets, End;
	if ( requester )
	{
		result = OpenRequester ( requester, Window );
		IIntuition->DisposeObject ( requester );
	}

	return result;
}

/* ReAction Progress Window */
enum
{
	OBJ_WINDOW,
	OBJ_MAINGROUP,
	OBJ_GROUP,
	OBJ_FUELGAUGE_ONE,
	OBJ_FUELGAUGE_TWO,
	OBJ_ABORT,

	OBJ_NUM
};

static Object * progress_objects[OBJ_NUM];
#define OBJ( x ) progress_objects[x]
#define GAD( x ) ( (struct Gadget *)progress_objects[x] )

static struct Window * progress_window;
static char			   progress_file_name[FILEBUF_SIZE];
static char			   progress_title[STATUSTEXT_SIZE];
static S32			   progress_file_counts[2];

Object *
ra_progresswindow_build ( STR title, S32 totalfiles, char copy_file_indicator )
{
	OBJ ( OBJ_FUELGAUGE_ONE ) = NULL;
	progress_file_counts[0]	  = 0;
	progress_file_counts[1]	  = totalfiles;
	progress_file_name[0]	  = '\0';
	strlcpy ( progress_title, title, sizeof ( progress_title ) );

	if ( copy_file_indicator )
	{
		OBJ ( OBJ_FUELGAUGE_ONE ) = FuelGaugeObject, FUELGAUGE_Min, 0, FUELGAUGE_Max, 100, FUELGAUGE_Level, 0, FUELGAUGE_Ticks,
								FALSE, FUELGAUGE_ShortTicks, FALSE, FUELGAUGE_Percent, FALSE, FUELGAUGE_Justification,
								FGJ_CENTER, End;
	}

	OBJ ( OBJ_WINDOW ) = WindowObject, WA_DragBar, TRUE, WA_Title, progress_title, WA_SmartRefresh, TRUE, WA_CloseGadget, FALSE,
					 WA_SizeGadget, FALSE, WA_DepthGadget, FALSE, WA_PubScreen, MainScreen, WA_InnerWidth,
					 Window ? Window->Width / 2 : 240, WA_Activate, TRUE, WINDOW_Position, WPOS_CENTERSCREEN, WINDOW_ParentGroup,
					 OBJ ( OBJ_MAINGROUP ) = HLayoutObject, LAYOUT_AddChild, SpaceObject, End, CHILD_WeightedWidth, 0,
					 LAYOUT_AddChild, OBJ ( OBJ_GROUP ) = VLayoutObject, LAYOUT_AddChild, SpaceObject, End,
					 OBJ ( OBJ_FUELGAUGE_ONE ) ? LAYOUT_AddChild : TAG_IGNORE, OBJ ( OBJ_FUELGAUGE_ONE ), LAYOUT_AddChild,
					 SpaceObject, End, LAYOUT_AddChild, OBJ ( OBJ_FUELGAUGE_TWO ) = FuelGaugeObject, GA_Text, "%ld / %ld",
					 FUELGAUGE_Min, 0, FUELGAUGE_Max, totalfiles, FUELGAUGE_Level, 1, FUELGAUGE_Ticks, FALSE,
					 FUELGAUGE_ShortTicks, FALSE, FUELGAUGE_Percent, FALSE, FUELGAUGE_Justification, FGJ_CENTER,
					 FUELGAUGE_VarArgs, progress_file_counts, End, LAYOUT_AddChild, SpaceObject, End, LAYOUT_AddChild,
					 HLayoutObject, LAYOUT_AddChild, SpaceObject, End, LAYOUT_AddChild, OBJ ( OBJ_ABORT ) = ButtonObject, GA_ID,
					 OBJ_ABORT, GA_RelVerify, TRUE, GA_Text, globstring[STR_ABORT], End, CHILD_WeightedWidth, 0, LAYOUT_AddChild,
					 SpaceObject, End, End, LAYOUT_AddChild, SpaceObject, End, End, CHILD_WeightedWidth, 100, LAYOUT_AddChild,
					 SpaceObject, End, CHILD_WeightedWidth, 0, End, End;

	return ( OBJ ( OBJ_WINDOW ) );
}

struct Window *
ra_progresswindow_open ( Object * obj )
{
	if ( obj )
	{
		progress_window = RA_OpenWindow ( obj );
	}

	return ( progress_window );
}

int
ra_progresswindow_close ( void )
{
	if ( progress_window )
	{
		RA_CloseWindow ( OBJ ( OBJ_WINDOW ) );
	}

	if ( OBJ ( OBJ_WINDOW ) )
	{
		IIntuition->DisposeObject ( OBJ ( OBJ_WINDOW ) );
	}

	progress_window = NULL;
	memset ( progress_objects, 0, sizeof ( progress_objects ) );

	return ( 0 );
}

int
ra_progresswindow_update_one ( S64 readwrite, S64 total, STR curname )
{
	S32 percent;

	if ( ( progress_window ) && ( OBJ ( OBJ_FUELGAUGE_ONE ) ) && ( config->dynamicflags & UPDATE_PROGRESSIND_COPY ) )
	{
		percent = 0;

		if ( ( total > 0 ) && ( readwrite > 0 ) )
		{
			percent = readwrite >= total ? 100 : (S32)( 100.0 * readwrite / total );
		}

		strlcpy ( progress_file_name, curname ? curname : "", sizeof ( progress_file_name ) );
		IIntuition->RefreshSetGadgetAttrs ( GAD ( OBJ_FUELGAUGE_ONE ), progress_window, NULL, GA_Text, progress_file_name,
											FUELGAUGE_Level, percent, TAG_END );
	}

	return ( 0 );
}

int
ra_progresswindow_update_two ( S32 value )
{
	if ( ( progress_window ) && ( OBJ ( OBJ_FUELGAUGE_TWO ) ) )
	{
		progress_file_counts[0] += value;
		IIntuition->RefreshSetGadgetAttrs ( GAD ( OBJ_FUELGAUGE_TWO ), progress_window, NULL, FUELGAUGE_Level,
											progress_file_counts[0], FUELGAUGE_VarArgs, progress_file_counts, TAG_END );
	}

	return ( 0 );
}
