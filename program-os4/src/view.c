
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

S32			view_file_process ( char *, S32, struct ExecBase * );
int			view_loadfile ( struct ViewData * );
static void cleanupviewfile ( struct ViewData * );
int			view_idcmp ( struct ViewData * );
void		view_display ( struct ViewData *, int, int );

void view_displayall ( struct ViewData * );

void view_print ( struct ViewData *, STR, S32, int );

void view_update_status ( struct ViewData * );
void view_pageup ( struct ViewData * );

void view_pagedown ( struct ViewData * );

void view_gotop ( struct ViewData * );

void view_gobottom ( struct ViewData * );

void view_search ( struct ViewData *, int );
void view_busy ( struct ViewData * );
void view_unbusy ( struct ViewData * );
void view_doscroll ( struct ViewData *, int, int );
int	 view_lineup ( struct ViewData * );
int	 view_linedown ( struct ViewData * );
void view_status_text ( struct ViewData *, char * );
void view_printtext ( struct ViewData *, int );

void view_checkprint ( struct ViewData *, int );
void view_makeuphex ( struct ViewData *, STR, U8 *, int, int );

void view_togglescroll ( struct ViewData * );
int	 view_setupdisplay ( struct ViewData * );
void view_viewhilite ( struct ViewData *, int, int, int, int );
void view_clearhilite ( struct ViewData *, int );
void view_fix_scroll_gadget ( struct ViewData * );

void view_clearsearch ( struct ViewData * );
int	 view_simplerequest ( struct ViewData *, char *, ... );
int	 view_whatsit ( struct ViewData *, char *, int, char * );

struct ViewMessage
{
	struct DeathMessage	 death;
	struct ViewMessage * next;
	struct Task *		 task;
	STR					 filename;
	STR					 name;
	int					 function;
	BOOL				 started;
	STR					 initialsearch;
};

struct viewhilite
{
	struct viewhilite * next;
	int					x;
	int					y;
	int					x1;
	int					y1;
};

enum
{
	PEN_BACKGROUND,
	PEN_SHADOW,
	PEN_SHINE,
	PEN_TEXT,
	PEN_TEXTBACKGROUND,
	VIEWPEN_STATUSTEXT,
	VIEWPEN_STATUSBACKGROUND,

	VIEWPEN_LAST_COLOUR
};

static const struct NewWindow viewer_window_template
	= { 0,
		0,
		0,
		0,
		255,
		255,
		IDCMP_RAWKEY | IDCMP_VANILLAKEY | IDCMP_MOUSEBUTTONS | IDCMP_EXTENDEDMOUSE | IDCMP_GADGETUP | IDCMP_GADGETDOWN
			| IDCMP_MOUSEMOVE,
		0,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		0,
		0,
		0,
		0,
		CUSTOMSCREEN };

static struct MsgPort *		viewer_death_port;
static struct ViewMessage * async_viewers;

static void
collect_viewer_replies ( void )
{
	struct ViewMessage *  finished_viewer;
	struct ViewMessage ** link;

	if ( ! viewer_death_port )
	{
		return;
	}

	while ( ( finished_viewer = (struct ViewMessage *)IExec->GetMsg ( viewer_death_port ) ) )
	{
		for ( link = &async_viewers; *link != finished_viewer; link = &( *link )->next )
		{
		}

		*link = finished_viewer->next;
		IExec->FreeVec ( finished_viewer );
	}
}

void
close_viewers ( void )
{
	struct ViewMessage * viewer;

	collect_viewer_replies ();

	if ( ! viewer_death_port )
	{
		return;
	}

	IExec->Forbid ();

	for ( viewer = async_viewers; viewer; viewer = viewer->next )
	{
		if ( viewer->task )
		{
			IExec->Signal ( viewer->task, SIGBREAKF_CTRL_C );
		}
	}

	IExec->Permit ();

	while ( async_viewers )
	{
		IExec->WaitPort ( viewer_death_port );
		collect_viewer_replies ();
	}

	IExec->FreeSysObject ( ASOT_PORT, viewer_death_port );
	viewer_death_port = NULL;
}

int
viewfile ( STR filename, STR name, int function, STR initialsearch, int wait, int noftype )
{
	struct ViewMessage * view_message;
	struct MsgPort *	 reply_port;
	struct Process *	 process;

	int	   filetype_function;
	size_t filename_size;
	size_t search_size;
	size_t name_size;
	int	   ret;

	if ( ! noftype )
	{
		filetype_function = FTFUNC_READ;

		if ( function == FUNC_HEXREAD )
		{
			filetype_function = FTFUNC_HEXREAD;
		}
		else if ( function == FUNC_ANSIREAD )
		{
			filetype_function = FTFUNC_ANSIREAD;
		}

		if ( checkfiletypefunc ( filename, filetype_function ) )
		{
			return ( 1 );
		}
	}

	collect_viewer_replies ();
	filename_size = strlen ( filename ) + 1;
	name_size	  = strlen ( name ) + 1;
	search_size	  = initialsearch ? strlen ( initialsearch ) + 1 : 0;
	view_message  = doAllocVec ( sizeof ( *view_message ) + filename_size + name_size + search_size, MEMF_SHARED | MEMF_CLEAR );

	if ( ! view_message )
	{
		return ( -4 );
	}

	view_message->filename = (STR)( view_message + 1 );
	view_message->name	   = view_message->filename + filename_size;
	memcpy ( view_message->filename, filename, filename_size );
	memcpy ( view_message->name, name, name_size );

	if ( initialsearch )
	{
		view_message->initialsearch = view_message->name + name_size;
		memcpy ( view_message->initialsearch, initialsearch, search_size );
	}

	view_message->function = function;

	if ( wait )
	{
		reply_port = IExec->AllocSysObjectTags ( ASOT_PORT, TAG_END );
	}
	else
	{
		if ( ! viewer_death_port )
		{
			viewer_death_port = IExec->AllocSysObjectTags ( ASOT_PORT, TAG_END );
		}

		reply_port = viewer_death_port;
	}

	if ( ! reply_port )
	{
		IExec->FreeVec ( view_message );

		return ( -4 );
	}

	view_message->death.dm_Msg.mn_Length	= sizeof ( view_message->death );
	view_message->death.dm_Msg.mn_ReplyPort = reply_port;

	IExec->Forbid ();
	process = IDOS->CreateNewProcTags ( NP_Name, "dopus_view", NP_Entry, &view_file_process, NP_EntryData, view_message,
										NP_StackSize, 65356, NP_NotifyOnDeathMessage, &view_message->death, NP_Child, TRUE,
										TAG_END );

	if ( ( process ) && ( ! wait ) )
	{
		if ( ! view_message->started )
		{
			view_message->task = &process->pr_Task;
		}

		view_message->next = async_viewers;
		async_viewers	   = view_message;
	}

	IExec->Permit ();
	ret = process ? 0 : -4;

	if ( wait )
	{
		if ( process )
		{
			IExec->WaitPort ( reply_port );
			IExec->GetMsg ( reply_port );
			ret = view_message->death.dm_ReturnCode;

			if ( ret == -2 )
			{
				IDOS->SetIoErr ( view_message->death.dm_Result2 );
			}
		}

		IExec->FreeSysObject ( ASOT_PORT, reply_port );
	}

	if ( ( wait ) || ( ! process ) )
	{
		IExec->FreeVec ( view_message );
	}

	return ( ret );
}

