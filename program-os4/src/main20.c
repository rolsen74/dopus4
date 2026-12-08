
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

void
quit ( void )
{
	int a;

	if ( appID )
	{
		IApplication->UnregisterApplication ( appID, TAG_DONE );
	}

	close_viewers ();
	remclock ();
	removehotkeys ();
	endnotifies ();

	if ( input_req )
	{
		IExec->CloseDevice ( (struct IORequest *)input_req );
		IExec->FreeSysObject ( ASOT_IOREQUEST, (struct IORequest *)input_req );
	}

	close_rexx_port ();

	IDOS->SetProcWindow ( windowptr_save );
	remove_arbiter ();
	closedisplay ();

	allocdirbuffers ( 0 );
	for ( a = 0; a < 2; a++ )
	{
		freedir ( dopus_specialwin[a], -1 );

		if ( completion[a].memory )
		{
			IDOpus->LFreeRemember ( &completion[a].memory );
		}
	}

	for ( a = 0; a < NUMFONTS; a++ )
	{
		freefont ( a );
	}

	freedynamiccfg ();
	//	freehelp();

	if ( dir_memory_pool )
	{
		IExec->FreeSysObject ( ASOT_MEMPOOL, dir_memory_pool );
	}

	if ( general_memory_pool )
	{
		IExec->FreeSysObject ( ASOT_MEMPOOL, general_memory_pool );
	}

	if ( help_memory_pool )
	{
		IExec->FreeSysObject ( ASOT_MEMPOOL, help_memory_pool );
		dopus_firsthelp = NULL;
	}
	if ( filetype_memory_pool )
	{
		IExec->FreeSysObject ( ASOT_MEMPOOL, filetype_memory_pool );
	}

	if ( menu_memory_pool )
	{
		IExec->FreeSysObject ( ASOT_MEMPOOL, menu_memory_pool );
	}
	/*  Memory allocated by CopyFile() in main5.c */
	if ( copybuffer )
	{
		IExec->FreeVec ( copybuffer );
	}

	IDOpus->LFreeRemember ( &border_key );
	IDOpus->FreeStringFile ( &stringdata );

	if ( configopus_segment )
	{
		IDOS->UnLoadSeg ( configopus_segment );
	}

	if ( dopusprint_segment )
	{
		IDOS->UnLoadSeg ( dopusprint_segment );
	}

	if ( user_appicon )
	{
		IIcon->FreeDiskObject ( user_appicon );
	}

	if ( nil_file_handle )
	{
		IDOS->Close ( nil_file_handle );
	}

	IDOS->UnLock ( ramdisk_lock );

	if ( func_reselection.reselection_list )
	{
		IExec->FreeVec ( func_reselection.reselection_list );
	}

	if ( count_port )
	{
		IExec->FreeSysObject ( ASOT_PORT, count_port );
	}

	if ( general_port )
	{
		IExec->FreeSysObject ( ASOT_PORT, general_port );
	}

	if ( appmsg_port )
	{
		IExec->FreeSysObject ( ASOT_PORT, appmsg_port );
	}

	if ( locale )
	{
		ILocale->CloseLocale ( locale );
	}

	myCloseResources ();

	main_proc->pr_CIS		  = old_pr_cis;
	main_proc->pr_COS		  = old_pr_cos;
	main_proc->pr_ConsoleTask = old_pr_consoletask;

	exit ( 0 );
}

void
remclock ( void )
{
	if ( clockmsg_port )
	{
		dotaskmsg ( clockmsg_port, TASK_QUIT, 0, 0, NULL, 0 );
		clock_task = NULL;
	}
}

void
removehotkeys ( void )
{
	if ( hotkeymsg_port )
	{
		dotaskmsg ( hotkeymsg_port, TASK_QUIT, 0, 0, NULL, 0 );
	}

	if ( hotkey_task )
	{
		IExec->DeleteTask ( hotkey_task );
		hotkey_task = NULL;
	}
}

void
freefont ( int num )
{
	if ( scr_font[num] )
	{
		IGraphics->CloseFont ( scr_font[num] );
	}

	scr_font[num] = NULL;
}

