/*****************************************************************
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this file,
* You can obtain one at http://mozilla.org/MPL/2.0/.
* Copyright (c) 2012 Harman International Industries, Inc.
* All rights reserved
* Copyright (C) 2014 Continental Automotive Systems, Inc.
****************************************************************/
#ifndef PROFILEMANAGERLOG_H_
#define PROFILEMANAGERLOG_H_

#include <string.h>

#define PROFILEMANAGERLOG_LEVEL_INFO 0
#define PROFILEMANAGERLOG_LEVEL_WARNING 1
#define PROFILEMANAGERLOG_LEVEL_DBG 2
#define PROFILEMANAGERLOG_LEVEL_ERROR 3

/**
 * This is the IF for the ProfileManagerLogic to report Debug, tracing or log output.
 * On a running IVI an instance of this class, which reports to DLT should be given
 * to the ProfileManagerLogic constructor
 */
class ProfileManagerLog {
public:
	ProfileManagerLog(){};
	virtual ~ProfileManagerLog(){};

	/**
	 * Sends a message to the log
	 * @param level Sets the severity level of the message, which can be used for filtering
	 * @param msg A message string
	 */
	virtual void Log(int level, std::string msg) = 0;
	virtual void LogInt(int level, std::string msg, int val) = 0;
	virtual void Log64(int level, std::string msg, uint64_t val) = 0;
        virtual void LogRaw(int level, std::string msg, void *data, u_int16_t length) = 0;
        virtual void LogStr(int level, std::string msg1, std::string msg2)=0;
};

#endif /* PROFILEMANAGERLOG_H_ */
