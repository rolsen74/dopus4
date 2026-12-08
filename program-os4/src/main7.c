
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

#ifndef SAMPLETYPE_Stereo
#define SAMPLETYPE_Stereo SVX_STEREO
#endif

#define RAWKEY_ESC 0x45
#define RAWKEY_Q   0x10
#define RAWKEY_X   0x32

static PTR audio_memory_pool; /* Memory pool for 8SVX player */

static struct MsgPort * audio_port[2]; /* 8SVX Sound player Ports */

static struct IOAudio * audio_requests[2][2];
static int				audio_pending[2][2];
static int				audio_device_open[2];

static STR audiodata;  /* Audio data to play */
static S64 audio_size; /* Size of audio data */

// struct Library *AHIBase;
struct Device *				 AHIBase;
struct AHIIFace *			 IAHI;
static struct MsgPort *		 AHImp;
static struct AHIRequest *	 AHIio;
static S8					 AHIDevice = -1;
static struct AHIAudioCtrl * actrl;
static S8					 AHIsignal = -1;

int
doplay8svx ( STR fname, int loop )
{
	Object * o;
	S8		 sig;

	if ( ! IDataTypes )
	{
		return ( 0 );
	}

	o = IDataTypes->NewDTObject ( fname, DTA_GroupID, GID_SOUND, TAG_END );

	if ( ! o )
	{
		return ( 0 );
	}

	sig = IExec->AllocSignal ( -1 );

	if ( sig == -1 )
	{
		IDataTypes->DisposeDTObject ( o );

		return ( 0 );
	}

	IIntuition->SetAttrs ( o, SDTA_SignalTask, IExec->FindTask ( NULL ), SDTA_SignalBit, 1UL << sig, DTA_Repeat,
						   loop ? TRUE : FALSE, TAG_END );
	IDataTypes->DoDTMethod ( o, NULL, NULL, DTM_TRIGGER, NULL, STM_PLAY, NULL );
	IExec->Wait ( ( 1UL << sig ) | SIGBREAKF_CTRL_C );
	IDataTypes->DisposeDTObject ( o );
	IExec->FreeSignal ( sig );

	return ( 1 );
}

void
drawrecaround ( struct RastPort * r, S32 x, S32 y, S32 x1, S32 y1, int width, int height )
{
	U8 o;

	o = IGraphics->GetAPen ( r );
	IGraphics->SetAPen ( r, 0 );

	if ( x > 0 )
	{
		IGraphics->RectFill ( r, 0, 0, x - 1, height - 1 );
	}

	if ( x1 < width )
	{
		IGraphics->RectFill ( r, x1, 0, width - 1, height - 1 );
	}

	if ( y > 0 )
	{
		IGraphics->RectFill ( r, 0, 0, width - 1, y - 1 );
	}

	if ( y1 < height )
	{
		IGraphics->RectFill ( r, 0, y1, width - 1, height - 1 );
	}

	IGraphics->SetAPen ( r, o );
}

/******************************************************************************
**** OpenAHI ******************************************************************
******************************************************************************/

/* Open the device for low-level usage */

S32
OpenAHI ( void )
{
	//	if((AHImp = IExec->CreateMsgPort()))
	if ( ( AHImp = IExec->AllocSysObject ( ASOT_PORT, NULL ) ) )
	{
		//		if((AHIio = (struct AHIRequest *)IExec->CreateIORequest(AHImp, sizeof(struct AHIRequest))))
		if ( ( AHIio = IExec->AllocSysObjectTags ( ASOT_IOREQUEST, ASOIOR_ReplyPort, AHImp, ASOIOR_Size,
												   sizeof ( struct AHIRequest ), TAG_END ) ) )
		{
			AHIio->ahir_Version = 4;
			if ( ! ( AHIDevice = IExec->OpenDevice ( AHINAME, AHI_NO_UNIT, (struct IORequest *)AHIio, 0 ) ) )
			{
				AHIBase = (struct Device *)AHIio->ahir_Std.io_Device;
				if ( ( IAHI = (struct AHIIFace *)IExec->GetInterface ( (struct Library *)AHIBase, "main", 1, NULL ) ) )
				{
					return TRUE;
				}
			}
		}
	}
	return FALSE;
}