S32
view_file_process ( char * argStr UNUSED, S32 argLen UNUSED, struct ExecBase * sysbase UNUSED )
{
	struct ConUnit *	 view_console_unit;
	struct ViewMessage * view_msg;
	struct MsgPort *	 view_port;
	struct ExamineData * data;
	struct ViewData *	 vdata;

	char portname[PN_SIZE];
	char titlebuf[300];
	int	 function;
	char buf[60];
	int	 retcode;
	S32	 error;
	S64	 size;
	int	 a;

	view_console_unit = NULL;
	view_port		  = NULL;
	view_msg		  = (struct ViewMessage *)IDOS->GetEntryData ();
	IExec->Forbid ();
	view_msg->started = TRUE;
	view_msg->task	  = IExec->FindTask ( NULL );
	IExec->Permit ();
	function = view_msg->function;
	retcode	 = -4;
	error	 = 0;

	IExec->Forbid ();

	for ( a = 0; a <= 9999; a++ )
	{
		snprintf ( portname, sizeof ( portname ), "%.*s_VIEW%d", PN_SIZE - 10, str_arexx_portname, a );

		if ( ! IExec->FindPort ( portname ) )
		{
			view_port = IExec->AllocSysObjectTags ( ASOT_PORT, ASOPORT_Name, portname, ASOPORT_CopyName, TRUE, ASOPORT_Public,
													TRUE, TAG_END );
			break;
		}
	}

	IExec->Permit ();

	if ( ! view_port )
	{
		goto cleanup_message;
	}

	data = IDOS->ExamineObjectTags ( EX_StringName, view_msg->filename, TAG_END );

	if ( ! data )
	{
		error	= IDOS->IoErr ();
		retcode = -2;
		goto cleanup_port;
	}

	size = data->FileSize;
	IDOS->FreeDosObject ( DOS_EXAMINEDATA, data );

	if ( ( size <= 0 ) || ( size > INT32_MAX - 16 ) )
	{
		retcode = -3;
		goto cleanup_port;
	}

	vdata = doAllocVec ( sizeof ( *vdata ), MEMF_SHARED | MEMF_CLEAR );

	if ( ! vdata )
	{
		goto cleanup_port;
	}

	strlcpy ( vdata->view_port_name, portname, sizeof ( vdata->view_port_name ) );
	vdata->view_port	  = view_port;
	vdata->view_file_size = size;
	vdata->view_file_name = view_msg->name;
	vdata->view_path_name = view_msg->filename;
	vdata->view_tab_size  = config->tabsize > 0 ? config->tabsize : 1;
	vdata->view_flags	  = config->viewbits;

	view_clearsearch ( vdata );
	vdata->view_search_flags = search_flags;

	retcode = view_setupdisplay ( vdata );

	if ( retcode )
	{
		goto cleanup_display;
	}

	snprintf ( titlebuf, sizeof ( titlebuf ), "%s - \"%s\"", globstring[STR_FILE], vdata->view_path_name );

	if ( vdata->view_flags & VIEWBITS_INWINDOW )
	{
		IIntuition->SetWindowTitles ( vdata->view_window, titlebuf, "Directory Opus Reader" );
	}
	else
	{
		IIntuition->SetWindowTitles ( vdata->view_window, (STR)~0, titlebuf );
	}

	IIntuition->ActivateWindow ( vdata->view_window );

	vdata->view_char_width		= ( vdata->view_display_right - vdata->view_display_left + 1 ) / vdata->view_font->tf_XSize;
	vdata->view_max_line_length = vdata->view_char_width + 1;

	view_status_text ( vdata, globstring[STR_READING_FILE] );

	retcode = view_loadfile ( vdata );

	if ( retcode <= 0 )
	{
		if ( retcode == -2 )
		{
			error = IDOS->IoErr ();
		}

		goto cleanup_display;
	}

	view_status_text ( vdata, globstring[STR_COUNTING_LINES] );

	if ( function == FUNC_SMARTREAD )
	{
		vdata->view_line_count = smartcountlines ( vdata );

		if ( vdata->view_line_count == -1 )
		{
			function = FUNC_HEXREAD;
		}
		else if ( vdata->view_line_count == -2 )
		{
			function = FUNC_ANSIREAD;
		}
	}

	if ( function == FUNC_HEXREAD )
	{
		vdata->view_display_as_hex	= TRUE;
		vdata->view_max_line_length = 16;
		vdata->view_char_width		= vdata->view_char_width > 62 ? 62 : vdata->view_char_width;
		vdata->view_line_count		= ( vdata->view_file_size + 15 ) / 16;
	}
	else if ( function == FUNC_ANSIREAD )
	{
		vdata->view_line_count = ansicountlines ( vdata );
	}
	else if ( function != FUNC_SMARTREAD )
	{
		vdata->view_line_count = countlines ( vdata );
	}

	if ( vdata->view_line_count < 0 )
	{
		retcode = -4;
		goto cleanup_display;
	}

	vdata->view_last_line = vdata->view_line_count - vdata->view_lines_per_screen;

	if ( vdata->view_last_line < 0 )
	{
		vdata->view_last_line = 0;
	}

	if ( vdata->view_flags & VIEWBITS_TEXTBORDERS )
	{
		IGadTools->GT_SetGadgetAttrs ( vdata->view_gadget_lookup[VIEW_LINECOUNT], vdata->view_window, NULL, GTNM_Number,
									   vdata->view_line_count, TAG_END );
		view_update_status ( vdata );
		view_status_text ( vdata, vdata->view_file_name );
	}

	if ( function == FUNC_ANSIREAD )
	{
		vdata->view_ansiread_window = IIntuition->OpenWindowTags (
			NULL, WA_Left, vdata->view_window->LeftEdge, WA_Top, vdata->view_window->TopEdge, WA_Width,
			vdata->view_char_width * vdata->view_font->tf_XSize, WA_Height, vdata->view_font->tf_YSize * 6, WA_Flags,
			WFLG_SMART_REFRESH | WFLG_BORDERLESS | WFLG_BACKDROP, WA_CustomScreen, (Tag)vdata->view_screen, WA_AutoAdjust, TRUE,
			TAG_END );

		if ( vdata->view_ansiread_window )
		{
			IIntuition->WindowToBack ( vdata->view_ansiread_window );
			IGraphics->SetFont ( vdata->view_ansiread_window->RPort, vdata->view_font );
			vdata->view_console_request.io_Message.mn_Length = sizeof ( vdata->view_console_request );
			vdata->view_console_request.io_Data				 = vdata->view_ansiread_window;
			vdata->view_console_request.io_Length			 = sizeof ( struct Window );

			if ( ! IExec->OpenDevice ( "console.device", CONU_STANDARD, (struct IORequest *)&vdata->view_console_request, 0 ) )
			{
				vdata->view_display_as_ansi = TRUE;
				view_console_unit			= (struct ConUnit *)vdata->view_console_request.io_Unit;

				for ( a = 0; a < MAXTABS - 1; a++ )
				{
					view_console_unit->cu_TabStops[a] = a * vdata->view_tab_size;
				}

				view_console_unit->cu_TabStops[MAXTABS - 1] = 0xffff;
				snprintf ( buf, sizeof ( buf ), "\x9b\x30\x20\x70\x9b%d\x75\x9b%d\x74", vdata->view_max_line_length + 1,
						   vdata->view_lines_per_screen );
				view_print ( vdata, buf, 1, strlen ( buf ) );
				vdata->view_max_line_length = 255;
			}
			else
			{
				IIntuition->CloseWindow ( vdata->view_ansiread_window );
				vdata->view_ansiread_window = NULL;
			}
		}
	}

	vdata->view_scroll_width = vdata->view_char_width * vdata->view_font->tf_XSize;

	view_displayall ( vdata );
	view_unbusy ( vdata );

	if ( view_msg->initialsearch )
	{
		strlcpy ( vdata->view_search_string, view_msg->initialsearch, sizeof ( vdata->view_search_string ) );
		view_search ( vdata, 1 );
	}

	retcode = view_idcmp ( vdata );

cleanup_display:
	if ( vdata->view_text_buffer )
	{
		IExec->FreeVec ( vdata->view_text_buffer );
	}

	if ( view_console_unit )
	{
		IExec->CloseDevice ( (struct IORequest *)&vdata->view_console_request );
	}

	if ( vdata->view_ansiread_window )
	{
		IIntuition->CloseWindow ( vdata->view_ansiread_window );
	}

	view_clearhilite ( vdata, 0 );
	cleanupviewfile ( vdata );
	IExec->FreeVec ( vdata );

cleanup_port:
	IExec->FreeSysObject ( ASOT_PORT, view_port );

cleanup_message:
	IExec->Forbid ();
	view_msg->task = NULL;
	IExec->Permit ();

	if ( retcode == -2 )
	{
		IDOS->SetIoErr ( error );
	}

	return ( retcode );
}

static void
cleanupviewfile ( struct ViewData * vdata )
{
	if ( vdata->view_window )
	{
		if ( vdata->view_flags & VIEWBITS_INWINDOW )
		{
			config->viewtext_topleftx = vdata->view_window->LeftEdge;
			config->viewtext_toplefty = vdata->view_window->TopEdge;
		}

		IIntuition->CloseWindow ( vdata->view_window );
	}

	if ( vdata->view_gadgets )
	{
		IGadTools->FreeGadgets ( vdata->view_gadgets );
	}

	if ( vdata->view_GTvi )
	{
		IGadTools->FreeVisualInfo ( vdata->view_GTvi );
	}

	if ( vdata->view_owns_screen )
	{
		IIntuition->CloseScreen ( vdata->view_screen );
	}

	if ( vdata->view_font )
	{
		IGraphics->CloseFont ( vdata->view_font );
	}
}

int
view_loadfile ( struct ViewData * vdata )
{
	struct IntuiMessage * message;

	S32	 received;
	BOOL stopped;
	BPTR input;
	S32	 chunk;
	S32	 error;
	S32	 done;

	input = IDOS->Open ( vdata->view_path_name, MODE_OLDFILE );

	if ( ! input )
	{
		return ( -2 );
	}

	vdata->view_text_buffer = doAllocVec ( vdata->view_file_size, MEMF_SHARED | MEMF_CLEAR );

	if ( ! vdata->view_text_buffer )
	{
		IDOS->Close ( input );

		return ( -4 );
	}

	done	 = 0;
	received = 0;
	stopped	 = FALSE;

	while ( ( done < vdata->view_file_size ) && ( ! stopped ) )
	{
		chunk = vdata->view_file_size - done;

		if ( chunk > 64 * 1024 )
		{
			chunk = 64 * 1024;
		}

		received = IDOS->Read ( input, vdata->view_text_buffer + done, chunk );

		if ( received <= 0 )
		{
			break;
		}

		done += received;
		stopped = ( IExec->SetSignal ( 0, 0 ) & SIGBREAKF_CTRL_C ) != 0;

		while ( ( message = IGadTools->GT_GetIMsg ( vdata->view_window->UserPort ) ) )
		{
			if ( message->Class == IDCMP_REFRESHWINDOW )
			{
				IGadTools->GT_BeginRefresh ( vdata->view_window );
				IGadTools->GT_EndRefresh ( vdata->view_window, TRUE );
			}
			else if ( ( message->Class == IDCMP_CLOSEWINDOW )
					  || ( ( message->Class == IDCMP_MOUSEBUTTONS ) && ( message->Code == IECODE_RBUTTON ) ) )
			{
				stopped = TRUE;
			}

			IGadTools->GT_ReplyIMsg ( message );
		}
	}

	error = received < 0 ? IDOS->IoErr () : 0;
	IDOS->Close ( input );
	vdata->view_file_size = done;

	if ( received < 0 )
	{
		IDOS->SetIoErr ( error );

		return ( -2 );
	}

	if ( stopped )
	{
		return ( -1 );
	}

	if ( ! done )
	{
		return ( -3 );
	}

	view_busy ( vdata );

	return ( 1 );
}

