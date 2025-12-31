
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
void about( void );

// -- arbiter.c
int ra_progresswindow_close( void );
int ra_progresswindow_update_one( int64, int64, STRPTR );
int ra_progresswindow_update_two( int32 );
int32 install_arbiter( void );
int32 arbiter_process( char *, int32, struct ExecBase * );
int32 arbiter_command( U32, U32, U32, int64, int64, PTR, char );
Object *ra_progresswindow_build( STRPTR, int32, char );
struct Window *ra_progresswindow_open( Object * );

// -- archive.c
int readarchive( struct DirectoryWindow *, int );
void freearchive( struct DirectoryWindow * );
BOOL unarcfiledir( struct DirectoryWindow *, const char *, char *, const char * );
BOOL getsourcefromarc( struct DirectoryWindow *, char *, char *, int );
void arcfillfib( struct FileInfoBlock *, struct Directory * );
void removetemparcfile( const char * );
void remove_arbiter( void );
U32 extractarchive( char *, char *, char * );

// -- assembly.c
int countlines(struct ViewData *);
int smartcountlines(struct ViewData *);
int ansicountlines(struct ViewData *);

// -- buffers.c
void allocdirbuffers( int );
void refreshwindow( int, int );
void check_old_buffer( int );
void makespecialdir( int, char * );
void startgetdir( int, int );
void go_to_buffer( int, struct DirectoryWindow * );
int replacepart( char *, char *, char * );
struct DirectoryWindow *findbuffer( char *, int, int, int );
void advancebuf( int, int );
int checkcurrentbuffer( int );
void incrementbuf( int, int, int );
void swapdirwin( void );
void dolistbuffers( int );
void clearbuffers( void );
void userentrymessage( struct DirectoryWindow *, struct Directory *, int );
int bringinbuffer( char *, int, int );
void renamebuffers( char *, char * );

// -- complete.c
void do_path_completion( int, U16 );

// -- custom.c
int handlefunctionss( char *, char *, char *, struct dopusfuncpar *, struct function_data * );
int closescriptfile( struct dopusfuncpar *, int, struct function_data * );
void parserunline( STRPTR, STRPTR, int );
int buildcustfunc( char *, int, char *, int *, int, int, int, struct function_data * );
int getfunction( char *, char ** );
int filloutdummy( char *, struct Directory * );
int customthing( char *, char *, char *, struct dopusfuncpar *, struct function_data * );
int openscriptfile( struct dopusfuncpar *, struct function_data * );
int getdummyfile( struct Directory *, STRPTR, int );
struct Directory *custgetfirst( struct function_data * );
int addfilename( char *, char *, char *, int );
void custunselect( struct Directory *, int, struct function_data * );
void custnextsel( struct Directory ** );
struct Directory *custgetfirst( struct function_data * );
int32 getdummypath( STRPTR, int, int );
int check_dest_path( struct function_data * );
void build_default_string( char *, char *, char *, char *, char *, int );
struct Directory *reload_file( int, char * );
void addreqfilename( char *, int, int );
void dofunctionstring( char *, char *, char *, struct dopusfuncpar * );
void do_title_string( char *, char *, int, char *, int );
void defaultpar( struct dopusfuncpar * );

// -- dirtree.c
int build_tree( struct RecursiveDirectory * );
void draw_dirtree_gfx( struct RastPort *, int, int, int );
void dotree( int );

// -- doerror.c
void dostatustext( char * );
int doerror( int );
void okay( void );
void myabort( void );
void geterrorstring( char *, int, int );
int checkerror( char *, char *, int );
void geterrorhelp( int );
void dofilename( char * );

// -- doidcmp.c
void doidcmp( void );
void copydirwin( struct DirectoryWindow *, struct DirectoryWindow *, int );
int isinwindow( int, int );
struct IntuiMessage *getintuimsg( void );
void flushidcmp( void );

// -- getusage.c
int getusage( void );

// -- iffload.c
int WaitForMouseClick( struct Window * );
int LoadPic( char * );

