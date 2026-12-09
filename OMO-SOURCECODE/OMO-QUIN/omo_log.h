#ifndef OMO_LOG_H
#define OMO_LOG_H

#include <stdint.h>
#include "menu.h"

/* Numeric levels select what is compiled in; the line prefix uses the letter. */
#define OMO_LOG_ERROR   1u
#define OMO_LOG_WARN    2u
#define OMO_LOG_INFO    3u
#define OMO_LOG_DEBUG   4u
#define OMO_LOG_VERBOSE 5u

#ifndef OMO_LOG_LEVEL
#define OMO_LOG_LEVEL OMO_LOG_INFO
#endif

/* level_ch is the prefix letter: 'E', 'W', 'I', 'D' or 'V'. */
void omo_log_write(char level_ch, const char *tag, const char *message);
/*
 * Writes only the "[L/TAG] " prefix for lines that carry values; the caller
 * finishes the line with omo_uart_write_* and omo_uart_write_crlf().
 */
void omo_log_begin(char level_ch, const char *tag);

#if OMO_LOG_LEVEL >= OMO_LOG_ERROR
#define OMO_LOGE(tag, message) omo_log_write('E', tag, message)
#else
#define OMO_LOGE(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_WARN
#define OMO_LOGW(tag, message) omo_log_write('W', tag, message)
#else
#define OMO_LOGW(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_INFO
#define OMO_LOGI(tag, message) omo_log_write('I', tag, message)
#else
#define OMO_LOGI(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_DEBUG
#define OMO_LOGD(tag, message) omo_log_write('D', tag, message)
#else
#define OMO_LOGD(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_VERBOSE
#define OMO_LOGV(tag, message) omo_log_write('V', tag, message)
#else
#define OMO_LOGV(tag, message) ((void)0)
#endif

#endif
