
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

#ifndef INC_DOPUS_VIEW_H
#define INC_DOPUS_VIEW_H

#ifdef __GNUC__
#ifdef __PPC__
#pragma pack( 2 )
#endif
#elif defined( __VBCC__ )
#pragma amiga - align
#endif

#define PN_SIZE 20 /* Size of portname[] */

struct ViewNode
{
	struct Node vnode;
	STR			filename;
	STR			name;
	S32			function;
	S32			wait;
	STR			initialsearch;
	S32			deleteonexit;
	STR			processname;
};

enum
{
	VIEW_SCROLLGADGET,
	VIEW_PAGEUP,
	VIEW_PAGEDOWN,
	VIEW_GOTOP,
	VIEW_GOBOTTOM,
	VIEW_SEARCH,
	VIEW_PRINT,
	VIEW_QUIT,
	VIEW_JUMPTOPERCENT,
	VIEW_JUMPTOPERCENTNUM,
	VIEW_JUMPTOLINE,
	VIEW_JUMPTOLINE1,
	VIEW_JUMPTOLINE2,
	VIEW_LINECOUNT,
	VIEW_FILENAME,

	VIEW_GAD_COUNT
};

struct ViewData
{
	S64 view_file_size;
	//	S32 view_file_size;
	S32 view_max_line_length;
	S32 view_tab_size;

	STR view_text_buffer;

	STR view_file_name;
	STR view_path_name;

	S32 view_line_count;

	S32 view_text_offset;
	S32 view_old_offset;
	S32 view_top_buffer_pos;
	S32 view_bottom_buffer_pos;

	S32 view_lines_per_screen;
	S32 view_last_line;

	S32 view_scroll;
	S32 view_scroll_dir;
	S32 view_scroll_width;
	S32 view_char_width;
	S32 view_display_as_hex;
	S32 view_display_as_ansi;
	S32 view_status_bar_ypos;

	char view_search_string[80];
	S32	 view_search_flags;
	S32	 view_search_offset;
	S32	 view_search_charoffset;
	S32	 view_pick_offset;
	S32	 view_pick_charoffset;

	struct Screen *	  view_screen;
	struct Window *	  view_window;
	struct RastPort * view_rastport;
	struct Window *	  view_ansiread_window;
	struct Gadget *	  view_gadgets;
	struct Gadget *	  view_gadget_lookup[VIEW_GAD_COUNT];
	struct TextAttr	  view_gadget_font;
	char			  view_button_labels[7][2];
	char			  view_status_buffer[108];
	U32				  view_flags;
	BOOL			  view_owns_screen;
	struct TextFont * view_font;

	S32 view_display_left;
	S32 view_display_top;
	S32 view_display_right;
	S32 view_display_bottom;
	S32 view_display_height;

	PTR view_GTvi;

	struct viewhilite * view_first_hilite;
	struct viewhilite * view_current_hilite;

	struct IOStdReq view_console_request;
	struct PropInfo view_prop_info;
	struct Image	view_prop_image;

	char			 view_port_name[PN_SIZE];
	struct MsgPort * view_port;

	S16			   view_colour_table[8];
	struct VisInfo view_vis_info;
};

#ifdef __GNUC__
#ifdef __PPC__
#pragma pack()
#endif
#elif defined( __VBCC__ )
#pragma default - align
#endif

#endif /* DOPUS_VIEW_H */
