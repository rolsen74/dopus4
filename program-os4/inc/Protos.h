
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

#ifndef INC_PROTOS_H
#define INC_PROTOS_H

// -- about.c
void about ( void );

// -- arbiter.c
S32				ra_progresswindow_close ( void );
S32				ra_progresswindow_update_one ( S64, S64, STR );
S32				ra_progresswindow_update_two ( S32 );
S32				install_arbiter ( void );
S32				arbiter_process ( STR, S32, struct ExecBase * );
S32				arbiter_command ( U32, U32, U32, S64, S64, PTR, char );
Object *		ra_progresswindow_build ( STR, S32, char );
struct Window * ra_progresswindow_open ( Object * );

// -- archive.c
S32	 readarchive ( struct DirectoryWindow *, S32 );
void freearchive ( struct DirectoryWindow * );
S32	 unarcfiledir ( struct DirectoryWindow *, STR, STR, STR );
S32	 getsourcefromarc ( struct DirectoryWindow *, STR, STR, S32 );
void arcfillfib ( struct FileInfoBlock *, struct Directory * );
void removetemparcfile ( STR );
void remove_arbiter ( void );
U32	 extractarchive ( STR, STR, STR );

// -- assembly.c
S32 smartcountlines ( struct ViewData * );
S32 ansicountlines ( struct ViewData * );
S32 countlines ( struct ViewData * );

// -- buffers.c
void					 allocdirbuffers ( S32 );
void					 refreshwindow ( S32, S32 );
void					 check_old_buffer ( S32 );
void					 makespecialdir ( S32, STR );
void					 startgetdir ( S32, S32 );
void					 go_to_buffer ( S32, struct DirectoryWindow * );
S32						 replacepart ( STR, STR, STR );
struct DirectoryWindow * findbuffer ( STR, S32, S32, S32 );
void					 advancebuf ( S32, S32 );
S32						 checkcurrentbuffer ( S32 );
void					 incrementbuf ( S32, S32, S32 );
void					 swapdirwin ( void );
void					 dolistbuffers ( S32 );
void					 clearbuffers ( void );
void					 userentrymessage ( struct DirectoryWindow *, struct Directory *, S32 );
BOOL					 drain_userentry_replies ( BOOL );
S32						 bringinbuffer ( STR, S32, S32 );
void					 renamebuffers ( STR, STR );

// -- complete.c
void do_path_completion ( S32, U16 );

// -- custom.c
S32				   handlefunctionss ( STR, STR, STR, struct dopusfuncpar *, struct function_data * );
S32				   closescriptfile ( struct dopusfuncpar *, S32, struct function_data * );
S32				   buildcustfunc ( STR, S32, STR, int *, S32, S32, S32, struct function_data * );
S32				   getfunction ( STR, char ** );
S32				   filloutdummy ( STR, struct Directory * );
S32				   customthing ( STR, STR, STR, struct dopusfuncpar *, struct function_data * );
S32				   openscriptfile ( struct dopusfuncpar *, struct function_data * );
S32				   getdummyfile ( struct Directory *, STR, S32 );
struct Directory * custgetfirst ( struct function_data * );
S32				   addfilename ( STR, STR, STR, S32 );
void			   custunselect ( struct Directory *, S32, struct function_data * );
void			   custnextsel ( struct Directory ** );
struct Directory * custgetfirst ( struct function_data * );
S32				   getdummypath ( STR, S32, S32 );
S32				   check_dest_path ( struct function_data * );
void			   build_default_string ( STR, STR, STR, STR, STR, S32 );
struct Directory * reload_file ( S32, STR );
void			   addreqfilename ( STR, S32, S32 );
void			   dofunctionstring ( STR, STR, STR, struct dopusfuncpar * );
void			   do_title_string ( STR, STR, S32, STR, S32 );
void			   defaultpar ( struct dopusfuncpar * );

