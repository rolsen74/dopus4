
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

#ifndef INC_EXTERN_H
#define INC_EXTERN_H

extern PLANEPTR					   drag_bob_buffer;		/* BOB buffer */
extern PLANEPTR					   drag_bob_savebuffer; /* BOB background save buffer */
extern struct RecursiveDirectory * first_recurse;		/* First recursive directory pointer */
extern struct dopusgadgetbanks *   dopus_firstgadbank;	/* The first gadget bank */
extern struct dopusgadgetbanks *   dopus_curgadbank;	/* The current gadget bank */
extern struct DirectoryWindow *	   dopus_specialwin[2]; /* Special buffer for each window */
extern struct DirectoryWindow *	   dopus_firstwin[2];	/* First buffer in each window */
extern struct DirectoryWindow *	   dopus_oldwin[2];		/* Last buffer displayed */
extern struct DirectoryWindow *	   dopus_curwin[2];		/* Currently displayed buffer */
extern struct SignalSemaphore *	   ss;
extern struct NotifyRequest *	   dos_notify_req[2];  /* Notify requests for both windows */
extern struct dopusfiletype *	   dopus_firsttype;	   /* The first filetype */
extern struct DOpusRemember *	   recurse_dir_key;	   /* Memory key for RecursiveDirectory's */
extern struct DOpusRemember *	   filetype_key;	   /* Memory key for filetype list */
extern struct DOpusRemember *	   rec_pathkey;		   /* Memory key for dir list */
extern struct DOpusRemember *	   border_key;		   /* Memory key for border data */
extern struct path_complete		   completion[2];	   /* Path-name completion data */
extern struct DirWindowPars		   func_reselection;   /* Reselection data */
extern struct RememberData *	   remember_data;	   /* Storage for remembered data */
extern struct StringExtend		   requester_stringex; /* Path fields StringExtension */
extern struct StringExtend		   string_extend;	   /* Path fields StringExtension */
extern struct ExtNewScreen		   main_scr;		   /* Main screen */
extern struct ExtNewWindow		   main_win;		   /* Main window */
extern struct IntuiMessage *	   IMsg;			   /* Main IntuiMessage pointer */
extern struct dopushotkey *		   dopus_firsthotkey;  /* The first hotkey */
extern struct dopushotkey *		   dopus_globalhotkey; /* The last hotkey function */
extern struct CommandList		   commandlist[];
extern struct ColourTable		   screen_pens[16]; /* Colour pen table */
extern struct DiskObject *		   user_appicon;	// HUX: User selected app icon
extern struct DiskObject *		   icontable[4];
extern struct StringData		   stringdata;			  /* String data */
extern struct StringInfo		   path_stringinfo[2];	  /* Path fields StringInfos */
extern struct IntuiText *		   menu_intuitext;		  /* IntuiText for custom menu items */
extern struct Rectangle			   scr_scroll_borders[2]; /* Scroll borders for dir windows */
extern struct AppWindow *		   dopus_appwindow;		  /* AppWindow */
extern struct PopupMenu *		   sortmenu;			  /* Sort pop-up menu */
extern struct Directory *		   func_single_entry;	  /* Single entry to operate on */
extern struct Directory *		   last_selected_entry;	  /* The last entry selected */
extern struct Directory			   dos_global_entry;	  /* Global single file entry */
extern struct DateStamp			   dos_copy_date;		  /* DateStamp of file last copied */
extern struct RMBGadget			   mainrmbgads[7];		  /* Screen right mouse button gadgets */
extern struct IOStdReq *		   input_req;			  /* Input IO Request block */
extern struct TextFont *		   scr_font[NUMFONTS];	  /* Fonts used in screen display */
extern struct RastPort *		   main_rp;				  /* Main window RastPort */
extern struct MenuItem *		   menu_menuitem;		  /* Custom menu items */
extern struct DrawInfo *		   DRI;
extern struct RastPort			   drag_bob_rastport; /* Rastport used to render BOB */
extern struct GelsInfo			   drag_gelsinfo;	  /* GelsInfo structure for BOB */
extern struct PropInfo			   vert_propinfo[2];  /* Vertical slider PropInfo */
extern struct PropInfo			   horiz_propinfo[2]; /* Horizontal slider PropInfo */
extern struct PropInfo			   drive_propinfo;	  /* Drive banks slider PropInfo */
extern struct PropInfo			   gadget_propinfo;	  /* Gadget banks slider PropInfo */
extern struct TextAttr			   main_screen_attr;  /* Main screen font */
extern struct TextAttr			   screen_attr;		  /* General screen font */
extern struct TextAttr			   menu_attr;		  /* Menu font */
extern struct RastPort			   dir_rp[2];		  /* Directory window RastPorts */
extern struct recpath *			   rec_firstpath;	  /* Directory path list pointer */
extern struct MsgPort *			   hotkeymsg_port;	  /* Messages to the hotkey task */
extern struct MsgPort *			   clockmsg_port;	  /* Messages to the clock task */
extern struct MsgPort *			   general_port;	  /* General Message Port */
extern struct MsgPort *			   applibport;
extern struct MsgPort *			   arexx_port;		   /* ARexx Port */
extern struct MsgPort *			   count_port;		   /* Port to establish run count */
extern struct MsgPort *			   appmsg_port;		   /* AppObject Message Port */
extern struct Process *			   main_proc;		   /* Main Process */
extern struct VSprite			   drag_dummy_sprite1; /* Dummy sprite 1 for GELs list */
extern struct VSprite			   drag_dummy_sprite2; /* Dummy sprite 2 for GELs list */
extern struct VSprite			   drag_sprite;		   /* VSprite used for dragging */
extern struct TagItem			   mainscreen_tags[];  /* Tags for the main screen */
extern struct TagItem			   mainwindow_tags[];  /* Tags for the main window */
extern struct Border *			   gadget_sel_border;  /* Borders for main gadgets */
extern struct Border *			   gadget_unsel_border;
extern struct Border *			   gadget_dog_sel_border; /* Main gadgets with dog-ears */
extern struct Border *			   gadget_dog_unsel_border;
extern struct Border *			   drive_bank_sel_border; /* Borders for the drive bank */
extern struct Border *			   drive_bank_unsel_border;
extern struct Border *			   drive_sel_border; /* Borders for drive gadgets */
extern struct Border *			   drive_unsel_border;
extern struct Screen *			   fontscreen;		/* Font display screen */
extern struct Screen *			   MainScreen;		/* Main screen */
extern struct Window *			   ansiread_window; /* Window for rendering ANSI text */
extern struct Window *			   reqoverride;		/* Pointer for SimpleRequest window */
extern struct Window *			   fontwindow;		/* Window for font display */
extern struct Window *			   Window;			/* Main window */
extern struct Config *			   config;			/* Configuration structure */
extern struct Locale *			   locale;
extern struct Gadget *			   iconifygadget;	   /* Iconify Gagdet for main window */
extern struct Gadget *			   drive_gadgets;	   /* Drive gadgets */
extern struct Gadget *			   main_gadgets;	   /* Custom gadgets */
extern struct Gadget			   iconbutpropgad;	   /* Button iconify slider */
extern struct Gadget			   screen_gadgets[24]; /* General screen gadgets */
extern struct Gadget			   path_strgadget[2];  /* Path field gadgets */
extern struct Gadget			   horiz_propgad[2];   /* Horizontal slider gadgets */
extern struct Gadget			   vert_propgad[2];	   /* Vertical slider gadgets */
extern struct Gadget			   drive_propgad;	   /* Drive banks slider gadget */
extern struct Gadget			   gadget_propgad;	   /* Gadget banks slider gadget */
extern struct Gadget			   size_gadgets[];
extern struct BitMap			   drag_bob_bitmap; /* Bitmap used to render BOB */
extern struct Image *			   iconifyimage;	/* Iconify Image for main window */
extern struct Image				   appicon_image;
extern struct Image				   horiz_propimage[2];				/* Horizontal slider Image */
extern struct Image				   vert_propimage[2];				/* Vertical slider Image */
extern struct Image				   gadget_propimage;				/* Gadget banks slider Image */
extern struct Image				   drive_propimage;					/* Drive banks slider Image */
extern struct Help *			   dopus_firsthelp;					/* The first help message */
extern struct Task *			   hotkey_task;						/* HotKey Task */
extern struct Task *			   clock_task;						/* Clock Task */
extern struct Menu				   menu_menus[5];					/* Custom menus */
extern struct Bob				   drag_bob;						/* BOB used for dragging */
extern char *					   str_last_rexx_result;			/* Last ARexx result */
extern char *					   str_select_pattern[4];			/* Four different Select patterns */
extern char *					   str_last_statustext;				/* Last status text displayed */
extern char *					   str_arexx_command;				/* Entered ARexx command string */
extern char *					   str_space_string;				/* 255 spaces in a string */
extern char *					   copybuffer;						/* Global file copy buffer for CopyFile() in main5.c */
extern char *					   rexx_pathbuffer[2];				/* Path buffer of an ARexx argument */
extern char *					   rexx_args[16];					/* ARexx arguments */
extern char *					   menu_itemnames;					/* Names of the menu items */
extern char						   menu_spaceitemnames[5][80];		/* Space background of menu items */
extern char						   func_external_file[1024];		/* External file to operate on */
extern char						   func_single_file[FILEBUF_SIZE];	/* Single file to operate on */
extern char						   str_hunt_name_parsed[164];		/* Hunt file parsed */
extern char						   str_config_basename[256];		/* Configuration file path name */
extern char						   str_arexx_portname[30];			/* ARexx Port name */
extern char						   str_version_string[30];			/* Current version string */
extern char						   str_filter_parsed[84];			/* File filter parsed */
extern char						   str_search_string[80];			/* String to search for */
extern char						   dos_notify_names[2][1024];		/* Notify requests name buffers */
extern char						   str_dopusrt_path[256];			/* DOpusRT path name */
extern char						   dos_copy_comment[80];			/* Comment of file last copied */
extern char						   str_config_file[256];			/* Configuration file */
extern char						   str_select_info[128];			/* Status bar text for selection info */
extern char						   str_undobuffer[UNDOBUF_SIZE];	/* General undo buffer for string gads */
extern char						   str_pathbuffer[2][PATHBUF_SIZE]; /* Path fields buffers */
extern char						   str_arcorgname[FILEBUF_SIZE];
extern char						   str_hunt_name[80]; /* File name to hunt for */
extern char						   formatstring[FORMATSTR_SIZE];
extern char						   gadgetstring[100];
extern char						   str_filter[40];	   /* File filter for searching */
extern BPTR						   dopusprint_segment; /* Segment pointer for ConfigOpus */
extern BPTR						   configopus_segment; /* Segment pointer for ConfigOpus */
extern BPTR						   ramdisk_lock;	   /* Lock on RAM: */
extern BPTR						   old_pr_cis;		   /* Old pr_CIS pointer */
extern BPTR						   old_pr_cos;		   /* Old pr_COS pointer */
extern STR						   config_replyport_basename;
extern STR						   str_protbits;
extern STR						   modifynames[];
extern S32						   scrdata_old_offset_store; /* Stored offset in directory window */
extern S32						   nil_file_handle;			 /* Handle on the NIL: device */
extern S32						   rexx_result_code;		 /* Return code for ARexx functions */
extern S32						   rexx_arg_value[16];		 /* Argument values */
extern S32						   rexx_return_value;		 /* RC for ARexx functions */
extern S32						   global_swap_window;		 /* Active window changed */
extern S32						   glob_unprotect_all;		 /* Unprotect all files */
extern S32						   replacedirs;				 /* Replace dirs instead of merging */
extern S32						   docky;
extern PTR						   windowptr_save;			/* Saved Window Pointer */
extern PTR						   general_memory_pool;		/* Memory pool for general stuff */
extern PTR						   old_pr_consoletask;		/* Old pr_ConsoleTask pointer */
extern PTR						   dir_memory_pool;			/* Memory pool for allocations */
extern PTR						   help_memory_pool;		/* Memory pool for help files */
extern PTR						   filetype_memory_pool;	/* Memory pool for filetype list */
extern PTR						   menu_memory_pool;		/* Memory pool for menus */
extern U16 *					   nullpalette;				/* Pointer to a black palette */
extern U64						   dos_global_bytecount;	/* Global byte count from recursive op */
extern U64						   dos_global_copiedbytes;	/* Bytes copied in a recursive op */
extern U64						   dos_global_deletedbytes; /* Bytes copied in a recursive op */
extern U32						   dos_global_blocksneeded; /* Number of blocks needed to copy */
extern U32						   dos_global_files;		/* Number of files found in recursive op */
extern U32						   dos_copy_protection;		/* Protection of file last copied */
extern U32						   data_colorclock;			/* Color clock value for this system */
extern U32						   xadoverwrite;
extern U32						   xadskipall;
extern U32						   xadnoabs;
extern U32						   xadmaketree;
extern U32						   appID;
extern U32						   time_current_sec;		  /* Current Second (from Intuition) */
extern U32						   time_current_micro;		  /* Current Micro (from Intuition) */
extern U32						   time_previous_sec;		  /* Previous Second (from Intuition) */
extern U32						   time_previous_micro;		  /* Previous Micro (from Intuition) */
extern U32						   status_flags;			  /* Various status bits */
extern U32						   func_global_function;	  /* Global function number */
extern U32						   rexx_signalbit;			  /* Signal bit for ARexx port */
extern U16						   scrdata_diskname_width[2]; /* Width of each diskname display */
extern U16						   scrdata_diskname_height;	  /* Height of the diskname displays */
extern U16						   scrdata_diskname_ypos;	  /* Y-Position of the diskname displays */
extern U16						   scrdata_diskname_xpos[2];  /* X-Position of each diskname display */
extern U16						   scrdata_dispwin_width[2];  /* Displayed width in each window */
extern U16						   scrdata_dispwin_height;	  /* Height of directory windows */
extern U16						   scrdata_dispwin_left[2];	  /* Left edge of directory windows */
extern U16						   scrdata_dispwin_xpos[2];	  /* Left edge of text in windows */
extern U16						   scrdata_dispwin_ypos;	  /* Y-Position of directory windows */
extern U16						   scrdata_dispwin_nchars[2]; /* Width of each window in characters */
extern U16						   scrdata_dispwin_lines;	  /* Number of lines in each window */
extern U16						   scrdata_dispwin_center;	  /* Center of the two windows */
extern U16						   scrdata_dirwin_xpos[2];	  /* Rendered X-Position of each window */
extern U16						   scrdata_dirwin_ypos[2];	  /* Rendered Y-Position of each window */
extern U16						   scrdata_dirwin_width[2];	  /* Rendered width of each window */
extern U16						   scrdata_dirwin_bottom;	  /* Rendered bottom of each window */
extern U16						   scrdata_dirwin_height;	  /* Rendered height of directory windows */
extern U16						   scrdata_dirwin_center;	  /* Rendered center of the two windows */
extern U16						   scrdata_status_width;	  /* Width of the status bar */
extern U16						   scrdata_status_height;	  /* Height of the status bar */
extern U16						   scrdata_status_xpos;		  /* X-Position of the status bar */
extern U16						   scrdata_status_ypos;		  /* Y-Position of the status bar */
extern U16						   scrdata_gadget_offset;	  /* X-Offset of entire gadget display */
extern U16						   scrdata_gadget_width;	  /* Width of the custom gadgets */
extern U16						   scrdata_gadget_xpos;		  /* X-Position of the custom gadgets */
extern U16						   scrdata_gadget_ypos;		  /* Y-Position of the custom gadgets */
extern U16						   scrdata_drive_width;		  /* Width of the drive gadgets */
extern U16						   scrdata_clock_width;		  /* Width of the clock bar */
extern U16						   scrdata_clock_height;	  /* Height of the clock bar */
extern U16						   scrdata_clock_xpos;		  /* x-pos of the clock bar */
extern U16						   scrdata_clock_ypos;		  /* y-pos of the clock bar */
extern U16						   scrdata_font_xsize;		  /* X-Size of the dir window font */
extern U16						   scrdata_font_ysize;		  /* Y-Size of the dir window font */
extern U16						   scrdata_font_baseline;	  /* Baseline of the dir window font */
extern U16						   scrdata_prop_height;		  /* Height of the vertical sliders */
extern U16						   scrdata_scr_height;		  /* Main screen/window height */
extern U16						   scrdata_xoffset;			  /* General x-offset */
extern U16						   scrdata_yoffset;			  /* General y-offset */
extern U16						   scrdata_width;			  /* Display width */
extern U16						   scrdata_height;			  /* Display height */
extern U16						   scrdata_string_height;	  /* Height of the path string gadgets */
extern U16						   scrdata_gadget_height;	  /* Height of the custom gadgets */
extern U16						   scrdata_norm_width;		  /* Normal width of the display */
extern U16						   scrdata_norm_height;		  /* Normal height of the display */
extern U16						   scr_gadget_bank_count;	  /* Number of button banks */
extern U16						   scr_gadget_rows;			  /* Number of button rows */
extern U16						   scr_min_width;			  /* Minimum window width */
extern U16						   scr_min_height;			  /* Minimum window height */
extern U16						   pageflip_data1[5];
extern U16						   pageflip_data2[3];
extern S16						   rexx_argcount;		   /* ARexx argument count */
extern S16						   data_drive_offset;	   /* Current drive offset */
extern S32						   system_dopus_runcount;  /* Run count of this copy */
extern S32						   recurse_max_depth;	   /* Maximum depth reached */
extern S32						   askeach;				   /* Should replace requester be displayed */
extern S32						   search_flags;		   /* Search flags */
extern S32						   autoskip;			   /* Should files be automatically owerwritten */
extern U8						   data_buffer_count[2];   /* Number of buffers in each window */
extern U8						   scrdata_statustext_pos; /* Status text positioning */
extern U8						   scrdata_is_pal;		   /* Indicates PAL or NTSC system */
extern U8						   menu_real_number[5];	   /* The real ordinal number of each menu */
extern U8						   func_entry_deleted;	   /* Indicates entry was deleted */
extern U8						   rexx_global_flag;	   /* Signifies an ARexx command */
extern U8						   beepwave[];
extern U8						   xadflags;
extern S8						   config_changed;		  /* Configuration has been changed */
extern S8						   data_active_window;	  /* Active directory window */
extern S8						   data_gadgetrow_offset; /* Gadget row offset */
extern S8						   status_iconified;	  /* Current iconified status */
extern S8						   status_configuring;	  /* Configuring status */
extern S8						   status_publicscreen;	  /* Are we on a public screen? */
extern S8						   status_haveaborted;	  /* The abort sequence has been hit */
extern S8						   status_rexxabort;	  /* Abort flag for ARexx scripts */
extern S8						   status_justabort;	  /* Have we just aborted? */
extern S8						   status_previousabort;  /* Did we abort a while ago ? */

#endif // INC_EXTERN_H