/******************************************************************************
**** CloseAHI *****************************************************************
******************************************************************************/

/* Close the device */

void
CloseAHI ( void )
{
	if ( actrl )
	{
		IAHI->AHI_ControlAudio ( actrl, AHIC_Play, FALSE, TAG_DONE );
		IAHI->AHI_FreeAudio ( actrl );
		actrl = NULL;
	}

	if ( AHIsignal >= 0 )
	{
		IExec->FreeSignal ( AHIsignal );
		AHIsignal = -1;
	}

	if ( IAHI )
	{
		IExec->DropInterface ( (struct Interface *)IAHI );
		IAHI = NULL;
	}

	if ( AHIDevice == 0 )
	{
		IExec->CloseDevice ( (struct IORequest *)AHIio );
	}

	AHIDevice = -1;
	AHIBase	  = NULL;

	if ( AHIio )
	{
		IExec->FreeSysObject ( ASOT_IOREQUEST, AHIio );
		AHIio = NULL;
	}

	if ( AHImp )
	{
		IExec->FreeSysObject ( ASOT_PORT, AHImp );
		AHImp = NULL;
	}
}

static int ahi_channels_started;

static ULONG
AHISoundFunc ( struct Hook * hook UNUSED, APTR audio, APTR message )
{
	struct AHIAudioCtrl *	 control;
	struct AHISoundMessage * smsg;

	int channel;

	control = audio;
	smsg	= message;

	channel = 1 << smsg->ahism_Channel;

	if ( ahi_channels_started & channel )
	{
		IAHI->AHI_SetSound ( smsg->ahism_Channel, AHI_NOSOUND, 0, 0, control, 0 );

		if ( smsg->ahism_Channel == 0 )
		{
			IExec->Signal ( control->ahiac_UserData, 1UL << AHIsignal );
		}
	}
	else
	{
		ahi_channels_started |= channel;
	}

	return ( 0 );
}

static struct Hook AHISoundHook;