// -- launchexternal.c
void setup_externals( void );
void dopus_print( int, struct DOpusArgsList *, int, char *, struct ViewData * );
void doconfig( void );
void fill_out_visinfo( struct VisInfo *, struct Screen * );
int dopus_iconinfo( char * );

// -- main.c
void allocstrings( void );
void allocdragbuffers( void );
void drawscreen( void );
void freedragbuffers( void );
void read_configuration( int );
char *astring( int );
void read_data_files( int );
struct TextFont *getfont( char *, int *, int, int );
void setupdisplay( int );
void get_config_file( STRPTR, CONST_STRPTR, int );
int get_data_file( char *, const char *, int );
int SetUp( int );

// -- main1.c
int readsetup( char * );
void getdefaultconfig( void );
void fixcstuff( struct ConfigStuff * );
void cstufffix( struct ConfigStuff * );
int savesetup( char * );

// -- main2.c
int doposprop( int );
void doposhprop( int );
void getprotdatelengths( struct RastPort * );
void fixhorizprop( int );
int getdir( struct DirectoryWindow *, int, int );
void checkdir( char *, struct Gadget * );
void displaydir( int );
void fixprop( int );
void freedir( struct DirectoryWindow *, int );
void verticalscroll( int, int );
void horizontalscroll( int, int );
void findfirstsel( int, int );
void findfirstchar( int, char );
void fixvertprop( int );
void nodayseedate( struct DateStamp *, char *, int );
void builddisplaystring( struct Directory *, char *, int );
void entry_text( int, struct Directory *, char *, int, int, int );
void setsizedisplen( struct RastPort * );
void displaydirgiven( int, struct Directory *, char );
void endfollow( int );
void buildkmgstring( char *, unsigned long long, int, int );
void doinfodisplay( struct Directory *, int );
void display_entry( struct Directory *, int, int, int );

// -- main3.c
void busy( void );
void unbusy( void );
struct Directory *addfile( struct DirectoryWindow *, int, char *, long long, int, struct DateStamp *, char *, int, int, int, char *, struct Directory *, U16, U16);
void removefile( struct Directory *, struct DirectoryWindow *, int, int );
int doroot( char *, int );
void free_file_memory( struct Directory * );
int namesort( char *, char * );
char *getstrafternum( char * );
int doparent( char *, int );
int dorun( char *, int, int );
void sortdir( struct DirectoryWindow *, int );

// -- main4.c
void doarrowgadgets( struct Gadget *, int );
void rectfill( struct RastPort *, int, int, int, int );
void dolittlegads( struct Gadget *, STRPTR, int );
int checkscreenmode( U32 );
char *isicon( char * );
int dateformat( int );
int isvalidwindow( int );
int iconwrite( int, char * );
int copyicon( char *, char *, int * );
int readfile( char *, char **, int64 * );
void makermbgad( struct RMBGadget *, struct Gadget *, int );
void makedir( int );
char *getarexxpath( int, int, int, int );
int getnewprot( int, int, int );

// -- main5.c
struct Directory *findfile( struct DirectoryWindow *, char *, int * );
struct Directory *checktot(struct DirectoryWindow *);
struct Directory *checkdevtot(struct DirectoryWindow *);
struct Directory *checkdirtot(struct DirectoryWindow *);
struct Directory *checkalltot( struct DirectoryWindow * );
int check_key_press( struct dopusfunction *, U16, U16 );
void update_buffer_stamp( int, int );
int copyfile( char *, char *, int *, char *, int );
int delfile( char *, char *, char *, int, int );
int getwildrename( char *, char *, char *, char * );

// -- main6.c
void fixhlen( int );
int getpal( void );
void startnotify( int );
void endnotify( int );
char *get_our_pubscreen( void );
void endnotifies( void );
void startnotifies( void );
int isvalidgad( struct newdopusfunction * );
int dormbgadget( int, int, struct newdopusfunction *, struct newdopusfunction * );
void quickfixmenus( void );
int gadgetfrompos( int, int );
char *getfiledescription( char *, int );
void change_port_name( char * );
void get_printdir_data( struct PrintDirData * );

// -- main7.c
char DUnpack( char *, int, char *, char );
int doplay8svx( char *, int );
void dosound( int );
void handle8svxerror( int );
void kill8svx( void );
int doplay8svxold( char *, int );

