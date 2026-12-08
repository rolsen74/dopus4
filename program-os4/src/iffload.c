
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

int
LoadPic ( STR name )
{
	struct BitMapHeader * bmhd;
	struct Window *		  dtwindow;
	struct Screen *		  dtscreen;
	struct BitMap *		  bm;

	Object *			  objwin;
	Object *dtfile;
	int					  returncode;
	BOOL				  locked;

	objwin = NULL;
	dtfile = NULL;
	dtwindow = NULL;
	dtscreen = NULL;
	returncode = 0;
	locked = FALSE;
	bmhd = NULL;
	bm = NULL;

	if ( MainScreen )
	{
		dtscreen = MainScreen;
	}
	else
	{
		dtscreen = IIntuition->LockPubScreen ( NULL );
		locked	 = dtscreen != NULL;
	}

	if ( dtscreen && IDataTypes
		 && ( dtfile = IDataTypes->NewDTObject ( name, DTA_GroupID, GID_PICTURE, PDTA_Remap, TRUE, PDTA_Screen, dtscreen,
												 PDTA_DestMode, PMODE_V43, TAG_END ) ) )
	{
		IDataTypes->DoDTMethod ( dtfile, NULL, NULL, DTM_PROCLAYOUT, NULL, TRUE );
		IDataTypes->GetDTAttrs ( dtfile, PDTA_BitMapHeader, &bmhd, PDTA_DestBitMap, &bm, TAG_DONE );

		if ( bmhd && bm )
		{
			objwin = WindowObject, WA_ScreenTitle, name, WA_Borderless, TRUE, WA_Activate, TRUE, WA_Flags, WFLG_RMBTRAP,
			WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_RAWKEY | IDCMP_ACTIVEWINDOW, WA_PubScreen, dtscreen, WA_Left, 0, WA_Top,
			dtscreen->BarHeight + 1, WA_Width, dtscreen->Width, WA_Height, dtscreen->Height - ( dtscreen->BarHeight + 1 ),
			WINDOW_ParentGroup, VLayoutObject, LAYOUT_AddChild, VirtualObject, VIRTUALA_Contents, VLayoutObject, LAYOUT_AddImage,
			BitMapObject, BITMAP_BitMap, bm, BITMAP_Width, bmhd->bmh_Width, BITMAP_Height, bmhd->bmh_Height, BITMAP_Precision,
			PRECISION_EXACT, BITMAP_Screen, dtscreen, End, End, End, End, End;
		}
	}

	if ( objwin )
	{
		dtwindow = RA_OpenWindow ( objwin );

		if ( dtwindow )
		{
			returncode = WaitForMouseClick ( dtwindow );

			if ( returncode == 0 )
			{
				returncode = 1;
			}
		}

		IIntuition->DisposeObject ( objwin );
	}

	if ( dtfile )
	{
		IDataTypes->DisposeDTObject ( dtfile );
		dtfile = NULL;
	}

	if ( locked )
	{
		IIntuition->UnlockPubScreen ( NULL, dtscreen );
		dtscreen = NULL;
	}

	return ( returncode );
}

/*
long min(long a, long b)
{
	return (a < b ? a : b);
}
*/