static S32
view_next_row ( struct ViewData * vdata, S32 start )
{
	const char * newline;

	if ( start >= vdata->view_file_size )
	{
		return ( vdata->view_file_size );
	}

	newline = memchr ( vdata->view_text_buffer + start, '\n', vdata->view_file_size - start );

	return ( newline ? newline - vdata->view_text_buffer + 1 : vdata->view_file_size );
}

static S32
view_previous_row ( struct ViewData * vdata, S32 start )
{
	S32 offset;

	if ( start <= 1 )
	{
		return ( 0 );
	}

	for ( offset = start - 2; offset >= 0; offset-- )
	{
		if ( vdata->view_text_buffer[offset] == '\n' )
		{
			break;
		}
	}

	return ( offset + 1 );
}

static void
view_jump_to_line ( struct ViewData * vdata, S32 line )
{
	S32 position;
	S32 current;

	if ( line < 0 )
	{
		line = 0;
	}
	else if ( line > vdata->view_last_line )
	{
		line = vdata->view_last_line;
	}

	if ( line == vdata->view_text_offset )
	{
		return;
	}

	if ( ! vdata->view_display_as_hex )
	{
		current	 = vdata->view_text_offset;
		position = vdata->view_top_buffer_pos;

		if ( line < current - line )
		{
			current	 = 0;
			position = 0;
		}
		else if ( vdata->view_line_count - line < line - current )
		{
			current	 = vdata->view_line_count;
			position = vdata->view_file_size;
		}

		while ( current < line )
		{
			position = view_next_row ( vdata, position );
			current++;
		}

		while ( current > line )
		{
			position = view_previous_row ( vdata, position );
			current--;
		}

		vdata->view_top_buffer_pos = position;
	}

	vdata->view_text_offset = line;
	view_displayall ( vdata );
}

int
view_idcmp ( struct ViewData * vdata )
{
	struct IntuiWheelData * wheel;
	struct IntuiMessage *	msg;

	BOOL  scroller_active;
	short scroll_pos[7];
	short scroll_speed;
	U16	  gadgetid;
	char  buf[60];
	S32	  wheel_y;
	long  number;
	int	  retcode;
	U32	  iclass;
	char  *end;
	U16	  code;
	U16	  qual;
	U32	  sigs;
	S32	  quit;
	int	  a;
	int	  b;

	retcode = 1;
	sigs = 0;
	quit = FALSE;
	scroller_active = FALSE;

	for ( a = 0; a < 7; a++ )
	{
		scroll_pos[a] = ( vdata->view_window->Height / 8 ) * ( a + 1 );
	}

	while ( ! quit )
	{
		if ( IExec->SetSignal ( 0, 0 ) & SIGBREAKF_CTRL_C )
		{
			break;
		}

		while ( ( msg = IGadTools->GT_GetIMsg ( vdata->view_window->UserPort ) ) )
		{
			iclass	 = msg->Class;
			code	 = msg->Code;
			qual	 = msg->Qualifier;
			gadgetid = 0;
			wheel_y	 = 0;

			if ( ( iclass == IDCMP_EXTENDEDMOUSE ) && ( code & IMSGCODE_INTUIWHEELDATA ) )
			{
				wheel = msg->IAddress;

				if ( wheel )
				{
					wheel_y = wheel->WheelY;
				}
			}
			else if ( ( ( iclass == IDCMP_GADGETDOWN ) || ( iclass == IDCMP_GADGETUP ) ) && ( msg->IAddress ) )
			{
				gadgetid = ( (struct Gadget *)msg->IAddress )->GadgetID;
			}

			IGadTools->GT_ReplyIMsg ( msg );

			switch ( iclass )
			{
				case IDCMP_REFRESHWINDOW:
					IGadTools->GT_BeginRefresh ( vdata->view_window );
					IGadTools->GT_EndRefresh ( vdata->view_window, TRUE );
					break;
				case IDCMP_CLOSEWINDOW:
					retcode = -1;
					quit	= TRUE;
					break;

				case IDCMP_MOUSEMOVE:
				{
					if ( scroller_active )
					{
						view_fix_scroll_gadget ( vdata );
					}
					break;
				}

				case IDCMP_EXTENDEDMOUSE:
				{
					if ( wheel_y < 0 )
					{
						view_lineup ( vdata );
					}
					else if ( wheel_y > 0 )
					{
						view_linedown ( vdata );
					}

					break;
				}

				case IDCMP_MOUSEBUTTONS:
					if ( code == SELECTDOWN )
					{
						view_togglescroll ( vdata );
					}
					else if ( code == MENUDOWN )
					{
						retcode = -1;
						quit	= TRUE;
					}
					break;

				case IDCMP_GADGETDOWN:
					if ( vdata->view_scroll )
					{
						view_togglescroll ( vdata );
						break;
					}
					switch ( gadgetid )
					{
						case VIEW_SCROLLGADGET:
						{
							scroller_active = TRUE;
							view_fix_scroll_gadget ( vdata );
							break;
						}
					}
					break;
				case IDCMP_GADGETUP:
					scroller_active = FALSE;

					if ( vdata->view_scroll )
					{
						view_togglescroll ( vdata );
						break;
					}
				testgad:
					switch ( gadgetid )
					{
						case VIEW_SCROLLGADGET:
							view_fix_scroll_gadget ( vdata );
							break;
						case VIEW_PAGEUP:
							view_pageup ( vdata );
							break;
						case VIEW_PAGEDOWN:
							view_pagedown ( vdata );
							break;
						case VIEW_GOTOP:
							view_gotop ( vdata );
							break;
						case VIEW_GOBOTTOM:
							view_gobottom ( vdata );
							break;
						case VIEW_SEARCH:
							view_search ( vdata, 1 );
							break;
						case VIEW_QUIT:
							quit = TRUE;
							break;
						case VIEW_PRINT:
							view_checkprint ( vdata, 0 );
							break;
						case VIEW_JUMPTOLINE:
						case VIEW_JUMPTOPERCENT:
						{
							view_busy ( vdata );
							buf[0] = 0;

							if ( gadgetid == VIEW_JUMPTOLINE )
							{
								a = 12;
								b = STR_JUMP_TO_LINE;
							}
							else
							{
								a = 5;
								b = STR_JUMP_TO_PERCENTAGE;
							}

							if ( view_whatsit ( vdata, globstring[b], a, buf ) )
							{
								number = strtol ( buf, &end, 10 );

								if ( end != buf )
								{
									if ( number < 0 )
									{
										number = 0;
									}

									if ( gadgetid == VIEW_JUMPTOPERCENT )
									{
										if ( number > 100 )
										{
											number = 100;
										}

										number = (S64)number * vdata->view_last_line / 100;
									}

									view_jump_to_line ( vdata, number );
								}
							}

							view_unbusy ( vdata );
							break;
						}
					}
					break;
				case IDCMP_VANILLAKEY:
					code = toupper ( code );
					if ( strchr ( globstring[STR_VIEW_BUTTONS], code ) )
					{
						switch ( (U32)strchr ( globstring[STR_VIEW_BUTTONS], code ) - (U32)globstring[STR_VIEW_BUTTONS] )
						{
							case 0:
								view_pageup ( vdata );
								break;
							case 1:
								view_pagedown ( vdata );
								break;
							case 2:
								view_gotop ( vdata );
								break;
							case 3:
								view_gobottom ( vdata );
								break;
							case 4:
								view_search ( vdata, 1 );
								break;
							case 5:
								view_checkprint ( vdata, 0 );
								break;
							case 6:
								quit = TRUE;
								break;
						}
					}
					else
					{
						switch ( code )
						{
							case 0x08: // BackSpace
								view_pageup ( vdata );
								break;
							case ' ': // Space
								view_pagedown ( vdata );
								break;
							case '/':
								view_search ( vdata, 1 );
								break;
							case 0x1B: // ESC
							{
								retcode = -1;
							}

							/* fall through */
							case 'X':
								quit = TRUE;
								break;
							case 'J':
								gadgetid = VIEW_JUMPTOLINE;
								goto testgad;
							case 'N':
								view_search ( vdata, 0 );
								break;
							case 'C':
								view_checkprint ( vdata, 1 );
								break;
							default:
								if ( qual & IEQUALIFIER_NUMERICPAD )
								{
									switch ( code )
									{
										case '1': // End
											view_gobottom ( vdata );
											break;
										case '7': // Home
											view_gotop ( vdata );
											break;
										case '9': // PageUp
											view_pageup ( vdata );
											break;
										case '3': // PageDown
											view_pagedown ( vdata );
											break;
										case '8': // CrsrUp
											if ( vdata->view_line_count <= vdata->view_lines_per_screen )
											{
												break;
											}

											{
												if ( qual & ( IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT ) )
												{
													view_pageup ( vdata );
												}
												else if ( qual & IEQUALIFIER_CONTROL )
												{
													view_gotop ( vdata );
												}
												else
												{
													view_lineup ( vdata );
												}
											}
											break;
										case '2': // CrsrDown
											if ( vdata->view_line_count <= vdata->view_lines_per_screen )
											{
												break;
											}

											{
												if ( qual & ( IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT ) )
												{
													view_pagedown ( vdata );
												}
												else if ( qual & IEQUALIFIER_CONTROL )
												{
													view_gobottom ( vdata );
												}
												else
												{
													view_linedown ( vdata );
												}
											}
											break;
									}
								}

								break;
						}
					}

					break;
				case IDCMP_RAWKEY:
					if ( vdata->view_scroll && code != 0x40 )
					{
						view_togglescroll ( vdata );
						break;
					}
					switch ( code )
					{

						case RAWKEY_PAGEUP:
							view_pageup ( vdata );
							break;
						case RAWKEY_PAGEDOWN:
							view_pagedown ( vdata );
							break;
						case RAWKEY_HOME:
							view_gotop ( vdata );
							break;
						case RAWKEY_END:
							view_gobottom ( vdata );
							break;
						case RAWKEY_CRSRUP:
							if ( vdata->view_line_count <= vdata->view_lines_per_screen )
							{
								break;
							}

							{
								if ( qual & ( IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT ) )
								{
									view_pageup ( vdata );
								}
								else if ( qual & IEQUALIFIER_CONTROL )
								{
									view_gotop ( vdata );
								}
								else
								{
									view_lineup ( vdata );
								}
							}
							break;
						case RAWKEY_CRSRDOWN:
							if ( vdata->view_line_count <= vdata->view_lines_per_screen )
							{
								break;
							}

							{
								if ( qual & ( IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT ) )
								{
									view_pagedown ( vdata );
								}
								else if ( qual & IEQUALIFIER_CONTROL )
								{
									view_gobottom ( vdata );
								}
								else
								{
									view_linedown ( vdata );
								}
							}
							break;
					}
					break;
			}
		}
		if ( ( (struct IntuitionBase *)( IIntuition->Data.LibBase ) )->ActiveWindow == vdata->view_window && vdata->view_scroll )
		{
			a = vdata->view_window->MouseY;
			if ( a < scroll_pos[3] )
			{
				if ( a < scroll_pos[0] )
				{
					scroll_speed = 1;
				}
				else if ( a < scroll_pos[1] )
				{
					scroll_speed = vdata->view_font->tf_YSize / 4;
				}
				else if ( a < scroll_pos[2] )
				{
					scroll_speed = vdata->view_font->tf_YSize / 2;
				}
				else if ( a < scroll_pos[3] - 10 )
				{
					scroll_speed = vdata->view_font->tf_YSize;
				}
				else
				{
					scroll_speed = 0;
				}

				if ( scroll_speed > 0 && vdata->view_line_count > vdata->view_lines_per_screen )
				{
					--vdata->view_text_offset;
					if ( vdata->view_text_offset < 0 )
					{
						vdata->view_text_offset = 0;
						view_togglescroll ( vdata );
					}
					else
					{
						if ( vdata->view_scroll_dir == 1 )
						{
							view_display ( vdata, scroll_speed, 1 );
						}
						else
						{
							view_display ( vdata, scroll_speed, 0 );
						}
					}
					vdata->view_scroll_dir = -1;
				}
			}
			else
			{
				if ( a > scroll_pos[6] )
				{
					scroll_speed = 1;
				}
				else if ( a > scroll_pos[5] )
				{
					scroll_speed = vdata->view_font->tf_YSize / 4;
				}
				else if ( a > scroll_pos[4] )
				{
					scroll_speed = vdata->view_font->tf_YSize / 2;
				}
				else if ( a > scroll_pos[3] + 10 )
				{
					scroll_speed = vdata->view_font->tf_YSize;
				}
				else
				{
					scroll_speed = 0;
				}

				if ( scroll_speed > 0 && vdata->view_line_count > vdata->view_lines_per_screen )
				{
					++vdata->view_text_offset;
					vdata->view_scroll_dir = 1;
					if ( vdata->view_text_offset > vdata->view_last_line )
					{
						vdata->view_text_offset = vdata->view_last_line;
						view_togglescroll ( vdata );
					}
					else
					{
						view_display ( vdata, scroll_speed, 0 );
					}
				}
			}
			continue;
		}
		sigs = IExec->Wait ( ( 1 << vdata->view_window->UserPort->mp_SigBit ) | SIGBREAKF_CTRL_C );

		if ( sigs & SIGBREAKF_CTRL_C )
		{
			quit = TRUE;
		}
	}
	return retcode;
}

