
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

#define BUTPROP 1
#define BUTEXIT 2

extern U16 uniconifydata[2][20];

static struct AppIcon *		appicon;
static struct AppMenuItem * appmenu;
static struct Image			iconbutpropimage;

static struct PropInfo iconbutpropinfo
	= { AUTOKNOB | FREEVERT | PROPNEWLOOK | PROPBORDERLESS, 0, 0, 0, 0x3000, 0, 0, 0, 0, 0, 0 };

struct Image uniconifyimage[2]
	= { { 0, 0, 11, 10, 2, uniconifydata[0], 3, 0, NULL }, { 0, 0, 11, 10, 2, uniconifydata[1], 3, 0, NULL } };

struct Gadget dummybordergad
	= { NULL, -18, 0,	 17, 10,  GFLG_GADGHNONE | GFLG_RELRIGHT, GACT_RIGHTBORDER, GTYP_BOOLGADGET, NULL, NULL,
		NULL, 0,   NULL, 0,	 NULL };

struct Gadget iconbutpropgad = { &dummybordergad,
								 -14,
								 0,
								 11,
								 0,
								 GFLG_GADGHNONE | GFLG_RELRIGHT,
								 GACT_IMMEDIATE | GACT_RELVERIFY | GACT_FOLLOWMOUSE | GACT_RIGHTBORDER,
								 GTYP_PROPGADGET,
								 (PTR)&iconbutpropimage,
								 NULL,
								 NULL,
								 0,
								 (PTR)&iconbutpropinfo,
								 BUTPROP,
								 NULL };

struct Gadget iconbutexitgad = { &iconbutpropgad,
								 0,
								 0,
								 11,
								 10,
								 GFLG_GADGIMAGE | GFLG_GADGHIMAGE | GFLG_RELRIGHT,
								 GACT_RELVERIFY | GACT_RIGHTBORDER,
								 GTYP_BOOLGADGET,
								 (PTR)&uniconifyimage[0],
								 (PTR)&uniconifyimage[1],
								 NULL,
								 0,
								 NULL,
								 BUTEXIT,
								 NULL };

struct NewWindow icon_win
	= { 100,  0,		   433,		   10,
		255,  255,		   ICON_IDCMP, WFLG_CLOSEGADGET | WFLG_RMBTRAP | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_NEWLOOKMENUS,
		NULL, NULL,		   NULL,	   NULL,
		NULL, 0,		   0,		   0,
		0,	  WBENCHSCREEN };
//, appicon_win =
//{
//	0, 0, 1, 1, 255, 255, ICON_IDCMP, WFLG_BACKDROP | WFLG_BORDERLESS | WFLG_SIMPLE_REFRESH | WFLG_NOCAREREFRESH, NULL, NULL,
// NULL, NULL, NULL, 0, 0, 0, 0, WBENCHSCREEN
//};

static int					  icon_len;
static int					  icon_type;
static int					  icon_gotclock;
static struct TextFont *	  winfont;
static char					  icontitletext[200];
static struct DOpusRemember * icon_key;
static struct MsgPort *		  iconify_time_port;
static struct TimeRequest	  iconify_timereq;

static struct DiskObject iconify_appicon
	= { 0,
		0,
		{ NULL, 0, 0, 80, 41, GADGBACKFILL, 0, 0, (PTR)&appicon_image, NULL, NULL, 0, NULL, 0, NULL },
		0,
		NULL,
		NULL,
		NO_ICON_POSITION,
		NO_ICON_POSITION,
		NULL,
		NULL,
		0 };