int
doplay8svxold ( STR fname, int loop )
{
	struct TagItem		 right_channel[8];
	struct MsgPort *	 window_port;
	struct AHISampleInfo sample;
	struct IOAudio *	 original;
	struct VoiceHeader	 voice;
	struct IOAudio *	 request;
	ChunkHeader			 chunk;

	static U8 audiochannels[2][4] = { { 9, 1, 8, 4 }, { 6, 2, 4, 8 } };
	U32		  channel_result;
	STR		  sample_data;
	int		  have_header;
	U32		  form_size;
	U32		  form_type;
	U32		  frequency;
	U32		  remaining;
	U32		  waitbits;
	U32		  channels;
	U32		  form_id;
	U32		  signals;
	STR		  decoded;
	int		  channel;
	U32		  stereo;
	U32		  volume;
	U32		  amount;
	U32		  offset;
	STR		  cursor;
	int		  result;
	U32		  class;
	U32		  size;
	int		  slot;
	U16		  code;
	U32		  pan;
	STR		  end;

	audio_memory_pool = IExec->AllocSysObjectTags ( ASOT_MEMPOOL, ASOPOOL_MFlags, MEMF_CLEAR, ASOPOOL_Puddle, 16384,
													ASOPOOL_Threshold, 4096, TAG_DONE );

	if ( ! audio_memory_pool )
	{
		return ( -2 );
	}

	status_flags &= ~STATUS_AUDIOLED;
	result = readfile ( fname, &audiodata, &audio_size );

	if ( result )
	{
		return ( result == -1 ? 0 : -2 );
	}

	size		= audio_size;
	sample_data = audiodata;
	frequency	= 10000;
	volume		= Unity;
	pan			= Unity / 2;
	channels	= 0;
	have_header = FALSE;

	if ( audio_size >= 12 )
	{
		memcpy ( &form_id, audiodata, sizeof ( form_id ) );
		memcpy ( &form_type, audiodata + 8, sizeof ( form_type ) );

		if ( ( form_id == ID_FORM ) && ( form_type == ID_8SVX ) )
		{
			memcpy ( &form_size, audiodata + 4, sizeof ( form_size ) );

			if ( ( form_size < 4 ) || ( form_size > audio_size - 8 ) )
			{
				return ( -3 );
			}

			cursor		= audiodata + 12;
			end			= audiodata + 8 + form_size;
			sample_data = NULL;
			size		= 0;

			while ( cursor < end )
			{
				if ( end - cursor < (int)sizeof ( chunk ) )
				{
					return ( -3 );
				}

				memcpy ( &chunk, cursor, sizeof ( chunk ) );
				cursor += sizeof ( chunk );
				remaining = end - cursor;

				if ( ( chunk.ckSize > remaining ) || ( ( chunk.ckSize == remaining ) && ( chunk.ckSize & 1 ) ) )
				{
					return ( -3 );
				}

				switch ( chunk.ckID )
				{
					case ID_VHDR:
					{
						if ( chunk.ckSize < sizeof ( voice ) )
						{
							return ( -3 );
						}

						memcpy ( &voice, cursor, sizeof ( voice ) );
						have_header = TRUE;
						break;
					}

					case ID_BODY:
					{
						sample_data = cursor;
						size		= chunk.ckSize;
						break;
					}

					case ID_CHAN:
					{
						if ( chunk.ckSize < sizeof ( channels ) )
						{
							return ( -3 );
						}

						memcpy ( &channels, cursor, sizeof ( channels ) );
						break;
					}

					case ID_PAN:
					{
						if ( chunk.ckSize < sizeof ( pan ) )
						{
							return ( -3 );
						}

						memcpy ( &pan, cursor, sizeof ( pan ) );
						break;
					}
				}

				cursor += chunk.ckSize + ( chunk.ckSize & 1 );
			}

			if ( ( ! have_header ) || ( ! sample_data ) || ( ! voice.vh_SamplesPerSec ) || ( pan > Unity ) )
			{
				return ( -3 );
			}

			frequency = voice.vh_SamplesPerSec;
			volume	  = voice.vh_Volume;

			if ( voice.vh_Compression == CMP_FIBDELTA )
			{
				if ( ( size <= 2 ) || ( size - 2 > INT_MAX / 2 ) )
				{
					return ( -4 );
				}

				size -= 2;
				decoded = IExec->AllocPooled ( audio_memory_pool, size * 2 );

				if ( ! decoded )
				{
					return ( -2 );
				}

				DUnpack ( sample_data + 2, size, decoded, sample_data[1] );
				sample_data = decoded;
				size *= 2;
			}
			else if ( voice.vh_Compression != CMP_NONE )
			{
				return ( -4 );
			}
		}
	}

	if ( ! size )
	{
		return ( -4 );
	}

	stereo = 0;

	if ( channels == SAMPLETYPE_Stereo )
	{
		if ( size & 1 )
		{
			return ( -3 );
		}

		size /= 2;
		stereo = size;
	}

	window_port = Window ? Window->UserPort : NULL;
	waitbits	= SIGBREAKF_CTRL_C;

	if ( window_port )
	{
		waitbits |= 1UL << window_port->mp_SigBit;
	}

	if ( OpenAHI () )
	{
		AHISoundHook.h_Entry = AHISoundFunc;
		actrl = IAHI->AHI_AllocAudio ( AHIA_AudioID, AHI_DEFAULT_ID, AHIA_MixFreq, AHI_DEFAULT_FREQ, AHIA_Channels,
									   stereo ? 2 : 1, AHIA_Sounds, stereo ? 2 : 1, loop ? TAG_IGNORE : AHIA_SoundFunc,
									   (Tag)&AHISoundHook, AHIA_UserData, (Tag)IExec->FindTask ( NULL ), TAG_DONE );

		if ( actrl )
		{
			sample.ahisi_Type	 = AHIST_M8S;
			sample.ahisi_Address = sample_data;
			sample.ahisi_Length	 = size;
			channel_result		 = IAHI->AHI_LoadSound ( 0, AHIST_SAMPLE, &sample, actrl );

			if ( ( stereo ) && ( channel_result == AHIE_OK ) )
			{
				sample.ahisi_Address = sample_data + stereo;
				channel_result		 = IAHI->AHI_LoadSound ( 1, AHIST_SAMPLE, &sample, actrl );
			}

			if ( ( channel_result == AHIE_OK ) && ( ( loop ) || ( ( AHIsignal = IExec->AllocSignal ( -1 ) ) >= 0 ) ) )
			{
				ahi_channels_started = 0;
				right_channel[0]	 = (struct TagItem){ AHIP_BeginChannel, 1 };
				right_channel[1]	 = (struct TagItem){ AHIP_Freq, frequency };
				right_channel[2]	 = (struct TagItem){ AHIP_Vol, volume };
				right_channel[3]	 = (struct TagItem){ AHIP_Pan, Unity };
				right_channel[4]	 = (struct TagItem){ AHIP_Sound, 1 };
				right_channel[5]	 = (struct TagItem){ loop ? AHIP_LoopSound : TAG_IGNORE, 1 };
				right_channel[6]	 = (struct TagItem){ AHIP_EndChannel, 0 };
				right_channel[7]	 = (struct TagItem){ TAG_END, 0 };
				channel_result		 = IAHI->AHI_ControlAudio ( actrl, AHIC_Play, TRUE, TAG_END );

				if ( channel_result == AHIE_OK )
				{
					IAHI->AHI_Play ( actrl, AHIP_BeginChannel, 0, AHIP_Freq, frequency, AHIP_Vol, volume, AHIP_Pan,
									 stereo ? 0 : Unity - pan, AHIP_Sound, 0, loop ? AHIP_LoopSound : TAG_IGNORE, 0,
									 AHIP_EndChannel, NULL, stereo ? TAG_MORE : TAG_END, (Tag)right_channel );
				}

				if ( ( channel_result == AHIE_OK ) && ( ! loop ) )
				{
					waitbits |= 1UL << AHIsignal;
				}
			}
			else
			{
				channel_result = 1;
			}

			if ( channel_result != AHIE_OK )
			{
				CloseAHI ();
			}
		}
	}

	if ( ! actrl )
	{
		CloseAHI ();

		for ( channel = 0; channel < 2; ++channel )
		{
			audio_port[channel]		   = IExec->AllocSysObject ( ASOT_PORT, NULL );
			original				   = IExec->AllocPooled ( audio_memory_pool, sizeof ( struct IOAudio ) );
			audio_requests[channel][0] = original;

			if ( ( ! audio_port[channel] ) || ( ! original ) )
			{
				return ( -2 );
			}

			original->ioa_Request.io_Message.mn_ReplyPort	= audio_port[channel];
			original->ioa_Request.io_Message.mn_Length		= sizeof ( struct IOAudio );
			original->ioa_Request.io_Message.mn_Node.ln_Pri = 75;
			original->ioa_Data								= audiochannels[channel];
			original->ioa_Length							= sizeof ( audiochannels[channel] );

			if ( IExec->OpenDevice ( "audio.device", 0, (struct IORequest *)original, 0 ) )
			{
				return ( -6 );
			}

			audio_device_open[channel]		 = TRUE;
			original->ioa_Request.io_Command = CMD_WRITE;
			original->ioa_Request.io_Flags	 = ADIOF_PERVOL;
			original->ioa_Volume			 = 64 * ( channel ? Unity - pan : pan ) / Unity;
			original->ioa_Period			 = data_colorclock / frequency;
			original->ioa_Cycles			 = 1;
			request							 = IExec->AllocPooled ( audio_memory_pool, sizeof ( struct IOAudio ) );
			audio_requests[channel][1]		 = request;

			if ( ! request )
			{
				return ( -2 );
			}

			*request = *original;

			for ( slot = 0; slot < 2; ++slot )
			{
				request			  = audio_requests[channel][slot];
				request->ioa_Data = IExec->AllocPooled ( audio_memory_pool, 12800 );

				if ( ! request->ioa_Data )
				{
					return ( -2 );
				}
			}

			waitbits |= 1UL << audio_port[channel]->mp_SigBit;
		}
	}

	offset = 0;

	for ( ;; )
	{
		if ( ! actrl )
		{
			for ( slot = 0; slot < 2; ++slot )
			{
				if ( ( audio_pending[0][slot] ) || ( audio_pending[1][slot] ) )
				{
					continue;
				}

				if ( offset == size )
				{
					if ( ! loop )
					{
						if ( ( ! audio_pending[0][1 - slot] ) && ( ! audio_pending[1][1 - slot] ) )
						{
							return ( 1 );
						}

						break;
					}

					offset = 0;
				}

				amount = size - offset;

				if ( amount > 12800 )
				{
					amount = 12800;
				}

				for ( channel = 0; channel < 2; ++channel )
				{
					request = audio_requests[channel][slot];
					IExec->CopyMem ( sample_data + offset + channel * stereo, request->ioa_Data, amount );
					request->ioa_Length			 = amount;
					audio_pending[channel][slot] = TRUE;
					IExec->BeginIO ( (struct IORequest *)request );
				}

				offset += amount;
			}
		}

		signals = IExec->Wait ( waitbits );

		if ( signals & SIGBREAKF_CTRL_C )
		{
			return ( -1 );
		}

		if ( ( window_port ) && ( signals & ( 1UL << window_port->mp_SigBit ) ) )
		{
			while ( getintuimsg () )
			{
				class = IMsg->Class;
				code  = IMsg->Code;
				IExec->ReplyMsg ( (struct Message *)IMsg );

				if ( ( ( class == IDCMP_MOUSEBUTTONS ) && ( code == MENUDOWN ) )
					 || ( ( class == IDCMP_RAWKEY ) && ( code == RAWKEY_ESC ) ) )
				{
					return ( -1 );
				}

				if ( ( ( class == IDCMP_MOUSEBUTTONS ) && ( code == SELECTDOWN ) )
					 || ( ( class == IDCMP_RAWKEY ) && ( ( code == RAWKEY_Q ) || ( code == RAWKEY_X ) ) ) )
				{
					return ( 1 );
				}
			}
		}

		if ( actrl )
		{
			if ( ( ! loop ) && ( signals & ( 1UL << AHIsignal ) ) )
			{
				return ( 1 );
			}
		}
		else
		{
			for ( channel = 0; channel < 2; ++channel )
			{
				for ( slot = 0; slot < 2; ++slot )
				{
					request = audio_requests[channel][slot];

					if ( ( audio_pending[channel][slot] ) && ( IExec->CheckIO ( (struct IORequest *)request ) ) )
					{
						result						 = IExec->WaitIO ( (struct IORequest *)request );
						audio_pending[channel][slot] = FALSE;

						if ( result )
						{
							return ( -6 );
						}
					}
				}
			}
		}
	}
}