int
view_setupdisplay ( struct ViewData * vdata )
{
	struct Screen *	  public_screen;
	struct NewWindow  viewwin;
	struct TextFont * font;
	struct NewGadget  ng;
	struct Gadget *	  g;

	U32 viewGTags[] = {
		GTSC_Arrows,
		12,
		PGA_Freedom,
		LORIENT_VERT,
		GA_RelVerify,
		TRUE,
		GA_Immediate,
		TRUE,
		TAG_DONE,
		GTNM_FrontPen,
		0,
		GTNM_BackPen,
		0,
		GTNM_Justification,
		GTJ_RIGHT,
		GTNM_Format,
		( U32 ) "%3ld%%",
		TAG_DONE,
		GTNM_FrontPen,
		0,
		GTNM_BackPen,
		0,
		GTNM_Justification,
		GTJ_RIGHT,
		TAG_DONE,
		GTNM_FrontPen,
		0,
		GTNM_BackPen,
		0,
		GTNM_Format,
		( U32 ) " - %ld",
		TAG_DONE,
		GTNM_FrontPen,
		0,
		GTNM_BackPen,
		0,
		GTNM_Format,
		( U32 ) " / %ld",
		TAG_DONE,
		GTTX_FrontPen,
		0,
		GTTX_BackPen,
		0,
		GTTX_Clipped,
		TRUE,
		TAG_DONE,
	};
	U16 zoom[4];
	int width;
	int fontx;
	int tc;
	int a;

	viewwin		  = viewer_window_template;
	public_screen = NULL;
	memset ( &ng, 0, sizeof ( ng ) );
	tc = 0;

	vdata->view_colour_table[PEN_BACKGROUND]		   = 0;
	vdata->view_colour_table[PEN_SHADOW]			   = config->gadgetbotcol;
	vdata->view_colour_table[PEN_SHINE]				   = config->gadgettopcol;
	vdata->view_colour_table[PEN_TEXT]				   = 1;
	vdata->view_colour_table[PEN_TEXTBACKGROUND]	   = 0;
	vdata->view_colour_table[VIEWPEN_STATUSTEXT]	   = config->statusfg;
	vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND] = config->statusbg;
	vdata->view_colour_table[VIEWPEN_LAST_COLOUR]	   = -1;

	viewwin.BlockPen = vdata->view_colour_table[PEN_SHINE];

	vdata->view_vis_info.vi_fg	   = vdata->view_colour_table[VIEWPEN_STATUSTEXT];
	vdata->view_vis_info.vi_bg	   = vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND];
	vdata->view_vis_info.vi_shine  = vdata->view_colour_table[PEN_SHINE];
	vdata->view_vis_info.vi_shadow = vdata->view_colour_table[PEN_SHADOW];

	vdata->view_vis_info.vi_stringcol[0]	   = vdata->view_colour_table[PEN_TEXT];
	vdata->view_vis_info.vi_stringcol[1]	   = vdata->view_colour_table[PEN_TEXTBACKGROUND];
	vdata->view_vis_info.vi_activestringcol[0] = vdata->view_colour_table[PEN_TEXT];
	vdata->view_vis_info.vi_activestringcol[1] = vdata->view_colour_table[PEN_TEXTBACKGROUND];

	if ( vdata->view_flags & VIEWBITS_INWINDOW )
	{
		viewwin.LeftEdge = config->viewtext_topleftx < 0 ? 0 : config->viewtext_topleftx;
		viewwin.TopEdge	 = config->viewtext_toplefty < 0 ? 0 : config->viewtext_toplefty;

		if ( Window )
		{
			viewwin.Screen = Window->WScreen;
		}
		else
		{
			public_screen  = IIntuition->LockPubScreen ( NULL );
			viewwin.Screen = public_screen;
		}

		if ( ! viewwin.Screen )
		{
			return ( -4 );
		}

		viewwin.Width  = config->viewtext_width;
		viewwin.Height = config->viewtext_height;

		if ( viewwin.Width <= 0 )
		{
			viewwin.Width += viewwin.Screen->Width;
		}

		if ( viewwin.Height <= 0 )
		{
			viewwin.Height += viewwin.Screen->Height;
		}

		if ( viewwin.Width < 50 )
		{
			viewwin.Width = 50;
		}

		if ( viewwin.Height < 50 )
		{
			viewwin.Height = 50;
		}

		viewwin.Flags = WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_RMBTRAP;
		viewwin.IDCMPFlags |= IDCMP_CLOSEWINDOW;
	}
	else
	{
		public_screen = IIntuition->LockPubScreen ( NULL );

		if ( ! public_screen )
		{
			return ( -4 );
		}

		vdata->view_screen = IIntuition->OpenScreenTags (
			NULL, SA_Type, CUSTOMSCREEN, SA_DisplayID, IGraphics->GetVPModeID ( &public_screen->ViewPort ), SA_Depth, 32,
			SA_Title, globstring[STR_TEXT_VIEWER_TITLE], SA_Pens, -1, SA_SharePens, TRUE, TAG_END );
		IIntuition->UnlockPubScreen ( NULL, public_screen );
		public_screen = NULL;

		if ( ! vdata->view_screen )
		{
			return ( -4 );
		}

		vdata->view_owns_screen = TRUE;
		viewwin.Screen			= vdata->view_screen;
		viewwin.TopEdge			= vdata->view_screen->BarHeight + 1;
		viewwin.Width			= vdata->view_screen->Width;
		viewwin.Height			= vdata->view_screen->Height - viewwin.TopEdge;
		viewwin.Flags			= WFLG_BORDERLESS | WFLG_RMBTRAP;
	}

	if ( vdata->view_flags & VIEWBITS_TEXTBORDERS )
	{
		viewwin.IDCMPFlags |= ARROWIDCMP | SCROLLERIDCMP | NUMBERIDCMP | TEXTIDCMP;
	}

	zoom[0]			   = (U16)~0;
	zoom[1]			   = (U16)~0;
	zoom[2]			   = viewwin.Width;
	zoom[3]			   = viewwin.Height;
	vdata->view_window = IIntuition->OpenWindowTags (
		&viewwin, WA_AutoAdjust, TRUE, ( vdata->view_flags & VIEWBITS_INWINDOW ) ? WA_Zoom : TAG_IGNORE, zoom, TAG_END );

	if ( public_screen )
	{
		IIntuition->UnlockPubScreen ( NULL, public_screen );
	}

	if ( ! vdata->view_window )
	{
		return ( -4 );
	}

	vdata->view_screen	 = vdata->view_window->WScreen;
	vdata->view_rastport = vdata->view_window->RPort;

	IExec->Forbid ();
	font = scr_font[FONT_TEXT] ? scr_font[FONT_TEXT] : vdata->view_rastport->Font;

	if ( font )
	{
		vdata->view_gadget_font.ta_Name	 = font->tf_Message.mn_Node.ln_Name;
		vdata->view_gadget_font.ta_YSize = font->tf_YSize;
		vdata->view_gadget_font.ta_Style = font->tf_Style;
		vdata->view_gadget_font.ta_Flags = font->tf_Flags;
		vdata->view_font				 = IGraphics->OpenFont ( &vdata->view_gadget_font );
	}

	IExec->Permit ();

	if ( ( ! vdata->view_font ) || ( ! vdata->view_font->tf_XSize ) || ( ! vdata->view_font->tf_YSize ) )
	{
		return ( -4 );
	}

	fontx							= vdata->view_font->tf_XSize;
	vdata->view_gadget_font.ta_Name = vdata->view_font->tf_Message.mn_Node.ln_Name;
	vdata->view_status_bar_ypos		= vdata->view_window->Height - ( vdata->view_font->tf_YSize + 1 );

	if ( vdata->view_flags & VIEWBITS_INWINDOW )
	{
		vdata->view_status_bar_ypos -= vdata->view_window->BorderBottom;

		vdata->view_display_left  = vdata->view_window->BorderLeft;
		vdata->view_display_top	  = vdata->view_window->BorderTop;
		vdata->view_display_right = -vdata->view_window->BorderRight;
	}

	width = vdata->view_window->Width;

	if ( vdata->view_flags & VIEWBITS_INWINDOW )
	{
		width -= vdata->view_window->BorderRight + vdata->view_window->BorderLeft;
	}

	if ( width <= fontx * ( 7 * 2 + 5 + 6 + 9 + 9 + 2 ) + 3 )
	{
		vdata->view_flags &= ~VIEWBITS_TEXTBORDERS;
	}

	if ( vdata->view_flags & VIEWBITS_TEXTBORDERS )
	{
		vdata->view_display_left += 2;
		vdata->view_display_top += 2;
		vdata->view_display_right += vdata->view_window->Width - 20;
		vdata->view_display_bottom = vdata->view_status_bar_ypos - 3;

		vdata->view_lines_per_screen = ( vdata->view_display_bottom - vdata->view_display_top ) / vdata->view_font->tf_YSize;
	}
	else
	{
		vdata->view_lines_per_screen = ( vdata->view_window->Height - vdata->view_display_top - 1 ) / vdata->view_font->tf_YSize;

		vdata->view_display_bottom = vdata->view_display_top + ( vdata->view_lines_per_screen * vdata->view_font->tf_YSize ) - 1;
		vdata->view_display_right += vdata->view_window->Width - 1;
	}

	if ( ( vdata->view_lines_per_screen <= 0 ) || ( vdata->view_display_right - vdata->view_display_left + 1 < fontx ) )
	{
		return ( -4 );
	}

	vdata->view_display_height = vdata->view_lines_per_screen * vdata->view_font->tf_YSize;

	IGraphics->SetFont ( vdata->view_rastport, vdata->view_font );

	IGraphics->SetAPen ( vdata->view_rastport, vdata->view_colour_table[PEN_TEXTBACKGROUND] );
	IGraphics->RectFill ( vdata->view_rastport, vdata->view_display_left, vdata->view_display_top, vdata->view_display_right,
						  vdata->view_display_bottom );

	if ( vdata->view_flags & VIEWBITS_TEXTBORDERS )
	{
		g				 = IGadTools->CreateContext ( &vdata->view_gadgets );
		vdata->view_GTvi = IGadTools->GetVisualInfoA ( vdata->view_screen, NULL );

		if ( ( ! g ) || ( ! vdata->view_GTvi ) )
		{
			return ( -4 );
		}

		/* text display border */
		IDOpus->Do3DBox ( vdata->view_rastport, vdata->view_display_left, vdata->view_display_top - 1,
						  ( vdata->view_display_right - vdata->view_display_left ) + 2,
						  vdata->view_display_bottom - vdata->view_display_top + 2, vdata->view_colour_table[PEN_SHINE],
						  vdata->view_colour_table[PEN_SHADOW] );
		/* status border */
		IDOpus->Do3DBox ( vdata->view_rastport, vdata->view_display_left, vdata->view_status_bar_ypos,
						  width - ( ( fontx * 7 * 2 ) + 4 ), vdata->view_font->tf_YSize, vdata->view_colour_table[PEN_SHINE],
						  vdata->view_colour_table[PEN_SHADOW] );
		/* status bar */
		IGraphics->SetAPen ( vdata->view_rastport, vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND] );
		IGraphics->RectFill ( vdata->view_rastport, vdata->view_display_left, vdata->view_status_bar_ypos,
							  vdata->view_window->Width
								  - ( ( vdata->view_flags & VIEWBITS_INWINDOW ) ? vdata->view_window->BorderRight : 0 )
								  - ( ( fontx * 7 * 2 ) + 3 ),
							  vdata->view_window->Height - 2
								  - ( ( vdata->view_flags & VIEWBITS_INWINDOW ) ? vdata->view_window->BorderBottom : 0 ) );

		if ( vdata->view_flags & VIEWBITS_INWINDOW )
		{
			width += vdata->view_window->BorderLeft;
		}

		ng.ng_VisualInfo = vdata->view_GTvi;
		ng.ng_TextAttr	 = &vdata->view_gadget_font;

		ng.ng_LeftEdge = vdata->view_display_right + 4;
		ng.ng_TopEdge  = vdata->view_display_top - 2;
		ng.ng_Height   = vdata->view_display_bottom - vdata->view_display_top + 4;
		ng.ng_Width	   = 16;
		ng.ng_GadgetID = VIEW_SCROLLGADGET;

		g = IGadTools->CreateGadgetA ( SCROLLER_KIND, g, &ng, (struct TagItem *)&viewGTags[tc] );

		if ( ! g )
		{
			return ( -4 );
		}
		vdata->view_gadget_lookup[VIEW_SCROLLGADGET] = g;

		while ( viewGTags[tc] )
		{
			tc += 2;
		}

		tc++;

		ng.ng_TopEdge  = vdata->view_status_bar_ypos - 1;
		ng.ng_Height   = vdata->view_font->tf_YSize + 2;
		ng.ng_Flags	   = PLACETEXT_IN;
		ng.ng_Width	   = fontx * 2;
		ng.ng_LeftEdge = width - ng.ng_Width;
		ng.ng_GadgetID = VIEW_QUIT;

		for ( a = 6; a >= 0; a-- )
		{
			vdata->view_button_labels[a][0] = globstring[STR_VIEW_BUTTONS][a];

			ng.ng_GadgetText = vdata->view_button_labels[a];

			g = IGadTools->CreateGadgetA ( BUTTON_KIND, g, &ng, NULL );

			if ( ! g )
			{
				return ( -4 );
			}
			vdata->view_gadget_lookup[VIEW_PAGEUP + a] = g;

			if ( a )
			{
				ng.ng_LeftEdge -= ng.ng_Width;
			}

			ng.ng_GadgetID--;
		}

		ng.ng_GadgetText = NULL;
		ng.ng_Flags		 = 0;

		ng.ng_Width = fontx * 5;
		ng.ng_LeftEdge -= ng.ng_Width;
		ng.ng_GadgetID = VIEW_JUMPTOPERCENT;

		g = IGadTools->CreateGadgetA ( GENERIC_KIND, g, &ng, NULL );

		if ( ! g )
		{
			return ( -4 );
		}
		vdata->view_gadget_lookup[VIEW_JUMPTOPERCENT] = g;
		g->Flags									  = GFLG_GADGHCOMP;
		g->Activation								  = GACT_RELVERIFY;
		g->GadgetType |= GTYP_BOOLGADGET;

		ng.ng_Width -= fontx;
		ng.ng_GadgetID = VIEW_JUMPTOPERCENTNUM;

		viewGTags[tc + 1] = vdata->view_colour_table[VIEWPEN_STATUSTEXT];
		viewGTags[tc + 3] = vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND];

		g = IGadTools->CreateGadgetA ( NUMBER_KIND, g, &ng, (struct TagItem *)&viewGTags[tc] );

		if ( ! g )
		{
			return ( -4 );
		}
		vdata->view_gadget_lookup[VIEW_JUMPTOPERCENTNUM] = g;

		while ( viewGTags[tc] )
		{
			tc += 2;
		}

		tc++;

		ng.ng_LeftEdge -= fontx * ( 6 + 9 + 9 + 2 );
		ng.ng_Width	   = fontx * ( 6 + 9 );
		ng.ng_GadgetID = VIEW_JUMPTOLINE;

		g = IGadTools->CreateGadgetA ( GENERIC_KIND, g, &ng, NULL );

		if ( ! g )
		{
			return ( -4 );
		}
		vdata->view_gadget_lookup[VIEW_JUMPTOLINE] = g;
		g->Flags								   = GFLG_GADGHCOMP;
		g->Activation							   = GACT_RELVERIFY;
		g->GadgetType |= GTYP_BOOLGADGET;

		ng.ng_Width	   = fontx * 6;
		ng.ng_GadgetID = VIEW_JUMPTOLINE1;

		for ( a = 0; a < 3; a++ )
		{
			viewGTags[tc + 1] = vdata->view_colour_table[VIEWPEN_STATUSTEXT];
			viewGTags[tc + 3] = vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND];

			g = IGadTools->CreateGadgetA ( NUMBER_KIND, g, &ng, (struct TagItem *)&viewGTags[tc] );

			if ( ! g )
			{
				return ( -4 );
			}
			vdata->view_gadget_lookup[a + VIEW_JUMPTOLINE1] = g;

			while ( viewGTags[tc] )
			{
				tc += 2;
			}

			tc++;

			ng.ng_LeftEdge += ng.ng_Width;

			if ( a == 0 )
			{
				ng.ng_Width = fontx * 9;
			}

			ng.ng_GadgetID++;
		}

		viewGTags[tc + 1] = vdata->view_colour_table[VIEWPEN_STATUSTEXT];
		viewGTags[tc + 3] = vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND];

		ng.ng_LeftEdge = 3;

		if ( vdata->view_flags & VIEWBITS_INWINDOW )
		{
			ng.ng_LeftEdge += vdata->view_window->BorderLeft;
		}

		ng.ng_Width	   = vdata->view_gadget_lookup[VIEW_JUMPTOLINE1]->LeftEdge - ng.ng_LeftEdge;
		ng.ng_GadgetID = VIEW_FILENAME;

		g = IGadTools->CreateGadgetA ( TEXT_KIND, g, &ng, (struct TagItem *)&viewGTags[tc] );

		if ( ! g )
		{
			return ( -4 );
		}
		vdata->view_gadget_lookup[VIEW_FILENAME] = g;

		IIntuition->AddGList ( vdata->view_window, vdata->view_gadgets, -1, -1, NULL );
		IIntuition->RefreshGList ( vdata->view_gadgets, vdata->view_window, NULL, -1 );
		IGadTools->GT_RefreshWindow ( vdata->view_window, NULL );
	}

	vdata->view_vis_info.vi_font	 = vdata->view_font;
	vdata->view_vis_info.vi_language = config->language;

	if ( vdata->view_vis_info.vi_flags & VISF_WINDOW )
	{
		vdata->view_vis_info.vi_screen = (struct Screen *)vdata->view_window;
	}
	else
	{
		vdata->view_vis_info.vi_screen = vdata->view_screen;
	}

	if ( config->generalscreenflags & SCR_GENERAL_REQDRAG )
	{
		vdata->view_vis_info.vi_flags |= VISF_BORDERS;
	}

	return ( 0 );
}