void
iconify ( int louise, S32 buttons, S32 banknum )
{
	struct dopusgadgetbanks **bankarray = {
			NULL,
		};
	struct dopusgadgetbanks *oldbank;
	struct dopusgadgetbanks *bank;
	struct dopushotkey * hotkey;
	struct AppMessage *	 amsg;
	struct dopusfuncpar	 par;
	struct MenuItem *	 item;
	struct Screen			 scrbuf;
	struct Screen			 *sptr;
	struct DateTime			 dt;

	int						 olddata_gadgetrow_offset;
	char					 formstring[100];
	int						 buttonrows;
	int						 bankcount;
	char					 date[16];
	char					 time[32];
	char					 buf1[50];
	char					 buf2[50];
	U16						 gadgetid;
	int						 waitbits;
	int						 bankstep;
	int						 oldusage;
	char					 buf[50];
	int						 nheight;
	int						 oldrows;
	int						 fastnum;
	int						 chipnum;
	int						 menunum;
	int						 itemnum;
	int						 nwidth;
	int						 cdelay;
	char *					 old;
	U32 class;
	int						 chipc;
	int						 usage;
	U16						 code;
	int						 wmes;
	int						 fast;
	int						 num;
	int						 x1;
	int						 y1;
	int						 h;
	int						 m;
	int						 s;
	int						 a;
	int						 b;
	int						 x;
	int						 y;
	int						 c;
	int						 d;
	int						 w;

	gadgetid = 0;
	a = 0;
	buttonrows = 0;
	fastnum = 0;
	chipnum = 0;
	bankcount = 0;
	bankstep = 0;
	oldusage = 100;

	endnotifies ();
	shutthingsdown ( 0 );

	status_iconified = 1;
	status_flags &= ~STATUS_ISINBUTTONS;
	cdelay = 0;
	memset ( &scrbuf, 0, sizeof ( scrbuf ) );
	appicon		  = NULL;
	icon_key	  = NULL;
	icon_type	  = config->icontype;
	icon_gotclock = 0;
	sptr		  = IIntuition->LockPubScreen ( NULL );

	if ( sptr )
	{
		scrbuf = *sptr;
	}
	else
	{
		scrbuf.Width  = scrdata_norm_width > 0 ? scrdata_norm_width : 640;
		scrbuf.Height = scrdata_norm_height > 0 ? scrdata_norm_height : 200;
		IGraphics->InitRastPort ( &scrbuf.RastPort );
	}

	nwidth	= scrbuf.Width;
	nheight = scrbuf.Height;
	winfont = scrbuf.RastPort.Font;

	if ( ! winfont )
	{
		winfont = scr_font[FONT_ICONIFY];
		IGraphics->SetFont ( &scrbuf.RastPort, winfont );
	}

	oldrows					 = config->gadgetrows;
	oldbank					 = dopus_curgadbank;
	olddata_gadgetrow_offset = data_gadgetrow_offset;

	if ( buttons )
	{
		bank	  = dopus_firstgadbank;
		bankcount = 0;
		while ( bank )
		{
			++bankcount;
			bank = bank->next;
		}
		if ( ( bankarray = IDOpus->LAllocRemember ( &icon_key, bankcount * 4, MEMF_CLEAR ) ) )
		{
			bank = dopus_firstgadbank;
			for ( a = 0; a < bankcount; a++ )
			{
				bankarray[a] = bank;
				bank		 = bank->next;
			}
		}
		else
		{
			bankcount = 0;
		}
		icon_win.LeftEdge = config->iconbutx;
		icon_win.TopEdge  = config->iconbuty;
		icon_type &= ~( ICON_NOWINDOW | ICON_APPICON );
		if ( buttons > 1 )
		{
			buttonrows = buttons - 1;

			if ( buttonrows != 2 && buttonrows != 3 && buttonrows != 6 )
			{
				buttonrows = config->gadgetrows;
			}
		}
		else
		{
			buttonrows = config->gadgetrows;
		}
		if ( buttonrows < 2 )
		{
			buttonrows = 2;
		}
		config->gadgetrows = buttonrows;
		scr_gadget_rows	   = buttonrows;
		bankstep		   = 6 / buttonrows;
	}
	else
	{
		icon_win.LeftEdge = config->iconx;
		icon_win.TopEdge  = config->icony;

		if ( ( icon_type & ICON_APPICON ) && ! docky )
		{
			if ( ! IWorkbench || ! ( appmenu = IWorkbench->AddAppMenuItemA ( 0, 0, str_arexx_portname, appmsg_port, 0 ) )
				 || ! ( appicon = IWorkbench->AddAppIconA ( 0, 0, "Directory Opus", appmsg_port, 0,
															user_appicon == NULL ? &iconify_appicon : user_appicon, NULL ) ) )
			{
				icon_type &= ~( ICON_APPICON );
				if ( appicon )
				{
					IWorkbench->RemoveAppIcon ( appicon );
					appicon = NULL;
				}
				if ( appmenu )
				{
					IWorkbench->RemoveAppMenuItem ( appmenu );
					appmenu = NULL;
				}
			}
		}
		else if ( docky )
		{
			IApplication->SetApplicationAttrs ( appID, REGAPP_Hidden, TRUE, TAG_DONE );
		}
	}

	if ( ! ( icon_type & ( ICON_NOWINDOW | ICON_APPICON ) ) )
	{
		icon_win.Title = (STR)str_space_string;
		if ( ! ( icon_type & ( ICON_MEMORY | ICON_DATE | ICON_TIME | ICON_CPU ) ) )
		{
			if ( buttons )
			{
				strlcpy ( buf, "WW", sizeof ( buf ) );
			}
			else
			{
				strlcpy ( buf, "DirOpusWW", sizeof ( buf ) );
			}
		}
		else
		{
			strlcpy ( buf, "W", sizeof ( buf ) );
			icon_gotclock = 1;
			if ( icon_type & ICON_MEMORY )
			{
				chipnum = getmaxmem ( MEMF_CHIP );
				fastnum = getmaxmem ( MEMF_FAST );
				if ( icon_type & ICON_BYTES )
				{
					chipnum += 3;
					fastnum += 3;
				}
				if ( icon_type & ICON_C_AND_F )
				{
					if ( fastnum < 2 )
					{
						snprintf ( buf2, sizeof ( buf2 ), "%lc:", globstring[STR_CLOCK_MEM][0] );
					}
					else
					{
						snprintf ( buf2, sizeof ( buf2 ), "%lc:", globstring[STR_CLOCK_CHIP][0] );
					}

					strlcat ( buf, buf2, sizeof ( buf ) );
				}
				else
				{
					if ( fastnum < 2 )
					{
						strlcat ( buf, globstring[STR_CLOCK_MEM], sizeof ( buf ) );
					}
					else
					{
						strlcat ( buf, globstring[STR_CLOCK_CHIP], sizeof ( buf ) );
					}
				}
				for ( a = 0; a < chipnum; a++ )
				{
					buf1[a] = '8';
				}

				buf1[a] = 0;
				strlcat ( buf, buf1, sizeof ( buf ) );
				if ( fastnum > 1 )
				{
					if ( icon_type & ICON_C_AND_F )
					{
						snprintf ( buf2, sizeof ( buf2 ), " %lc:", globstring[STR_CLOCK_FAST][0] );
					}
					else
					{
						snprintf ( buf2, sizeof ( buf2 ), " %s", globstring[STR_CLOCK_FAST] );
					}

					strlcat ( buf, buf2, sizeof ( buf ) );

					for ( a = 0; a < fastnum; a++ )
					{
						buf1[a] = '8';
					}

					buf1[a] = 0;
					strlcat ( buf, buf1, sizeof ( buf ) );
				}
				strlcat ( buf, " ", sizeof ( buf ) );
			}
			if ( icon_type & ICON_CPU )
			{
				strlcat ( buf, "CPU:100% ", sizeof ( buf ) );
			}

			if ( icon_type & ICON_DATE )
			{
				strlcat ( buf, "88-WWW-88 ", sizeof ( buf ) );
			}

			if ( icon_type & ICON_TIME )
			{
				strlcat ( buf, "88:88:88", sizeof ( buf ) );

				if ( config->dateformat & DATE_12HOUR )
				{
					strlcat ( buf, "P", sizeof ( buf ) );
				}

				strlcat ( buf, " ", sizeof ( buf ) );
			}
			if ( ( icon_len = strlen ( buf ) ) && buf[icon_len - 1] != ' ' )
			{
				strlcat ( buf, " ", sizeof ( buf ) );
			}

			strlcat ( buf, "W", sizeof ( buf ) );
		}
		icon_len = 0;

		icon_win.Height = scrbuf.WBorTop + winfont->tf_YSize + ( 1 );
		icon_win.Width	= dotextlength ( &scrbuf.RastPort, buf, &icon_len, 0 );
		if ( buttons )
		{
			icon_win.Height += buttonrows * ( scr_font[FONT_ICONIFY]->tf_YSize + 2 ) + scrbuf.WBorBottom;
			icon_win.Width			= scrbuf.Width;
			iconbutexitgad.LeftEdge = -14;

			iconbutexitgad.TopEdge	  = scrbuf.WBorTop + winfont->tf_YSize + 3;
			dummybordergad.TopEdge	  = iconbutexitgad.TopEdge;
			iconbutpropgad.TopEdge	  = iconbutexitgad.TopEdge + 12;
			iconbutpropgad.Height	  = icon_win.Height - iconbutpropgad.TopEdge - scrbuf.WBorBottom - 1;
			dummybordergad.NextGadget = NULL;

			icon_win.FirstGadget = &iconbutexitgad;
		}
		else
		{
			icon_win.Width += 50;
			icon_win.FirstGadget = NULL;
		}

		if ( icon_win.LeftEdge + icon_win.Width > nwidth )
		{
			icon_win.LeftEdge = nwidth - icon_win.Width;
		}

		if ( icon_win.TopEdge + icon_win.Height > nheight )
		{
			icon_win.TopEdge = nheight - icon_win.Height - 1;
		}

		if ( icon_win.LeftEdge < 0 )
		{
			icon_win.LeftEdge = 0;
		}

		if ( icon_win.TopEdge < 0 )
		{
			icon_win.TopEdge = 0;
		}

		Window = IIntuition->OpenWindow ( &icon_win );

		if ( sptr )
		{
			IIntuition->UnlockPubScreen ( NULL, sptr );
			sptr = NULL;
		}

		if ( ! Window )
		{
			goto uniconify;
		}

		main_rp = Window->RPort;
		winfont = main_rp->Font;

		if ( IWorkbench )
		{
			dopus_appwindow = IWorkbench->AddAppWindowA ( APPWINID, 0, Window, appmsg_port, NULL );
		}

		if ( buttons )
		{
			get_colour_table ();
			IDOpus->FixSliderBody ( Window, &iconbutpropgad, ( bankcount * 6 ) / buttonrows, 1, 1 );
			IGraphics->SetFont ( main_rp, scr_font[FONT_ICONIFY] );
			scrdata_drive_width	  = 0;
			data_gadgetrow_offset = 0;
			if ( ( dopus_curgadbank = dopus_firstgadbank ) )
			{
				for ( a = 0; a < banknum; a++ )
				{
					if ( ! dopus_curgadbank->next )
					{
						break;
					}

					dopus_curgadbank = dopus_curgadbank->next;
				}
			}
			IDOpus->FixSliderPot ( Window, &iconbutpropgad, a * bankstep, ( bankcount * 6 ) / buttonrows, 1, 1 );
			w					 = Window->Width - Window->BorderLeft - Window->BorderRight;
			scrdata_gadget_width = w / 7;
			scrdata_gadget_xpos	 = ( ( w - ( scrdata_gadget_width * 7 ) ) / 2 ) + Window->BorderLeft;

			if ( scrdata_gadget_xpos < Window->BorderLeft )
			{
				scrdata_gadget_xpos = Window->BorderLeft;
			}

			scrdata_gadget_offset = 0;
			scrdata_gadget_height = scr_font[FONT_ICONIFY]->tf_YSize + 2;
			scrdata_gadget_ypos	  = Window->BorderTop + 1;
			drawgadgets ( 1, 0 );
			layout_menus ();
			status_flags |= STATUS_ISINBUTTONS;
		}
		else
		{
			IGraphics->SetFont ( main_rp, winfont );
		}

		IGraphics->SetDrMd ( main_rp, JAM2 );
		if ( icon_gotclock )
		{
			iconify_time_port = IExec->AllocSysObject ( ASOT_PORT, NULL );
			icon_gotclock	  = 0;

			if ( iconify_time_port )
			{
				memset ( &iconify_timereq, 0, sizeof ( iconify_timereq ) );
				iconify_timereq.Request.io_Message.mn_Length	= sizeof ( iconify_timereq );
				iconify_timereq.Request.io_Message.mn_ReplyPort = iconify_time_port;

				if ( IExec->OpenDevice ( TIMERNAME, UNIT_VBLANK, &iconify_timereq.Request, 0 ) == 0 )
				{
					icon_gotclock					   = 1;
					iconify_timereq.Request.io_Command = TR_ADDREQUEST;
					iconify_timereq.Request.io_Flags   = 0;
					iconify_timereq.Time.Seconds	   = 0;
					iconify_timereq.Time.Microseconds  = 2;
					IExec->SendIO ( &iconify_timereq.Request );
				}
				else
				{
					IExec->FreeSysObject ( ASOT_PORT, iconify_time_port );
					iconify_time_port = NULL;
				}
			}
		}

		if ( ! icon_gotclock )
		{
			if ( buttons )
			{
				IIntuition->SetWindowTitles ( Window, globstring[STR_BUTTON_STRIP], (STR)-1 );
			}
			else
			{
				IIntuition->SetWindowTitles ( Window, "DirOpus", (STR)-1 );
			}
		}
	}

	if ( sptr )
	{
		IIntuition->UnlockPubScreen ( NULL, sptr );
	}

	if ( ! ( status_flags & STATUS_DONEREXX ) )
	{
		status_flags |= STATUS_DONEREXX;
		rexx_command ( config->startupscript, NULL );
	}

	for ( ;; )
	{
		waitbits = 0;
		if ( IWorkbench )
		{
			if ( icon_type & ICON_APPICON || dopus_appwindow )
			{
				waitbits |= 1 << appmsg_port->mp_SigBit;
			}
		}
		if ( ( IApplication ) && ( appID ) && ( applibport ) )
		{
			waitbits |= 1UL << applibport->mp_SigBit;
		}
		if ( icon_gotclock )
		{
			formstring[0] = 0;
			if ( icon_type & ICON_MEMORY )
			{
				chipc = 0;							  // IExec->AvailMem(MEMF_CHIP);
				fast  = IExec->AvailMem ( MEMF_ANY ); // - chipc;
				if ( ! ( icon_type & ICON_BYTES ) )
				{
					chipc /= 1024;
					fast /= 1024;
				}
				if ( fastnum > 1 )
				{
					if ( icon_type & ICON_C_AND_F )
					{
						snprintf ( buf1, sizeof ( buf1 ), "%lc:%%%dld %lc:%%%dld ", globstring[STR_CLOCK_CHIP][0], chipnum,
								   globstring[STR_CLOCK_FAST][0], fastnum );
					}
					else
					{
						snprintf ( buf1, sizeof ( buf1 ), "%s%%%dld %s%%%dld ", globstring[STR_CLOCK_CHIP], chipnum,
								   globstring[STR_CLOCK_FAST], fastnum );
					}
					snprintf ( buf, sizeof ( buf ), buf1, chipc, fast );
				}
				else
				{
					if ( icon_type & ICON_C_AND_F )
					{
						snprintf ( buf1, sizeof ( buf1 ), "%lc:%%%dld ", globstring[STR_CLOCK_MEM][0], chipnum );
					}
					else
					{
						snprintf ( buf1, sizeof ( buf1 ), "%s%%%dld ", globstring[STR_CLOCK_MEM], chipnum );
					}
					snprintf ( buf, sizeof ( buf ), buf1, chipc );
				}
				strlcat ( formstring, buf, sizeof ( formstring ) );
			}
			if ( icon_type & ICON_CPU )
			{
				usage = getusage ();

				if ( ! usage )
				{
					usage = oldusage;
				}

				snprintf ( buf, sizeof ( buf ), "CPU:%3d%% ", usage );
				strlcat ( formstring, buf, sizeof ( formstring ) );
				oldusage = usage;
			}
			IDOS->DateStamp ( &( dt.dat_Stamp ) );
			initdatetime ( &dt, date, time, 0 );
			if ( icon_type & ICON_DATE )
			{
				strlcat ( formstring, date, sizeof ( formstring ) );
				strlcat ( formstring, " ", sizeof ( formstring ) );
			}
			if ( icon_type & ICON_TIME )
			{
				if ( config->dateformat & DATE_12HOUR )
				{
					h = dt.dat_Stamp.ds_Minute / 60;
					m = dt.dat_Stamp.ds_Minute % 60;
					s = dt.dat_Stamp.ds_Tick / TICKS_PER_SECOND;
					snprintf ( time, sizeof ( time ), "%02" PRId32 ":%02" PRId32 ":%02" PRId32 "", h, m, s );
				}
				strlcat ( formstring, time, sizeof ( formstring ) );
				strlcat ( formstring, " ", sizeof ( formstring ) );
			}
			if ( ! cdelay )
			{
				formstring[(U32)icon_len < sizeof ( formstring ) ? icon_len : (int)sizeof ( formstring ) - 1] = 0;
				iconstatustext ( formstring, buttons );
			}
			waitbits |= 1 << iconify_time_port->mp_SigBit;
		}
		if ( Window )
		{
			waitbits |= 1 << Window->UserPort->mp_SigBit;
		}

		waitbits |= INPUTSIG_UNICONIFY | rexx_signalbit | INPUTSIG_HOTKEY;
		if ( ( wmes = IExec->Wait ( waitbits ) ) & INPUTSIG_HOTKEY )
		{
			if ( dopus_globalhotkey == (struct dopushotkey *)-1 )
			{
				cleanupiconify ();
				status_iconified = 0;
				quit ();
			}
			else if ( dopus_globalhotkey == (struct dopushotkey *)-2 )
			{
				dopus_globalhotkey = NULL;
				continue;
			}
			else if ( dopus_globalhotkey )
			{
				hotkey			   = dopus_globalhotkey;
				dopus_globalhotkey = NULL;
				IExec->CopyMem ( (STR)&hotkey->func.which, (STR)&par, sizeof ( struct dopusfuncpar ) );
				par.which &= FLAG_OUTWIND | FLAG_NOQUOTE | FLAG_SHELLUP | FLAG_DOPUSUP;
				par.which |= FLAG_ASYNC;

				if ( par.which & FLAG_OUTWIND )
				{
					par.which |= FLAG_WB2F;
				}

				status_flags |= STATUS_FROMHOTKEY;
				dofunctionstring ( hotkey->func.function, hotkey->name, NULL, &par );
				status_flags &= ~STATUS_FROMHOTKEY;
			}
		}

		if ( ( IApplication ) && ( appID ) && ( applibport ) && ( wmes & ( 1UL << applibport->mp_SigBit ) ) )
		{
			struct ApplicationMsg * applibmsg;

			while ( ( applibmsg = (struct ApplicationMsg *)IExec->GetMsg ( applibport ) ) )
			{
				U32 applibmsgtype;

				applibmsgtype = applibmsg->type;

				switch ( applibmsgtype )
				{
					case APPLIBMT_Unhide:
						IApplication->SetApplicationAttrs ( appID, REGAPP_Hidden, FALSE, TAG_DONE );
						IExec->ReplyMsg ( (struct Message *)applibmsg );
						goto deiconify;
						break;
					case APPLIBMT_ToFront:
						IApplication->SetApplicationAttrs ( appID, REGAPP_Hidden, FALSE, TAG_DONE );
						IExec->ReplyMsg ( (struct Message *)applibmsg );
						goto deiconify;
						break;
					case APPLIBMT_OpenDoc:
					{
						struct ApplicationOpenPrintDocMsg * aopdm;

						char								pathbuf[768];
						char								filebuf[256];

						aopdm = (struct ApplicationOpenPrintDocMsg *)&applibmsg->msg;

						strlcpy ( pathbuf, aopdm->fileName, sizeof ( pathbuf ) );
						strlcpy ( filebuf, IDOS->FilePart ( aopdm->fileName ), sizeof ( filebuf ) );
						*IDOS->PathPart ( pathbuf ) = 0;
						strlcpy ( func_external_file, aopdm->fileName, sizeof ( func_external_file ) );
						ftype_doubleclick ( pathbuf, filebuf, 0 );
						unbusy ();
					}
					break;
					case APPLIBMT_Quit:
						IExec->ReplyMsg ( (struct Message *)applibmsg );
						cleanupiconify ();
						status_iconified = 0;
						quit ();
						break;
				}
				IExec->ReplyMsg ( (struct Message *)applibmsg );
			}
		}

		if ( IWorkbench )
		{
			if ( ( ( ( icon_type & ICON_APPICON ) && ! docky ) || dopus_appwindow ) && wmes & 1 << appmsg_port->mp_SigBit )
			{
				if ( dopus_appwindow )
				{
					IIntuition->ActivateWindow ( Window );
				}
				while ( ( amsg = (struct AppMessage *)IExec->GetMsg ( appmsg_port ) ) )
				{
					if ( ( amsg->am_Type == AMTYPE_APPICON && amsg->am_NumArgs == 0 )
						 || ( amsg->am_Type == AMTYPE_APPMENUITEM ) )
					{
						IExec->ReplyMsg ( (struct Message *)amsg );
						goto endiconify;
					}
					else if ( ( amsg->am_Type == AMTYPE_APPICON )
							  || ( amsg->am_Type == AMTYPE_APPWINDOW && amsg->am_ID == APPWINID ) )
					{
						for ( a = 0; a < amsg->am_NumArgs; a++ )
						{
							if ( amsg->am_ArgList[a].wa_Lock )
							{
								if ( Window && ( status_flags & STATUS_ISINBUTTONS ) && ( amsg->am_MouseY > Window->BorderTop ) )
								{
									if ( dopus_curgadbank && ( b = gadgetfrompos ( amsg->am_MouseX, amsg->am_MouseY ) ) != -1 )
									{
										b += data_gadgetrow_offset * 7;
										if ( isvalidgad ( &dopus_curgadbank->gadgets[b] ) )
										{
											const char * name;

											if ( ! IDOS->NameFromLock ( amsg->am_ArgList[a].wa_Lock, func_external_file,
																		sizeof ( func_external_file ) ) )
											{
												continue;
											}

											name = amsg->am_ArgList[a].wa_Name;

											if ( ( name ) && ( ! name[0] ) && ( func_external_file[0] )
												 && ( func_external_file[strlen ( func_external_file ) - 1] == ':' ) )
											{
												name = "Disk.info";
											}

											if ( ( name ) && ( name[0] )
												 && ( ! IDOS->AddPart ( func_external_file, name,
																		sizeof ( func_external_file ) ) ) )
											{
												continue;
											}

											if ( ( ! IDOpus->CheckExist ( func_external_file, NULL ) )
												 && ( strlcat ( func_external_file, ".info", sizeof ( func_external_file ) )
													  >= sizeof ( func_external_file ) ) )
											{
												continue;
											}
											dofunctionstring ( dopus_curgadbank->gadgets[b].function,
															   dopus_curgadbank->gadgets[b].name, NULL,
															   (struct dopusfuncpar *)&dopus_curgadbank->gadgets[b].which );

											if ( ! status_iconified )
											{
												break;
											}

											cdelay = 3;
											IIntuition->ModifyIDCMP ( Window, ICON_IDCMP );
										}
									}
								}
								else if ( ! Window )
								{
									if ( ( amsg->am_ArgList[a].wa_Name ) && ( amsg->am_ArgList[a].wa_Name[0] ) )
									{
										char pathbuf[256];

										if ( ! IDOS->NameFromLock ( amsg->am_ArgList[a].wa_Lock, pathbuf, sizeof ( pathbuf ) ) )
										{
											continue;
										}

										strlcpy ( func_external_file, pathbuf, sizeof ( func_external_file ) );

										if ( ! IDOS->AddPart ( func_external_file, amsg->am_ArgList[a].wa_Name,
															   sizeof ( func_external_file ) ) )
										{
											continue;
										}
										ftype_doubleclick ( pathbuf, amsg->am_ArgList[a].wa_Name, 0 );
										//										IIntuition->ModifyIDCMP(Window, ICON_IDCMP);
										unbusy ();
									}
								}
							}
						}
						func_external_file[0] = 0;
					}
					IExec->ReplyMsg ( (struct Message *)amsg );

					if ( ! status_iconified )
					{
						return;
					}
				}
			}
		}
		if ( wmes & rexx_signalbit )
		{
			func_global_function = 0;
			rexx_dispatch ( 0 );

			if ( func_global_function == FUNC_UNICONIFY )
			{
				wmes = INPUTSIG_UNICONIFY;
			}
			else if ( func_global_function == FUNC_QUIT )
			{
				cleanupiconify ();
				status_iconified = 0;
				quit ();
			}
		}
		if ( wmes & INPUTSIG_UNICONIFY )
		{
		endiconify:
			status_iconified = -1;
			cleanupiconify ();
			goto uniconify;
		}
		if ( Window && wmes & 1 << Window->UserPort->mp_SigBit )
		{
			while ( getintuimsg () )
			{
				class = IMsg->Class;
				code  = IMsg->Code;
				x	  = IMsg->MouseX;
				y	  = IMsg->MouseY;

				if ( class == IDCMP_GADGETUP || class == IDCMP_GADGETDOWN )
				{
					gadgetid = ( (struct Gadget *)IMsg->IAddress )->GadgetID;
				}

				IExec->ReplyMsg ( (struct Message *)IMsg );
				switch ( class )
				{
					case IDCMP_MENUPICK:
						if ( ! buttons )
						{
							break;
						}

						Window->Flags |= WFLG_RMBTRAP;
						if ( Window->MenuStrip && code != MENUNULL )
						{
							menunum = menu_real_number[MENUNUM ( code )];
							num		= ITEMNUM ( code );
							item	= menu_menus[menunum].FirstItem;
							for ( a = 0, itemnum = 0; a < num && item; a++ )
							{
								if ( item->Flags & ITEMTEXT )
								{
									++itemnum;
								}

								item = item->NextItem;
							}
							if ( item )
							{
								a = ( menunum * 20 ) + itemnum;

								if ( ! isvalidgad ( &config->menu[a] ) )
								{
									break;
								}

								dofunctionstring ( config->menu[a].function, config->menu[a].name, NULL,
												   (struct dopusfuncpar *)&config->menu[a].which );

								if ( ! status_iconified )
								{
									return;
								}

								cdelay = 3;
								IIntuition->ModifyIDCMP ( Window, ICON_IDCMP );
							}
						}
						break;
					case IDCMP_GADGETDOWN:
						if ( ! buttons || gadgetid != BUTPROP || ! bankcount )
						{
							break;
						}

						FOREVER
						{
							bank				  = dopus_curgadbank;
							b					  = data_gadgetrow_offset;
							data_gadgetrow_offset = IDOpus->GetSliderPos ( &iconbutpropgad, ( bankcount * 6 ) / buttonrows, 1 );
							a					  = data_gadgetrow_offset / bankstep;
							data_gadgetrow_offset %= bankstep;
							data_gadgetrow_offset *= buttonrows;
							dopus_curgadbank = bankarray[a];

							if ( bank != dopus_curgadbank || data_gadgetrow_offset != b )
							{
								drawgadgets ( 0, 0 );
							}

							if ( getintuimsg () )
							{
								class = IMsg->Class;
								IExec->ReplyMsg ( (struct Message *)IMsg );

								if ( class == IDCMP_MOUSEMOVE )
								{
									continue;
								}

								if ( class == IDCMP_GADGETUP )
								{
									break;
								}
							}
							IExec->Wait ( 1 << Window->UserPort->mp_SigBit );
						}
						IDOpus->FixSliderPot ( Window, &iconbutpropgad,
											   ( a * bankstep ) + ( data_gadgetrow_offset / buttonrows ),
											   ( bankcount * 6 ) / buttonrows, 1, 1 );
						break;
					case IDCMP_GADGETUP:
						if ( ! buttons )
						{
							break;
						}

						if ( gadgetid >= MAIN_GAD_BASE && gadgetid < MAIN_GAD_BASE + GADCOUNT )
						{
							a = ( gadgetid - MAIN_GAD_BASE ) + ( data_gadgetrow_offset * 7 );

							if ( ! dopus_curgadbank || ! ( isvalidgad ( &dopus_curgadbank->gadgets[a] ) ) )
							{
								break;
							}

							dofunctionstring ( dopus_curgadbank->gadgets[a].function, dopus_curgadbank->gadgets[a].name, NULL,
											   (struct dopusfuncpar *)&dopus_curgadbank->gadgets[a].which );

							if ( ! status_iconified )
							{
								return;
							}

							cdelay = 3;
							IIntuition->ModifyIDCMP ( Window, ICON_IDCMP );
						}
						else if ( gadgetid == BUTEXIT )
						{
							goto deiconify;
						}

						break;
					case IDCMP_CLOSEWINDOW:
						if ( ! ( a = simplerequest ( TDRIMAGE_QUESTION, globstring[STR_REALLY_QUIT], globstring[STR_QUIT],
													 str_cancelstring, globstring[STR_UNICONIFY], NULL ) ) )
						{
							break;
						}

						if ( a == 2 )
						{
							goto endiconify;
						}

						cleanupiconify ();
						status_iconified = 0;
						quit ();
						break;
					case IDCMP_MOUSEBUTTONS:
						if ( code != MENUDOWN )
						{
							if ( ! ( icon_type & ( ICON_MEMORY | ICON_DATE | ICON_TIME | ICON_CPU ) ) )
							{
								iconstatustext ( "Dir Opus", buttons );
							}

							break;
						}
						if ( buttons )
						{
							if ( x < 0 || y < Window->BorderTop || x > Window->Width || y > Window->Height )
							{
								quickfixmenus ();
								break;
							}
							for ( c = 0; c < buttonrows; c++ )
							{
								a = 42 + ( ( data_gadgetrow_offset + c ) * 7 );
								for ( d = 0; d < 7; d++, a++ )
								{
									if ( isvalidgad ( &dopus_curgadbank->gadgets[a] ) )
									{
										y1 = ( c * scrdata_gadget_height ) + scrdata_gadget_ypos - 1;
										x1 = scrdata_gadget_xpos + ( d * scrdata_gadget_width );
										if ( x >= x1 && x < x1 + scrdata_gadget_width && y >= y1
											 && y < y1 + scrdata_gadget_height )
										{
											if ( ! ( dormbgadget ( x1, y1, &dopus_curgadbank->gadgets[a - 42],
																   &dopus_curgadbank->gadgets[a] ) ) )
											{
												dofunctionstring ( dopus_curgadbank->gadgets[a].function,
																   dopus_curgadbank->gadgets[a].name, NULL,
																   (struct dopusfuncpar *)&dopus_curgadbank->gadgets[a].which );

												if ( ! status_iconified )
												{
													return;
												}

												cdelay = 3;
												IIntuition->ModifyIDCMP ( Window, ICON_IDCMP );
												c = buttonrows;
												break;
											}
										}
									}
								}
							}
							break;
						}
					deiconify:
						status_iconified = -1;
						cleanupiconify ();
					uniconify:
						config->gadgetrows	  = oldrows;
						dopus_curgadbank	  = oldbank;
						data_gadgetrow_offset = olddata_gadgetrow_offset;
						SetUp ( louise );
						if ( Window && status_publicscreen )
						{
							IIntuition->ScreenToFront ( Window->WScreen );
						}
						rexx_command ( config->uniconscript, NULL );
						startnotifies ();
						startgetdir ( 0, 0 );
						startgetdir ( 1, 0 );
						IDOpus->LFreeRemember ( &icon_key );
						return;
				}
			}
		}
		if ( icon_gotclock && IExec->CheckIO ( &iconify_timereq.Request ) )
		{
			IExec->WaitIO ( &iconify_timereq.Request );
			iconify_timereq.Time.Seconds	  = 1;
			iconify_timereq.Time.Microseconds = 0;
			IExec->SendIO ( &iconify_timereq.Request );
			if ( cdelay )
			{
				if ( ! ( --cdelay ) )
				{
					old = Window->Title;
					IIntuition->SetWindowTitles ( Window, str_space_string, (STR)-1 );
					IIntuition->SetWindowTitles ( Window, old, (STR)-1 );
				}
			}
		}
	}
}