void
kill8svx ( void )
{
	struct IORequest * request;

	int channel;
	int slot;

	CloseAHI ();

	for ( channel = 0; channel < 2; ++channel )
	{
		for ( slot = 0; slot < 2; ++slot )
		{
			if ( audio_pending[channel][slot] )
			{
				request = (struct IORequest *)audio_requests[channel][slot];

				if ( ! IExec->CheckIO ( request ) )
				{
					IExec->AbortIO ( request );
				}

				IExec->WaitIO ( request );
				audio_pending[channel][slot] = FALSE;
			}
		}

		if ( audio_device_open[channel] )
		{
			IExec->CloseDevice ( (struct IORequest *)audio_requests[channel][0] );
			audio_device_open[channel] = FALSE;
		}

		audio_requests[channel][0] = NULL;
		audio_requests[channel][1] = NULL;

		if ( audio_port[channel] )
		{
			IExec->FreeSysObject ( ASOT_PORT, audio_port[channel] );
			audio_port[channel] = NULL;
		}
	}

	if ( audiodata )
	{
		IExec->FreeVec ( audiodata );
		audiodata = NULL;
	}

	if ( audio_memory_pool )
	{
		IExec->FreeSysObject ( ASOT_MEMPOOL, audio_memory_pool );
		audio_memory_pool = NULL;
	}
}