// -- dirtree.c
S32	 build_tree ( struct RecursiveDirectory * );
void draw_dirtree_gfx ( struct RastPort *, S32, S32, S32 );
void dotree ( S32 );

// -- doerror.c
void dostatustext ( STR );
S32	 doerror ( S32 );
void okay ( void );
void myabort ( void );
void geterrorstring ( STR, S32, S32 );
S32	 checkerror ( STR, STR, S32 );
void geterrorhelp ( S32 );
void dofilename ( STR );

// -- doidcmp.c
void				  doidcmp ( void );
void				  copydirwin ( struct DirectoryWindow *, struct DirectoryWindow *, S32 );
S32					  isinwindow ( S32, S32 );
struct IntuiMessage * getintuimsg ( void );
void				  flushidcmp ( void );

// -- getusage.c
S32 getusage ( void );

// -- iffload.c
S32 WaitForMouseClick ( struct Window * );
S32 LoadPic ( STR );

// -- launchexternal.c
void setup_externals ( void );
void dopus_print ( S32, struct DOpusArgsList *, S32, STR, struct ViewData * );
void doconfig ( void );
void fill_out_visinfo ( struct VisInfo *, struct Screen * );
S32	 dopus_iconinfo ( STR );

// -- main.c
void			  allocstrings ( void );
void			  allocdragbuffers ( void );
void			  drawscreen ( void );
void			  freedragbuffers ( void );
BOOL			  read_configuration ( S32 );
char *			  astring ( S32 );
void			  read_data_files ( S32 );
struct TextFont * getfont ( STR, int *, S32, S32 );
void			  setupdisplay ( S32 );
void			  get_config_file ( STR, STR, S32 );
S32				  get_data_file ( STR, STR, S32 );
S32				  SetUp ( S32 );

// -- main1.c
S32	 readsetup ( STR );
void getdefaultconfig ( void );
void fixcstuff ( struct ConfigStuff * );
void cstufffix ( struct ConfigStuff * );
S32	 savesetup ( STR );

// -- main2.c
S32	 doposprop ( S32 );
void doposhprop ( S32 );
void getprotdatelengths ( struct RastPort * );
void fixhorizprop ( S32 );
S32	 getdir ( struct DirectoryWindow *, S32, S32 );
void checkdir ( STR, struct Gadget * );
void displaydir ( S32 );
void fixprop ( S32 );
void freedir ( struct DirectoryWindow *, S32 );
void verticalscroll ( S32, S32 );
void horizontalscroll ( S32, S32 );
void findfirstsel ( S32, S32 );
void findfirstchar ( S32, char );
void fixvertprop ( S32 );
void nodayseedate ( struct DateStamp *, STR, S32 );
void builddisplaystring ( struct Directory *, STR, S32 );
void entry_text ( S32, struct Directory *, STR, S32, S32, S32 );
void setsizedisplen ( struct RastPort * );
void displaydirgiven ( S32, struct Directory *, char );
void endfollow ( S32 );
void buildkmgstring ( STR, U64, S32, S32 );
void doinfodisplay ( struct Directory *, S32 );
void display_entry ( struct Directory *, S32, S32, S32 );

// -- main3.c
void			   busy ( void );
void			   unbusy ( void );
struct Directory * addfile ( struct DirectoryWindow *, S32, STR, S64, S32, struct DateStamp *, STR, S32, S32, S32, STR,
							 struct Directory *, U16, U16 );
void			   removefile ( struct Directory *, struct DirectoryWindow *, S32, S32 );
S32				   doroot ( STR, S32 );
void			   free_file_memory ( struct Directory * );
S32				   namesort ( STR, STR );
char *			   getstrafternum ( STR );
S32				   doparent ( STR, S32 );
S32				   dorun ( STR, S32, S32 );
void			   sortdir ( struct DirectoryWindow *, S32 );

