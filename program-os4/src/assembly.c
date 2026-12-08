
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

static S32
ansi_sequence_length ( const unsigned char * text, S32 length )
{
	S32 offset;

	if ( text[0] == 0x9b )
	{
		offset = 1;
	}
	else if ( ( length >= 2 ) && ( text[0] == 0x1b ) && ( text[1] == '[' ) )
	{
		offset = 2;
	}
	else
	{
		return ( 0 );
	}

	while ( ( offset < length ) && ( text[offset] >= 0x20 ) && ( text[offset] <= 0x3f ) )
	{
		offset++;
	}

	if ( ( offset < length ) && ( text[offset] >= 0x40 ) && ( text[offset] <= 0x7e ) )
	{
		return ( offset + 1 );
	}

	return ( 0 );
}

static S64
wrap_view_rows ( const unsigned char * text, S32 length, int width, int tab_size, BOOL ansi, unsigned char * output,
				 S32 * line_count )
{
	S64			  separator_output;
	unsigned char byte;
	S32			  escape_length;
	int			  next_column;
	S32			  separator;
	BOOL		  has_data;
	S64			  written;
	S32			  offset;
	int			  column;

	*line_count = 0;
	written		= 0;
	offset		= 0;

	while ( offset < length )
	{
		separator		 = -1;
		separator_output = 0;
		column			 = 0;
		has_data		 = FALSE;

		while ( offset < length )
		{
			byte		  = text[offset];
			escape_length = ansi ? ansi_sequence_length ( text + offset, length - offset ) : 0;

			if ( escape_length )
			{
				if ( output )
				{
					memmove ( output + written, text + offset, escape_length );
				}

				offset += escape_length;
				written += escape_length;
				has_data = TRUE;
				continue;
			}

			if ( ( byte == '\t' ) || ( byte == ' ' ) )
			{
				separator		 = offset;
				separator_output = written;
			}

			next_column = byte == '\t' ? column + tab_size - column % tab_size : column + 1;

			if ( ( byte != '\n' ) && ( next_column > width ) && ( column > 0 ) )
			{
				if ( separator >= 0 )
				{
					offset	= separator + 1;
					written = separator_output;
				}

				if ( output )
				{
					output[written] = '\n';
				}

				written++;
				break;
			}

			if ( ( ansi ) && ( byte < ' ' ) && ( byte != '\n' ) && ( byte != '\t' ) )
			{
				byte = ' ';
			}

			if ( output )
			{
				output[written] = byte;
			}

			written++;
			offset++;
			column	 = next_column;
			has_data = TRUE;

			if ( byte == '\n' )
			{
				break;
			}
		}

		if ( has_data )
		{
			++*line_count;
		}
	}

	return ( written );
}

static int
count_view_rows ( struct ViewData * view, BOOL ansi )
{
	const unsigned char * text;
	unsigned char *		  output;
	S32					  line_count;
	int					  tab_size;
	S64					  written;
	int					  width;

	text = (const unsigned char *)view->view_text_buffer;

	if ( ( view->view_file_size <= 0 ) || ( ! text ) )
	{
		return ( 0 );
	}

	if ( view->view_file_size > INT32_MAX - 16 )
	{
		return ( -3 );
	}

	width	 = view->view_max_line_length > 1 ? view->view_max_line_length - 1 : 1;
	tab_size = view->view_tab_size > 0 ? view->view_tab_size : 1;
	written	 = wrap_view_rows ( text, view->view_file_size, width, tab_size, ansi, NULL, &line_count );

	if ( written > INT32_MAX - 16 )
	{
		return ( -3 );
	}

	output = (unsigned char *)view->view_text_buffer;

	if ( written > view->view_file_size )
	{
		output = doAllocVec ( written, MEMF_SHARED );

		if ( ! output )
		{
			return ( -3 );
		}
	}

	wrap_view_rows ( text, view->view_file_size, width, tab_size, ansi, output, &line_count );

	if ( output != (unsigned char *)view->view_text_buffer )
	{
		IExec->FreeVec ( view->view_text_buffer );
		view->view_text_buffer = (STR)output;
	}

	view->view_file_size = written;

	return ( line_count );
}

int
countlines ( struct ViewData * vd )
{
	return ( count_view_rows ( vd, FALSE ) );
}

int
ansicountlines ( struct ViewData * vd )
{
	return ( count_view_rows ( vd, TRUE ) );
}

int
smartcountlines ( struct ViewData * vd )
{
	const unsigned char * text;
	unsigned int		  control_count;
	unsigned char		  byte;
	S64					  length;
	S64					  offset;

	length = vd->view_file_size;
	text   = (const unsigned char *)vd->view_text_buffer;

	if ( ( length <= 0 ) || ( ! text ) )
	{
		return ( 0 );
	}

	control_count = 0;

	for ( offset = 0; offset < length; offset++ )
	{
		byte = text[offset];

		if ( ( ( byte & 0x7f ) >= 0x20 ) || ( byte == '\t' ) || ( byte == '\n' ) || ( byte == '\f' ) || ( byte == '\r' ) )
		{
			control_count = 0;
			continue;
		}

		control_count++;

		if ( ( control_count >= 6 ) || ( length < 6 ) )
		{
			return ( -1 );
		}

		if ( ( offset + 1 < length )
			 && ( ( ( byte == 0x1b ) && ( text[offset + 1] == '[' ) )
				  || ( ( byte == 0x9b ) && ( text[offset + 1] >= 0x20 ) && ( text[offset + 1] <= 0x7f ) ) ) )
		{
			return ( -2 );
		}
	}

	return ( countlines ( vd ) );
}
