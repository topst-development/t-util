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

#ifndef TU_LOGGER_H
#define TU_LOGGER_H

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

#include <stdio.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#include <pthread.h>
#include <assert.h>
#include <time.h>
#include <sys/time.h>
#include <sys/syscall.h>
#include <unistd.h>

#define MAX_LOG_BUFFER_SIZE     1024

#define TU_LOG_LEVEL_FATAL      1    /*Fatal system errors, should be very rare*/
#define TU_LOG_LEVEL_ERROR      2    /*Error with impact on correct functionality*/
#define TU_LOG_LEVEL_WARN       3    /*Warning if correct behavior cannot not be ensured*/
#define TU_LOG_LEVEL_INFO       4    /*Informational, providing high level understanding*/
#define TU_LOG_LEVEL_DEBUG      5    /*Detailed debug information for programmers*/
#define TU_LOG_LEVEL_TRACE      6    /*Trace debug information for programmers*/

#define DEFAULT_TU_LOG_LEVEL    4

#define TU_LOG_ENV_DEBUG             "TU_DEBUG"
#define TU_LOG_ENV_FILE_PATH         "TU_LOG_PATH"
#define TU_LOG_ENV_MUTE_STDOUT       "TU_LOG_MUTE_STDOUT"

struct TU_Logger
{
    bool bInitialized;
    bool bIsLogFile;
    bool bMuteStdOutput;

    const char* psOject;
    char* psPathLogFile;

    int iGlobalLogLevel;
    int iObjectLogLevel;

    FILE* fd;
    pthread_mutex_t stMutex;
};

typedef struct TU_Logger TU_Logger;

typedef void (*LoggerCallback)(unsigned int timestamp, int level, const char* msg);

void g_register_callback_logger(LoggerCallback log_cb);
void g_set_loglevel_logger(int level);

void initial_logger(TU_Logger* logger, const char* object);
void tu_log(TU_Logger* logger, const char* object, int level, const char* file, u_int line, const char *fmt, ...);

#define LOG(logger, ...)  (void)tu_log(logger, (logger)->psOject, DEFAULT_TU_LOG_LEVEL, __FILE__, __LINE__, __VA_ARGS__)
#define LOGF(logger, ...)  (void)tu_log(logger, (logger)->psOject, TU_LOG_LEVEL_FATAL, __FILE__, __LINE__, __VA_ARGS__)
#define LOGE(logger, ...)  (void)tu_log(logger, (logger)->psOject, TU_LOG_LEVEL_ERROR, __FILE__, __LINE__, __VA_ARGS__)
#define LOGW(logger, ...)  (void)tu_log(logger, (logger)->psOject, TU_LOG_LEVEL_WARN, __FILE__, __LINE__, __VA_ARGS__)
#define LOGI(logger, ...)  (void)tu_log(logger, (logger)->psOject, TU_LOG_LEVEL_INFO, __FILE__, __LINE__, __VA_ARGS__)
#define LOGD(logger, ...)  (void)tu_log(logger, (logger)->psOject, TU_LOG_LEVEL_DEBUG, __FILE__, __LINE__, __VA_ARGS__)
#define LOGT(logger, ...)  (void)tu_log(logger, (logger)->psOject, TU_LOG_LEVEL_TRACE, __FILE__, __LINE__, __VA_ARGS__)

#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif // TU_LOGGER_H