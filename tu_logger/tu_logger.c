/*******************************************************************************

*   Copyright (c) Telechips Inc.
*   TCC Version 1.0

This source code contains confidential information of Telechips.

Any unauthorized use without a written permission of Telechips including not
limited to re-distribution in source or binary form is strictly prohibited.

This source code is provided "AS IS" and nothing contained in this source code
shall constitute any express or implied warranty of any kind, including without
limitation, any warranty of merchantability, fitness for a particular purpose
or non-infringement of any patent, copyright or other third party intellectual
property right.
No warranty is made, express or implied, regarding the information's accuracy,
completeness, or performance.

In no event shall Telechips be liable for any claim, damages or other
liability arising from, out of or in connection with this source code or
the use in the source code.

This source code is provided subject to the terms of a Mutual Non-Disclosure
Agreement between Telechips and Company.
*
*******************************************************************************/
#include <string.h>
#include <errno.h>
#include <stdint.h>

#include <glib.h>
#include <glib/gprintf.h>

#include "tu_logger.h"

#define LOG_BUFFER_SIZE_MAX (1024)
#define LOG_LEVEL_INVALID (0xFF)
#define P_CAST(tar, src) (void)memcpy((void*)&(tar), (void*)&(src), sizeof(void*))

static int SF_atoi(const char *buff);

static const char* SF_getFileName(const char* filepath);
static int SF_getObjectLogLevel(char *env_str, const char *object);
static int SF_getGlobalLogLevel(char *env_str);
static void SF_getTimestamp(char* timestamp, size_t size);
static char SF_getLevelChar(int level);
static void SF_readEnv(char** ptEnv, char** ptEnvLog, char** ptEnvMuteStdOut);
static unsigned int getCurrentTimestamp(void);

static LoggerCallback g_log_CB = NULL;
static int g_log_level = LOG_LEVEL_INVALID;

void g_register_callback_logger(LoggerCallback log_cb)
{
    g_log_CB = log_cb;
}

void g_set_loglevel_logger(int level)
{
    g_log_level = level;
}

void initial_logger(TU_Logger *logger, const char* object)
{
	char *ptEnv = NULL;
	char *ptEnvLog = NULL;
	char *ptEnvMuteStdOut = NULL;

	SF_readEnv(&ptEnv, &ptEnvLog, &ptEnvMuteStdOut);

	logger->bInitialized = false;
	logger->bIsLogFile = false;
	logger->iGlobalLogLevel = DEFAULT_TU_LOG_LEVEL;
	logger->iObjectLogLevel = DEFAULT_TU_LOG_LEVEL;
	logger->psOject = NULL;
	logger->fd = NULL;

	(void)pthread_mutex_init(&logger->stMutex, NULL);

	(void)pthread_mutex_lock(&logger->stMutex);

	if(ptEnv != NULL)
	{
		logger->iGlobalLogLevel = SF_getGlobalLogLevel(ptEnv);

		if(object != NULL)
		{
			logger->iObjectLogLevel = SF_getObjectLogLevel(ptEnv, object);

			if(logger->iObjectLogLevel == 0)
			{
				logger->iObjectLogLevel = logger->iGlobalLogLevel;
			}
		}
	}

	if(ptEnvLog != NULL)
	{
		logger->fd = fopen(ptEnvLog, "a+");

		if(logger->fd != NULL)
		{
			logger->bIsLogFile = true;
		}
	}

	if(ptEnvMuteStdOut != NULL)
	{
		logger->bMuteStdOutput = true;
	}

	logger->psOject = object;

	(void)pthread_mutex_unlock(&logger->stMutex);

	logger->bInitialized = true;
}

