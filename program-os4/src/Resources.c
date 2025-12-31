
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

#include "DOpus4.h"

// --
// Global Pointers

struct Library *				ApplicationBase		= NULL;
struct Library *				AmigaGuideBase		= NULL;
struct Library *				CxBase				= NULL;
struct Library *				GadToolsBase		= NULL;
struct Library *				LayersBase			= NULL;
struct Library * 				PopupMenuBase		= NULL;
struct Library *				RexxSysBase			= NULL;
struct Library *				XadMasterBase		= NULL;
struct Library *				IntuitionBase		= NULL;
struct Library *				GfxBase				= NULL;
struct Library *				AslBase				= NULL;
struct Library *				DataTypesBase		= NULL;
struct Library *				WorkbenchBase		= NULL;
struct Library *				DiskfontBase		= NULL;
struct Library *				IconBase			= NULL;
struct Library *				LayoutBase			= NULL;
struct Library *				LocaleBase			= NULL;
struct Library *				WindowBase			= NULL;
struct Library *				BitMapBase			= NULL;
struct Library *				ButtonBase			= NULL;
struct Library *				VirtualBase			= NULL;
struct Library *				SpaceBase			= NULL;
struct Library *				FuelGaugeBase		= NULL;
struct Library *				RequesterBase		= NULL;
struct Library *				DOpusBase			= NULL;

// --

Class *							ButtonClass			= NULL;
// Class *						ChooserClass		= NULL;
// Class *						LabelClass			= NULL;
Class *							LayoutClass			= NULL;
// Class *						SliderClass			= NULL;
Class *							SpaceClass			= NULL;
Class *							VirtualClass		= NULL;
Class *							FuelGaugeClass		= NULL;
Class *							BitMapClass			= NULL;
Class *							WindowClass			= NULL;
Class *							RequesterClass		= NULL;

// --

struct ApplicationIFace *		IApplication 		= NULL;
struct AmigaGuideIFace *		IAmigaGuide 		= NULL;
struct CommoditiesIFace *		ICommodities 		= NULL;
struct GadToolsIFace *			IGadTools			= NULL;
struct LayersIFace *			ILayers				= NULL;
struct PopupMenuIFace *			IPopupMenu			= NULL;
struct RexxSysIFace *			IRexxSys			= NULL;
struct XadMasterIFace *			IXadMaster			= NULL;
struct IntuitionIFace *			IIntuition			= NULL;
struct GraphicsIFace *			IGraphics			= NULL;
struct AslIFace *				IAsl				= NULL;
struct DataTypesIFace *			IDataTypes			= NULL;
struct WorkbenchIFace *			IWorkbench			= NULL;
struct DiskfontIFace *			IDiskfont			= NULL;
struct IconIFace *				IIcon				= NULL;
struct LayoutIFace *			ILayout				= NULL;
struct LocaleIFace *			ILocale				= NULL;
struct WindowIFace *			IWindow				= NULL;
struct BitMapIFace *			IBitMap				= NULL;
struct ButtonIFace *			IButton				= NULL;
struct VirtualIFace *			IVirtual			= NULL;
struct SpaceIFace *				ISpace				= NULL;
struct RequesterIFace *			IRequester			= NULL;
struct FuelGaugeIFace *			IFuelGauge			= NULL;
struct DOpusIFace *				IDOpus				= NULL;

// -- 

enum OpenType
{
	OT_End,
	OT_Class,
	OT_Library,
	OT_Interface,
	OT_Last
};

struct OpenStruct
{
	enum OpenType		os_Type;
	STR					os_STR;
	U32					os_VAL;
	U32					os_FLAGS;
	PTR					os_PTR1;
	PTR					os_PTR2;
};

#define OS_LIB_NAME		os_STR
#define OS_LIB_VERS		os_VAL
#define OS_LIB_BASE		os_PTR1

#define OS_IFC_NAME		os_STR
#define OS_IFC_VERS		os_VAL
#define OS_IFC_BASE		os_PTR1
#define OS_IFC_IFC		os_PTR2

#define OS_CLS_NAME		os_STR
#define OS_CLS_VERS		os_VAL
#define OS_CLS_BASE		os_PTR1
#define OS_CLS_CLS		os_PTR2

// Flags
//  0 = Needed (default)
//  1 = Try to open (not mandatory)
//  2 = Skip (only close)

// --

// rwo -- hmm I have only dopus.lib v22 installed
#undef LIB_VER
#define LIB_VER 22

static struct OpenStruct OpenList[] =
{
	// -- Need Intuition for Classes
	{ OT_Library,		"intuition.library",		0,	0,		& IntuitionBase,	NULL },
	{ OT_Interface,		"main",						1,	0,		& IntuitionBase,	& IIntuition },