// -- main8.c
void fix_rmb_gadgets( void );
void removewindowgadgets( struct Window * );
void layoutcenter( int );
void getprot( int, char * );
void dosizedirwindows( int );
void sizedirwindow_gfx( int );
void fix_stringex( struct StringExtend * );
int checkexec( char * );
void newcli( char * );
int getprotval( char * );
int checkexistreplace( char *, char *, int, struct DateStamp *, int, int );
struct Gadget *addreqgadgets( struct RequesterBase *, struct TagItem **, int, int * );
void fix_requester( struct RequesterBase *, char * );
void set_reqobject( struct TagItem *, U32, U32 );

// -- main9.c
void get_colour_table( void );
void do3dbox( struct RastPort *, int, int, int, int );
void SetDrawModes( struct RastPort *, U8, U8, U8 );
void free_colour_table( void );
int64 bytes( char *, int64 *, int * );

// -- main10.c
struct MsgPort *CreateUniquePort( CONST_STRPTR, STRPTR, int *, int );
void initdatetime( struct DateTime *, STRPTR, STRPTR, int );
U32 clone_screen( struct Screen *, struct ExtNewScreen * );
void checksize( int );
void copy_datestamp( struct DateStamp *, struct DateStamp * );
void setcurdir( int );
void doarexx( int );
void dodevicelist( int );
char *parsedatetime( char *, char *, char *, int *, int );

// -- main11.c
void iconify( int, int, int );
void iconstatustext( const char *, int );
int getmaxmem( U32 );
void cleanupiconify( void );

// -- main12.c
PTR doAllocVec( U32, U32 );
void getsizestring( char *, U64, int );
void dodiskinfo( char * );

// -- main13.c
void seename( int );
void displayname( int, int );
int getroot( char *, struct DateStamp * );
void seedate( struct DateStamp *, char *, int, int );
BPTR getrootlock( BPTR );
void relabel_disk( int, char * );
int setdate( char *, struct DateStamp * );
void strtostamp( char *, char *, struct DateStamp * );

// -- main14.c
int32 expand_path( CONST_STRPTR, STRPTR );
struct ExamineData *examineobject( char * );
int checkexist( char *, int * );
void doassign( int );
int checksame( char *, char *, int );
int checkdest( int );

// -- main15.c
void initclock( void );
int internal_function( int, int, char *, char * );
void ftype_doubleclick( char *, char *, int );
int checklastsaved( void );
int checkdefaults( void );
void do_parent_root( int );
int checknewconfig( void );
int filesearch( char *, int *, int );
void dragcompgad( int, int );

// -- main16.c
void readhelp( char *file );
void dohelp( char *, char *, int, int, char * );
void setdirsize( struct Directory *, long long, int );
void checkstringgads( int );
int showfont( char *, int, int );
int checkisfont( char *, char *, int );
void cleanup_fontdisplay( void );
void doreadhelp( char * );

// -- main17.c
int rexxdisp( struct RexxMsg *, struct CommandList *, char * );
void dopustofront( void );
void removeargstring( int );
int parse( STRPTR );
void rexx_return( struct RexxMsg *, long long );
void dopustoback( void );
void modify( U8 * );
void dopustoback( void );

// -- main18.c
int recursedir( STRPTR, STRPTR, int, int );
int addrecurse( struct DOpusRemember **, STRPTR, STRPTR, int, PTR, PTR, BPTR, struct FileInfoBlock *, struct Directory *, struct DirectoryWindow * );

// -- main19.c
int simplerequest( U32 image, STRPTR txt, ...) ;
int whatsit( char *, int, char *, char * );
void doreselect( struct DirWindowPars *, int );
void makereselect( struct DirWindowPars *, int );
struct dopusfiletype *checkfiletype( char *, int, int );
void shutthingsdown( int );
int64 typesearch( int, char *, int, char *, int );
int searchbuffer( char *, int, char *, int, int );
int dochecktype( struct dopusfiletype *, char *, int, struct ExamineData * );
int dorequest( struct DOpusSimpleRequest *, char *, char **, int *, struct Window * );
int checkfiletypefunc( char *, int );
int checktypechars( int, char *, int );
void hilite_req_gadget( struct Window *, U16 );