void tu_log(TU_Logger* logger, const char* object, int level, const char* file, u_int line, const char *fmt, ...)
{
	char psTimestamp[32] = {0,};
	char cCharLevel;
    int effectiveLogLevel;
    va_list args;
    char stdbuffer[LOG_BUFFER_SIZE_MAX];
    char cbbuffer[LOG_BUFFER_SIZE_MAX];
    int offset = 0;
    int globallog_level = 0;
    char *ptEnv = NULL;
    size_t size = 0;
    size_t buffer_size;

	if(logger != NULL)
	{
		(void)pthread_mutex_lock(&logger->stMutex);

		if(logger->bInitialized)
		{
			if(g_log_level != LOG_LEVEL_INVALID)
			{
				globallog_level = g_log_level;
				ptEnv = getenv(TU_LOG_ENV_DEBUG);
				if(ptEnv != NULL)
				{
					logger->iObjectLogLevel = SF_getObjectLogLevel(ptEnv, object);
					if(logger->iObjectLogLevel == 0)
					{
						logger->iObjectLogLevel = g_log_level;
					}
				}
				else
				{
					logger->iObjectLogLevel = g_log_level;
				}
			}
			else
			{
				globallog_level = logger->iGlobalLogLevel;
			}

			effectiveLogLevel = (object == NULL) ? globallog_level : logger->iObjectLogLevel;

			if (level <= effectiveLogLevel)
			{
				// Standard output
				if(logger->bMuteStdOutput == false)
				{
					SF_getTimestamp(psTimestamp, sizeof(psTimestamp));
					cCharLevel = SF_getLevelChar(level);
					// offset = g_snprintf(stdbuffer, sizeof(stdbuffer), "[%s][%c][%s:%d]", psTimestamp, cCharLevel, file, line);
					offset = g_snprintf(stdbuffer, sizeof(stdbuffer), "[%s][%c]", psTimestamp, cCharLevel);
					if (object != NULL)
					{
						buffer_size = sizeof(stdbuffer);
						if ((offset >= 0) && ((size_t)offset < buffer_size))
						{
							int written = g_snprintf(stdbuffer + offset, buffer_size - (size_t)offset, "[%s] ", object);
							if ((written > 0) && ((size_t)(offset + written) < buffer_size))
							{
								offset += written;

								va_start(args, fmt);
								g_vsnprintf(stdbuffer + offset, buffer_size - (size_t)offset, fmt, args);
								va_end(args);
								strcat(stdbuffer, "\n");

								g_fprintf(stderr, "%s", stdbuffer);
							}
						}
					}
				}

				// Callback output
				buffer_size = sizeof(cbbuffer);
				if (g_log_CB != NULL)
				{
					offset = g_snprintf(cbbuffer, buffer_size, "[%s:%d]", file, line);
					if ((object != NULL) && (offset >= 0) && ((size_t)offset < buffer_size))
					{
						int additional_written = g_snprintf(cbbuffer + offset, buffer_size - (size_t)offset, "[%s] ", object);
						if (additional_written > 0)
						{
							offset += additional_written;
						}
					}
					va_start(args, fmt);
					if (offset >= 0 && (size_t)offset < buffer_size)
					{
						g_vsnprintf(cbbuffer + offset, buffer_size - (size_t)offset, fmt, args);
					}
					va_end(args);
					strcat(cbbuffer, "\n");
					g_log_CB(getCurrentTimestamp(), level, cbbuffer);
				}

				// File output
				if(logger->bIsLogFile)
				{
					if(object != NULL)
					{
						g_fprintf(logger->fd, "[%s] ", object);
					}
					g_fprintf(logger->fd, "%s", stdbuffer);
					(void)fflush(logger->fd);
				}
			}
		}
		(void)pthread_mutex_unlock(&logger->stMutex);
	}
}

static int SF_atoi(const char *buff)
{
	char *end;
	int ret = 0;

	errno = 0;
	const long sl = strtol(buff, &end, 10);
	if ((sl != 0) && (errno == EINVAL)) {
		(void)g_printf("[%s:%d] Failed to strtol %ld. buff=%s \n",  __func__, __LINE__, sl, buff);
		ret = -EINVAL;
	} else if (((sl == LONG_MAX) || (sl == LONG_MIN)) && (errno == ERANGE)) {
		(void)g_printf("[%s:%d] Failed to strtol (outside of range) %ld\n", __func__, __LINE__, sl);
		ret = -EINVAL;
	} else if (errno != 0) {
		(void)g_printf("[%s:%d] Failed to strtol %ld. buff=%s \n",  __func__, __LINE__, sl, buff);
		ret = -EINVAL;
	} else if (end == buff) {
		(void)g_printf("[%s:%d] Failed to strtol %ld. buff=%s \n",  __func__, __LINE__, sl, buff);
		ret = -EINVAL;
	} else {
		// none
	}

	if (ret == 0) {
		if ((sl > INT_MAX) || (sl < INT_MIN)) {
			(void)g_printf("[%s:%d] Outside of range for integer type\n", __func__, __LINE__);
		} else {
			ret = (int)sl;
		}
	}

	return ret;
}

static const char* SF_getFileName(const char* filepath)
{
	const char* filename = strrchr(filepath, (int)'/');
	return (filename != NULL) ? &filename[1] : filepath;
}

