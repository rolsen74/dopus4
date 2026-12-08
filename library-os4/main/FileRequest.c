/*
 *  $VER: FileRequest.c $Revision$ (01-Feb-2006)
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

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dos.h>
#include <proto/asl.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <graphics/gfxbase.h>
#include <libraries/dopus.h>
#include <libraries/asl.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
//#include <dopus/filereq.h>
#include <stdarg.h>

#include "extras.h"

/****** dopus/main/FileRequest ******************************************
*
*   NAME
*      FileRequest -- Description
*
*   SYNOPSIS
*      int FileRequest(struct DOpusFileReq * freq);
*
*   FUNCTION
*
*   INPUTS
*       freq - 
*
*   RESULT
*       The result ...
*
*   EXAMPLE
*
*   NOTES
*
*   BUGS
*
*   SEE ALSO
*
*****************************************************************************
*
*/

static int collect_request_files(struct DOpusIFace *Self, struct DOpusFileReq *freq, struct FileRequester *request)
{
	struct DOpusRemember *key;

	char path[PATHBUF_SIZE];
	const char *name;
	BOOL full_paths;
	char **files;
	ULONG count;
	ULONG i;

	if ( ( request->fr_NumArgs < 0 ) ||
	     ( (ULONG)request->fr_NumArgs >= UINT32_MAX / sizeof(*files) - 1 ) ||
	     ( ( request->fr_NumArgs ) && ( ! request->fr_ArgList ) ) )
	{
		return( 0 );
	}

	count = request->fr_NumArgs;

	if ( ! count )
	{
		if ( ( ! request->fr_File ) || ( ! request->fr_File[0] ) )
		{
			return( 0 );
		}

		count = 1;
	}

	key = NULL;
	full_paths = (freq->flags & DFRF_MULTIPATH) != 0;
	files = Self->LAllocRemember(&key, (count + 1) * sizeof(*files), MEMF_CLEAR);

	if ( ! files )
	{
		goto failed;
	}

	for ( i = 0; i < count; ++i )
	{
		name = request->fr_NumArgs ? request->fr_ArgList[i].wa_Name : request->fr_File;

		if ( ( ! name ) || ( ! name[0] ) )
		{
			goto failed;
		}

		if ( full_paths )
		{
			if ( ( request->fr_NumArgs ) && ( request->fr_ArgList[i].wa_Lock ) )
			{
				if ( ! IDOS->NameFromLock(request->fr_ArgList[i].wa_Lock, path, sizeof(path)) )
				{
					goto failed;
				}
			}
			else if ( strlcpy(path, request->fr_Drawer ? request->fr_Drawer : "", sizeof(path)) >= sizeof(path) )
			{
				goto failed;
			}

			if ( ! IDOS->AddPart(path, name, sizeof(path)) )
			{
				goto failed;
			}

			name = path;
		}

		files[i] = Self->LAllocRemember(&key, strlen(name) + 1, MEMF_CLEAR);

		if ( ! files[i] )
		{
			goto failed;
		}

		strcpy(files[i], name);
	}

	Self->LFreeRemember(&freq->filearraykey);
	freq->filearraykey = key;
	freq->filearray = files;

	return( 1 );

failed:
	Self->LFreeRemember(&key);

	return( 0 );
}