/*
int LoadPic(char *name)
{
	int retcode = 1;
	PTR dto = NULL;
	struct Screen *dtscreen = NULL;

	if(MainScreen)
	{
		dtscreen = MainScreen;
	}
	else
	{
		dtscreen = IIntuition->LockPubScreen(NULL);
	}

	if(dtscreen)
	{

		if(DataTypesBase && IDataTypes)
		{
			if((dto = IDataTypes->NewDTObject(name, DTA_GroupID, GID_PICTURE, PDTA_Remap, TRUE, PDTA_Screen, dtscreen,
PDTA_DestMode,PMODE_V43, TAG_END)))
			{
				struct BitMapHeader *bmhd = NULL;
				struct BitMap *bm = NULL;
				S32 winw, winh, winx, winy;
				struct Window *dtwin = NULL;

				IDataTypes->DoDTMethod(dto, NULL, NULL, DTM_PROCLAYOUT, NULL, TRUE);

				IDataTypes->GetDTAttrs(dto, PDTA_BitMapHeader, &bmhd, PDTA_DestBitMap, &bm, TAG_DONE);

				winw = (dtscreen->Width < bmhd->bmh_Width) ? dtscreen->Width : bmhd->bmh_Width; //min(dtscreen->Width,
bmhd->bmh_Width); winh = (dtscreen->Height < bmhd->bmh_Height) ? dtscreen->Height : bmhd->bmh_Height; //min(dtscreen->Height,
bmhd->bmh_Height); winx = (dtscreen->Width - winw) >> 1; winy = (dtscreen->Height - winh) >> 1;

				dostatustext(name);

				if((dtwin = IIntuition->OpenWindowTags(NULL, WA_CustomScreen, dtscreen, WA_Left, winx, WA_Top, winy,
WA_InnerWidth, winw, WA_InnerHeight, winh, WA_Flags, WFLG_GIMMEZEROZERO | WFLG_ACTIVATE | WFLG_RMBTRAP, WA_IDCMP,
IDCMP_MOUSEBUTTONS | IDCMP_VANILLAKEY, TAG_END)))
				{
					IGraphics->BltBitMapRastPort(bm, 0, 0, dtwin->RPort, 0, 0, winw, winh, 0xC0);

					WaitForMouseClick(dtwin);

					IIntuition->CloseWindow(dtwin);
				}
				IDataTypes->DisposeDTObject(dto);
			}
		}
		if(dtscreen != MainScreen)
			IIntuition->UnlockPubScreen(NULL, dtscreen);
	}

	return (retcode);
}
*/

int
WaitForMouseClick ( struct Window * wind )
{
	struct IntuiMessage * msg;

	int waitbits;
	int waitfor;
	int retcode;
	U32 class;
	int ticks;
	U16 code; //, qual;

	ticks = 0;
	waitfor = 0;
	retcode = 1;

	waitbits = 1 << wind->UserPort->mp_SigBit;

	for ( ;; )
	{
		while ( ( msg = (struct IntuiMessage *)IExec->GetMsg ( wind->UserPort ) ) )
		{
			class = msg->Class;
			code  = msg->Code;
			//			qual = msg->Qualifier;
			IExec->ReplyMsg ( (struct Message *)msg );
			switch ( class )
			{

				case IDCMP_INTUITICKS:
					if ( waitfor && ( ++ticks ) >= waitfor )
					{
						retcode = 0;
					}

					break;

				case IDCMP_VANILLAKEY:
				{
					if ( code == 27 )
					{
						retcode = -1;
					}

					break;
				}

				case IDCMP_RAWKEY:
				{
					if ( code == RAWKEY_ESC )
					{
						retcode = -1;
					}

					break;
				}

				case IDCMP_ACTIVEWINDOW:
					IIntuition->ModifyIDCMP ( wind, ( wind->IDCMPFlags & ~IDCMP_ACTIVEWINDOW ) | IDCMP_INACTIVEWINDOW );
					break;

				case IDCMP_INACTIVEWINDOW:
				{
					if ( ( (struct IntuitionBase *)( IIntuition->Data.LibBase ) )->ActiveScreen != wind->WScreen )
					{
						retcode = -3;
						break;
					}
					code = SELECTDOWN;
				}

				/* fall through */
				case IDCMP_MOUSEBUTTONS:
					if ( code == IECODE_LBUTTON )
					{
						retcode = 0;
					}
					else if ( code == IECODE_RBUTTON )
					{
						retcode = -1;
					}

					break;
			}

			if ( retcode != 1 )
			{
				break;
			}
		}

		if ( retcode != 1 )
		{
			break;
		}

		IExec->Wait ( waitbits );
	}
	return ( retcode );
}