void
remiclock ( void )
{
	if ( ! icon_gotclock )
	{
		return;
	}

	if ( ! IExec->CheckIO ( &iconify_timereq.Request ) )
	{
		IExec->AbortIO ( &iconify_timereq.Request );
	}

	IExec->WaitIO ( &iconify_timereq.Request );
	IExec->CloseDevice ( &iconify_timereq.Request );
	IExec->FreeSysObject ( ASOT_PORT, iconify_time_port );
	iconify_time_port = NULL;
	icon_gotclock	  = 0;
}

int
getmaxmem ( U32 type )
{
	U32 size;
	int a;

	size = 0;

	size = IExec->AvailMem ( type | MEMF_TOTAL );
	size = ( size + 1023 ) / 1024;

	for ( a = 1;; a++ )
	{
		if ( ! ( size /= 10 ) )
		{
			break;
		}
	}

	return ( a );
}

void
iconstatustext ( STR buf, S32 buttons UNUSED )
{
	strlcpy ( icontitletext, buf, sizeof ( icontitletext ) );
	IIntuition->SetWindowTitles ( Window, icontitletext, (STR)-1 );
}

void
cleanupiconify ( void )
{
	if ( icon_type & ICON_APPICON )
	{
		if ( appicon )
		{
			IWorkbench->RemoveAppIcon ( appicon );
			appicon = NULL;
		}
		if ( appmenu )
		{
			IWorkbench->RemoveAppMenuItem ( appmenu );
			appmenu = NULL;
		}
		if ( Window )
		{
			IIntuition->CloseWindow ( Window );
			Window = NULL;
		}
	}
	else
	{
		if ( Window )
		{
			if ( status_flags & STATUS_ISINBUTTONS )
			{
				free_colour_table ();
				if ( IWorkbench && dopus_appwindow )
				{
					IWorkbench->RemoveAppWindow ( dopus_appwindow );
					dopus_appwindow = NULL;
				}
				config->iconbutx = Window->LeftEdge;
				config->iconbuty = Window->TopEdge;
			}
			else
			{
				config->iconx = Window->LeftEdge;
				config->icony = Window->TopEdge;
			}
		}
		if ( icon_gotclock )
		{
			remiclock ();
		}

		if ( Window )
		{
			if ( Window->MenuStrip )
			{
				IIntuition->ClearMenuStrip ( Window );
			}

			IIntuition->CloseWindow ( Window );
			Window = NULL;
		}
	}
	IDOpus->LFreeRemember ( &icon_key );
}