void
view_display ( struct ViewData * vdata, int scroll_speed, int w UNUSED )
{
	S32 direction;
	S32 offset;
	S32 pixels;
	S32 amount;
	S32 step;
	S32 row;

	if ( vdata->view_text_offset == vdata->view_old_offset )
	{
		return;
	}

	view_clearhilite ( vdata, 1 );
	view_clearsearch ( vdata );
	direction = vdata->view_text_offset < vdata->view_old_offset ? -1 : 1;
	row		  = direction < 0 ? 0 : vdata->view_lines_per_screen - 1;
	pixels	  = vdata->view_font->tf_YSize;
	step	  = pixels / scroll_speed;

	if ( step < 1 )
	{
		step = 1;
	}

	while ( pixels > 0 )
	{
		amount = pixels < step ? pixels : step;
		view_doscroll ( vdata, direction * amount, vdata->view_scroll_width );
		pixels -= amount;
	}

	if ( vdata->view_display_as_hex )
	{
		offset = ( vdata->view_text_offset + row ) * 16;

		if ( offset < vdata->view_file_size )
		{
			view_print ( vdata, vdata->view_text_buffer + offset, row, 16 );
		}
	}
	else
	{
		if ( direction < 0 )
		{
			vdata->view_top_buffer_pos	  = view_previous_row ( vdata, vdata->view_top_buffer_pos );
			vdata->view_bottom_buffer_pos = view_previous_row ( vdata, vdata->view_bottom_buffer_pos );
			offset						  = vdata->view_top_buffer_pos;
		}
		else
		{
			vdata->view_top_buffer_pos	  = view_next_row ( vdata, vdata->view_top_buffer_pos );
			vdata->view_bottom_buffer_pos = view_next_row ( vdata, vdata->view_bottom_buffer_pos );
			offset						  = vdata->view_bottom_buffer_pos;
		}

		if ( offset < vdata->view_file_size )
		{
			view_print ( vdata, vdata->view_text_buffer + offset, row, view_next_row ( vdata, offset ) - offset );
		}
	}

	vdata->view_old_offset = vdata->view_text_offset;
	view_update_status ( vdata );
}

