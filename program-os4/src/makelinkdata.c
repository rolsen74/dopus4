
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

enum
{
	MAKELINK_CANCEL,
	MAKELINK_OKAY,
	MAKELINK_NAME,
	MAKELINK_DESTNAME,
	MAKELINK_DESTSELECT,
	MAKELINK_TYPE
};

static struct RequesterBase makelink_req = {
	.rb_width	   = 46,
	.rb_height	   = 7,
	.rb_widthfine  = 48,
	.rb_heightfine = 27,
	.rb_leftoffset = 8,
	.rb_topoffset  = 6,
	.rb_idcmpflags = IDCMP_MOUSEBUTTONS | IDCMP_GADGETUP,
};

static struct TagItem makelink_type_gadget[] = { { RO_Type, OBJECT_GADGET },
												 { RO_GadgetType, GADGET_CYCLE },
												 { RO_GadgetID, MAKELINK_TYPE },
												 { RO_Top, 1 },
												 { RO_TopFine, 2 },
												 { RO_Width, 8 },
												 { RO_WidthFine, 24 },
												 { RO_Height, 1 },
												 { RO_HeightFine, 6 },
												 { RO_HighRecess, TRUE },
												 { TAG_END, 0 } };

static struct TagItem makelink_name_gadget[] = { { RO_Type, OBJECT_GADGET },
												 { RO_GadgetType, GADGET_STRING },
												 { RO_GadgetID, MAKELINK_NAME },
												 { RO_Top, 1 },
												 { RO_TopFine, 4 },
												 { RO_Height, 1 },
												 { RO_HeightFine, 2 },
												 { RO_Left, 8 },
												 { RO_LeftFine, 28 },
												 { RO_Width, 38 },
												 { RO_StringBuf, 0 },
												 { RO_StringLen, FILEBUF_SIZE }, // Must be less than PATHBUF_SIZE.
												 { RO_StringUndo, (U32)str_undobuffer },
												 { TAG_END, 0 } };

static struct TagItem makelink_destname_gadget[] = { { RO_Type, OBJECT_GADGET },
													 { RO_GadgetType, GADGET_STRING },
													 { RO_GadgetID, MAKELINK_DESTNAME },
													 { RO_Top, 4 },
													 { RO_TopFine, 8 },
													 { RO_Height, 1 },
													 { RO_HeightFine, 2 },
													 //	{ RO_Left,8 },
													 { RO_LeftFine, 4 },
													 { RO_Width, 46 },
													 { RO_WidthFine, 2 },
													 { RO_StringBuf, 0 },
													 { RO_StringLen, PATHBUF_SIZE - 1 },
													 { RO_StringUndo, (U32)str_undobuffer },
													 { TAG_END, 0 } };

static struct TagItem makelink_glass_gadget[] = { { RO_Type, OBJECT_GADGET },
												  { RO_GadgetType, GADGET_TINYGLASS },
												  { RO_GadgetID, MAKELINK_DESTSELECT },
												  { RO_Top, 4 },
												  { RO_TopFine, 6 },
												  { RO_Left, 47 },
												  { RO_LeftFine, 2 },
												  //	{ RO_Width,2 },
												  { RO_WidthFine, 24 },
												  { RO_Height, 1 },
												  { RO_HeightFine, 6 },
												  { RO_HighRecess, TRUE },
												  { TAG_END, 0 } };

static struct TagItem makelink_okay_gadget[] = { { RO_Type, OBJECT_GADGET },
												 { RO_GadgetType, GADGET_BOOLEAN },
												 { RO_GadgetID, MAKELINK_OKAY },
												 { RO_Top, 6 },
												 { RO_TopFine, 11 },
												 { RO_Height, 1 },
												 { RO_HeightFine, 6 },
												 { RO_Width, 10 },
												 { RO_TextNum, STR_OKAY },
												 { RO_TextPos, TEXTPOS_CENTER },
												 { RO_HighRecess, TRUE },
												 { TAG_END, 0 } };

static struct TagItem makelink_cancel_gadget[] = { { RO_Type, OBJECT_GADGET },
												   { RO_GadgetType, GADGET_BOOLEAN },
												   { RO_GadgetID, MAKELINK_CANCEL },
												   { RO_Top, 6 },
												   { RO_TopFine, 11 },
												   { RO_Height, 1 },
												   { RO_HeightFine, 6 },
												   { RO_Width, 10 },
												   { RO_Left, 36 },
												   { RO_LeftFine, 32 },
												   { RO_TextNum, STR_CANCEL },
												   { RO_TextPos, TEXTPOS_CENTER },
												   { RO_HighRecess, TRUE },
												   { TAG_END, 0 } };

