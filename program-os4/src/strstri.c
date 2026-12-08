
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

STR
strstri ( STR string, STR substring )
{
	size_t needle_length;
	size_t position;
	size_t length;

	length		  = strlen ( string );
	needle_length = strlen ( substring );

	if ( ! needle_length )
	{
		return ( string );
	}

	if ( needle_length > length )
	{
		return ( NULL );
	}

	for ( position = 0; position <= length - needle_length; position++ )
	{
		if ( strnicmp ( string + position, substring, needle_length ) == 0 )
		{
			return ( string + position );
		}
	}

	return ( NULL );
}