static int SF_getGlobalLogLevel(char *env_str)
{
	int level = 0;
	unsigned long size = 0;
	char *envToken = NULL;
	static char *olds;
	void *tmpAlloc = NULL;

	if(env_str != NULL)
	{
		size = strlen(env_str);

		if(size > 0U)
		{
			if(env_str[size-1U] == '\n')
			{
				env_str[size-1U] = '\0';
			}

			tmpAlloc = g_malloc(sizeof (char) * size);
			if(tmpAlloc != NULL)
			{
				P_CAST(envToken, tmpAlloc);
				(void)memcpy(envToken, env_str, size);

				envToken = __strtok_r(envToken, ",", &olds);
			}
		}

		while(envToken != NULL)
		{
			if(strstr(envToken, ":") == NULL)
			{
				level = SF_atoi(envToken);
				break;
			}

			envToken = __strtok_r(NULL, ",", &olds);
		}
	}
	return level;
}

static int SF_getObjectLogLevel(char *env_str, const char *object)
{
	int level = 0;
	unsigned long size = 0;
	char *envToken = NULL;
	void *tmpAlloc = NULL;
	static char *olds;

	if((env_str != NULL) && (object != NULL))
	{
		size = strlen(env_str);
		if(size > 0U)
		{
			tmpAlloc = g_malloc(sizeof (char) * size);
			if(tmpAlloc != NULL)
			{
				P_CAST(envToken, tmpAlloc);
				(void)memcpy(envToken, env_str, size);
				if(envToken[size-1U] == '\n')
				{
					envToken[size-1U] = '\0';
				}
				envToken = __strtok_r(envToken, ",", &olds);
			}
		}

		const char *strLogLevel;
		while(envToken != NULL)
		{
			if(strstr(envToken, object) != NULL)
			{
				strLogLevel = strstr(envToken, ":");
				if(strLogLevel != NULL)
				{
					level = SF_atoi(&strLogLevel[1]);
					break;
				}
			}
			envToken = __strtok_r(NULL, ",", &olds);
		}
	}

	return level;
}

static void SF_getTimestamp(char* timestamp, size_t size)
{
	struct timeval now;

	(void)gettimeofday(&now, NULL);

	time_t sec = now.tv_sec; /* a necessary variable to avoid a runtime error on Windows */
	struct tm calendar;

	(void)localtime_r(&sec, &calendar);

	(void)strftime(timestamp, size, "%y-%m-%d %H:%M:%S", &calendar);
	(void)g_sprintf(&timestamp[17], ".%06ld", (long) now.tv_usec);
}

static char SF_getLevelChar(int level)
{
	char res = 'N';

	switch (level)
	{
		case TU_LOG_LEVEL_TRACE: res = 'T'; break;
		case TU_LOG_LEVEL_DEBUG: res = 'D'; break;
		case TU_LOG_LEVEL_INFO:  res = 'I'; break;
		case TU_LOG_LEVEL_WARN:  res = 'W'; break;
		case TU_LOG_LEVEL_ERROR: res = 'E'; break;
		case TU_LOG_LEVEL_FATAL: res = 'F'; break;
		default: res = 'N'; break;
	}

	return res;
}

static void SF_readEnv(char** ptEnv, char** ptEnvLog, char** ptEnvMuteStdOut)
{
	if(ptEnv != NULL)
	{
		*ptEnv = getenv(TU_LOG_ENV_DEBUG);
		if(*ptEnv == NULL)
		{
			// Do nothing
		}
	}
	if(ptEnvLog != NULL)
	{
		*ptEnvLog = getenv(TU_LOG_ENV_FILE_PATH);
		if(*ptEnvLog == NULL)
		{
			// Do nothing
		}
	}
	if(ptEnvMuteStdOut != NULL)
	{
		*ptEnvMuteStdOut = getenv(TU_LOG_ENV_MUTE_STDOUT);
		if(*ptEnvMuteStdOut == NULL)
		{
			// Do nothing
		}
	}
}

static unsigned int getCurrentTimestamp(void)
{
	unsigned int retTime = 0u;
	int64_t tempTime = 0;
	struct timespec tspec;

	(void)clock_gettime(CLOCK_MONOTONIC, &tspec);

	if(tspec.tv_sec <= (INT64_MAX / 1000))
	{
		tempTime = ((int64_t)(tspec.tv_sec * 1000));

		if(tempTime <= (INT64_MAX - (tspec.tv_nsec / 1000000LL)))
		{
			tempTime += (int64_t)(tspec.tv_nsec / 1000000LL);
		}
	}

	if(tempTime < UINT32_MAX)
	{
		retTime = (uint32_t)tempTime;
	}

	return retTime;
}