static struct TagItem makelink_type_text[] = { { RO_Type, OBJECT_BORDER },
											   { RO_BorderType, BORDER_NONE },
											   { RO_Width, 8 },
											   { RO_WidthFine, 24 },
											   { RO_TopFine, -1 },
											   { RO_Height, 1 },
											   { RO_TextNum, STR_MAKELINK_TYPE },
											   { RO_TextPos, TEXTPOS_CENTER },
											   { TAG_END, 0 } };

static struct TagItem makelink_name_text[] = { { RO_Type, OBJECT_BORDER },
											   { RO_BorderType, BORDER_NONE },
											   { RO_Left, 8 },
											   { RO_LeftFine, 28 },
											   { RO_Width, 38 },
											   { RO_TopFine, -1 },
											   { RO_Height, 1 },
											   { RO_TextNum, STR_MAKELINK_NAME },
											   { RO_TextPos, TEXTPOS_CENTER },
											   { TAG_END, 0 } };

static struct TagItem makelink_dest_text[] = { { RO_Type, OBJECT_BORDER },
											   { RO_BorderType, BORDER_NONE },
											   { RO_Width, 46 },
											   { RO_WidthFine, 26 },
											   { RO_Top, 3 },
											   { RO_TopFine, 3 },
											   { RO_Height, 1 },
											   { RO_TextNum, STR_MAKELINK_DESTINATION },
											   { RO_TextPos, TEXTPOS_CENTER },
											   { TAG_END, 0 } };

static struct TagItem * makelink_gadgets[] = { makelink_name_gadget,
											   makelink_type_gadget,
											   makelink_destname_gadget,
											   makelink_glass_gadget,
											   makelink_okay_gadget,
											   makelink_cancel_gadget,
											   NULL };

int
getmakelinkdata ( char * namebuf, char * destbuf, int * type )
{
	struct Gadget *makelink_destname_gad;
	struct Gadget *makelink_type_gad;
	struct Gadget * name_gad;
	struct Window * swindow;

	char *			makelink_type_array[3] = { globstring[STR_MAKELINK_TYPE_SOFT], globstring[STR_MAKELINK_TYPE_HARD], NULL };
	char			makelink_namebuf[FILEBUF_SIZE] = { 0 };
	char			makelink_destbuf[PATHBUF_SIZE] = { 0 };
	int				makelink_type;
	U16				gadgetid;
	U32 class;

	gadgetid = 0;

	strlcpy ( makelink_namebuf, namebuf, sizeof ( makelink_namebuf ) );
	strlcpy ( makelink_destbuf, destbuf, sizeof ( makelink_destbuf ) );
	makelink_type = *type ? 1 : 0;

	fix_requester ( &makelink_req, globstring[STR_ENTER_MAKELINK_PARAMS] );

	set_reqobject ( makelink_name_gadget, RO_StringBuf, (U32)makelink_namebuf );
	set_reqobject ( makelink_destname_gadget, RO_StringBuf, (U32)makelink_destbuf );

	if ( ! ( swindow = IDOpus->OpenDORequester ( &makelink_req ) )
		 || ! ( name_gad = addreqgadgets ( &makelink_req, makelink_gadgets, 0, NULL ) )
		 || ! ( IDOpus->AddRequesterObject ( &makelink_req, makelink_type_text ) )
		 || ! ( IDOpus->AddRequesterObject ( &makelink_req, makelink_name_text ) )
		 || ! ( IDOpus->AddRequesterObject ( &makelink_req, makelink_dest_text ) ) )
	{
		IDOpus->CloseRequester ( &makelink_req );
		return ( 0 );
	}
	IDOpus->RefreshRequesterObject ( &makelink_req, NULL );

	makelink_type_gad	  = name_gad->NextGadget;
	makelink_destname_gad = makelink_type_gad->NextGadget;
	IDOpus->DoCycleGadget ( makelink_type_gad, swindow, makelink_type_array, makelink_type );

	IDOpus->ActivateStrGad ( name_gad, swindow );

	FOREVER
	{
		IExec->Wait ( 1 << swindow->UserPort->mp_SigBit );
		while ( ( IMsg = (struct IntuiMessage *)IExec->GetMsg ( swindow->UserPort ) ) )
		{
			class = IMsg->Class;
			switch ( class )
			{
				case IDCMP_GADGETUP:
					gadgetid = ( (struct Gadget *)IMsg->IAddress )->GadgetID;
					break;
			}
			IExec->ReplyMsg ( (struct Message *)IMsg );

			switch ( class )
			{
				case IDCMP_MOUSEBUTTONS:
					IDOpus->ActivateStrGad ( name_gad, swindow );
					break;

				case IDCMP_GADGETUP:
					switch ( gadgetid )
					{
						case MAKELINK_TYPE:
							if ( ++makelink_type > 1 )
							{
								makelink_type = 0;
							}

							IDOpus->DoCycleGadget ( makelink_type_gad, swindow, makelink_type_array, makelink_type );
							IDOpus->ActivateStrGad ( name_gad, swindow );
							break;
						case MAKELINK_DESTSELECT:
						{
							struct FileRequester * aslreq;

							char				   filebuf[FILEBUF_SIZE];
							char				   dirbuf[PATHBUF_SIZE];
							char				   *ptr;

							strlcpy ( dirbuf, makelink_destbuf, sizeof ( dirbuf ) );
							if ( ( ptr = (STR)IDOS->FilePart ( dirbuf ) ) > dirbuf )
							{
								strlcpy ( filebuf, ptr, sizeof ( filebuf ) );
								*ptr = 0;
							}
							else if ( IDOpus->CheckExist ( dirbuf, NULL ) < 1 )
							{
								dirbuf[0] = 0;
								strlcpy ( filebuf, makelink_destbuf, sizeof ( filebuf ) );
							}
							else
							{
								filebuf[0] = 0;
							}

							if ( ( aslreq = IAsl->AllocAslRequestTags ( ASL_FileRequest, ASLFR_Window, swindow, ASLFR_TitleText,
																		globstring[STR_FILE_REQUEST], ASLFR_InitialFile, filebuf,
																		ASLFR_InitialDrawer, dirbuf, TAG_END ) ) )
							{
								if ( IAsl->AslRequest ( aslreq, NULL ) )
								{
									if ( ( strlcpy ( dirbuf, aslreq->fr_Drawer, sizeof ( dirbuf ) ) < sizeof ( dirbuf ) )
										 && ( IDOS->AddPart ( dirbuf, aslreq->fr_File, sizeof ( dirbuf ) ) ) )
									{
										strlcpy ( makelink_destbuf, dirbuf, sizeof ( makelink_destbuf ) );
									}
									else
									{
										doerror ( ERROR_LINE_TOO_LONG );
									}
								}
								IDOpus->RefreshStrGad ( makelink_destname_gad, swindow );
								IDOpus->ActivateStrGad ( makelink_destname_gad, swindow );
								IAsl->FreeAslRequest ( aslreq );
							}
						}
						break;
						case MAKELINK_OKAY:
						{
							if ( ( strlcpy ( namebuf, str_pathbuffer[data_active_window], PATHBUF_SIZE ) >= PATHBUF_SIZE )
								 || ( ! IDOS->AddPart ( namebuf, makelink_namebuf, PATHBUF_SIZE ) ) )
							{
								doerror ( ERROR_LINE_TOO_LONG );
								break;
							}

							strlcpy ( destbuf, makelink_destbuf, PATHBUF_SIZE );
							*type = makelink_type;
							IDOpus->CloseRequester ( &makelink_req );

							return ( 1 );
						}

						case MAKELINK_CANCEL:
						{
							IDOpus->CloseRequester ( &makelink_req );

							return ( 0 );
						}
					}
					break;
			}
		}
	}
}

