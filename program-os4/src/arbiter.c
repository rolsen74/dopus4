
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

static struct MsgPort *		 arbiter_reply_port;
static struct MsgPort *		 arbiter_command_port;
static struct DeathMessage * arbiter_death_message;

S32
install_arbiter ( void )
{
	struct Process * process;

	arbiter_reply_port = IExec->AllocSysObjectTags ( ASOT_PORT, TAG_END );

	if ( ! arbiter_reply_port )
	{
		return ( 0 );
	}

	arbiter_death_message = IExec->AllocSysObjectTags ( ASOT_MESSAGE, ASOMSG_Size, sizeof ( struct DeathMessage ),
														ASOMSG_ReplyPort, arbiter_reply_port, TAG_END );

	if ( arbiter_death_message )
	{
		process = IDOS->CreateNewProcTags ( NP_Entry, &arbiter_process, NP_Name, "dopus_arbiter", NP_NotifyOnDeathMessage,
											arbiter_death_message, TAG_END );

		if ( process )
		{
			arbiter_command_port = &process->pr_MsgPort;

			return ( 1 );
		}
	}

	remove_arbiter ();

	return ( 0 );
}

void
remove_arbiter ( void )
{
	if ( arbiter_command_port )
	{
		arbiter_command ( ARBITER_REMOVE, 0, 0, 0, 0, NULL, 0 );
		arbiter_command_port = NULL;
		IExec->WaitPort ( arbiter_reply_port );
		IExec->GetMsg ( arbiter_reply_port );
	}

	if ( arbiter_death_message )
	{
		IExec->FreeSysObject ( ASOT_MESSAGE, arbiter_death_message );
		arbiter_death_message = NULL;
	}

	if ( arbiter_reply_port )
	{
		IExec->FreeSysObject ( ASOT_PORT, arbiter_reply_port );
		arbiter_reply_port = NULL;
	}
}

S32
arbiter_command ( U32 command, U32 current, U32 total, S64 file_current, S64 file_total, PTR data, char copy_file_indicator )
{
	struct ArbiterMessage message;

	if ( ! arbiter_command_port )
	{
		return ( 0 );
	}

	memset ( &message, 0, sizeof ( message ) );
	message.msg.mn_Length		= sizeof ( message );
	message.msg.mn_ReplyPort	= arbiter_reply_port;
	message.command				= command;
	message.current				= current;
	message.total				= total;
	message.file_current		= file_current;
	message.file_total			= file_total;
	message.data				= data;
	message.copy_file_indicator = copy_file_indicator;

	IExec->PutMsg ( arbiter_command_port, &message.msg );
	IExec->WaitPort ( arbiter_reply_port );
	IExec->GetMsg ( arbiter_reply_port );

	return ( message.command );
}

S32
arbiter_process ( char * argstr UNUSED, S32 arglen UNUSED, struct ExecBase * sysbase2 UNUSED )
{
	struct ArbiterMessage * message;
	struct MsgPort *		process_port;

	Object * progress_object;
	U32		 command_mask;
	U32		 window_mask;
	BOOL	 removing;
	U32		 signals;
	U32		 result;
	U16		 code;

	process_port	= IDOS->GetProcMsgPort ( NULL );
	command_mask	= 1UL << process_port->mp_SigBit;
	progress_object = NULL;
	window_mask		= 0;
	removing		= FALSE;

	while ( ! removing )
	{
		signals = IExec->Wait ( command_mask | window_mask );

		if ( signals & command_mask )
		{
			while ( ( message = (struct ArbiterMessage *)IExec->GetMsg ( process_port ) ) )
			{
				switch ( message->command )
				{
					case ARBITER_REMOVE:
					{
						removing = TRUE;
						break;
					}

					case ARBITER_PROGRESS_OPEN:
					{
						ra_progresswindow_close ();
						window_mask = 0;
						progress_object
							= ra_progresswindow_build ( message->data, message->total, message->copy_file_indicator );

						if ( ra_progresswindow_open ( progress_object ) )
						{
							IIntuition->GetAttrs ( progress_object, WINDOW_SigMask, &window_mask, TAG_END );
						}
						else
						{
							ra_progresswindow_close ();
							progress_object = NULL;
						}
						break;
					}

					case ARBITER_PROGRESS_INCREASE:
					{
						ra_progresswindow_update_two ( message->current );
						break;
					}

					case ARBITER_PROGRESS_UPDATE:
					{
						ra_progresswindow_update_one ( message->file_current, message->file_total, message->data );
						break;
					}

					case ARBITER_PROGRESS_CLOSE:
					{
						ra_progresswindow_close ();
						progress_object = NULL;
						window_mask		= 0;
						break;
					}
				}

				message->command = 0;
				IExec->ReplyMsg ( &message->msg );
			}
		}

		if ( ( progress_object ) && ( signals & window_mask ) )
		{
			while ( ( result = RA_HandleInput ( progress_object, &code ) ) != WMHI_LASTMSG )
			{
				if ( ( ( result & WMHI_CLASSMASK ) == WMHI_GADGETUP ) && ( ( result & WMHI_GADGETMASK ) == 5 ) )
				{
					status_haveaborted = status_rexxabort = 1;
					IExec->Signal ( (struct Task *)main_proc, SIGBREAKF_CTRL_C );
				}
			}
		}
	}

	ra_progresswindow_close ();

	return ( 0 );
}
