/*
 *  $VER: SaveConfig.c $Revision$ (01-Feb-2006)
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


#include <string.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <proto/utility.h>
#include <dos/errors.h>
#include <stdio.h>

#include "extras.h"

/****** dopus/main/SaveConfig ******************************************
*
*   NAME
*      SaveConfig -- Description
*
*   SYNOPSIS
*      int SaveConfig(char * name, struct ConfigStuff * cstuff);
*
*   FUNCTION
*
*   INPUTS
*       name - 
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

static int write_config(const char *, struct ConfigStuff *);

int _DOpus_SaveConfig(struct DOpusIFace *Self, STRPTR name, struct ConfigStuff *cstuff)
{
	struct ExamineData *previous;

	size_t directory_size;
	int parent_length;
	char *directory;
	BOOL replaced;
	char *staged;
	char *backup;
	int attempt;
	LONG error;
	BPTR lock;

	(void)Self;

	if ( ( ! name ) || ( ! name[0] ) || ( ! cstuff ) || ( ! cstuff->config ) )
	{
		IDOS->SetIoErr(ERROR_REQUIRED_ARG_MISSING);

		return( 0 );
	}

	parent_length = IDOS->FilePart(name) - name;
	directory_size = parent_length + sizeof(".dopus-config-00000000");
	directory = doAllocVec(directory_size, MEMF_ANY);

	if ( ! directory )
	{
		IDOS->SetIoErr(ERROR_NO_FREE_STORE);

		return( 0 );
	}

	lock = 0;
	error = ERROR_OBJECT_EXISTS;

	for ( attempt = 0; attempt < 8; ++attempt )
	{
		snprintf(directory, directory_size, "%.*s.dopus-config-%08lx", parent_length, name,
			(unsigned long)IUtility->GetUniqueID());

		lock = IDOS->CreateDir(directory);

		if ( lock )
		{
			IDOS->UnLock(lock);
			break;
		}

		error = IDOS->IoErr();
		if ( error != ERROR_OBJECT_EXISTS )
		{
			break;
		}
	}

	if ( ! lock )
	{
		IExec->FreeVec(directory);
		IDOS->SetIoErr(error);

		return( 0 );
	}

	replaced = FALSE;
	staged = IUtility->ASPrintf("%s/new", directory);
	backup = IUtility->ASPrintf("%s/previous", directory);

	if ( ( ! staged ) || ( ! backup ) )
	{
		error = ERROR_NO_FREE_STORE;
		goto done;
	}

	if ( ! write_config(staged, cstuff) )
	{
		error = IDOS->IoErr();
		goto done;
	}

	previous = IDOS->ExamineObjectTags(EX_StringName, name, TAG_END);

	if ( previous )
	{
		error = 0;

		if ( ! EXD_IS_FILE(previous) )
		{
			error = ERROR_OBJECT_WRONG_TYPE;
		}
		else if ( previous->Protection & EXDF_NO_WRITE )
		{
			error = ERROR_WRITE_PROTECTED;
		}
		else if ( previous->Protection & EXDF_NO_DELETE )
		{
			error = ERROR_DELETE_PROTECTED;
		}
		else if ( ! IDOS->SetProtection(staged, previous->Protection & ~EXDF_ARCHIVE) )
		{
			error = IDOS->IoErr();
		}

		IDOS->FreeDosObject(DOS_EXAMINEDATA, previous);

		if ( error )
		{
			goto done;
		}

		if ( ! IDOS->Rename(name, backup) )
		{
			error = IDOS->IoErr();
			goto done;
		}

		replaced = TRUE;
	}
	else if ( IDOS->IoErr() != ERROR_OBJECT_NOT_FOUND )
	{
		error = IDOS->IoErr();
		goto done;
	}

	if ( ! IDOS->Rename(staged, name) )
	{
		error = IDOS->IoErr();

		if ( replaced )
		{
			/* Keep the previous file if another writer blocks restoration. */
			IDOS->Rename(backup, name);
		}
	}
	else
	{
		error = 0;
		cstuff->config->version = CONFIG_VERSION;
		cstuff->config->magic = CONFIG_MAGIC;

		if ( replaced )
		{
			IDOS->Delete(backup);
		}
	}

done:
	if ( staged )
	{
		if ( error )
		{
			IDOS->Delete(staged);
		}

		IExec->FreeVec(staged);
	}

	if ( backup )
	{
		IExec->FreeVec(backup);
	}

	IDOS->Delete(directory);
	IExec->FreeVec(directory);
	IDOS->SetIoErr(error);

	return( error == 0 );
}