int
makelink ( int rexx )
{
	char name[PATHBUF_SIZE];
	char path[PATHBUF_SIZE];
	BPTR previous_lock;
	BPTR active_lock;
	BPTR target_lock;
	int	 result;
	int	 error;
	int	 mode;

	name[0] = path[0] = '\0';
	active_lock = previous_lock = target_lock = 0;
	mode = result = error = 0;

	if ( rexx )
	{
		if ( ( strlcpy ( name, rexx_args[0], sizeof ( name ) ) >= sizeof ( name ) )
			 || ( strlcpy ( path, rexx_args[1], sizeof ( path ) ) >= sizeof ( path ) ) )
		{
			doerror ( ERROR_LINE_TOO_LONG );

			return ( 0 );
		}

		mode = atoi ( rexx_args[2] ) != 0;
	}
	else
	{
		if ( ! getmakelinkdata ( name, path, &mode ) )
		{
			return ( 0 );
		}

		active_lock = IDOS->Lock ( str_pathbuffer[data_active_window], ACCESS_READ );

		if ( ! active_lock )
		{
			doerror ( -1 );

			return ( 0 );
		}

		previous_lock = IDOS->SetCurrentDir ( active_lock );
	}

	if ( ( ! name[0] ) || ( ! path[0] ) )
	{
		error = ERROR_REQUIRED_ARG_MISSING;
	}
	else
	{
		target_lock = IDOS->Lock ( path, ACCESS_READ );

		if ( target_lock )
		{
			if ( mode )
			{
				result = IDOS->MakeLink ( name, (PTR)target_lock, LINK_HARD );
			}
			else
			{
				result = IDOS->MakeLink ( name, path, LINK_SOFT );
			}
		}

		if ( ! result )
		{
			error = IDOS->IoErr ();
		}
	}

	if ( target_lock )
	{
		IDOS->UnLock ( target_lock );
	}

	if ( active_lock )
	{
		IDOS->SetCurrentDir ( previous_lock );
		IDOS->UnLock ( active_lock );
	}

	if ( result )
	{
		okay ();
	}
	else
	{
		doerror ( error );
	}

	return ( result != 0 );
}