void
handle8svxerror ( int res )
{
	switch ( res )
	{
		case 0:
			doerror ( -1 );
			break;
		case -2:
			doerror ( ERROR_NO_FREE_STORE );
			break;
		case -3:
		case -4:
			dostatustext ( globstring[STR_ERROR_IN_IFF] );
			break;
		case -6:
			dostatustext ( globstring[STR_CANT_ALLOCATE_AUDIO] );
			break;
	}
}

void
dosound ( int type )
{
	if ( type )
	{
		struct IOAudio audio;

		static U8	   achannels[8] = { 1 + 2, 1 + 4, 2 + 8, 4 + 8, 1, 2, 4, 8 };
		int			   a;

		if ( OpenAHI () )
		{
			if ( ( actrl = IAHI->AHI_AllocAudio ( AHIA_AudioID, AHI_DEFAULT_ID, AHIA_MixFreq, AHI_DEFAULT_FREQ, AHIA_Channels, 1,
												  AHIA_Sounds, 1, TAG_DONE ) ) )
			{
				struct AHISampleInfo sample = { AHIST_M8S, beepwave, 16 };

				if ( IAHI->AHI_LoadSound ( 0, AHIST_SAMPLE, &sample, actrl ) == AHIE_OK )
				{
					IAHI->AHI_ControlAudio ( actrl, AHIC_Play, TRUE, TAG_END );

					for ( a = 0; a < 11; a++ )
					{
						IAHI->AHI_Play ( actrl, AHIP_BeginChannel, 0, AHIP_Freq, ( a % 2 ) ? 6000 : 9000, AHIP_Vol, 0x10000L,
										 AHIP_Pan, 0x8000L, AHIP_Sound, 0, AHIP_EndChannel, NULL, TAG_END );
						IDOS->Delay ( 6 );
					}

					IAHI->AHI_ControlAudio ( actrl, AHIC_Play, FALSE, TAG_DONE );

					CloseAHI ();

					return;
				}
				else
				{
					CloseAHI ();
				}
			}
			else
			{
				CloseAHI ();
			}
		}
		else
		{
			CloseAHI ();
		}
		memset ( &audio, 0, sizeof ( audio ) );
		audio.ioa_Request.io_Message.mn_ReplyPort	= general_port;
		audio.ioa_Request.io_Message.mn_Length		= sizeof ( audio );
		audio.ioa_Request.io_Message.mn_Node.ln_Pri = 90;
		audio.ioa_Data								= achannels;
		audio.ioa_Length							= sizeof ( achannels );
		if ( IExec->OpenDevice ( "audio.device", 0, (struct IORequest *)&audio, 0 ) == 0 )
		{
			audio.ioa_Request.io_Command = CMD_WRITE;
			audio.ioa_Request.io_Flags	 = ADIOF_PERVOL;
			audio.ioa_Volume			 = 64;
			audio.ioa_Data				 = (U8 *)beepwave;
			audio.ioa_Length			 = 16;
			audio.ioa_Cycles			 = 60;

			for ( a = 0; a < 11; a++ )
			{
				audio.ioa_Period = ( a % 2 ) ? 600 : 400;
				IExec->BeginIO ( (struct IORequest *)&audio );
				IExec->WaitIO ( (struct IORequest *)&audio );
			}

			IExec->CloseDevice ( (struct IORequest *)&audio );
		}
		else
		{
			dostatustext ( globstring[STR_CANT_ALLOCATE_AUDIO] );
		}
	}
	else
	{
		IIntuition->DisplayBeep ( NULL );
	}
}

static char codetodelta[16] = { -34, -21, -13, -8, -5, -3, -2, -1, 0, 1, 2, 3, 5, 8, 13, 21 };

char
DUnpack ( STR source, int n, STR dest, char x )
{
	unsigned char d;
	int			  lim;
	int			  i;

	lim = n << 1;
	for ( i = 0; i < lim; ++i )
	{
		d = source[i >> 1];

		if ( i & 1 )
		{
			d &= 0xf;
		}
		else
		{
			d >>= 4;
		}

		x += codetodelta[d];
		dest[i] = x;
	}
	return ( x );
}