// -- main4.c
void   doarrowgadgets ( struct Gadget *, S32 );
void   rectfill ( struct RastPort *, S32, S32, S32, S32 );
void   dolittlegads ( struct Gadget *, STR, S32 );
S32	   checkscreenmode ( U32 );
char * isicon ( STR );
S32	   dateformat ( S32 );
S32	   isvalidwindow ( S32 );
S32	   iconwrite ( S32, STR );
S32	   copyicon ( STR, STR, int * );
S32	   readfile ( STR, char **, S64 * );
void   makermbgad ( struct RMBGadget *, struct Gadget *, S32 );
void   makedir ( S32 );
char * getarexxpath ( S32, S32, S32, S32 );
S32	   getnewprot ( S32, S32, S32 );

// -- main5.c
struct Directory * findfile ( struct DirectoryWindow *, STR, int * );
struct Directory * checktot ( struct DirectoryWindow * );
struct Directory * checkdevtot ( struct DirectoryWindow * );
struct Directory * checkdirtot ( struct DirectoryWindow * );
struct Directory * checkalltot ( struct DirectoryWindow * );
S32				   check_key_press ( struct dopusfunction *, U16, U16 );
void			   update_buffer_stamp ( S32, S32 );
S32				   copyfile ( STR, STR, int *, STR, S32 );
S32				   delfile ( STR, STR, STR, S32, S32 );
S32				   getwildrename ( STR, STR, STR, STR, size_t );

// -- main6.c
void   fixhlen ( S32 );
S32	   getpal ( void );
void   startnotify ( S32 );
void   endnotify ( S32 );
char * get_our_pubscreen ( void );
void   endnotifies ( void );
void   startnotifies ( void );
S32	   isvalidgad ( struct newdopusfunction * );
S32	   dormbgadget ( S32, S32, struct newdopusfunction *, struct newdopusfunction * );
void   quickfixmenus ( void );
S32	   gadgetfrompos ( S32, S32 );
char * getfiledescription ( STR, S32 );
void   change_port_name ( STR );
void   get_printdir_data ( struct PrintDirData * );

// -- main7.c
char DUnpack ( STR, S32, STR, char );
S32	 doplay8svx ( STR, S32 );
void dosound ( S32 );
void handle8svxerror ( S32 );
void kill8svx ( void );
S32	 doplay8svxold ( STR, S32 );

// -- main8.c
void			fix_rmb_gadgets ( void );
void			removewindowgadgets ( struct Window * );
void			layoutcenter ( S32 );
void			getprot ( S32, STR );
void			dosizedirwindows ( S32 );
void			sizedirwindow_gfx ( S32 );
void			fix_stringex ( struct StringExtend * );
S32				checkexec ( STR );
void			newcli ( STR );
S32				getprotval ( STR );
S32				checkexistreplace ( STR, STR, S32, struct DateStamp *, S32, S32 );
struct Gadget * addreqgadgets ( struct RequesterBase *, struct TagItem **, S32, int * );
void			fix_requester ( struct RequesterBase *, STR );
void			set_reqobject ( struct TagItem *, U32, U32 );

// -- main9.c
void get_colour_table ( void );
void do3dbox ( struct RastPort *, S32, S32, S32, S32 );
void SetDrawModes ( struct RastPort *, U8, U8, U8 );
void free_colour_table ( void );
S64	 bytes ( STR, S64 *, int * );

// -- main10.c
struct MsgPort * CreateUniquePort ( STR, STR, int *, S32 );
void			 initdatetime ( struct DateTime *, STR, STR, S32 );
U32				 clone_screen ( struct Screen *, struct ExtNewScreen * );
void			 checksize ( S32 );
void			 copy_datestamp ( struct DateStamp *, struct DateStamp * );
void			 setcurdir ( S32 );
void			 doarexx ( S32 );
void			 dodevicelist ( S32 );
char *			 parsedatetime ( STR, STR, STR, int *, S32 );