static int write_config(const char *name, struct ConfigStuff *cstuff)
{
	struct wr_dopusfiletype filetype_record;
	struct newdopusfunction gadget_record;
	struct dopushotkey hotkey_record;
	struct dopusgadgetbanks *bank;
	struct dopusfiletype *type;
	struct dopushotkey *hotkey;
	struct Config *config;
	struct Config *record;

	LONG error;
	BPTR out;
	int ret;
	int a;

	ret = 0;
	config = cstuff->config;
	record = doAllocVec(sizeof(*record), MEMF_ANY);

	if ( ! record )
	{
		IDOS->SetIoErr(ERROR_NO_FREE_STORE);

		return( 0 );
	}

	out = IDOS->Open(name, MODE_NEWFILE);

	if ( ! out )
	{
		error = IDOS->IoErr();
		IExec->FreeVec(record);
		IDOS->SetIoErr(error);

		return( 0 );
	}

	memcpy(record, config, sizeof(*record));
	record->version = CONFIG_VERSION;
	record->magic = CONFIG_MAGIC;

	for ( a = 0; a < MENUCOUNT; ++a )
	{
		record->menu[a].name = NULL;
		record->menu[a].function = NULL;
	}

	for ( a = 0; a < DRIVECOUNT; ++a )
	{
		record->drive[a].function = NULL;
	}

	if ( IDOS->Write(out, record, sizeof(*record)) != (LONG)sizeof(*record) )
	{
		goto error;
	}
	for(a = 0; a < MENUCOUNT; a++)
	{
		if(!writestring(out, config->menu[a].function))
		{
			goto error;
		}
	}

	for(a = 0; a < MENUCOUNT; a++)
	{
		if(!writestring(out, config->menu[a].name))
		{
			goto error;
		}
	}

	for(a = 0; a < DRIVECOUNT; a++)
	{
		if(!writestring(out, config->drive[a].function))
		{
			goto error;
		}
	}

	type = cstuff->firsttype;
	while(type)
	{
		if((IDOS->Write(out, "\006F", 2)) < 2)
		{
			goto error;
		}

		memcpy(&filetype_record, type, sizeof(filetype_record));
		filetype_record.next = NULL;

		if ( IDOS->Write(out, &filetype_record, sizeof(filetype_record)) != (LONG)sizeof(filetype_record) )
		{
			goto error;
		}
		if(!writestring(out, type->recognition))
		{
			goto error;
		}

		for(a = 0; a < FILETYPE_FUNCNUM; a++)
		{
			if(!writestring(out, type->function[a]))
			{
				goto error;
			}
		}

		if(!writestring(out, type->iconpath))
		{
			goto error;
		}

		type = type->next;
	}
	bank = cstuff->firstbank;
	while (bank)
	{
		if((IDOS->Write(out, "\003G", 2)) < 2)
		{
			goto error;
		}

		for ( a = 0; a < GADCOUNT; ++a )
		{
			memcpy(&gadget_record, &bank->gadgets[a], sizeof(gadget_record));
			gadget_record.name = NULL;
			gadget_record.function = NULL;

			if ( IDOS->Write(out, &gadget_record, sizeof(gadget_record)) != (LONG)sizeof(gadget_record) )
			{
				goto error;
			}
		}
		for(a = 0; a < GADCOUNT; a++)
		{
			if(!writestring(out, bank->gadgets[a].function))
			{
				goto error;
			}
		}

		for(a = 0; a < GADCOUNT; a++)
		{
			if(!writestring(out, bank->gadgets[a].name))
			{
				goto error;
			}
		}

		bank = bank->next;
	}
	hotkey = cstuff->firsthotkey;
	while (hotkey)
	{
		if((IDOS->Write(out, "\005H", 2)) < 2)
		{
			goto error;
		}

		memcpy(&hotkey_record, hotkey, sizeof(hotkey_record));
		hotkey_record.next = NULL;
		hotkey_record.func.function = NULL;

		if ( IDOS->Write(out, &hotkey_record, sizeof(hotkey_record)) != (LONG)sizeof(hotkey_record) )
		{
			goto error;
		}
		if(!writestring(out, hotkey->func.function))
		{
			goto error;
		}

		hotkey = hotkey->next;
	}
	ret = 1;
error:
	error = ret ? 0 : IDOS->IoErr();
	IExec->FreeVec(record);

	if ( ( ! IDOS->Close(out) ) && ( ret ) )
	{
		error = IDOS->IoErr();
		ret = 0;
	}

	if ( ! ret )
	{
		IDOS->SetIoErr(error ? error : ERROR_DISK_FULL);
	}

	return( ret );
}

