/*
 *  $VER: SearchPathList.c $Revision$ (01-Feb-2006)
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
#include <dos/dos.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>
#include <string.h>

/****** dopus/main/SearchPathList ******************************************
*
*   NAME
*      SearchPathList -- Description
*
*   SYNOPSIS
*      int SearchPathList(char * name, char * buffer, int size);
*
*   FUNCTION
*
*   INPUTS
*       name - 
*       buffer - 
*       size - 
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

struct PathList
{
	BPTR nextPath;
	BPTR pathLock;
};

const static char *pathlists[7] = { "Workbench", "Initial CLI", "Shell Process", "New CLI", "AmigaShell", "New_WShell", "Background CLI" };

int _DOpus_SearchPathList(struct DOpusIFace *Self, char *name, char *buffer, int size)
{
	struct CommandLineInterface *cli;
	struct Process *myproc;
	struct PathList *wext;
	struct Process *proc;

	BPTR lock1;
	APTR wsave;
	BPTR lock;
	int pass;
	int a;

	if ( ( ! name ) || ( ! name[0] ) || ( ! buffer ) || ( size <= 0 ) )
	{
		return( 0 );
	}

	pass = 0;

	myproc = (struct Process *)IExec->FindTask(0);
	wsave = IDOS->SetProcWindow((APTR)-1L);

	if((lock = IDOS->Lock(name, ACCESS_READ)))
	{
		IDOS->UnLock(lock);
		IDOS->SetProcWindow(wsave);

		return( strlcpy(buffer, name, size) < (size_t)size );
	}
    
	IExec->Forbid();
	proc = myproc;
	for(a = 0; a < 8; a++)
	{
		if ( ( proc ) && ( proc->pr_Task.tc_Node.ln_Type == NT_PROCESS ) )
		{
			if((cli = (struct CommandLineInterface *)BADDR(proc->pr_CLI)))
			{
				for (wext = (struct PathList *)BADDR(cli->cli_PathList); wext; wext = (struct PathList *)BADDR(wext->nextPath))
				{
					if ((lock1 = IDOS->DupLock(wext->pathLock)))
					{
						BOOL got_path;

						got_path = IDOS->NameFromLock(lock1, buffer, size);
						IDOS->UnLock(lock1);

						if ( ( got_path ) && ( IDOS->AddPart(buffer, name, size) ) &&
						     ( lock = IDOS->Lock(buffer, ACCESS_READ) ) )
						{
							pass = 1;
							IDOS->UnLock(lock);
							break;
						}
					}
				}
			}
		}
		if(pass)
		{
			break;
		}

		if(a < 7)
		{
			proc = (struct Process *)IExec->FindTask(pathlists[a]);
		}
	}
	IExec->Permit();
	IDOS->SetProcWindow(wsave);

	return(pass);
}
