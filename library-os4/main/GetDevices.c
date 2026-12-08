/*
 *  $VER: GetDevices.c $Revision$ (01-Feb-2006)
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
#include <proto/dos.h>
#include <proto/utility.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>
#include <string.h>

#include "extras.h"

/****** dopus/main/GetDevices ******************************************
*
*   NAME
*      GetDevices -- Description
*
*   SYNOPSIS
*      int GetDevices(struct ConfigStuff * cstuff);
*
*   FUNCTION
*
*   INPUTS
*       cstuff - 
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

static int collect_devices(char **paths, int *count, ULONG flags)
{
	struct DosList *dl;

	char pathname[256];
	int result;

	dl = IDOS->LockDosList(flags | LDF_READ);

	if ( ! dl )
	{
		return( 0 );
	}

	result = 1;

	while ( ( *count < DRIVECOUNT ) && ( dl = IDOS->NextDosEntry(dl, flags) ) )
	{
		if ( ( flags == LDF_DEVICES ) && ( ( dl->dol_Type != DLT_DEVICE ) || ( ! dl->dol_Port ) ) )
		{
			continue;
		}

		pathname[0] = 0;
		IDOS->CopyStringBSTRToC(dl->dol_Name, pathname, sizeof(pathname));
		pathname[sizeof(pathname) - 1] = 0;

		if ( ( ! pathname[0] ) || ( strlcat(pathname, ":", sizeof(pathname)) >= sizeof(pathname) ) )
		{
			continue;
		}

		paths[*count] = getstringcopy(pathname);

		if ( ! paths[*count] )
		{
			result = 0;
			break;
		}

		++*count;
	}

	IDOS->UnLockDosList(flags | LDF_READ);

	return( result );
}

static void sort_devices(struct dopusfunction *drives, int count)
{
	int gap;
	int i;
	int j;

	for ( gap = count / 2; gap > 0; gap /= 2 )
	{
		for ( i = gap; i < count; ++i )
		{
			for ( j = i - gap; j >= 0; j -= gap )
			{
				if ( IUtility->Stricmp(drives[j].name, drives[j + gap].name) <= 0 )
				{
					break;
				}

				SwapMem((char *)&drives[j], (char *)&drives[j + gap], sizeof(*drives));
			}
		}
	}
}

int _DOpus_GetDevices(struct DOpusIFace *Self, struct ConfigStuff *cstuff)
{
	struct dopusfunction *drives;

	char *paths[DRIVECOUNT];
	int devices;
	int count;
	int i;

	if ( ( ! cstuff ) || ( ! cstuff->config ) )
	{
		return( 0 );
	}

	memset(paths, 0, sizeof(paths));
	count = 0;
	drives = cstuff->config->drive;

	if ( ! collect_devices(paths, &count, LDF_DEVICES) )
	{
		goto failed;
	}

	devices = count;

	if ( ( count < DRIVECOUNT ) && ( ! collect_devices(paths, &count, LDF_ASSIGNS) ) )
	{
		goto failed;
	}

	for ( i = 0; i < DRIVECOUNT; ++i )
	{
		freestring(drives[i].function);
		drives[i].function = paths[i];
		strlcpy(drives[i].name, paths[i] ? paths[i] : "", sizeof(drives[i].name));
	}

	sort_devices(drives, devices);
	sort_devices(drives + devices, count - devices);

	return( 1 );

failed:
	for ( i = 0; i < count; ++i )
	{
		freestring(paths[i]);
	}

	return( 0 );
}
