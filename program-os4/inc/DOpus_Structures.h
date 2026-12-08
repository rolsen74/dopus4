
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
#error Include DOpus4.h first
#endif

#ifndef INC_DOPUS_STRUCTURES
#define INC_DOPUS_STRUCTURES

#ifdef __GNUC__
#ifdef __PPC__
#pragma pack( 2 )
#endif
#elif defined( __VBCC__ )
#pragma amiga - align
#endif

struct CustEntryMessage
{
	struct Message cem_Message;
	S32			   cem_Action;
	STR			   cem_Data;
	S32			   cem_UserData;
};

struct RecursiveDirectory
{
	struct RecursiveDirectory * next;
	char						name[FILEBUF_SIZE];
	struct DateStamp			date;
	struct RecursiveDirectory * child;
};

struct Help
{
	struct Help * next;
	STR			  lookup;
	STR			  message;
};

#if 0
// rwo
struct ProcessStart
{
	BPTR	ps_NextSeg;
	U16		ps_JMP;
	PTR		ps_EntryPoint;
};
#endif

struct dopusfuncpar
{
	S32 which;
	S32 stack;
	U8	key;
	U8	qual;
	S8	type;
	S8	pri;
	S8	delay;
};

struct recpath
{
	STR				 path;
	struct recpath * next;
};

struct dopustaskmsg
{
	struct Message msg;
	S32			   command;
	S32			   total;
	S32			   value;
	S32			   flag;
	STR			   data;
};

#define TASKMSGFLAG_SINGLE 0
#define TASKMSGFLAG_DOUBLE 1

struct DirectoryWindow
{
	struct DirectoryWindow * next;
	struct DirectoryWindow * last;
	S32						 number;
	S32						 pad;
	struct Directory *		 firstentry;
	struct Directory *		 firstfile;
	struct Directory *		 firstdir;
	char					 directory[256];
	char					 diskname[32];
	S32						 total;
	S32						 filetot;
	S32						 dirtot;
	S32						 filesel;
	S32						 dirsel;
	S64						 bytestot;
	S64						 bytessel;
	S32						 offset;
	S32						 hoffset;
	S32						 oldoff;
	S32						 oldhoff;
	S32						 hlen;
	S64						 disktot;
	S64						 diskfree;
	S32						 diskblock;
	char					 custhandler[32];
	char					 realdevice[32];
	S32						 flags;
	struct DateStamp		 dirstamp;
	char					 volumename[32];
	U16						 last_owner;
	U16						 last_group;
	char					 owner_name[32];
	char					 group_name[32];
	struct xadArchiveInfo *	 xai;
	STR						 arcname;
	char					 arcpassword[32];
};

#define DWF_ABORTED	 1
#define DWF_READONLY 2
#define DWF_ARCHIVE	 4

struct args
{
	char		  argstring[256];
	struct args * next;
};

struct function_data
{
	struct args *		   arg_first, *arg_current, *arg_use;
	struct DOpusRemember * arg_memkey;
	struct recpath *	   reload_first, *reload_current, *recursive_path;
	struct DOpusRemember * reload_memkey;
	struct Directory *	   entry_current, *entry_first, entry_external;
	int					   output_file, rereadsource, rereaddest;
	int					   fileargpos, external_flag, activewin, inactivewin;
	int					   function_count;
	char				   scriptname[80], tempfile[80];
	char				   source_path[256], dest_path[256];
	char				   last_file[256];
	struct DOpusFileReq	   file_request;
};

struct complete_entry
{
	struct complete_entry * next;
	struct complete_entry * last;
	char					name[FILEBUF_SIZE];
};

struct path_complete
{
	char					match[FILEBUF_SIZE];
	char					path[256];
	struct complete_entry * firstentry;
	struct complete_entry * currententry;
	struct DOpusRemember *	memory;
};

struct RememberData
{
	char  copyflags;
	char  deleteflags;
	char  errorflags;
	char  displaypos[2][16];
	char  generalflags;
	char  iconflags;
	char  existflags;
	char  sortflags;
	char  dynamicflags;
	char  outputcmd[80];
	char  output[80];
	char  scrdepth;
	char  screenflags;
	int	  screenmode;
	int	  scrw;
	int	  scrh;
	char  dirflags;
	char  defaulttool[80];
	char  showdelay;
	char  viewbits;
	char  fadetime;
	char  hiddenbit;
	char  showpat[40];
	char  hidepat[40];
	char  icontype;
	char  scrclktype;
	char  showfree;
	char  fontsizes[NUMFONTS];
	char  fontbufs[NUMFONTS][40];
	char  dateformat;
	int	  gadgetrows;
	U16	  displaylength[2][16];
	S16	  windowdelta;
	char  sortmethod[2];
	char  separatemethod[2];
	short wbwinx, wbwiny;
	short scr_winw, scr_winh;
	char  pubscreen_name[80];
	char  portname[30];
};

struct SearchResult
{
	char * position;
	int	   size;
	int	   lines;
	int	   lastLinePosition;
};

struct ColourTable
{
	U32 red;
	U32 green;
	U32 blue;
	U8	pen;
	S8	alloc;
};

#ifdef __GNUC__
#ifdef __PPC__
#pragma pack()
#endif
#elif defined( __VBCC__ )
#pragma default - align
#endif

#include <dopus/dopusmessage.h>

#endif /* DOPUS_STRUCTURES */
