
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

static struct RecursiveDirectory ** recurse_parent_array; /* Array of parent directories */
static char *						tree_buffer;
static char *tree_path_buffer;
int									tree_buffer_size = PATHBUF_SIZE;

void
dotree ( int win )
{
	struct Directory * entry;

	char			   name[sizeof ( dopus_curwin[win]->directory )];
	int				   ret;
	int				   a;
	int				   b;

	if ( status_iconified || dopus_curwin[win]->total == 0 || str_pathbuffer[win][0] == 0
		 || ( dopus_curwin[win]->flags & DWF_ARCHIVE ) )
	{
		return;
	}

	strlcpy ( name, dopus_curwin[win]->directory, sizeof ( name ) );
	advancebuf ( win, 1 );
	strlcpy ( dopus_curwin[win]->directory, name, sizeof ( dopus_curwin[win]->directory ) );
	strlcpy ( str_pathbuffer[win], name, sizeof ( str_pathbuffer[0] ) );
	checkdir ( str_pathbuffer[win], &path_strgadget[win] );
	if ( dopus_curwin[win]->flags & DWF_ARCHIVE )
	{
		freearchive ( dopus_curwin[win] );
		dopus_curwin[win]->flags &= ~DWF_ARCHIVE;
	}
	freedir ( dopus_curwin[win], win );
	dopus_curwin[win]->diskfree = dopus_curwin[win]->disktot = dopus_curwin[win]->diskblock = -1;
	strlcpy ( dopus_curwin[win]->diskname, globstring[STR_DIR_TREE], sizeof ( dopus_curwin[win]->diskname ) );

	dostatustext ( globstring[STR_SCANNING_TREE] );
	busy ();
	data_active_window = win;

	ret = recursedir ( str_pathbuffer[win], NULL, R_GETNAMES, 0 );

	if ( first_recurse && ret >= 0 )
	{
		recurse_parent_array = IDOpus->LAllocRemember (
			&recurse_dir_key, ( recurse_max_depth + 1 ) * sizeof ( *recurse_parent_array ), MEMF_CLEAR );
		tree_buffer		 = IDOpus->LAllocRemember ( &recurse_dir_key, tree_buffer_size, MEMF_CLEAR );
		tree_path_buffer = IDOpus->LAllocRemember ( &recurse_dir_key, tree_buffer_size, MEMF_CLEAR );
		if ( recurse_parent_array && tree_buffer && tree_path_buffer )
		{
			dostatustext ( globstring[STR_BUILDING_TREE] );

			if ( ! build_tree ( first_recurse ) )
			{
				ret = -1;
			}
		}
		else
		{
			doerror ( ERROR_NO_FREE_STORE );
			ret = -1;
		}
	}
	IDOpus->LFreeRemember ( &recurse_dir_key );
	recurse_parent_array = NULL;
	tree_buffer			 = NULL;
	tree_path_buffer	 = NULL;
	first_recurse		 = NULL;

	entry = dopus_curwin[win]->firstentry;
	a	  = 0;
	while ( entry )
	{
		b = strlen ( entry->comment );

		if ( b > a )
		{
			a = b;
		}

		entry = entry->next;
	}
	a *= scrdata_font_xsize;
	a += 2;

	if ( a < scrdata_dispwin_nchars[win] )
	{
		a = scrdata_dispwin_nchars[win];
	}

	dopus_curwin[win]->hlen = a;
	refreshwindow ( win, 3 );

	if ( ret >= 0 )
	{
		okay ();
	}

	unbusy ();
}

static int
build_tree_rows ( struct RecursiveDirectory * rec, int depth )
{
	int a;
	int b;

	if ( depth > recurse_max_depth || tree_buffer_size < 4 || depth > ( tree_buffer_size - 4 ) / 3 )
	{
		return ( 0 );
	}

	while ( rec )
	{
		b = 0;

		if ( strlcpy ( tree_path_buffer, str_pathbuffer[data_active_window], tree_buffer_size ) >= (size_t)tree_buffer_size )
		{
			return ( 0 );
		}

		for ( a = 0; a < depth; a++ )
		{
			if ( recurse_parent_array[a]->next )
			{
				tree_buffer[b++] = '|';
			}
			else
			{
				tree_buffer[b++] = ' ';
			}

			if ( ! IDOS->AddPart ( tree_path_buffer, recurse_parent_array[a]->name, tree_buffer_size ) )
			{
				return ( 0 );
			}

			tree_buffer[b++] = ' ';
			tree_buffer[b++] = ' ';
		}
		if ( rec->next )
		{
			strlcpy ( &tree_buffer[b], "|--", tree_buffer_size - b );
		}
		else
		{
			strlcpy ( &tree_buffer[b], "+--", tree_buffer_size - b );
		}

		if ( ( strlcpy ( &tree_buffer[b + 3], rec->name, tree_buffer_size - ( b + 3 ) )
			   >= (size_t)( tree_buffer_size - ( b + 3 ) ) )
			 || ( ! IDOS->AddPart ( tree_path_buffer, rec->name, tree_buffer_size ) ) )
		{
			return ( 0 );
		}
		if ( ! ( addfile ( dopus_curwin[data_active_window], data_active_window, rec->name, 0, ENTRY_CUSTOM, &rec->date,
						   tree_buffer, 0, CUSTOMENTRY_DIRTREE, FALSE, tree_path_buffer, NULL, 0, 0 ) ) )
		{
			return ( 0 );
		}

		if ( rec->child )
		{
			recurse_parent_array[depth] = rec;

			if ( ! build_tree_rows ( rec->child, depth + 1 ) )
			{
				return ( 0 );
			}
		}
		rec = rec->next;
	}
	return ( 1 );
}

int
build_tree ( struct RecursiveDirectory * rec )
{
	return build_tree_rows ( rec, 0 );
}

void
draw_dirtree_gfx ( struct RastPort * rp, S32 x, S32 y, int type )
{
	int x_plus_half;
	int half_xsize;
	int half_ysize;

	half_xsize	= scrdata_font_xsize / 2;
	half_ysize	= scrdata_font_ysize / 2;
	x_plus_half = x + half_xsize;

	if ( status_flags & STATUS_SQUAREPIXEL )
	{
		++x_plus_half;
	}

	switch ( type )
	{
		case DIRTREEGFX_VERT:
		case DIRTREEGFX_VERTCROSS:
		case DIRTREEGFX_BRANCH:
			rectfill ( rp, x_plus_half, y, ( status_flags & STATUS_SQUAREPIXEL ) ? 1 : 2,
					   ( type == DIRTREEGFX_BRANCH ) ? half_ysize : scrdata_font_ysize );
			if ( type != DIRTREEGFX_VERT )
			{
				IGraphics->Move ( rp, x_plus_half, y + half_ysize );
				IGraphics->Draw ( rp, x + scrdata_font_xsize - 1, y + half_ysize );
			}
			break;
		case DIRTREEGFX_CROSS:
		case DIRTREEGFX_FINALCROSS:
			IGraphics->Move ( rp, x, y + half_ysize );
			IGraphics->Draw ( rp, x + scrdata_font_xsize - ( ( type == DIRTREEGFX_CROSS ) ? 1 : 2 ), y + half_ysize );
			break;
	}
}
