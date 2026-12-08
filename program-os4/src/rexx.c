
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

#define MAXRXOUTSTANDING 300
#define RXERRORIMGONE	 100
#define RXERRORNOCMD	 30

struct RexxDispatchFrame
{
	struct RexxDispatchFrame * previous;
	struct RexxMsg *		   message;
};

static struct RexxDispatchFrame * active_rexx_dispatch;
static struct MsgPort *			  rexx_reply_port;
static int						  rexx_closing;
static long						  replies_pending;

static void
finish_rexx_reply ( struct RexxMsg * reply )
{
	if ( reply->rm_Args[1] )
	{
		rexx_msg_reply ( reply );
	}

	if ( ( ! reply->rm_Result1 ) && ( reply->rm_Result2 ) && ( reply->rm_Action & RXFF_RESULT ) )
	{
		IRexxSys->DeleteArgstring ( (STR)reply->rm_Result2 );
	}

	IRexxSys->DeleteArgstring ( reply->rm_Args[0] );
	IRexxSys->DeleteRexxMsg ( reply );
	--replies_pending;
}

static void
collect_rexx_replies ( void )
{
	struct RexxMsg * reply;

	if ( ! rexx_reply_port )
	{
		return;
	}

	while ( ( reply = (struct RexxMsg *)IExec->GetMsg ( rexx_reply_port ) ) )
	{
		finish_rexx_reply ( reply );
	}
}

void
rexx_dispatch ( int allfuncs )
{
	struct RexxDispatchFrame frame;
	struct RexxMsg *		 msg;

	char * command;
	int	   dontreply;
	int	   cmd;
	int	   a;

	drain_userentry_replies ( FALSE );
	collect_rexx_replies ();

	while ( ( msg = (struct RexxMsg *)IExec->GetMsg ( arexx_port ) ) )
	{
		if ( ( ! RexxSysBase || ! ( IRexxSys->IsRexxMsg ( msg ) ) ) && msg->rm_Node.mn_Node.ln_Type != NT_REPLYMSG )
		{

			struct DOpusMessage *  dopusmsg;
			struct DOpusArgsList * arglist;

			dopusmsg = (struct DOpusMessage *)msg;

			switch ( dopusmsg->command )
			{
				case DOPUSMSG_GETVIS:
					fill_out_visinfo ( (struct VisInfo *)dopusmsg->data, NULL );
					break;
				case DOPUSMSG_GETNEXTFILE:
					arglist = (struct DOpusArgsList *)dopusmsg->data;
					if ( arglist->single_file )
					{
						strlcpy ( arglist->file_data, arglist->single_file, PATHBUF_SIZE );
						arglist->single_file = NULL;
					}
					else if ( arglist->file_list )
					{
						struct Directory * entry;

						entry = (struct Directory *)arglist->file_list;
						strlcpy ( arglist->file_data, dopus_curwin[arglist->file_window]->directory, PATHBUF_SIZE );
						IDOS->AddPart ( arglist->file_data, entry->name, PATHBUF_SIZE );
						arglist->last_select = arglist->file_list;

						entry = entry->next;
						while ( entry )
						{
							if ( entry->type < 0 && entry->selected )
							{
								break;
							}

							entry = entry->next;
						}

						arglist->file_list = (PTR)entry;
					}
					else
					{
						arglist->file_data[0] = 0;
					}

					break;
				case DOPUSMSG_UNSELECTFILE:
					arglist = (struct DOpusArgsList *)dopusmsg->data;
					if ( arglist->last_select )
					{
						unselect ( arglist->file_window, arglist->last_select );
						arglist->last_select = NULL;
					}
					break;
				case DOPUSMSG_GETPRINTDIR:
					get_printdir_data ( (struct PrintDirData *)dopusmsg->data );
					break;
			}
			IExec->ReplyMsg ( (struct Message *)dopusmsg );
		}
		else if ( RexxSysBase && IRexxSys )
		{
			if ( msg->rm_Node.mn_Node.ln_Type == NT_REPLYMSG )
			{
				continue;
			}
			else
			{
				command = (STR)msg->rm_Args[0];
				while ( ( command ) && ( *command > 0 ) && ( *command <= ' ' ) )
				{
					++command;
				}
				msg->rm_Result1 = 0;
				msg->rm_Result2 = 0;
				dontreply		= 0;
				if ( rexx_closing )
				{
					msg->rm_Result1 = RXERRORIMGONE;
				}
				else if ( ( ! command ) || ( ! *command ) )
				{
					msg->rm_Result1 = RXERRORNOCMD;
				}
				else
				{
					frame.previous		 = active_rexx_dispatch;
					frame.message		 = msg;
					active_rexx_dispatch = &frame;

					for ( cmd = 0; commandlist[cmd].name; cmd++ )
					{
						a = strlen ( commandlist[cmd].name );
						//						if((strncmp(commandlist[cmd].name, command, a)) == 0 && (command[a] == 0 ||
						//(isspace((unsigned char)command[a]))))
						if ( ( IUtility->Strnicmp ( commandlist[cmd].name, command, a ) ) == 0
							 && ( command[a] == 0 || ( isspace ( (unsigned char)command[a] ) ) ) )
						{
							func_global_function = 0;
							rexxdisp ( msg, &commandlist[cmd], command + a );

							if ( ! frame.message )
							{
								dontreply = 1;
								break;
							}

							if ( ! allfuncs || func_global_function == FUNC_ICONIFY || func_global_function == FUNC_QUIT )
							{
								break;
							}

							if ( func_global_function )
							{
								char buf[sizeof ( "-2147483648" )];

								rexx_result_code  = 0;
								rexx_return_value = 0;
								internal_function ( func_global_function, rexx_global_flag, NULL, NULL );
								func_global_function = 0;

								if ( ! frame.message )
								{
									dontreply = 1;
									break;
								}

								snprintf ( buf, sizeof ( buf ), "%" PRId32 "", rexx_return_value );
								rexx_set_return ( msg, rexx_result_code, buf );
							}
							break;
						}
					}
					active_rexx_dispatch = frame.previous;

					if ( ! commandlist[cmd].name )
					{
						dontreply = rexx_command ( msg->rm_Args[0], msg ) != NULL;

						if ( ! dontreply )
						{
							msg->rm_Result1 = RXERRORNOCMD;
						}
					}
				}
				if ( ! dontreply )
				{
					IExec->ReplyMsg ( (struct Message *)msg );
				}
			}
		}
		else if ( msg->rm_Node.mn_Node.ln_Type != NT_REPLYMSG )
		{
			IExec->ReplyMsg ( (struct Message *)msg );
		}
	}
}