// -- main20.c
void quit( void );
void freedynamiccfg( void );
void freefont( int );
int checkwindowquit( void );
void remclock( void );
void closedisplay( void );
void dotaskmsg( struct MsgPort *, int, int, int, char *, int );
void freehelp( void );
void removehotkeys( void );

// -- main21.c
void init_menus( void );
void layout_menus( void );
void nextdrives( void );
void setupgadgets( void );
void drawgadgets( int, int );
int gettextlength( struct TextFont *, CONST_STRPTR, int *, int );
void fixgadgetprop( void );
int dotextlength( struct RastPort *, CONST_STRPTR, int *, int );
void doposdriveprop( void );
void doposgadgetprop( int );
void drawgadgetcorner( struct RastPort *, int, int );
int makeusstring( char *, char *, int * );
void fix_gadget_highlight( struct newdopusfunction *, struct Gadget *, int );
void drawcornerimage( struct RastPort *, int, int, int, int, int );
void get_bar_item( struct MenuItem *, struct MenuItem *, struct Image * );
struct Image *get_bar_image( int, int, int );

// -- main22.c
int dofilefunction( int, int, char *, char *, int, int, int );

// -- makelinkdata.c
int makelink( int );

// -- parentmulti.c
int do_parent_multi( char *, int );
int get_multi_volume( BPTR, char **, struct DOpusRemember ** );

// -- popupmenu.c
void initlistermenu( void );
void handlelistermenu( int );

// -- protectdata.c
void do_prot_display( int, Object_Border *, struct Gadget * );
int getprotectdata( int *, int * );

// -- reaction.c
int ra_simplerequest( CONST_STRPTR, CONST_STRPTR, U32 );

// -- recurse.c
int32 recursive_getbytes( STRPTR, int32, int32 );
int32 recursive_delete( STRPTR );
int32 recursive_hunt( STRPTR );

// -- remember.c
void do_restore_config( struct RememberData * );

// -- renamedata.c
int getrenamedata( char *, char *, int );

// -- rexx.c
struct RexxMsg *rexx_command( char *, struct RexxMsg * );
void rexx_dispatch( int );
void rexx_set_return( struct RexxMsg *, int, char * );
void close_rexx_port( void );
void rexx_msg_reply( struct RexxMsg * );

// -- searchdata.c
int get_search_data( char *, int *, struct Window *, struct TextFont * );

// -- select.c
int doactive( int, int );
void doselinfo( int );
void updateselectinfo( struct Directory *, int, int );
int unselect( int, struct Directory * );
int makeactive( int, int );
int dopus_select( int, int );
void dormbscroll( int );
void doselection( int, int );
void doselect( int );
void globalselect( int, int );
void globaltoggle( int );
void unbyte( int );
void getprotselvals( char *, int * );
void getseldatestamps( char *, struct DateStamp *, struct DateStamp * );
void wildselect( char *, int, int, int );
void wildselectthisone( struct Directory *, int, int );
void protselect( int, int, int, int );
void dateselect( struct DateStamp *, struct DateStamp *, int, int );
void checkselection( struct Directory * );
void defselect( int, int, int );

// -- selectdata.c
int getselectdata( char **, int * );

// -- strings.c
void readstrings( const char * );
int getkeyshortcut( CONST_STRPTR );

// -- strstri.c
CONST_STRPTR strstri( CONST_STRPTR, CONST_STRPTR );

// -- tasks.c
void hotkeytaskcode( void );
void clocktask( void );
CxObj *set_dopus_filter( CxObj *, struct MsgPort *, const char *, U16, U16, int, int );
void add_hotkey_objects( CxObj *, struct MsgPort *, int );
void set_hotkey( CxObj *, U16, U16 );

// -- remember.c
void do_remember_config( struct RememberData * );

// -- view.c
int viewfile( STRPTR, STRPTR, int, STRPTR, int, int );
void cleanupviewfile( struct ViewData * );

#endif // INC_PROTOS_H