void
view_displayall ( struct ViewData * vdata )
{
	S32 offset;
	S32 next;
	S32 row;

	IGraphics->SetAPen ( vdata->view_rastport, vdata->view_colour_table[PEN_TEXTBACKGROUND] );
	IGraphics->RectFill ( vdata->view_rastport, vdata->view_display_left, vdata->view_display_top, vdata->view_display_right,
						  vdata->view_status_bar_ypos - 3 );
	IGraphics->SetAPen ( vdata->view_rastport, vdata->view_colour_table[PEN_TEXT] );

	view_clearhilite ( vdata, 0 );
	view_clearsearch ( vdata );

	if ( vdata->view_display_as_hex )
	{
		offset = vdata->view_text_offset * 16;

		for ( row = 0; ( row < vdata->view_lines_per_screen ) && ( offset < vdata->view_file_size ); row++ )
		{
			view_print ( vdata, vdata->view_text_buffer + offset, row, 16 );
			offset += 16;
		}
	}
	else
	{
		offset						  = vdata->view_top_buffer_pos;
		vdata->view_bottom_buffer_pos = vdata->view_file_size;

		for ( row = 0; ( row < vdata->view_lines_per_screen ) && ( offset < vdata->view_file_size ); row++ )
		{
			next = view_next_row ( vdata, offset );
			view_print ( vdata, vdata->view_text_buffer + offset, row, next - offset );

			if ( row == vdata->view_lines_per_screen - 1 )
			{
				vdata->view_bottom_buffer_pos = offset;
			}

			offset = next;
		}
	}

	vdata->view_old_offset = vdata->view_text_offset;
	view_update_status ( vdata );
}

void
view_print ( struct ViewData * vdata, STR str, S32 y, int len )
{
	U8	textbuf[300];
	S32 tab_width;
	S32 column;
	S32 input;
	S32 count;
	S32 used;
	U8	ch;

	if ( len <= 0 )
	{
		return;
	}

	if ( vdata->view_display_as_ansi )
	{
		if ( str[len - 1] == '\n' )
		{
			--len;
		}

		vdata->view_console_request.io_Data	   = ( PTR ) "\f";
		vdata->view_console_request.io_Length  = 1;
		vdata->view_console_request.io_Command = CMD_WRITE;
		IExec->DoIO ( (struct IORequest *)&vdata->view_console_request );

		if ( len )
		{
			vdata->view_console_request.io_Data	   = (PTR)str;
			vdata->view_console_request.io_Length  = len;
			vdata->view_console_request.io_Command = CMD_WRITE;
			IExec->DoIO ( (struct IORequest *)&vdata->view_console_request );
		}

		if ( y >= 0 )
		{
			IGraphics->ClipBlit ( vdata->view_ansiread_window->RPort, 0, 0, vdata->view_rastport, vdata->view_display_left,
								  vdata->view_display_top + y * vdata->view_font->tf_YSize, vdata->view_ansiread_window->Width,
								  vdata->view_font->tf_YSize, 0xc0 );
		}

		return;
	}

	IGraphics->Move ( vdata->view_rastport, vdata->view_display_left,
					  vdata->view_display_top + y * vdata->view_font->tf_YSize + vdata->view_font->tf_Baseline );

	if ( vdata->view_display_as_hex )
	{
		view_makeuphex ( vdata, str, textbuf, vdata->view_text_offset + y, sizeof ( textbuf ) );
		IGraphics->Text ( vdata->view_rastport, (STR)textbuf, vdata->view_char_width < 62 ? vdata->view_char_width : 62 );

		return;
	}

	tab_width = vdata->view_tab_size > 0 ? vdata->view_tab_size : 1;
	column	  = 0;
	used	  = 0;

	for ( input = 0; ( input < len ) && ( column < vdata->view_char_width ); input++ )
	{
		ch	  = str[input];
		count = 1;

		if ( ch == '\t' )
		{
			count = tab_width - column % tab_width;
			ch	  = ' ';
		}
		else if ( ch == '\n' )
		{
			ch = ' ';
		}

		while ( ( count-- > 0 ) && ( column < vdata->view_char_width ) )
		{
			textbuf[used++] = ch;
			column++;

			if ( used == sizeof ( textbuf ) )
			{
				IGraphics->Text ( vdata->view_rastport, (STR)textbuf, used );
				used = 0;
			}
		}
	}

	if ( used )
	{
		IGraphics->Text ( vdata->view_rastport, (STR)textbuf, used );
	}
}

static void
view_scroller_size ( struct ViewData * vdata, S32 * total, S32 * visible )
{
	*total = vdata->view_line_count;

	if ( *total > 32767 )
	{
		*total = 32767;
	}

	if ( ! vdata->view_last_line )
	{
		*visible = *total;
	}
	else
	{
		*visible = (S64)vdata->view_lines_per_screen * *total / vdata->view_line_count;

		if ( ! *visible )
		{
			*visible = 1;
		}
	}
}