struct RexxMsg *
send_rexx_command ( STR command, int ( *replyfunc ) (), struct RexxMsg * msg )
{
	struct RexxMsg * RexxMsg;
	struct MsgPort * rxport;

	if ( ( ! IRexxSys ) || ( ! arexx_port ) || ( rexx_closing ) || ( replies_pending >= MAXRXOUTSTANDING ) || ( ! command )
		 || ( ! command[0] ) )
	{
		return ( NULL );
	}

	if ( ! rexx_reply_port )
	{
		rexx_reply_port = IExec->AllocSysObjectTags ( ASOT_PORT, ASOPORT_AllocSig, FALSE, ASOPORT_Signal, arexx_port->mp_SigBit,
													  ASOPORT_Action, PA_SIGNAL, ASOPORT_Target, main_proc, TAG_END );

		if ( ! rexx_reply_port )
		{
			return ( NULL );
		}
	}

	if ( ( RexxMsg = (struct RexxMsg *)IRexxSys->CreateRexxMsg ( rexx_reply_port, "dopus", str_arexx_portname ) )
		 && ( RexxMsg->rm_Args[0] = (STR)IRexxSys->CreateArgstring ( command, (long)strlen ( command ) ) ) )
	{

		RexxMsg->rm_Action = RXCOMM;

		if ( ( msg ) && ( msg->rm_Action & RXFF_RESULT ) )
		{
			RexxMsg->rm_Action |= RXFF_RESULT;
		}
		RexxMsg->rm_Args[1]				 = (STR)replyfunc;
		RexxMsg->rm_Args[2]				 = (STR)msg;
		RexxMsg->rm_Node.mn_Node.ln_Name = ( STR ) "REXX";

		IExec->Forbid ();

		if ( ( rxport = IExec->FindPort ( "REXX" ) ) )
		{
			IExec->PutMsg ( rxport, (struct Message *)RexxMsg );
		}

		IExec->Permit ();
		if ( rxport )
		{
			++replies_pending;
			return ( RexxMsg );
		}
		else
		{
			IRexxSys->DeleteArgstring ( RexxMsg->rm_Args[0] );
		}
	}
	if ( RexxMsg )
	{
		IRexxSys->DeleteRexxMsg ( RexxMsg );
	}

	return ( NULL );
}

