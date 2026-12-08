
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

#ifndef INC_DOPUS4_H
#define INC_DOPUS4_H

#include <proto/ahi.h>
#include <proto/amigaguide.h>
#include <proto/application.h>
#include <proto/asl.h>
#include <proto/bitmap.h>
#include <proto/console.h>
#include <proto/commodities.h>
#include <proto/datatypes.h>
#include <proto/diskfont.h>
#include <proto/dos.h>
#include <proto/dopus.h>
#include <proto/exec.h>
#include <proto/fuelgauge.h>
#include <proto/gadtools.h>
#include <proto/graphics.h>
#include <proto/icon.h>
#include <proto/input.h>
#include <proto/intuition.h>
#include <proto/layers.h>
#include <proto/layout.h>
#include <proto/locale.h>
#include <proto/popupmenu.h>
#include <proto/requester.h>
#include <proto/rexxsyslib.h>
#include <proto/space.h>
#include <proto/virtual.h>
#include <proto/wb.h>
#include <proto/window.h>
#include <proto/xadmaster.h>

#include <datatypes/soundclass.h>
#include <devices/audio.h>
#include <devices/console.h>
#include <devices/conunit.h>
#include <devices/input.h>
#include <dos/dosextens.h>
#include <dos/obsolete.h>
#include <classes/requester.h>
#include <classes/window.h>
#include <gadgets/fuelgauge.h>
#include <gadgets/space.h>
#include <gadgets/virtual.h>
#include <images/bitmap.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#include <reaction/reaction.h>
#include <reaction/reaction_macros.h>
#include <workbench/startup.h>

#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

// --
#if 1

#ifndef U8
typedef uint8_t U8;
#endif

#ifndef U16
typedef uint16_t U16;
#endif

#ifndef U32
typedef uint32_t U32;
#endif

#ifndef U64
typedef uint64_t U64;
#endif

#ifndef S8
typedef int8_t S8;
#endif

#ifndef S16
typedef int16_t S16;
#endif

#ifndef S32
typedef int32_t S32;
#endif

#ifndef S64
typedef int64_t S64;
#endif

#ifndef PTR
typedef void * PTR;
#endif

#ifndef STR
typedef char * STR;
#endif

#ifndef F32
typedef float F32;
#endif

#ifndef F64
typedef double F64;
#endif

#endif
// --
// Public/Shared
#include "../include-os4/dopus/dopusmessage.h"
#include "../include-os4/dopus/dopusiff.h"

// Program Internal
#include "sd/DOpus_Strings.h"
#include "inc/DOpus_Flags.h"
#include "inc/DOpus_Functions.h"
#include "inc/DOpus_Structures.h"
#include "inc/arbiter.h"
#include "inc/launchexternal.h"
#include "inc/searchdata.h"
#include "inc/view.h"

// --
// dopusdataq.h
#define FORMATSTR_SIZE		 1024

// --
// Copyed from dopus.h
// should be moved into a another file

#define APPWINID			 1

#define TASK_QUIT			 999
#define TASK_HOTKEY_WAKEUP	 33
#define PROGRESS_OPEN		 100
#define PROGRESS_UPDATE		 101
#define PROGRESS_CLOSE		 102
#define PROGRESS_INCREASE	 103
#define HOTKEY_HOTKEYCHANGE	 120
#define HOTKEY_NEWHOTKEYS	 121
#define HOTKEY_KILLHOTKEYS	 122
#define CLOCK_ACTIVE		 130

#define IEQUALIFIER_ANYSHIFT ( IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT )
#define VALID_QUALIFIERS                                                                                                        \
	( IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND | IEQUALIFIER_CONTROL | IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT               \
	  | IEQUALIFIER_LALT | IEQUALIFIER_RALT )
#define ICON_IDCMP                                                                                                              \
	( IDCMP_CLOSEWINDOW | IDCMP_MOUSEBUTTONS | IDCMP_DISKINSERTED | IDCMP_DISKREMOVED | IDCMP_GADGETUP | IDCMP_GADGETDOWN       \
	  | IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW | IDCMP_MOUSEMOVE | IDCMP_MENUPICK )

#define REXXARG_SIZE		   256
#define SELECTPAT_SIZE		   80
#define STATUSTEXT_SIZE		   512
#define FILEFUNCBUF_SIZE	   300

#define XAD_WRITEOVER		   1
#define XAD_NOABS			   2
#define XAD_MAKETREE		   4

#define ENTRY_FILE			   -1
#define ENTRY_DEVICE		   0
#define ENTRY_DIRECTORY		   1
#define ENTRY_LINK			   4
#define ENTRY_CUSTOM		   999
#define CUSTOMENTRY_DIRTREE	   1
#define CUSTOMENTRY_BUFFERLIST 2
#define CUSTOMENTRY_USER	   3