void
view_update_status ( struct ViewData * vdata )
{
	S32 last_visible;
	S32 percent;
	S32 visible;
	S32 total;
	S32 top;

	if ( ! ( vdata->view_flags & VIEWBITS_TEXTBORDERS ) )
	{
		return;
	}

	view_scroller_size ( vdata, &total, &visible );
	percent		 = 100;
	top			 = 0;
	last_visible = vdata->view_line_count;

	if ( vdata->view_last_line )
	{
		last_visible = vdata->view_text_offset + vdata->view_lines_per_screen;
		percent		 = (S64)vdata->view_text_offset * 100 / vdata->view_last_line;
		top			 = (S64)vdata->view_text_offset * ( total - visible ) / vdata->view_last_line;
	}

	IGadTools->GT_SetGadgetAttrs ( vdata->view_gadget_lookup[VIEW_JUMPTOLINE1], vdata->view_window, NULL, GTNM_Number,
								   vdata->view_text_offset, TAG_END );
	IGadTools->GT_SetGadgetAttrs ( vdata->view_gadget_lookup[VIEW_JUMPTOLINE2], vdata->view_window, NULL, GTNM_Number,
								   last_visible, TAG_END );
	IGadTools->GT_SetGadgetAttrs ( vdata->view_gadget_lookup[VIEW_JUMPTOPERCENTNUM], vdata->view_window, NULL, GTNM_Number,
								   percent, TAG_END );
	IGadTools->GT_SetGadgetAttrs ( vdata->view_gadget_lookup[VIEW_SCROLLGADGET], vdata->view_window, NULL, GTSC_Top, top,
								   GTSC_Total, total, GTSC_Visible, visible, TAG_END );
}

void
view_pageup ( struct ViewData * vdata )
{
	view_jump_to_line ( vdata, vdata->view_text_offset - vdata->view_lines_per_screen );
}

void
view_pagedown ( struct ViewData * vdata )
{
	S32 remaining;

	remaining = vdata->view_last_line - vdata->view_text_offset;

	view_jump_to_line ( vdata, vdata->view_text_offset
								   + ( remaining < vdata->view_lines_per_screen ? remaining : vdata->view_lines_per_screen ) );
}

void
view_gotop ( struct ViewData * vdata )
{
	view_jump_to_line ( vdata, 0 );
}

void
view_gobottom ( struct ViewData * vdata )
{
	view_jump_to_line ( vdata, vdata->view_last_line );
}

void
view_search ( struct ViewData * vdata, S32 ask )
{
	struct SearchResult match;

	char temp[128];
	int	 bpos;
	int	 mlen;
	int	 off;
	int	 a;
	int	 c;
	int	 d;
	int	 e;
	int	 f;

	view_clearhilite ( vdata, 1 );

	if ( ! vdata->view_search_string[0] )
	{
		ask = 1;
	}

	strlcpy ( temp, vdata->view_search_string, sizeof ( temp ) );
	view_busy ( vdata );

	if ( ask )
	{
		if ( ! ( get_search_data ( vdata->view_search_string, &vdata->view_search_flags, vdata->view_window,
								   vdata->view_font ) ) )
		{
			view_unbusy ( vdata );
			return;
		}
	}

	if ( ! vdata->view_search_string[0] )
	{
		view_unbusy ( vdata );
		return;
	}

	if ( stricmp ( temp, vdata->view_search_string ) )
	{
		view_clearsearch ( vdata );
	}

	if ( vdata->view_display_as_hex )
	{
		if ( vdata->view_search_offset != -1 )
		{
			a	= ( vdata->view_search_offset * 16 ) + vdata->view_search_charoffset;
			off = vdata->view_search_offset;
		}
		else
		{
			a	= vdata->view_text_offset * 16;
			off = vdata->view_text_offset;
		}
	}
	else
	{
		if ( vdata->view_search_charoffset != -1 )
		{
			a	= vdata->view_search_charoffset;
			off = vdata->view_search_offset;
		}
		else
		{
			a	= vdata->view_top_buffer_pos;
			off = vdata->view_text_offset;
		}
	}
dosearch:
	if ( ( a >= 0 ) && ( a < vdata->view_file_size )
		 && ( typesearch_buffer ( vdata->view_search_string, vdata->view_search_flags, vdata->view_text_buffer + a,
								  vdata->view_file_size - a, &match )
			  > -1 ) )
	{

		if ( vdata->view_display_as_hex )
		{
			bpos = match.position - vdata->view_text_buffer;
			off	 = bpos / 16;
			c	 = bpos % 16;
			mlen = match.size;
			if ( vdata->view_pick_charoffset != bpos )
			{
				if ( off - vdata->view_text_offset >= vdata->view_lines_per_screen )
				{
					view_jump_to_line ( vdata, off );
				}

				d = ( 10 + ( c * 2 ) + ( c / 4 ) ) * vdata->view_font->tf_XSize;

				if ( ( f = c + mlen ) > 16 )
				{
					f = 16;
				}

				e = ( 10 + ( f * 2 ) + ( f / 4 ) ) * vdata->view_font->tf_XSize;

				if ( ( f % 4 ) == 0 )
				{
					e -= vdata->view_font->tf_XSize;
				}

				for ( a = 0; a < 2; a++ )
				{
					view_viewhilite ( vdata, d, ( off - vdata->view_text_offset ) * vdata->view_font->tf_YSize, e - 1,
									  ( off - vdata->view_text_offset ) * vdata->view_font->tf_YSize
										  + ( vdata->view_font->tf_YSize - 1 ) );
					d = ( 46 + c ) * vdata->view_font->tf_XSize;
					e = ( 46 + f ) * vdata->view_font->tf_XSize;
				}
				vdata->view_pick_offset		  = -1;
				vdata->view_pick_charoffset	  = bpos;
				vdata->view_search_offset	  = off;
				vdata->view_search_charoffset = c + 1;
			}
			else
			{
				a = bpos + 1;
				goto dosearch;
			}
		}
		else
		{
			off += match.lines;
			bpos = match.lastLinePosition + a;
			if ( ( vdata->view_pick_offset != bpos ) || ( vdata->view_pick_charoffset != off ) )
			{
				if ( vdata->view_text_offset == vdata->view_last_line || vdata->view_line_count < vdata->view_lines_per_screen
					 || off < vdata->view_text_offset + vdata->view_lines_per_screen || off > vdata->view_last_line )
				{

					if ( off > vdata->view_last_line )
					{
						view_gobottom ( vdata );
					}

					vdata->view_search_charoffset = bpos;
					vdata->view_search_offset	  = off;

					view_viewhilite ( vdata, 0, ( off - vdata->view_text_offset ) * vdata->view_font->tf_YSize,
									  vdata->view_char_width * vdata->view_font->tf_XSize,
									  ( off - vdata->view_text_offset ) * vdata->view_font->tf_YSize
										  + ( vdata->view_font->tf_YSize - 1 ) );
				}
				else
				{
					vdata->view_top_buffer_pos = bpos;
					vdata->view_text_offset	   = off;
					view_displayall ( vdata );
					view_viewhilite ( vdata, 0, 0, vdata->view_char_width * vdata->view_font->tf_XSize,
									  vdata->view_font->tf_YSize - 1 );
				}
				vdata->view_pick_offset		= bpos;
				vdata->view_pick_charoffset = off;
			}
			else
			{
				a = view_next_row ( vdata, bpos );
				++off;
				goto dosearch;
			}
		}
	}
	else
	{
		view_clearsearch ( vdata );
		view_simplerequest ( vdata, globstring[STR_STRING_NOT_FOUND], globstring[STR_CONTINUE], NULL );
	}
	view_unbusy ( vdata );
	return;
}

void
view_busy ( struct ViewData * vdata )
{
	IIntuition->SetWindowPointer ( vdata->view_window, WA_BusyPointer, TRUE, TAG_END );
	/*	if(!vdata->view_window->Pointer)
			IDOpus->SetBusyPointer(vdata->view_window);
		if(!vdata->view_window->FirstRequest)
		{
			IIntuition->InitRequester(&vdata->view_busy_request);
			IIntuition->Request(&vdata->view_busy_request, vdata->view_window);
		}*/
}

void
view_unbusy ( struct ViewData * vdata )
{
	IIntuition->SetWindowPointer ( vdata->view_window, WA_BusyPointer, FALSE, TAG_END );
	/*	IIntuition->ClearPointer(vdata->view_window);
		if(vdata->view_window->FirstRequest)
			IIntuition->EndRequest(&vdata->view_busy_request, vdata->view_window);*/
}

void
view_doscroll ( struct ViewData * vdata, S32 dy, int w )
{
	if ( ! vdata->view_display_as_ansi )
	{
		SetWrMsk ( vdata->view_rastport, vdata->view_colour_table[PEN_TEXT] );
	}

	IGraphics->ScrollRaster ( vdata->view_rastport, 0, dy, vdata->view_display_left, vdata->view_display_top,
							  vdata->view_display_left + w, vdata->view_display_top + vdata->view_display_height - 1 );

	if ( ! vdata->view_display_as_ansi )
	{
		SetWrMsk ( vdata->view_rastport, 0xff );
	}
}

int
view_lineup ( struct ViewData * vdata )
{
	if ( vdata->view_text_offset == 0 )
	{
		return ( 0 );
	}

	--vdata->view_text_offset;

	if ( vdata->view_scroll_dir == 1 )
	{
		view_display ( vdata, 1, 1 );
	}
	else
	{
		view_display ( vdata, 1, 0 );
	}

	vdata->view_scroll_dir = -1;
	return ( 1 );
}

int
view_linedown ( struct ViewData * vdata )
{
	if ( vdata->view_text_offset >= vdata->view_last_line )
	{
		return ( 0 );
	}

	++vdata->view_text_offset;
	vdata->view_scroll_dir = 1;
	view_display ( vdata, 1, 0 );
	return ( 1 );
}