// -- main11.c
void iconify ( S32, S32, S32 );
void iconstatustext ( STR, S32 );
S32	 getmaxmem ( U32 );
void cleanupiconify ( void );

// -- main12.c
PTR	 doAllocVec ( U32, U32 );
void getsizestring ( STR, U64, S32 );
void dodiskinfo ( STR );

// -- main13.c
void seename ( S32 );
void displayname ( S32, S32 );
S32	 getroot ( STR, struct DateStamp * );
void seedate ( struct DateStamp *, STR, S32, S32 );
BPTR getrootlock ( BPTR );
void relabel_disk ( S32, STR );
S32	 setdate ( STR, struct DateStamp * );
BOOL strtostamp ( STR, STR, struct DateStamp * );

// -- main14.c
S32					 expand_path ( STR, STR );
struct ExamineData * examineobject ( STR );
S32					 checkexist ( STR, int * );
void				 doassign ( S32 );
S32					 checksame ( STR, STR, S32 );
S32					 checkdest ( S32 );

// -- main15.c
void initclock ( void );
S32	 internal_function ( S32, S32, STR, STR );
void ftype_doubleclick ( STR, STR, S32 );
S32	 checklastsaved ( void );
S32	 checkdefaults ( void );
void do_parent_root ( S32 );
S32	 checknewconfig ( void );
S32	 filesearch ( STR, int *, S32 );
void dragcompgad ( S32, S32 );

// -- main16.c
void readhelp ( char * file );
void dohelp ( STR, STR, S32, S32, STR );
void setdirsize ( struct Directory *, S64, S32 );
void checkstringgads ( S32 );
S32	 showfont ( STR, S32, S32 );
S32	 checkisfont ( STR, STR, S32 );
void cleanup_fontdisplay ( void );
void doreadhelp ( STR );

// -- main17.c
S32	 rexxdisp ( struct RexxMsg *, struct CommandList *, STR );
void dopustofront ( void );
void removeargstring ( S32 );
S32	 parse ( STR );
void rexx_return ( struct RexxMsg *, S64 );
void dopustoback ( void );
void modify ( U8 * );
void dopustoback ( void );

// -- main18.c
S32 recursedir ( STR, STR, S32, S32 );
S32 addrecurse ( struct DOpusRemember **, STR, STR, S32, PTR, PTR, BPTR, struct FileInfoBlock *, struct Directory *,
				 struct DirectoryWindow * );

// -- main19.c
S32					   simplerequest ( U32 image, STR txt, ... );
S32					   whatsit ( STR, S32, STR, STR );
void				   doreselect ( struct DirWindowPars *, S32 );
void				   makereselect ( struct DirWindowPars *, S32 );
struct dopusfiletype * checkfiletype ( STR, S32, S32 );
void				   shutthingsdown ( S32 );
S64					   typesearch ( S32, STR, S32 );
int					   typesearch_buffer ( char *, int, char *, S32, struct SearchResult * );
S32					   dochecktype ( struct dopusfiletype *, STR, S32, struct ExamineData * );
S32					   dorequest ( struct DOpusSimpleRequest *, STR, char **, int *, struct Window * );
S32					   checkfiletypefunc ( STR, S32 );
S32					   checktypechars ( S32, STR, S32 );
void				   hilite_req_gadget ( struct Window *, U16 );

// -- main20.c
void quit ( void );
void freedynamiccfg ( void );
void freefont ( S32 );
S32	 checkwindowquit ( void );
void remclock ( void );
void closedisplay ( void );
void dotaskmsg ( struct MsgPort *, S32, S32, S32, STR, S32 );
void freehelp ( void );
void removehotkeys ( void );