#define CUSTENTRY_CANSELECT	   0x00010000

#define USERENTRY_ERROR		   -1
#define USERENTRY_FUNCTION	   0
#define USERENTRY_DOUBLECLICK  1
#define USERENTRY_CLICKMCLICK  2

#define ENTRYTYPE( t )                                                                                                          \
	( ( t == ENTRY_CUSTOM ) ? ENTRY_CUSTOM : ( ( t == 0 ) ? ENTRY_DEVICE : ( ( t < 0 ) ? ENTRY_FILE : ENTRY_DIRECTORY ) ) )

#define MAXDISPLAYLENGTH 300

static inline int
isonlyword ( unsigned char c )
{
	return ! c || isspace ( c ) || ispunct ( c );
}

#define MENUCOUNT			  100
#define GADCOUNT			  84
#define DRIVECOUNT			  32
#define NUMFONTS			  16
#define USEDRIVECOUNT		  30
#define FILETYPE_FUNCNUM	  16

#define DRIVE1				  200
#define DRIVE2				  201
#define DRIVE3				  202
#define DRIVE4				  203
#define DRIVE5				  204
#define DRIVE6				  205

#define ARROWS_INSIDE		  0
#define ARROWS_OUTSIDE		  1
#define ARROWS_EACHSIDE		  2

#define ABSI( n )			  ( ( n < 0 ) ? -n : n )

#define MODE_WORKBENCHUSE	  1
#define MODE_WORKBENCHCLONE	  2
#define MODE_PUBLICSCREEN	  3

#define STATUS_HELP			  1	   /* Help mode is active */
#define STATUS_IANSCRAP		  2	   /* Various things for Ian */
#define STATUS_ISINBUTTONS	  4	   /* Is current iconified to buttons */
#define STATUS_DONEREXX		  8	   /* Done the initial ARexx script */
#define STATUS_BUSY			  16   /* Busy */
#define STATUS_AUDIOLED		  32   /* AudioLed is off */
#define STATUS_GLOBALFILE	  64   /* File is a global one */
#define STATUS_VERIFYFAIL	  128  /* Verify requester was cancelled */
#define STATUS_FROMHOTKEY	  256  /* File is run from hotkey */
#define STATUS_IANSCRAP2	  512  /* More of Ian's crap :-) */
#define STATUS_SQUAREPIXEL	  1024 /* Screen has square pixels */
#define STATUS_NEWLOOK		  2048 /* New-look sliders */

#define MAXMENULENGTH		  64

// --
// from screendata.h

#define SCRGAD_LEFTSTRING	  0
#define SCRGAD_RIGHTSTRING	  1
#define SCRGAD_LEFTPARENT	  0
#define SCRGAD_RIGHTPARENT	  1

#define SCRGAD_TINYBUFFERLIST 2
#define SCRGAD_TINYRESELECT	  3
#define SCRGAD_TINYSELECT	  4
#define SCRGAD_TINYAREXX	  5

#define SCRGAD_TINYHELP		  6
#define SCRGAD_TINYERRORHELP  7
#define SCRGAD_TINYFILTER	  8
#define SCRGAD_TINYCONFIGURE  9
#define SCRGAD_TINYICONIFY	  10
#define SCRGAD_TINYQUIT		  11

#define SCRGAD_MOVELEFT1	  12
#define SCRGAD_MOVELEFT2	  13
#define SCRGAD_MOVERIGHT1	  14
#define SCRGAD_MOVERIGHT2	  15
#define SCRGAD_MOVEUP1		  16
#define SCRGAD_MOVEUP2		  17
#define SCRGAD_MOVEDOWN1	  18
#define SCRGAD_MOVEDOWN2	  19
#define SCRGAD_BUFFERLEFT1	  20
#define SCRGAD_BUFFERLEFT2	  21
#define SCRGAD_BUFFERRIGHT1	  22
#define SCRGAD_BUFFERRIGHT2	  23

#define SCRGAD_LEFTPROP		  30
#define SCRGAD_RIGHTPROP	  31
#define SCRGAD_LEFTHPROP	  32
#define SCRGAD_RIGHTHPROP	  33
#define SCRGAD_DRIVEPROP	  34
#define SCRGAD_GADGETPROP	  35

#define MAIN_GAD_BASE		  1000 /* GadgetID base of custom gadgets */

// --

#include "inc/Extern.h"
#include "inc/Protos.h"

// --

#endif // INC_DOPUS4_H
