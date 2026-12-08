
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

#define VERSION_STRING( value )	   VERSION_STRINGIFY ( value )
#define VERSION_STRINGIFY( value ) #value

#if defined( __GNUC__ )
#if defined( __GNUC_PATCHLEVEL__ )
static const char * compiler
	= "GCC " VERSION_STRING ( __GNUC__ ) "." VERSION_STRING ( __GNUC_MINOR__ ) "." VERSION_STRING ( __GNUC_PATCHLEVEL__ );
#else
static const char * compiler = "GCC " VERSION_STRING ( __GNUC__ ) "." VERSION_STRING ( __GNUC_MINOR__ ) ".x";
#endif
#endif

STR USED version = NEW_VERSTAG " OS4";
STR comp_date = __DATE__;
STR comp_time = __TIME__;

void
about ( void )
{
	unsigned long library_revision;
	unsigned long library_version;
	char		  buf[1024];

	library_version	 = DOpusBase->lib_Version;
	library_revision = DOpusBase->lib_Revision;

	snprintf ( buf, sizeof ( buf ), globstring[STR_ABOUT], "Directory Opus " VERSION_STR "." REVISION_STR "." SUBREVISION_STR,
			   VERSION, REVISION, SUBREVISION, library_version, library_revision, compiler, comp_date, comp_time );

	IDOS->TimedDosRequesterTags ( TDR_Timeout, 0, TDR_Window, Window, TDR_ImageType, TDRIMAGE_INFO, TDR_FormatString, "%s",
								  TDR_Arg1, buf, TDR_TitleString, "About...", TDR_GadgetString, globstring[STR_CONTINUE],
								  TAG_DONE );
}