	// -- Libraries
	{ OT_Library,		"application.library",		0,	1,		& ApplicationBase,	NULL },
	{ OT_Library,		"amigaguide.library",		0,	0,		& AmigaGuideBase,	NULL },
	{ OT_Library,		"commodities.library",		0,	1,		& CxBase,			NULL },
	{ OT_Library,		"gadtools.library",			0,	0,		& GadToolsBase,		NULL },
	{ OT_Library,		"layers.library",			0,	0,		& LayersBase,		NULL },
	{ OT_Library,		"popupmenu.library",		0,	0,		& PopupMenuBase,	NULL },
	{ OT_Library,		"rexxsyslib.library",		0,	0,		& RexxSysBase,		NULL },
	{ OT_Library,		"xadmaster.library",		0,	0,		& XadMasterBase,	NULL },
	{ OT_Library,		"graphics.library",			0,	0,		& GfxBase,			NULL },
	{ OT_Library,		"asl.library",				0,	0,		& AslBase,			NULL },
	{ OT_Library,		"datatypes.library",		0,	0,		& DataTypesBase,	NULL },
	{ OT_Library,		"workbench.library",		0,	0,		& WorkbenchBase,	NULL },
	{ OT_Library,		"diskfont.library",			0,	0,		& DiskfontBase,		NULL },
	{ OT_Library,		"icon.library",				0,	0,		& IconBase,			NULL },
	{ OT_Library,		"locale.library",			0,	0,		& LocaleBase,		NULL },
	{ OT_Library,		"dopus.library",	LIB_VER,	0,		& DOpusBase,		NULL },

	// -- Note: Intuition must be opened before OT classes
	{ OT_Class,			"gadgets/button.gadget",	0,	0,		& ButtonBase,		& ButtonClass },
	{ OT_Class,			"gadgets/layout.gadget",	0,	0,		& LayoutBase,		& LayoutClass },
	{ OT_Class,			"gadgets/space.gadget",		0,	0,		& SpaceBase,		& SpaceClass },
	{ OT_Class,			"gadgets/virtual.gadget",	0,	0,		& VirtualBase,		& VirtualClass },
	{ OT_Class,			"gadgets/fuelgauge.gadget",	0,	0,		& FuelGaugeBase,	& FuelGaugeClass },
	{ OT_Class,			"images/bitmap.image",		0,	0,		& BitMapBase,		& BitMapClass },
	{ OT_Class,			"requester.class",			0,	0,		& RequesterBase,	& RequesterClass },
	{ OT_Class,			"window.class",				0,	0,		& WindowBase,		& WindowClass },

	// -- Interfaces
	{ OT_Interface,		"application",				2,	1,		& ApplicationBase,	& IApplication },
//	{ OT_Interface,		"prefsobjects",				2,	0,		& ApplicationBase,	& IPrefsObjects },
	{ OT_Interface,		"main",						1,	0,		& AmigaGuideBase,	& IAmigaGuide },
	{ OT_Interface,		"main",						1,	1,		& CxBase,			& ICommodities },
	{ OT_Interface,		"main",						1,	0,		& GadToolsBase,		& IGadTools },
	{ OT_Interface,		"main",						1,	0,		& LayersBase,		& ILayers },
	{ OT_Interface,		"main",						1,	0,		& PopupMenuBase,	& IPopupMenu },
	{ OT_Interface,		"main",						1,	0,		& RexxSysBase,		& IRexxSys },
	{ OT_Interface,		"main",						1,	0,		& XadMasterBase,	& IXadMaster },
	{ OT_Interface,		"main",						1,	0,		& GfxBase,			& IGraphics },
	{ OT_Interface,		"main",						1,	0,		& AslBase,			& IAsl },
	{ OT_Interface,		"main",						1,	0,		& DataTypesBase,	& IDataTypes },
	{ OT_Interface,		"main",						1,	0,		& WorkbenchBase,	& IWorkbench },
	{ OT_Interface,		"main",						1,	0,		& DiskfontBase,		& IDiskfont },
	{ OT_Interface,		"main",						1,	0,		& IconBase,			& IIcon },
	{ OT_Interface,		"main",						1,	0,		& LayoutBase,		& ILayout },
	{ OT_Interface,		"main",						1,	0,		& LocaleBase,		& ILocale },
	{ OT_Interface,		"main",						1,	0,		& WindowBase,		& IWindow },
	{ OT_Interface,		"main",						1,	0,		& BitMapBase,		& IBitMap },
	{ OT_Interface,		"main",						1,	0,		& ButtonBase,		& IButton },
	{ OT_Interface,		"main",						1,	0,		& VirtualBase,		& IVirtual },
	{ OT_Interface,		"main",						1,	0,		& SpaceBase,		& ISpace },
	{ OT_Interface,		"main",						1,	0,		& RequesterBase,	& IRequester },
	{ OT_Interface,		"main",						1,	0,		& FuelGaugeBase,	& IFuelGauge },
	{ OT_Interface,		"main",						1,	0,		& DOpusBase,		& IDOpus },
	{ OT_End,			NULL,						0,	0,		NULL,				NULL },
};

// --