void
view_status_text ( struct ViewData * vdata, char * str )
{
	struct Gadget * gadget;

	gadget = vdata->view_gadget_lookup[VIEW_FILENAME];

	if ( gadget )
	{
		strlcpy ( vdata->view_status_buffer, str, sizeof ( vdata->view_status_buffer ) );
		IGadTools->GT_SetGadgetAttrs ( gadget, vdata->view_window, NULL, GTTX_Text, vdata->view_status_buffer, TAG_END );
	}
}

void
view_printtext ( struct ViewData * vdata, int state )
{
	struct DOpusArgsList print_args;

	char message[60];
	U8	 hex_row[64];
	BPTR output;
	BOOL failed;
	S32	 offset;
	S32	 length;
	S32	 first;
	S32	 error;
	S32	 last;
	S32	 end;
	S32	 row;

	if ( ( state == 0 ) && ( ! vdata->view_display_as_hex ) )
	{
		print_args.single_file = vdata->view_path_name;
		print_args.file_window = -1;
		print_args.file_list   = NULL;
		print_args.last_select = NULL;
		dopus_print ( 0, &print_args, 0, vdata->view_port_name, vdata );

		return;
	}

	output = IDOS->Open ( "PRT:", MODE_NEWFILE );

	if ( ! output )
	{
		view_simplerequest ( vdata, globstring[STR_CANT_OPEN_PRINTER], globstring[STR_CONTINUE], NULL );

		return;
	}

	failed = FALSE;

	if ( ! vdata->view_display_as_hex )
	{
		offset = vdata->view_top_buffer_pos;
		end	   = view_next_row ( vdata, vdata->view_bottom_buffer_pos );
		length = end - offset;

		if ( length > 0 )
		{
			failed = IDOS->Write ( output, vdata->view_text_buffer + offset, length ) != length;
		}
	}
	else
	{
		first = state ? vdata->view_text_offset : 0;
		last  = vdata->view_line_count;

		if ( ( state ) && ( last - first > vdata->view_lines_per_screen ) )
		{
			last = first + vdata->view_lines_per_screen;
		}

		for ( row = first; ( row < last ) && ( ! ( IExec->SetSignal ( 0, 0 ) & SIGBREAKF_CTRL_C ) ); row++ )
		{
			offset = row * 16;
			view_makeuphex ( vdata, vdata->view_text_buffer + offset, hex_row, row, sizeof ( hex_row ) );
			length = strlen ( (STR)hex_row );

			if ( IDOS->Write ( output, hex_row, length ) != length )
			{
				failed = TRUE;
				break;
			}
		}
	}

	error = failed ? IDOS->IoErr () : 0;

	if ( ( ! IDOS->Close ( output ) ) && ( ! failed ) )
	{
		failed = TRUE;
		error  = IDOS->IoErr ();
	}

	if ( failed )
	{
		snprintf ( message, sizeof ( message ), globstring[STR_ERROR_PRINTING_FILE], error );
		view_simplerequest ( vdata, message, globstring[STR_CONTINUE], NULL );
	}
}

void
view_checkprint ( struct ViewData * vdata, S32 code )
{
	view_busy ( vdata );

	if ( ( code == 0 && ! vdata->view_display_as_hex )
		 || ( view_simplerequest ( vdata, globstring[STR_READY_PRINTER], str_okaystring, str_cancelstring, NULL ) ) )
	{
		view_printtext ( vdata, code );
	}

	view_unbusy ( vdata );
}

void
view_makeuphex ( struct ViewData * vdata, STR hex, U8 * textbuf, int line, int textbuf_size )
{
	static const char digits[] = "0123456789abcdef";
	S64	 available;
	char row[64];
	S32	 offset;
	S32	 index;
	U8	 byte;

	available = vdata->view_file_size - (S64)line * 16;

	if ( available > 16 )
	{
		available = 16;
	}

	snprintf ( row, sizeof ( row ), "%08lx: ", (unsigned long)line * 16 );
	memset ( row + 10, ' ', 52 );

	for ( index = 0; index < available; index++ )
	{
		offset			= 10 + index * 2 + index / 4;
		byte			= hex[index];
		row[offset]		= digits[byte >> 4];
		row[offset + 1] = digits[byte & 15];
		row[46 + index] = isprint ( byte ) ? byte : '.';
	}

	row[62] = '\n';
	row[63] = 0;
	strlcpy ( (STR)textbuf, row, textbuf_size );
}

void
view_togglescroll ( struct ViewData * vdata )
{
	if ( vdata->view_scroll )
	{
		vdata->view_scroll = 0;
		IIntuition->ClearPointer ( vdata->view_window );
	}
	else if ( vdata->view_line_count > vdata->view_lines_per_screen )
	{
		vdata->view_scroll = 1;
	}
}

void
view_viewhilite ( struct ViewData * vdata, S32 x, S32 y, S32 x1, S32 y1 )
{
	struct viewhilite * hi;

	if ( ! ( hi = doAllocVec ( sizeof ( struct viewhilite ), MEMF_SHARED | MEMF_CLEAR ) ) )
	{
		return;
	}

	if ( vdata->view_current_hilite )
	{
		vdata->view_current_hilite->next = hi;
	}
	else
	{
		vdata->view_first_hilite = hi;
	}

	vdata->view_current_hilite = hi;
	hi->x					   = x + vdata->view_display_left;
	hi->y					   = y + vdata->view_display_top;
	hi->x1					   = x1 + vdata->view_display_left;
	hi->y1					   = y1 + vdata->view_display_top;
	IGraphics->SetDrMd ( vdata->view_rastport, COMPLEMENT );
	IGraphics->RectFill ( vdata->view_rastport, hi->x, hi->y, hi->x1, hi->y1 );
	IGraphics->SetDrMd ( vdata->view_rastport, JAM1 );
}

void
view_clearhilite ( struct ViewData * vdata, int show )
{
	struct viewhilite *next;
	struct viewhilite *hi;

	hi = vdata->view_first_hilite;

	if ( show )
	{
		IGraphics->SetDrMd ( vdata->view_rastport, COMPLEMENT );
	}

	while ( hi )
	{
		next = hi->next;

		if ( show )
		{
			IGraphics->RectFill ( vdata->view_rastport, hi->x, hi->y, hi->x1, hi->y1 );
		}

		IExec->FreeVec ( hi );
		hi = next;
	}
	vdata->view_first_hilite = vdata->view_current_hilite = NULL;

	if ( show )
	{
		IGraphics->SetDrMd ( vdata->view_rastport, JAM1 );
	}
}

void
view_fix_scroll_gadget ( struct ViewData * vdata )
{
	S32	  visible;
	S32	  target;
	S32	  total;
	ULONG top;

	if ( ( ! vdata->view_gadget_lookup[VIEW_SCROLLGADGET] ) || ( ! vdata->view_last_line ) )
	{
		return;
	}

	if ( ! IGadTools->GT_GetGadgetAttrs ( vdata->view_gadget_lookup[VIEW_SCROLLGADGET], vdata->view_window, NULL, GTSC_Top,
										  (Tag)&top, TAG_END ) )
	{
		return;
	}

	view_scroller_size ( vdata, &total, &visible );
	total -= visible;

	if ( top >= (ULONG)total )
	{
		target = vdata->view_last_line;
	}
	else
	{
		target = ( (S64)top * vdata->view_last_line + total - 1 ) / total;
	}

	view_jump_to_line ( vdata, target );
}

void
view_clearsearch ( struct ViewData * vdata )
{
	vdata->view_search_offset = vdata->view_search_charoffset = vdata->view_pick_offset = vdata->view_pick_charoffset = -1;
}

int
view_simplerequest ( struct ViewData * vdata, char * txt, ... )
{
	struct DOpusSimpleRequest request;

	char *cancelgad;
	char *					  gads[4];
	int						  rets[3];
	va_list					  ap;
	char *gad;
	int						  num;
	int						  a;
	int						  r;

	cancelgad = NULL;

	memset ( &request, 0, sizeof ( request ) );
	va_start ( ap, txt );
	r	= 1;
	num = 0;
	for ( a = 0; a < 3; a++ )
	{
		if ( ! ( gad = (STR)va_arg ( ap, char * ) ) )
		{
			break;
		}
		if ( a == 1 )
		{
			cancelgad = gad;
		}
		else
		{
			gads[num]	= gad;
			rets[num++] = r++;
		}
	}
	if ( cancelgad )
	{
		gads[num]	= cancelgad;
		rets[num++] = 0;
	}

	gads[num] = NULL;

	request.hi = vdata->view_colour_table[PEN_SHINE];
	request.lo = vdata->view_colour_table[PEN_SHADOW];
	request.fg = vdata->view_colour_table[VIEWPEN_STATUSTEXT];
	request.bg = vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND];

	request.strbuf = NULL;
	request.flags  = SRF_CANCEL_ON_BREAK;

	va_end ( ap );

	return ( dorequest ( &request, txt, gads, rets, vdata->view_window ) );
}

int
view_whatsit ( struct ViewData * vdata, STR txt, int max, STR buffer )
{
	struct DOpusSimpleRequest request;

	char *					  gads[3];
	int						  rets[2];

	gads[0] = str_okaystring;
	rets[0] = 1;
	gads[1] = str_cancelstring;
	rets[1] = 0;
	gads[2] = NULL;

	request.hi = vdata->view_colour_table[PEN_SHINE];
	request.lo = vdata->view_colour_table[PEN_SHADOW];
	request.fg = vdata->view_colour_table[VIEWPEN_STATUSTEXT];
	request.bg = vdata->view_colour_table[VIEWPEN_STATUSBACKGROUND];

	request.strbuf = buffer;
	request.strlen = max;
	request.flags  = SRF_CANCEL_ON_BREAK;
	return ( dorequest ( &request, txt, gads, rets, vdata->view_window ) );
}