// -- main21.c
void		   init_menus ( void );
void		   layout_menus ( void );
void		   nextdrives ( void );
void		   setupgadgets ( void );
void		   drawgadgets ( S32, S32 );
S32			   gettextlength ( struct TextFont *, STR, int *, S32 );
void		   fixgadgetprop ( void );
S32			   dotextlength ( struct RastPort *, STR, int *, S32 );
void		   doposdriveprop ( void );
void		   doposgadgetprop ( S32 );
void		   drawgadgetcorner ( struct RastPort *, S32, S32 );
void		   fix_gadget_highlight ( struct newdopusfunction *, struct Gadget *, S32 );
void		   drawcornerimage ( struct RastPort *, S32, S32, S32, S32, S32 );
void		   get_bar_item ( struct MenuItem *, struct MenuItem *, struct Image * );
struct Image * get_bar_image ( S32, S32 );

// -- main22.c
S32 dofilefunction ( S32, S32, STR, STR, S32, S32, S32 );

// -- makelinkdata.c
S32 makelink ( S32 );

// -- parentmulti.c
S32 do_parent_multi ( STR, S32 );
S32 get_multi_volume ( BPTR, char **, struct DOpusRemember ** );

// -- popupmenu.c
void initlistermenu ( void );
void handlelistermenu ( S32 );

// -- protectdata.c
void do_prot_display ( S32, Object_Border *, struct Gadget * );
S32	 getprotectdata ( int *, int * );

// -- reaction.c
S32 ra_simplerequest ( STR, STR, U32 );

// -- recurse.c
S32 recursive_getbytes ( STR, S32, S32 );
S32 recursive_delete ( STR );
S32 recursive_hunt ( STR );

// -- remember.c
void do_restore_config ( struct RememberData * );

// -- renamedata.c
S32 getrenamedata ( STR, STR, S32 );

// -- rexx.c
struct RexxMsg * rexx_command ( STR, struct RexxMsg * );
void			 rexx_dispatch ( S32 );
void			 rexx_set_return ( struct RexxMsg *, S32, STR );
void			 close_rexx_port ( void );
BOOL			 rexx_can_quit ( void );
void			 rexx_msg_reply ( struct RexxMsg * );

// -- searchdata.c
S32 get_search_data ( STR, int *, struct Window *, struct TextFont * );

// -- select.c
S32	 doactive ( S32, S32 );
void doselinfo ( S32 );
void updateselectinfo ( struct Directory *, S32, S32 );
S32	 unselect ( S32, struct Directory * );
S32	 makeactive ( S32, S32 );
S32	 dopus_select ( S32, S32 );
void dormbscroll ( S32 );
void doselection ( S32, S32 );
void doselect ( S32 );
void globalselect ( S32, S32 );
void globaltoggle ( S32 );
void unbyte ( S32 );
void getprotselvals ( STR, int * );
BOOL getseldatestamps ( STR, struct DateStamp *, struct DateStamp * );
void wildselect ( STR, S32, S32, S32 );
void wildselectthisone ( struct Directory *, S32, S32 );
void protselect ( S32, S32, S32, S32 );
void dateselect ( struct DateStamp *, struct DateStamp *, S32, S32 );
void checkselection ( struct Directory * );
void defselect ( S32, S32, S32 );

// -- selectdata.c
S32 getselectdata ( char **, int * );

// -- strings.c
void readstrings ( STR );
S32	 getkeyshortcut ( STR );

// -- strstri.c
STR strstri ( STR, STR );

// -- tasks.c
void	hotkeytaskcode ( void );
void	clocktask ( void );
CxObj * set_dopus_filter ( CxObj *, struct MsgPort *, STR, U16, U16, S32, S32 );
void	add_hotkey_objects ( CxObj *, struct MsgPort *, S32 );
void	set_hotkey ( CxObj *, U16, U16 );

// -- remember.c
void do_remember_config ( struct RememberData * );

// -- view.c
S32	 viewfile ( STR, STR, S32, STR, S32, S32 );
void close_viewers ( void );

// --
// My new files

// -- Resources
S32	 myOpenResources ( void );
void myCloseResources ( void );

#endif // INC_PROTOS_H
