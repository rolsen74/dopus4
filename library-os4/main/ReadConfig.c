/*
 *  $VER: ReadConfig.c $Revision$ (01-Feb-2006)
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
#include <string.h>
#include <stdint.h>

#include <exec/exec.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <dos/dos.h>
#include <graphics/gfxbase.h>
#include <libraries/dopus.h>
#include <intuition/intuition.h>
#include <dopus/requesters.h>
#include <dopus/config.h>
#include <dopus/stringdata.h>
#include <proto/dopus.h>
#include <stdarg.h>

#include "extras.h"

/****** dopus/main/ReadConfig ******************************************
*
*   NAME
*      ReadConfig -- Description
*
*   SYNOPSIS
*      int ReadConfig(STRPTR name, struct ConfigStuff * cstuff);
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

static void terminate_config_strings(struct Config *config)
{
	int i;

	config->outputcmd[sizeof(config->outputcmd) - 1] = 0;
	config->output[sizeof(config->output) - 1] = 0;
	config->language[sizeof(config->language) - 1] = 0;
	config->pubscreen_name[sizeof(config->pubscreen_name) - 1] = 0;
	config->startupscript[sizeof(config->startupscript) - 1] = 0;
	config->toolicon[sizeof(config->toolicon) - 1] = 0;
	config->projecticon[sizeof(config->projecticon) - 1] = 0;
	config->drawericon[sizeof(config->drawericon) - 1] = 0;
	config->defaulttool[sizeof(config->defaulttool) - 1] = 0;
	config->showpat[sizeof(config->showpat) - 1] = 0;
	config->hidepat[sizeof(config->hidepat) - 1] = 0;
	config->showpatparsed[sizeof(config->showpatparsed) - 1] = 0;
	config->hidepatparsed[sizeof(config->hidepatparsed) - 1] = 0;
	config->configreturnscript[sizeof(config->configreturnscript) - 1] = 0;
	config->uniconscript[sizeof(config->uniconscript) - 1] = 0;
	config->shellstartup[sizeof(config->shellstartup) - 1] = 0;

	for ( i = 0; i < sizeof(config->menutit) / sizeof(config->menutit[0]); ++i )
	{
		config->menutit[i][sizeof(config->menutit[i]) - 1] = 0;
	}

	for ( i = 0; i < NUMFONTS; ++i )
	{
		config->fontbufs[i][sizeof(config->fontbufs[i]) - 1] = 0;
	}

	config->autodirs[0][sizeof(config->autodirs[0]) - 1] = 0;
	config->autodirs[1][sizeof(config->autodirs[1]) - 1] = 0;
}

static int read_config(struct DOpusIFace *Self, STRPTR name, struct ConfigStuff *cstuff)
{
	struct dopusdrive old_drives[OLDDRIVECOUNT];
	struct dopusfiletype *newtype;
	struct olddopusfiletype otype;
	struct dopusgadgetbanks *bank;
	struct dopusgadgetbanks *temp;
	struct dopushotkey *curhotkey;
	struct dopushotkey *hotkey;
	struct DOpusRemember *key;
	struct Config *config;

	const int buf_size = CONFIG_STRING_SIZE;
	BOOL allocation_failed;
	int64 file_size;
	char buf2[102];
	char buf3[102];
	STRPTR cbuf;
	int record;
	USHORT ver;
	USHORT mag;
	STRPTR buf;
	int size;
	uint32 b;
	int pos;
	int gad;
	BPTR in;
	int bk;
	int mv;
	int a;

	allocation_failed = FALSE;
	ver = 0;
	mag = 0;
	bank = NULL;
	config = cstuff->config;
	curhotkey = NULL;

	if(!(in = IDOS->Open(name, MODE_OLDFILE)))
	{
		return (IDOS->IoErr());
	}

	file_size = IDOS->GetFileSize(in);
	if((IDOS->Read(in, (STRPTR)&ver, 2)) < 2 || (IDOS->Read(in, (STRPTR)&mag, 2)) < 2 || mag != CONFIG_MAGIC || ver == 0xde)
	{
		if(mag == CONFIG_MAGIC && ver == 0xde)
		{
			struct DOpusSimpleRequest req = {0};

			STRPTR gads[2];
			int rets[1];

			req.text = (char *)library_strings[STR_CONFIG_TOO_OLD];
			gads[0] = (char *)library_strings[STR_CONTINUE];
			gads[1] = NULL;
			rets[0] = 0;
			req.gads = gads;
			req.rets = rets;
			req.hi = -1;
			req.lo = -1;
			req.fg = -1;
			req.bg = -1;
			req.strbuf = NULL;
			req.flags = SRF_BORDERS;
			req.font = ((struct GfxBase *)(IGraphics->Data.LibBase))->DefaultFont;
			req.title = (char *)library_strings[STR_REQUEST];

			Self->DoSimpleRequest(NULL, &req);
		}
		IDOS->Close(in);
		return (ERROR_NOT_CONFIG);
	}
	if(file_size <= (int64)sizeof(*config) || file_size > INT32_MAX ||
	   IDOS->ChangeFilePosition(in, 0, OFFSET_BEGINNING) == -1)
	{
		IDOS->Close(in);
		return (ERROR_NOT_CONFIG);
	}
	size = file_size - sizeof(*config);
	if ( ( IDOS->Read(in, config, sizeof(*config)) != (LONG)sizeof(*config) ) ||
	     ( config->version != ver ) || ( config->magic != mag ) )
	{
		memset(config, 0, sizeof(*config));
		IDOS->Close(in);
		return (ERROR_NOT_CONFIG);
	}

	terminate_config_strings(config);

	if(config->version < CONFIG_LESS_DODRIVES)
	{
		memcpy(old_drives, config->drive, sizeof(old_drives));
	}

	for ( a = 0; a < DRIVECOUNT; ++a )
	{
		config->drive[a].function = NULL;
		config->drive[a].name[sizeof(config->drive[a].name) - 1] = 0;
	}
	for(a = 0; a < MENUCOUNT; a++)
	{
		config->menu[a].function = NULL;
		if(config->version <= CONFIG_NEW_FUNCTIONS)
		{
			memcpy(buf2, &config->menu[a], 16);
			buf2[16] = 0;
			config->menu[a].name = getstringcopy(buf2);

			if(!config->menu[a].name)
			{
				allocation_failed = TRUE;
			}

			memset(config->menu[a].pad2, 0, sizeof(config->menu[a].pad2));
		}
		else
		{
			config->menu[a].name = NULL;
		}
	}
	if(allocation_failed)
	{
		IDOS->Close(in);
		return (ERROR_NO_FREE_STORE);
	}
	if(config->version < CONFIG_CHANGE_DISPLAY)
	{
		for(a = 0; a < 2; a++)
		{
			for(b = 0; b < 8; b++)
			{
				config->displaypos[a][b] = config->old_displaypos[a][b];
				config->displaylength[a][b] = (config->old2_displaylength[a][b]) * 8;
				config->old_displaypos[a][b] = 0;
				config->old2_displaylength[a][b] = 0;
			}
			for(b = 8; b < 16; b++)
			{
				config->displaypos[a][b] = -1;
				config->displaylength[a][b] = 0;
			}
		}
	}
	else if(config->version < CONFIG_BIG_DISPLEN)
	{
		for(a = 0; a < 2; a++)
		{
			for(b = 0; b < 16; b++)
			{
				config->displaylength[a][b] = (config->old_displaylength[a][b]) * 8;
				config->old_displaylength[a][b] = 0;
			}
		}
	}

	if(config->version < CONFIG_CHANGE_CONFIGXY)
	{
		config->config_x = -1;
		config->config_y = -1;
	}

	if(config->version < CONFIG_CHANGE_DIMENS)
	{
		config->scr_winx = config->wbwinx;
		config->scr_winy = config->wbwiny;
		config->scr_winw = config->scrw;
		config->scr_winh = config->scrh;
		config->pubscreen_name[0] = 0;
	}

	if(config->version < CONFIG_NEW_SLIDERS)
	{
		config->slider_pos = 1;
	}

	if(config->version <= OLD_CONFIG_VERSION)
	{
		config->scrdepth += 2;
		config->dateformat = 1;
		for(a = 0; a < 2; a++)
		{
			for(b = 0; b < 5; b++)
			{
				config->displaypos[a][b] = b;
			}

			for(b = 5; b < 16; b++)
			{
				config->displaypos[a][b] = -1;
			}

			config->displaylength[a][DISPLAY_NAME] = 32 * 8;
			config->displaylength[a][DISPLAY_COMMENT] = 40 * 8;
			config->displaylength[a][DISPLAY_FILETYPE] = 16 * 8;
			config->displaylength[a][DISPLAY_OWNER] = 16 * 8;
			config->displaylength[a][DISPLAY_GROUP] = 16 * 8;
			config->sortmethod[a] = 0;
			config->separatemethod[a] = 1;
		}
		config->sortflags = 0;
		config->scrclktype = SCRCLOCK_MEMORY | SCRCLOCK_DATE | SCRCLOCK_TIME;

		if(config->icontype == 3)
		{
			config->icontype = ICON_NOWINDOW;
		}
		else
		{
			config->icontype = 0;
		}

		config->icontype |= ICON_MEMORY | ICON_DATE | ICON_TIME;
		config->showfree = (unsigned char)config->showfree < 8 ? 1U << (unsigned char)config->showfree : 0;
		config->hotkeyqual = config->hotkeycode & 0xff;
		config->hotkeycode >>= 8;
		config->stringfgcol = 1;
		config->stringbgcol = 0;
		config->stringselfgcol = 1;
		config->stringselbgcol = 0;
	}
	if(config->version <= CONFIG_CHANGE_PALETTE)
	{
		for(a = 0, b = 0; a < 16; a++)
		{
			config->new_palette[b++] = (((config->Palette[a] >> 8) & 0xfU) << 28) | 0x0fffffff;
			config->new_palette[b++] = (((config->Palette[a] >> 4) & 0xfU) << 28) | 0x0fffffff;
			config->new_palette[b++] = ((config->Palette[a] & 0xfU) << 28) | 0x0fffffff;
		}
	}
	if(config->version <= CONFIG_CHANGE_BUFCOUNT)
	{
		config->bufcount /= 2;

		if(config->bufcount < 1)
		{
			config->bufcount = 1;
		}
	}
	if(config->version < CONFIG_LESS_DODRIVES)
	{
		memset(config->drive, 0, sizeof(config->drive));
		for(a = 0; a < OLDDRIVECOUNT; a++)
		{
			old_drives[a].name[sizeof(old_drives[a].name) - 1] = 0;
			old_drives[a].path[sizeof(old_drives[a].path) - 1] = 0;
			strlcpy(config->drive[a].name, old_drives[a].name, sizeof(config->drive[a].name));
			config->drive[a].key = old_drives[a].key;
			config->drive[a].qual = old_drives[a].qual;
			config->drive[a].fpen = old_drives[a].fpen;
			config->drive[a].bpen = old_drives[a].bpen;
			if(config->version <= OLD_CONFIG_VERSION)
			{
				config->drive[a].function = getstringcopy(old_drives[a].path);
				if(!config->drive[a].function)
				{
					IDOS->Close(in);
					return (ERROR_NO_FREE_STORE);
				}
			}
		}
		for(a = OLDDRIVECOUNT; a < DRIVECOUNT; a++)
		{
			config->drive[a].fpen = 3;
		}
	}
	if(config->version <= CONFIG_CHANGE_DOSREQ)
	{
		config->errorflags ^= 1;
		config->hotkeyflags = 0;
		config->pad3 = config->pad4 = config->pad8 = 0;

		for(a = 0; a < 2; a++)
		{
			config->pad7[a] = 0;
		}

		memset(config->morepadding, 0, sizeof(config->morepadding));
		for(a = 0; a < 2; a++)
		{
			config->scrollborders[a].MinX = ~0;
			config->scrollborders[a].MaxX = ~0;
			config->scrollborders[a].MinY = ~0;
			config->scrollborders[a].MaxY = ~0;
		}
		config->generalscreenflags = 2;
	}
	if(config->version <= CONFIG_CHANGE_ARROWS)
	{
		for(a = 0; a < 3; a++)
		{
			config->arrowsize[a] = 8;
		}
	}

	if(config->version <= CONFIG_CHANGE_EXTERN)
	{
		memset(config->pad9a, 0, sizeof(config->pad9a));
		config->loadexternal = 0;
	}
	key = NULL;
	if(!(cbuf = (STRPTR)Self->LAllocRemember(&key, size, MEMF_CLEAR)) || !(buf = (STRPTR)Self->LAllocRemember(&key, buf_size, MEMF_CLEAR)))
	{
		IDOS->Close(in);
		Self->LFreeRemember(&key);
		return (ERROR_NO_FREE_STORE);
	}
	if(IDOS->Read(in, cbuf, size) != size)
	{
		IDOS->Close(in);
		goto invalid;
	}
	IDOS->Close(in);

	pos = 0;
	for(a = 0; a < MENUCOUNT; a++)
	{
		pos = read_config_string(cbuf, size, pos, buf, buf_size);

		if(pos == -1)
		{
			goto invalid;
		}

		if(buf[0])
		{
			Self->AssignMenu(cstuff, a, (STRPTR)-1, buf);
		}

		if(buf[0] && !config->menu[a].function)
		{
			goto no_memory;
		}
	}
	if(config->version > CONFIG_NEW_FUNCTIONS)
	{
		for(a = 0; a < MENUCOUNT; a++)
		{
			pos = read_config_string(cbuf, size, pos, buf, buf_size);

			if(pos == -1)
			{
				goto invalid;
			}

			if(buf[0])
			{
				Self->AssignMenu(cstuff, a, buf, (STRPTR)-1);
			}

			if(buf[0] && !config->menu[a].name)
			{
				goto no_memory;
			}
		}
	}
	if(config->version > OLD_CONFIG_VERSION)
	{
		for(a = 0; a < DRIVECOUNT; a++)
		{
			pos = read_config_string(cbuf, size, pos, buf, buf_size);

			if(pos == -1)
			{
				goto invalid;
			}

			if(buf[0])
			{
				AssignDrive(cstuff, a, (STRPTR)-1, buf);
			}

			if(buf[0] && !config->drive[a].function)
			{
				goto no_memory;
			}
		}
	}
	else
	{
		for(a = 0; a < ARCHIVECOUNT; a++)
		{
			if((pos = read_config_string(cbuf, size, pos, buf, buf_size)) == -1)
			{
				goto invalid;
			}
		}
	}
	bk = -1;

	while(pos < size)
	{
		if(size - pos < 2)
		{
			goto invalid;
		}

		if(cbuf[pos] == 5 && cbuf[pos + 1] == 'H')
		{
			pos += 2;

			if((size_t)(size - pos) < sizeof(struct dopushotkey))
			{
				goto invalid;
			}

			record = pos;
			pos += sizeof(struct dopushotkey);

			if((pos = read_config_string(cbuf, size, pos, buf, buf_size)) == -1)
			{
				goto invalid;
			}

			hotkey = doAllocVec(sizeof(*hotkey), MEMF_CLEAR);

			if(!hotkey)
			{
				goto no_memory;
			}

			memcpy(hotkey, cbuf + record, sizeof(*hotkey));
			hotkey->name[sizeof(hotkey->name) - 1] = 0;
			hotkey->func.name[sizeof(hotkey->func.name) - 1] = 0;
			hotkey->next = NULL;
			hotkey->func.function = getstringcopy(buf);

			if(curhotkey)
			{
				curhotkey->next = hotkey;
			}
			else
			{
				cstuff->firsthotkey = hotkey;
			}

			curhotkey = hotkey;

			if(!hotkey->func.function)
			{
				goto no_memory;
			}
		}
		else if(cbuf[pos] == 6 && cbuf[pos + 1] == 'F')
		{
			pos += 2;

			if((size_t)(size - pos) < sizeof(struct wr_dopusfiletype))
			{
				goto invalid;
			}

			if((newtype = (struct dopusfiletype *) Self->LAllocRemember(&cstuff->typekey, sizeof(struct dopusfiletype), MEMF_CLEAR)))
			{
				IExec->CopyMem((STRPTR)&cbuf[pos], (STRPTR)newtype, sizeof(struct wr_dopusfiletype));
				newtype->type[sizeof(newtype->type) - 1] = 0;
				newtype->typeid[sizeof(newtype->typeid) - 1] = 0;
				if(config->version <= CONFIG_CHANGE_FTYPE)
				{
					newtype->type[31] = 0;
					newtype->typeid[0] = 0;
				}
				pos += sizeof(struct wr_dopusfiletype);
				newtype->recognition = NULL;

				for(a = 0; a < FILETYPE_FUNCNUM; a++)
				{
					newtype->function[a] = NULL;
				}

				if((pos = read_config_string(cbuf, size, pos, buf, buf_size)) == -1)
				{
					goto invalid;
				}

				if((newtype->recognition = Self->LAllocRemember(&cstuff->typekey, strlen(buf) + 1, 0)))
				{
					strlcpy((STRPTR)newtype->recognition, buf, strlen(buf) + 1);
				}
				else
				{
					goto no_memory;
				}

				for(a = 0; a < FILETYPE_FUNCNUM; a++)
				{
					newtype->actionstring[a][sizeof(newtype->actionstring[a]) - 1] = 0;

					if((pos = read_config_string(cbuf, size, pos, buf, buf_size)) == -1)
					{
						goto invalid;
					}

					if((newtype->function[a] = Self->LAllocRemember(&cstuff->typekey, strlen(buf) + 1, 0)))
					{
						strlcpy(newtype->function[a], buf, strlen(buf) + 1);
					}
					else
					{
						goto no_memory;
					}
				}
				newtype->iconpath = NULL;
				if(config->version > CONFIG_CHANGE_FILETYPE)
				{
					pos = read_config_string(cbuf, size, pos, buf, buf_size);

					if(pos == -1)
					{
						goto invalid;
					}

					if(buf[0] && (newtype->iconpath = Self->LAllocRemember(&cstuff->typekey, strlen(buf) + 1, 0)))
					{
						strlcpy(newtype->iconpath, buf, strlen(buf) + 1);
					}
					else if(buf[0])
					{
						goto no_memory;
					}
				}
				linkinnewfiletype(cstuff, newtype);
			}
			else
			{
				goto no_memory;
			}
		}
		else if(cbuf[pos] == 1 && cbuf[pos + 1] == 'F')
		{
			pos += 2;

			if((size_t)(size - pos) < sizeof(struct olddopusfiletype))
			{
				goto invalid;
			}

			if((newtype = (struct dopusfiletype *)Self->LAllocRemember(&cstuff->typekey, sizeof(struct dopusfiletype), MEMF_CLEAR)))
			{
				IExec->CopyMem((STRPTR)&cbuf[pos], (STRPTR)&otype, sizeof(struct olddopusfiletype));
				otype.type[sizeof(otype.type) - 1] = 0;
				otype.filepat[sizeof(otype.filepat) - 1] = 0;
				otype.recogchars[sizeof(otype.recogchars) - 1] = 0;
				pos += sizeof(struct olddopusfiletype);
				strlcpy(newtype->type, otype.type, 32);
				newtype->type[31] = 0;
				newtype->typeid[0] = 0;

				for(a = 0; a < FILETYPE_FUNCNUM; a++)
				{
					newtype->function[a] = NULL;
				}

				for(a = 0; a < 4; a++)
				{
					otype.actionstring[a][sizeof(otype.actionstring[a]) - 1] = 0;
					strlcpy(newtype->actionstring[a], otype.actionstring[a], sizeof(newtype->actionstring[a]));
					newtype->which[a] = otype.which[a];
					newtype->stack[a] = otype.stack[a];
					newtype->pri[a] = otype.pri[a];
					newtype->delay[a] = otype.delay[a];
				}
				for(a = 4; a < FILETYPE_FUNCNUM; a++)
				{
					newtype->stack[a] = 8192;
					newtype->delay[a] = 2;
				}
				for(a = 0; a < 4; a++)
				{
					if((pos = read_config_string(cbuf, size, pos, buf, buf_size)) == -1)
					{
						goto invalid;
					}

					if((newtype->function[a] = Self->LAllocRemember(&cstuff->typekey, strlen(buf) + 1, MEMF_CLEAR)))
					{
						strlcpy(newtype->function[a], buf, strlen(buf) + 1);
					}
					else
					{
						goto no_memory;
					}
				}
				buf[0] = 0;

				if(otype.filepat[0])
				{
					snprintf(buf, buf_size, "%c%s%c", FTYC_MATCHNAME, otype.filepat, ((otype.recogchars[0]) ? ((otype.and) ? FTYC_AND : FTYC_OR) : FTYC_ENDSECTION));
				}

				if(otype.recogchars[0])
				{
					b = mv = 0;
					for(a = 0; a < 100; a++)
					{
						if(!otype.recogchars[a] || otype.recogchars[a] == ',')
						{
							buf2[b] = 0;
							if(mv == 0)
							{
								unsigned long offset;

								if((IDOS->HexToLong(buf2, &offset)) > 0)
								{
									snprintf(buf3, sizeof(buf3), "%c%lu%c", FTYC_MOVETO, offset, FTYC_ENDSECTION);
									strlcat(buf, buf3, buf_size);
								}
								mv = 1;
							}
							else
							{
								strlcat(buf, (char[]){ FTYC_MATCH, '$', 0 }, buf_size);
								strlcat(buf, buf2, buf_size);
								strlcat(buf, (char[]){ FTYC_AND, 0 }, buf_size);
								mv = 0;
							}
							if(!otype.recogchars[a])
							{
								break;
							}

							b = 0;
						}
						else
						{
							if(mv == 1 && otype.recogchars[a] == '.')
							{
								if(b >= sizeof(buf2) - 2)
								{
									goto invalid;
								}

								buf2[b++] = '?';
								buf2[b++] = '?';
							}
							else if(b < sizeof(buf2) - 1)
							{
								buf2[b++] = otype.recogchars[a];
							}
							else
							{
								goto invalid;
							}
						}
					}
					b = strlen(buf);

					if(b && buf[b - 1] == (char)FTYC_AND)
					{
						buf[b - 1] = 0;
					}
				}
				if((newtype->recognition = Self->LAllocRemember(&cstuff->typekey, strlen(buf) + 1, MEMF_CLEAR)))
				{
					strlcpy((STRPTR)newtype->recognition, buf, strlen(buf) + 1);
				}
				else
				{
					goto no_memory;
				}

				linkinnewfiletype(cstuff, newtype);
			}
			else
			{
				goto no_memory;
			}
		}
		else if((cbuf[pos] == 2 || cbuf[pos] == 3) && cbuf[pos + 1] == 'G')
		{
			if(cbuf[pos] == 2)
			{
				a = 0;
				b = sizeof(struct olddopusgadget) * GADCOUNT;
			}
			else
			{
				a = 1;
				b = sizeof(struct newdopusfunction) * GADCOUNT;
			}
			pos += 2;

			if(b > (uint32)(size - pos))
			{
				goto invalid;
			}

			++bk;

			if(!(temp = doAllocVec(sizeof(struct dopusgadgetbanks), MEMF_CLEAR)))
			{
				goto no_memory;
			}

			if(!cstuff->firstbank)
			{
				cstuff->firstbank = temp;
			}
			else
			{
				bank->next = temp;
			}

			bank = temp;
			if(a)
			{
				IExec->CopyMem((STRPTR)&cbuf[pos], (STRPTR)bank->gadgets, sizeof(struct newdopusfunction) * GADCOUNT);
				pos += (sizeof(struct newdopusfunction) * GADCOUNT);
			}
			else
			{
				for(a = 0; a < GADCOUNT; a++)
				{
					IExec->CopyMem((STRPTR)&cbuf[pos], (STRPTR)&bank->gadgets[a], 10);
					IExec->CopyMem((STRPTR)&cbuf[pos + 10], (STRPTR)&bank->gadgets[a].which, 16);
					pos += sizeof(struct olddopusgadget);
				}
			}
			for(gad = 0; gad < GADCOUNT; gad++)
			{
				bank->gadgets[gad].function = NULL;

				if(config->version > CONFIG_NEW_FUNCTIONS)
				{
					bank->gadgets[gad].name = NULL;
				}
				else
				{
					memcpy(buf2, &bank->gadgets[gad], 16);
					buf2[16] = 0;
					bank->gadgets[gad].name = getstringcopy(buf2);
					memset(bank->gadgets[gad].pad2, 0, sizeof(bank->gadgets[gad].pad2));

					if(!bank->gadgets[gad].name)
					{
						allocation_failed = TRUE;
					}
				}
			}
			if(allocation_failed)
			{
				goto no_memory;
			}

			for(gad = 0; gad < GADCOUNT; gad++)
			{
				if((pos = read_config_string(cbuf, size, pos, buf, buf_size)) == -1)
				{
					goto invalid;
				}

				Self->AssignGadget(cstuff, bk, gad, (STRPTR)-1, buf);

				if(buf[0] && !bank->gadgets[gad].function)
				{
					goto no_memory;
				}
			}

			if(config->version > CONFIG_NEW_FUNCTIONS)
			{
				for(gad = 0; gad < GADCOUNT; gad++)
				{
					if((pos = read_config_string(cbuf, size, pos, buf, buf_size)) == -1)
					{
						goto invalid;
					}

					Self->AssignGadget(cstuff, bk, gad, buf, (STRPTR)-1);

					if(buf[0] && !bank->gadgets[gad].name)
					{
						goto no_memory;
					}
				}
			}
		}
		else
		{
			goto invalid;
		}
	}

	Self->LFreeRemember(&key);

	if(config->version < CONFIG_USERAW0_HOTKEY)
	{
		for(a = 0; a < MENUCOUNT; a++)
		{
			if(config->menu[a].key == 0)
			{
				config->menu[a].key = 0xff;
			}
		}

		for(a = 0; a < DRIVECOUNT; a++)
		{
			if(config->drive[a].key == 0)
			{
				config->drive[a].key = 0xff;
			}
		}

		for(bank = cstuff->firstbank; bank; bank = bank->next)
		{
			for(a = 0; a < GADCOUNT; a++)
			{
				if(bank->gadgets[a].key == 0)
				{
					bank->gadgets[a].key = 0xff;
				}
			}
		}

		strlcpy(config->autodirs[1], config->autodirs[0] + 30, sizeof(config->autodirs[1]));
	}

	cstuff->curbank = cstuff->firstbank;
	config->hiddenbit = 0; // Hiddenbit option disabled
	return (1);

no_memory:
	Self->LFreeRemember(&key);
	return( ERROR_NO_FREE_STORE );

invalid:
	Self->LFreeRemember(&key);
	return( ERROR_NOT_CONFIG );
}

int _DOpus_ReadConfig(struct DOpusIFace *Self, STRPTR name, struct ConfigStuff *cstuff)
{
	struct Config *destination;
	struct ConfigStuff staged;
	struct Config *temporary;

	int result;

	if ( ( ! name ) || ( ! name[0] ) || ( ! cstuff ) || ( ! cstuff->config ) )
	{
		return( ERROR_NOT_CONFIG );
	}

	temporary = doAllocVec(sizeof(*temporary), MEMF_CLEAR);

	if ( ! temporary )
	{
		return( ERROR_NO_FREE_STORE );
	}

	memset(&staged, 0, sizeof(staged));
	staged.config = temporary;
	result = read_config(Self, name, &staged);

	if ( result == 1 )
	{
		destination = cstuff->config;
		Self->FreeConfig(cstuff);
		*destination = *temporary;
		*cstuff = staged;
		cstuff->config = destination;
	}
	else
	{
		Self->FreeConfig(&staged);
	}

	IExec->FreeVec(temporary);

	return( result );
}

