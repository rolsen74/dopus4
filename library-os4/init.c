/*
 *  $VER: init.c $Revision$ (01-Feb-2006)
 *
 *  This file is part of dopus.
 *
 *  (C) Copyright 2006 Hyperion Entertainment
 *      All rights reserved
 *
 * $Id$
 *
 * $Log$
 *
 *
 */


#include <exec/exec.h>
#include <proto/exec.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

/* Version Tag */
#include "dopus.library_rev.h"
STATIC CONST UBYTE __attribute__ ((used)) verstag[] = VERSTAG " OS4";

struct Interface *INewlib;
static struct Library *NewlibBase;

struct Library *SysBase;
struct ExecIFace *IExec;
struct Library *DOSBase;
struct DOSIFace *IDOS;
struct Library *IntuitionBase;
struct IntuitionIFace *IIntuition;
struct Library *GfxBase;
struct GraphicsIFace *IGraphics;
struct Library *UtilityBase;
struct UtilityIFace *IUtility;

struct DOpusBase
{
	struct Library LibNode;
	BPTR SegList;
};

/*
 * The system (and compiler) rely on a symbol named _start which marks
 * the beginning of execution of an ELF file. To prevent others from 
 * executing this library, and to keep the compiler/linker happy, we
 * define an empty _start symbol here.
 *
 * On the classic system (pre-AmigaOS4) this was usually done by
 * moveq #0,d0
 * rts
 *
 */
int32 _start(void);

int32 _start(void)
{
	/* If you feel like it, open DOS and print something to the user */
	return 100;
}


static struct Interface *open_dependency(const char *name, ULONG version, struct Library **base)
{
	*base = IExec->OpenLibrary(name, version);

	if ( ! *base )
	{
		return( NULL );
	}

	return( IExec->GetInterface(*base, "main", 1, NULL) );
}

static void close_dependency(struct Interface *interface, struct Library *base)
{
	if ( interface )
	{
		IExec->DropInterface(interface);
	}

	if ( base )
	{
		IExec->CloseLibrary(base);
	}
}

static void close_dependencies(void)
{
	close_dependency((struct Interface *)IUtility, UtilityBase);
	close_dependency((struct Interface *)IIntuition, IntuitionBase);
	close_dependency((struct Interface *)IGraphics, GfxBase);
	close_dependency((struct Interface *)IDOS, DOSBase);
	close_dependency(INewlib, NewlibBase);
}

static APTR libExpunge(struct LibraryManagerInterface *Self)
{
	struct DOpusBase *base;

	BPTR segment;

	base = (struct DOpusBase *)Self->Data.LibBase;

	if ( base->LibNode.lib_OpenCnt )
	{
		base->LibNode.lib_Flags |= LIBF_DELEXP;

		return( NULL );
	}

	segment = base->SegList;
	IExec->Remove((struct Node *)base);
	close_dependencies();
	IExec->DeleteLibrary(&base->LibNode);

	return( (APTR)segment );
}

static struct Library *libOpen(struct LibraryManagerInterface *Self, ULONG version)
{
	struct Library *base;

	base = Self->Data.LibBase;

	if ( ( version > base->lib_Version ) || ( base->lib_OpenCnt == 0xffff ) )
	{
		return( NULL );
	}

	base->lib_Flags &= ~LIBF_DELEXP;
	++base->lib_OpenCnt;

	return( base );
}

static APTR libClose(struct LibraryManagerInterface *Self)
{
	struct Library *base;

	base = Self->Data.LibBase;

	if ( ! base->lib_OpenCnt )
	{
		return( NULL );
	}

	--base->lib_OpenCnt;

	if ( ( ! base->lib_OpenCnt ) && ( base->lib_Flags & LIBF_DELEXP ) )
	{
		return( libExpunge(Self) );
	}

	return( NULL );
}

static struct Library *libInit(struct Library *library, APTR segment, struct Interface *exec)
{
	struct DOpusBase *base;

	base = (struct DOpusBase *)library;
	IExec = (struct ExecIFace *)exec;
	SysBase = exec->Data.LibBase;

