#ifndef OMO_LOG_H
#define OMO_LOG_H

#include <stdint.h>
#include "menu.h"

#define OMO_LOG_ERROR   1u
#define OMO_LOG_WARN    2u
#define OMO_LOG_INFO    3u
#define OMO_LOG_DEBUG   4u
#define OMO_LOG_VERBOSE 5u

#ifndef OMO_LOG_LEVEL
#define OMO_LOG_LEVEL OMO_LOG_INFO
#endif

void omo_log_write(uint8_t level, const char *tag, const char *message);
/*
 * Writes only the "[L/TAG] " prefix for lines that carry values; the caller
 * finishes the line with omo_uart_write_* and omo_uart_write_crlf().
 */
void omo_log_begin(uint8_t level, const char *tag);

#if OMO_LOG_LEVEL >= OMO_LOG_ERROR
#define OMO_LOGE(tag, message) omo_log_write(OMO_LOG_ERROR, tag, message)
#else
#define OMO_LOGE(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_WARN
#define OMO_LOGW(tag, message) omo_log_write(OMO_LOG_WARN, tag, message)
#else
#define OMO_LOGW(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_INFO
#define OMO_LOGI(tag, message) omo_log_write(OMO_LOG_INFO, tag, message)
#else
#define OMO_LOGI(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_DEBUG
#define OMO_LOGD(tag, message) omo_log_write(OMO_LOG_DEBUG, tag, message)
#else
#define OMO_LOGD(tag, message) ((void)0)
#endif

#if OMO_LOG_LEVEL >= OMO_LOG_VERBOSE
#define OMO_LOGV(tag, message) omo_log_write(OMO_LOG_VERBOSE, tag, message)
#else
#define OMO_LOGV(tag, message) ((void)0)
#endif

#endif