int _DOpus_FileRequest(struct DOpusIFace *Self, struct DOpusFileReq *freq)
{
	struct FileRequester *file_request;
	struct FontRequester *font_request;
	struct TagItem tags[9];
	struct Library *base;
	struct AslIFace *asl;

	char file[FILEBUF_SIZE];
	char font_name[40];
	BOOL drawers_only;
	char drawer[256];
	int32 font_size;
	size_t length;
	APTR request;
	char *part;
	BOOL multi;
	int result;
	BOOL font;
	int count;

	if ( ! freq )
	{
		return( 0 );
	}

	base = IExec->OpenLibrary("asl.library", 50L);

	if ( ! base )
	{
		return( 0 );
	}

	asl = (struct AslIFace *)IExec->GetInterface(base, "main", 1, NULL);

	if ( ! asl )
	{
		IExec->CloseLibrary(base);

		return( 0 );
	}

	result = 0;
	count = 0;
	font = (freq->flags & DFRF_FONT) != 0;
	drawers_only = (freq->flags & DFRF_DIRREQ) != 0;
	multi = ( ( ! font ) && ( ! drawers_only ) && ( freq->flags & DFRF_MULTI ) );
	strlcpy(drawer, freq->dirbuf ? freq->dirbuf : "", sizeof(drawer));
	strlcpy(file, freq->filebuf ? freq->filebuf : "", sizeof(file));

	if ( ( ! font ) && ( drawer[0] ) && ( Self->CheckExist(drawer, NULL) < 0 ) )
	{
		part = (STRPTR)IDOS->FilePart(drawer);

		if ( part )
		{
			strlcpy(file, part, sizeof(file));
			*part = 0;
		}
	}

	if ( freq->title )
	{
		tags[count++] = (struct TagItem){ font ? ASLFO_TitleText : ASLFR_TitleText, (uint32)freq->title };
	}

	tags[count++] = (struct TagItem){font ? ASLFO_Window : ASLFR_Window,
		(uint32)(freq->window ? freq->window : ((struct IntuitionBase *)IIntuition->Data.LibBase)->ActiveWindow) };

	if ( font )
	{
		length = strlen(drawer);

		if ( ( length > 0 ) && ( drawer[length - 1] == '/' ) )
		{
			drawer[length - 1] = 0;
		}

		part = (STRPTR)IDOS->FilePart(drawer);
		strlcpy(font_name, part ? part : "", sizeof(font_name));
		tags[count++] = (struct TagItem){ ASLFO_InitialName, (uint32)font_name };

		if ( ( IDOS->StrToLong(file, &font_size) > 0 ) && ( font_size > 0 ) )
		{
			tags[count++] = (struct TagItem){ ASLFO_InitialSize, (uint32)font_size };
		}
	}
	else
	{
		tags[count++] = (struct TagItem){ ASLFR_DrawersOnly, drawers_only };
		tags[count++] = (struct TagItem){ ASLFR_DoSaveMode, (freq->flags & DFRF_SAVE) != 0 };
		tags[count++] = (struct TagItem){ ASLFR_DoMultiSelect, multi };

		if ( ! drawers_only )
		{
			tags[count++] = (struct TagItem){ ASLFR_InitialFile, (uint32)file };
		}

		if ( freq->dirbuf )
		{
			tags[count++] = (struct TagItem){ ASLFR_InitialDrawer, (uint32)drawer };
		}
	}

	tags[count] = (struct TagItem){ TAG_END, 0 };
	request = asl->AllocAslRequest(font ? ASL_FontRequest : ASL_FileRequest, tags);

	if ( request )
	{
		if ( asl->AslRequest(request, NULL) )
		{
			result = 1;

			if ( font )
			{
				font_request = request;

				if ( freq->dirbuf )
				{
					snprintf(freq->dirbuf, sizeof(drawer), "FONTS:%s/", font_request->fo_Attr.ta_Name);
				}

				if ( freq->filebuf )
				{
					snprintf(freq->filebuf, FILEBUF_SIZE, "%d", font_request->fo_Attr.ta_YSize);
				}
			}
			else
			{
				file_request = request;

				if ( multi )
				{
					result = collect_request_files(Self, freq, file_request);
				}

				if ( result )
				{
					if ( freq->dirbuf )
					{
						strlcpy(freq->dirbuf, file_request->fr_Drawer, sizeof(drawer));
					}

					if ( ( freq->filebuf ) && ( ! drawers_only ) )
					{
						strlcpy(freq->filebuf, file_request->fr_File, FILEBUF_SIZE);
					}
				}
			}
		}

		asl->FreeAslRequest(request);
	}

	IExec->DropInterface((struct Interface *)asl);
	IExec->CloseLibrary(base);

	return( result );
}