void
freehelp ( void )
{
	struct Help *record;
	struct Help *next;

	record			= dopus_firsthelp;
	dopus_firsthelp = NULL;

	while ( record )
	{
		next = record->next;
		IExec->FreePooled ( help_memory_pool, record->lookup, strlen ( record->lookup ) + 1 );
		IExec->FreePooled ( help_memory_pool, record->message, strlen ( record->message ) + 1 );
		IExec->FreePooled ( help_memory_pool, record, sizeof ( *record ) );
		record = next;
	}
}

void
freedynamiccfg ( void )
{
	struct ConfigStuff cstuff;

	fixcstuff ( &cstuff );
	IDOpus->FreeConfig ( &cstuff );
	cstufffix ( &cstuff );
}

int
checkwindowquit ( void )
{
	close_viewers ();

	if ( MainScreen )
	{
		for ( ;; )
		{
			if ( ( IIntuition->PubScreenStatus ( MainScreen, PSNF_PRIVATE ) & PSNF_PRIVATE ) == 0 )
			{
				busy ();
				if ( ! ( simplerequest ( TDRIMAGE_WARNING, globstring[STR_ALIEN_WINDOWS], globstring[STR_RETRY],
										 str_cancelstring, NULL ) ) )
				{
					unbusy ();
					IIntuition->PubScreenStatus ( MainScreen, 0 );
					return ( 0 );
				}
			}
			else
			{
				break;
			}
		}
	}

	unbusy ();
	return ( 1 );
}

void
dotaskmsg ( struct MsgPort * port, S32 command, int value, int total, char * data, int flag )
{
	struct dopustaskmsg * taskmsg;
	struct MsgPort *	  reply;

	if ( ! port )
	{
		return;
	}

	reply = IExec->AllocSysObjectTags ( ASOT_PORT, TAG_END );

	if ( ! reply )
	{
		return;
	}

	taskmsg = IExec->AllocSysObjectTags ( ASOT_MESSAGE, ASOMSG_Size, sizeof ( *taskmsg ), ASOMSG_ReplyPort, reply, TAG_END );

	if ( taskmsg )
	{
		taskmsg->command = command;
		taskmsg->total	 = total;
		taskmsg->value	 = value;
		taskmsg->flag	 = flag;
		taskmsg->data	 = data;

		IExec->PutMsg ( port, (struct Message *)taskmsg );

		while ( ! IExec->GetMsg ( reply ) )
		{
			IExec->WaitPort ( reply );
		}

		IExec->FreeSysObject ( ASOT_MESSAGE, taskmsg );
	}

	IExec->FreeSysObject ( ASOT_PORT, reply );
}

void
closedisplay ( void )
{
	if ( status_iconified )
	{
		cleanupiconify ();
	}
	else
	{
		if ( MainScreen )
		{
			IIntuition->ScreenToBack ( MainScreen );
		}

		freedragbuffers ();
		IExec->Forbid ();
		if ( Window )
		{
			if ( Window->MenuStrip )
			{
				IIntuition->ClearMenuStrip ( Window );
			}
			if ( IWorkbench && dopus_appwindow )
			{
				IWorkbench->RemoveAppWindow ( dopus_appwindow );
				dopus_appwindow = NULL;
			}
			free_colour_table ();
			IIntuition->RemoveGadget ( Window, iconifygadget );
			IIntuition->DisposeObject ( (Object *)iconifygadget );
			IIntuition->DisposeObject ( (Object *)iconifyimage );

			IIntuition->CloseWindow ( Window );
			Window = NULL;
		}
		if ( MainScreen )
		{
			if ( ! IIntuition->CloseScreen ( MainScreen ) )
			{
				simplerequest ( TDRIMAGE_WARNING, globstring[STR_CANNOT_CLOSE_SCREEN], str_okaystring, NULL );
				while ( ! ( IIntuition->CloseScreen ( MainScreen ) ) )
				{
					IDOS->Delay ( 50 );
				}
			}
			MainScreen = NULL;
		}
		IExec->Permit ();
	}
}

/*  Old window cleanup that closes windows dopus that doesn't own - bad!
//	struct Window *wind, *temp;
	for(wind = MainScreen->FirstWindow; wind;)
	{
printf("In closewindow loop\n");
		temp = wind->NextWindow;
		if(wind != Window)
		{
			IIntuition->CloseWindow(wind);
printf("Closed a window\n");
		}
		wind = temp;
	}
*/