S32 myOpenResources( void )
{
S32 retval;
S32 pos;
PTR ptr;

	retval = FALSE;

	for( pos=0 ; TRUE ; pos++ )
	{
		if ( OpenList[pos].os_Type == OT_End )
		{
			break;
		}

		if ( OpenList[pos].os_FLAGS & 2 )
		{
			// Don't Open
			continue;
		}

		switch( OpenList[pos].os_Type )
		{
			case OT_Library:
			{
				PTR *base = OpenList[pos].OS_LIB_BASE;

				if ( ! base )
				{
					goto bailout;
				}

				if ( *base == NULL )
				{
					STR name = OpenList[pos].OS_LIB_NAME;
					U32 vers = OpenList[pos].OS_LIB_VERS;

					ptr = IExec->OpenLibrary( name, vers );

					if ( ! ptr )
					{
						if ( ! ( OpenList[pos].os_FLAGS & 1 ))
						{
							printf( "Error opening library '%s' v%" PRIu32 " ( Entry #%" PRId32 " )\n", name, vers, pos );
							goto bailout;
						}
					}
					else
					{
						*base = ptr;
					}
				}
				break;
			}

			case OT_Interface:
			{
				PTR *ifc_storage = OpenList[pos].OS_IFC_IFC;

				if ( ! ifc_storage )
				{
					goto bailout;
				}

				if ( *ifc_storage == NULL )
				{
					PTR *	ifc_base  = OpenList[pos].OS_IFC_BASE;
					STR 	ifc_name  = OpenList[pos].OS_IFC_NAME;
					U32 	ifc_vers  = OpenList[pos].OS_IFC_VERS;
					STR		ifc_owner = "<unknown>";

					if (( ifc_base ) && ( *ifc_base ))
					{
						ptr = IExec->GetInterface( *ifc_base, ifc_name, ifc_vers, NULL );
					}
					else
					{
						ptr = NULL;
					}

					if ( ! ptr )
					{
						if ( ! ( OpenList[pos].os_FLAGS & 1 ))
						{
							for ( S32 i=pos-1 ; i >= 0 ; i-- )
							{
								if (( OpenList[i].os_Type == OT_Library )
								||	( OpenList[i].os_Type == OT_Class ))
								{
									if ( OpenList[i].os_PTR1 == ifc_base )
									{
										ifc_owner = OpenList[i].os_STR;
										break;
									}
								}
							}

							printf( "Error obtaining '%s' interface v%" PRIu32 " for '%s' ( Entry #%" PRId32 " )\n", ifc_name, ifc_vers, ifc_owner, pos );
							goto bailout;
						}
					}
					else
					{
						*ifc_storage = ptr;
					}
				}
				break;
			}

			case OT_Class:
			{
				PTR *base = OpenList[pos].OS_CLS_BASE;

				if ( ! base )
				{
					goto bailout;
				}

				if ( *base == NULL )
				{
					// Make sure you have opened Intuition first
					if ( ! IIntuition )
					{
						goto bailout;
					}

					struct IClass **cls = OpenList[pos].OS_CLS_CLS;
					STR name = OpenList[pos].OS_CLS_NAME;
					U32 vers = OpenList[pos].OS_CLS_VERS;

					ptr = IIntuition->OpenClass( name, vers, cls );

					if ( ! ptr )
					{
						if ( ! ( OpenList[pos].os_FLAGS & 1 ))
						{
							printf( "Error opening class '%s' v%" PRIu32 " ( Entry #%" PRId32 " )\n", name, vers, pos );
							goto bailout;
						}
					}
					else
					{
						*base = ptr;
					}
				}
				break;
			}

			default:
			{
				goto bailout;
			}
		}
	}

	retval = TRUE;

bailout:

	return( retval );
}

// --

void myCloseResources( void )
{
S32 pos;

	// -- Find End of List
	for( pos=0 ; TRUE ; pos++ )
	{
		if ( OpenList[pos].os_Type == OT_End )
		{
			break;
		}
	}

	// -- Walk back
	while( pos > 0 )
	{
		pos--;

		switch( OpenList[pos].os_Type )
		{
			case OT_Library:
			{
				PTR *base = OpenList[pos].OS_LIB_BASE;

				if ( *base )
				{
					IExec->CloseLibrary( *base );
					*base = NULL;
				}
				break;
			}

			case OT_Interface:
			{
				PTR *ifc = OpenList[pos].OS_IFC_IFC;

				if ( *ifc )
				{
					IExec->DropInterface( *ifc );
					*ifc = NULL;
				}
				break;
			}

			case OT_Class:
			{
				struct IClass **cls = OpenList[pos].OS_CLS_CLS;
				PTR *base = OpenList[pos].OS_CLS_BASE;

				if ( *base )
				{
					IIntuition->CloseClass( (PTR) *base );
					*base = NULL;
					*cls = NULL;
				}
				break;
			}

			default:
			{
				break;
			}
		}
	}
}

// --
