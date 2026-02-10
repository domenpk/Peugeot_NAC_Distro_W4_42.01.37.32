/**
 * @licence app begin@
 * Copyright (C) 2012  BMW AG
 *
 * This file is part of GENIVI Project Dlt - Diagnostic Log and Trace console apps.
 *
 * Contributions are licensed to the GENIVI Alliance under one or more
 * Contribution License Agreements.
 *
 * \copyright
 * This Source Code Form is subject to the terms of the
 * Mozilla Public License, v. 2.0. If a  copy of the MPL was not distributed with
 * this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 *
 * \author Lassi Marttala <lassi.lm.marttala@partner.bmw.de> BMW 2012
 *
 * \file dlt-system-logfile.c
 * For further information see http://www.genivi.org/.
 * @licence end@
 */

/*******************************************************************************
**                                                                            **
**  SRC-MODULE: dlt-system-logfile.c                                                  **
**                                                                            **
**  TARGET    : linux                                                         **
**                                                                            **
**  PROJECT   : DLT                                                           **
**                                                                            **
**  AUTHOR    : Lassi Marttala <lassi.lm.marttala@partner.bmw.de>             **
**              Alexander Wenzel Alexander.AW.Wenzel@bmw.de                   **
**                                                                            **
**  PURPOSE   :                                                               **
**                                                                            **
**  REMARKS   :                                                               **
**                                                                            **
**  PLATFORM DEPENDANT [yes/no]: yes                                          **
**                                                                            **
**  TO BE CHANGED BY USER [yes/no]: no                                        **
**                                                                            **
*******************************************************************************/


#include <pthread.h>
#include <unistd.h>
#include "dlt-system.h"
#include <string.h>

// Modes of sending
#define SEND_MODE_OFF  0
#define SEND_MODE_ONCE 1
#define SEND_MODE_ON   2

DLT_IMPORT_CONTEXT(dltsystem);

extern DltSystemThreads threads;
DltContext logfileContext[DLT_SYSTEM_LOG_FILE_MAX];

unsigned int get_current_time()
{
    struct timespec sTimeSpec;
    uint32_t dwCurMSec = 0;

    clock_gettime(CLOCK_MONOTONIC, &sTimeSpec);
    dwCurMSec = sTimeSpec.tv_sec * 1000 + sTimeSpec.tv_nsec / 1000000;

    return dwCurMSec;
}

int check_linenumber_filter(LogFileOptions fileopt, int n, int linenumber)
{
    int i;

    if (fileopt.LineNumberFilterCount[n] == 0)
    {
        return 1;
    }
    for (i = 0; i < fileopt.LineNumberFilterCount[n]; i++)
    {
        switch (fileopt.LineNumberFilter[n][i].eType)
        {
            case LogLinenumberFilterType_SingleLine:
                if (linenumber == fileopt.LineNumberFilter[n][i].value1)
                {
                    return 1;
                }
                break;

            case LogLinenumberFilterType_Range:
                if ((linenumber >= fileopt.LineNumberFilter[n][i].value1) &&
                    (linenumber <= fileopt.LineNumberFilter[n][i].value2))
                {
                    return 1;
                }
                break;

            case LogLinenumberFilterType_FromLineToEnd:
                if (linenumber >= fileopt.LineNumberFilter[n][i].value1)
                {
                    return 1;
                }
                break;

            default:
                DLT_LOG(dltsystem, DLT_LOG_WARN, DLT_STRING("dlt-system-logfile, wrong linenumber filter type."));
                return 0;
        };
    }

    return 0;
}

void send_file(LogFileOptions const *fileopt, int n)
{
	DLT_LOG(dltsystem, DLT_LOG_DEBUG,
			DLT_STRING("dlt-system-logfile, sending file."));
	FILE * pFile;
	DltContext context = logfileContext[n];
	char buffer[1024];
	char *bytes;
	int seq = 1;

    pFile = fopen((*fileopt).Filename[n],"r");

	if(pFile != NULL)
	{
		while (!feof(pFile)) {
			if (fgets(buffer,sizeof(buffer),pFile) != NULL)
			{
                if (check_linenumber_filter(*fileopt, n, seq) == 1)
                {
        			if(feof(pFile)) {
        				DLT_LOG(context, DLT_LOG_INFO, DLT_INT(seq*-1), DLT_STRING(buffer));
        				break;
        			}
        			else {
        				DLT_LOG(context, DLT_LOG_INFO, DLT_INT(seq), DLT_STRING(buffer));
        			}
                }
			}

            if (buffer[strlen(buffer) - 1] == '\n')
            {
                seq++;
            }
		}
		fclose(pFile);
	}
	else
	{
		DLT_LOG(dltsystem, DLT_LOG_ERROR,
				DLT_STRING("dlt-system-logfile, failed to open file."),
                DLT_STRING((*fileopt).Filename[n]));
	}
}

void register_contexts(LogFileOptions const *fileopts)
{
	DLT_LOG(dltsystem, DLT_LOG_DEBUG,
			DLT_STRING("dlt-system-logfile, registering file contexts."));
	int i;
    for(i = 0;i < (*fileopts).Count;i++)
	{
        DLT_REGISTER_CONTEXT(logfileContext[i], (*fileopts).ContextId[i],
                (*fileopts).Filename[i]);
	}
}

void logfile_thread(void *v_conf)
{
	DLT_LOG(dltsystem, DLT_LOG_DEBUG,
			DLT_STRING("dlt-system-logfile, in thread."));
	DltSystemConfiguration *conf = (DltSystemConfiguration *) v_conf;

    register_contexts(&(conf->LogFile));

	unsigned int logfile_time[DLT_SYSTEM_LOG_FILE_MAX];
    unsigned int current_time;
    unsigned int next_wakeup;
	int i;
    
    current_time = get_current_time();
	for(i = 0;i < conf->LogFile.Count;i++)
		logfile_time[i] = current_time + conf->LogFile.TimeDelay[i];

	while(!threads.shutdown)
	{
        /* Calc sleep time... */
        current_time = get_current_time();
        next_wakeup = 0xFFFFFFFF;
    	for(i = 0;i < conf->LogFile.Count;i++)
    	{
            if ((conf->LogFile.Mode[i] != SEND_MODE_OFF) && (logfile_time[i] < next_wakeup))
            {
                next_wakeup = logfile_time[i];
            }
    	}

        /* Ensure that the next wakeup is in the future */
        if (next_wakeup <= current_time)
        {
            next_wakeup = current_time + 1;
        }

        /* Sleep until the next logfile has to be processed... */
		usleep((next_wakeup - current_time) * 1000);
        
        current_time = get_current_time();
		for(i = 0;i < conf->LogFile.Count;i++)
		{
			if(conf->LogFile.Mode[i] == SEND_MODE_OFF)
				continue;

            if (logfile_time[i] <= current_time)
            {
                send_file(&(conf->LogFile), i);
				logfile_time[i] += conf->LogFile.TimeDelay[i];
				if(conf->LogFile.Mode[i] == SEND_MODE_ONCE)
					conf->LogFile.Mode[i] = SEND_MODE_OFF;
            }
		}
	}
}

void start_logfile(DltSystemConfiguration *conf)
{
	DLT_LOG(dltsystem, DLT_LOG_DEBUG,
			DLT_STRING("dlt-system-logfile, starting."));
	DLT_LOG(dltsystem,DLT_LOG_DEBUG,DLT_STRING("Starting thread for logfile"));
	static pthread_attr_t t_attr;
	static pthread_t pt;
	pthread_create(&pt, &t_attr, (void *)logfile_thread, conf);
	threads.threads[threads.count++] = pt;
}