void
rexx_msg_reply ( struct RexxMsg * msg )
{
	struct RexxMsg * oldmsg;

	if ( ( oldmsg = (struct RexxMsg *)( msg->rm_Args[2] ) ) )
	{
		if ( msg->rm_Result1 )
		{
			oldmsg->rm_Result1 = msg->rm_Result1;
			oldmsg->rm_Result2 = msg->rm_Result2;
		}
		else
		{
			rexx_set_return ( oldmsg, 0, ( msg->rm_Action & RXFF_RESULT ) ? (STR)msg->rm_Result2 : NULL );
		}
		IExec->ReplyMsg ( (struct Message *)oldmsg );
	}
}

struct RexxMsg *
rexx_command ( STR command, struct RexxMsg * syncmsg )
{
	struct RexxMsg * msg;

	if ( ! command || ! command[0] )
	{
		msg = NULL;
	}
	else if ( syncmsg )
	{
		msg = send_rexx_command ( command, (PTR)&rexx_msg_reply, syncmsg );
	}
	else
	{
		msg = send_rexx_command ( command, NULL, NULL );
	}

	return ( msg );
}

void
rexx_copyresult ( char * result )
{
	char * new_lrr;

	if ( result )
	{
		if ( ( new_lrr = doAllocVec ( strlen ( result ) + 1, MEMF_ANY ) ) )
		{
			strlcpy ( new_lrr, result, strlen ( result ) + 1 );
			IExec->FreeVec ( str_last_rexx_result );
			str_last_rexx_result = new_lrr;
		}
	}
}

void
rexx_set_return ( struct RexxMsg * msg, int rc, STR result )
{
	if ( str_last_rexx_result )
	{
		str_last_rexx_result[0] = 0;
	}

	if ( msg && RexxSysBase )
	{
		if ( rc || ! result || ! ( msg->rm_Action & ( 1 << RXFB_RESULT ) ) )
		{
			msg->rm_Result1 = rc;
			msg->rm_Result2 = 0;
		}
		else
		{
			msg->rm_Result1 = 0;
			msg->rm_Result2 = (long)IRexxSys->CreateArgstring ( result, strlen ( result ) );
			rexx_copyresult ( result );
		}
	}
	else
	{
		rexx_copyresult ( result );
	}
}

BOOL
rexx_can_quit ( void )
{
	collect_rexx_replies ();

	if ( ( ! drain_userentry_replies ( FALSE ) ) || ( replies_pending ) )
	{
		dostatustext ( globstring[STR_REXX_REPLIES_PENDING] );
		rexx_result_code = ERROR_OBJECT_IN_USE;

		return ( FALSE );
	}

	return ( TRUE );
}

void
close_rexx_port ( void )
{
	struct RexxDispatchFrame * frame;
	struct Message *		   message;
	struct RexxMsg *		   request;

	if ( ( RexxSysBase ) && ( IRexxSys ) )
	{
		rexx_closing = 1;

		for ( frame = active_rexx_dispatch; frame; frame = frame->previous )
		{
			if ( frame->message )
			{
				frame->message->rm_Result1 = RXERRORIMGONE;
				frame->message->rm_Result2 = 0;
				IExec->ReplyMsg ( (struct Message *)frame->message );
				frame->message = NULL;
			}
		}

		drain_userentry_replies ( TRUE );
		collect_rexx_replies ();

		while ( replies_pending )
		{
			IExec->Wait ( rexx_signalbit );
			rexx_dispatch ( 0 );
		}

		if ( rexx_reply_port )
		{
			IExec->FreeSysObject ( ASOT_PORT, rexx_reply_port );
			rexx_reply_port = NULL;
		}
	}

	if ( arexx_port )
	{
		IExec->Forbid ();

		while ( ( message = IExec->GetMsg ( arexx_port ) ) )
		{
			if ( message->mn_Node.ln_Type == NT_REPLYMSG )
			{
				continue;
			}

			request = (struct RexxMsg *)message;

			if ( ( IRexxSys ) && ( IRexxSys->IsRexxMsg ( request ) ) )
			{
				request->rm_Result1 = RXERRORIMGONE;
				request->rm_Result2 = 0;
			}

			IExec->ReplyMsg ( message );
		}

		IExec->FreeSysObject ( ASOT_PORT, arexx_port );
		arexx_port = NULL;
		IExec->Permit ();
	}
}