	library->lib_Node.ln_Type = NT_LIBRARY;
	library->lib_Node.ln_Pri = 0;
	library->lib_Node.ln_Name = (STRPTR)"dopus.library";
	library->lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
	library->lib_Version = VERSION;
	library->lib_Revision = REVISION;
	library->lib_IdString = (APTR)VSTRING;
	base->SegList = (BPTR)segment;

	INewlib = open_dependency("newlib.library", 52, &NewlibBase);
	IDOS = (struct DOSIFace *)open_dependency("dos.library", 50, &DOSBase);
	IGraphics = (struct GraphicsIFace *)open_dependency("graphics.library", 50, &GfxBase);
	IIntuition = (struct IntuitionIFace *)open_dependency("intuition.library", 50, &IntuitionBase);
	IUtility = (struct UtilityIFace *)open_dependency("utility.library", 50, &UtilityBase);

	if ( ( ! INewlib ) || ( ! IDOS ) || ( ! IGraphics ) || ( ! IIntuition ) || ( ! IUtility ) )
	{
		close_dependencies();

		return( NULL );
	}

	return( library );
}

/* ------------------- Manager Interface ------------------------ */
/* These are generic. Replace if you need more fancy stuff */
STATIC ULONG _manager_Obtain(struct LibraryManagerInterface *Self)
{
	return( __atomic_add_fetch(&Self->Data.RefCount, 1, __ATOMIC_RELAXED) );
}

STATIC ULONG _manager_Release(struct LibraryManagerInterface * Self)
{
	ULONG count;

	count = __atomic_load_n(&Self->Data.RefCount, __ATOMIC_RELAXED);

	while ( count )
	{
		if ( __atomic_compare_exchange_n(&Self->Data.RefCount, &count, count - 1,
			FALSE, __ATOMIC_RELAXED, __ATOMIC_RELAXED) )
		{
			return( count - 1 );
		}
	}

	return( 0 );
}

/* Manager interface vectors */
STATIC CONST APTR lib_manager_vectors[] =
{
	_manager_Obtain,
	_manager_Release,
	NULL,
	NULL,
	libOpen,
	libClose,
	libExpunge,
	NULL,
	(APTR) - 1
};

/* "__library" interface tag list */
STATIC CONST struct TagItem lib_managerTags[] =
{
	{MIT_Name, (Tag) "__library"},
	{MIT_VectorTable, (Tag) lib_manager_vectors},
	{MIT_Version, 1},
	{TAG_DONE, 0}
};

/* ------------------- Library Interface(s) ------------------------ */

#include "dopus_vectors.c"

/* Uncomment this line (and see below) if your library has a 68k jump table */
/* extern APTR VecTable68K[]; */

STATIC CONST struct TagItem mainTags[] =
{
	{MIT_Name, (Tag) "main"},
	{MIT_VectorTable, (Tag) main_vectors},
	{MIT_Version, 1},
	{TAG_DONE, 0}
};

STATIC CONST CONST_APTR libInterfaces[] =
{
	lib_managerTags,
	mainTags,
	NULL
};

STATIC CONST struct TagItem libCreateTags[] =
{
	{CLT_DataSize, sizeof(struct DOpusBase)},
	{CLT_InitFunc, (Tag) libInit},
	{CLT_Interfaces, (Tag) libInterfaces},
	/* Uncomment the following line if you have a 68k jump table */
	/* { CLT_Vector68K, (Tag)VecTable68K }, */
	{TAG_DONE, 0}
};


/* ------------------- ROM Tag ------------------------ */
STATIC CONST struct Resident lib_res __attribute__ ((used)) =
{
	RTC_MATCHWORD, (struct Resident *)&lib_res,
	(APTR) (&lib_res + 1), RTF_NATIVE | RTF_AUTOINIT,	/* Add RTF_COLDSTART if you want to be resident */
	VERSION, NT_LIBRARY,					/* Make this NT_DEVICE if needed */
	0,							/* PRI, usually not needed unless you're resident */
	"dopus.library", VSTRING,
	(APTR) libCreateTags
};
