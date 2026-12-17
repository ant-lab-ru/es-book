#pragma once

#include <stdint.h>

#include "ant-lib/pif-tick.h"
#include "ant-lib/elog-types.h"
#include "ant-lib/elog-logger-if.h"

/*
 *  .----------------------------------------------------------------------------------------.
 *  | module | code | level | count | uptime |                   format string               |
 *  |     32 |   16 |     2 |    14 |     32 |                                               |
 *  |----------------------------------------|-----------------------------------------------|
 *  |            12 bytes: head              | up to ELOG_REPORT_MSG_MAX_LEN bytes: optional |
 *  `----------------------------------------------------------------------------------------`
 */

/*  CELL STRUCTURE
 *  .----------------------------------.
 *  | module |  code  |  level | count |
 *  |----------------------------------|
 *  | Cell 8 bytes. Count up to 16383  |
 *  `----------------------------------`
 */

#define ELOG_NAME(name) static constexpr char ELOG_NAME_[ELOG_MODULE_NAME_MAX_LEN + 1] = name;

/**
 * @brief Detailed debugging output.
 *
 * DEBUG used for debug devices before target using or for imitators.
 *
 *
 * Description of the stages of data processing.
 * "Recv 10 bytes from 127.0.0.1:34000"
 * "Frame check done"
 * "Send 24 bytes to 127.0.0.1:32111"
 *
 */
#if ELOG_DEBUG_FMT_ON
#define ELOG_DEBUG(...) elog_timelog(ELOG_NAME_, 0, ELOG_DEBUG_LEVEL, 0, __VA_ARGS__);
#elif
#define ELOG_DEBUG(f, ...)
#endif

/**
 * @brief Key points of the code executing.
 * "Connection created"
 * "File 'pig.png' transfered to 127.0.0.1"
 * "Action 'do measure' complited"
 *
 * Listing must not include frame rate or bytes rate messages
 */
#if ELOG_INFO_FMT_ON
#define ELOG_INFO(...) elog_timelog(ELOG_NAME_, 0, ELOG_INFO_LEVEL, 0, __VA_ARGS__);
#elif
#define ELOG_INFO(f, ...)
#endif

#if ELOG_EVENT_FMT_ON
#define ELOG_EVENT(code) elog_countlog(ELOG_NAME_, code, ELOG_INFO_LEVEL);
#elif
#define ELOG_EVENT(code)
#endif

#if ELOG_WARN_FMT_ON
#define ELOG_WARN(code, ...) \
    elog_timelog(ELOG_NAME_, code, ELOG_WARN_LEVEL, elog_countlog(ELOG_NAME_, code, ELOG_WARN_LEVEL), __VA_ARGS__);
#elif
#define ELOG_WARN(code, ...) elog_countlog(ELOG_NAME_, code, ELOG_WARN_LEVEL);
#endif

#if ELOG_ERROR_FMT_ON
#define ELOG_ERROR(code, ...) \
    elog_timelog(ELOG_NAME_, code, ELOG_ERROR_LEVEL, elog_countlog(ELOG_NAME_, code, ELOG_ERROR_LEVEL), __VA_ARGS__);
#elif
#define ELOG_ERROR(code, ...) elog_countlog(ELOG_NAME_, code, ELOG_ERROR_LEVEL);
#endif

// Timelog API
bool elog_timelog_init(ILoggerElog* logger, ITick* tick, elog_levels_t default_level = ELOG_INFO_LEVEL,
                       bool drop_if_ovf = true);

bool elog_timelog_set_level(elog_levels_t timelog_level);
bool elog_timelog_set_level_logger(elog_levels_t timelog_level, ILoggerElog* new_logger);
bool elog_timelog_add_route(const char* module, ILoggerElog* new_logger);
bool elog_timelog_delete_route(const char* module);
bool elog_timelog_delete_all_routes();

// Countlog API
bool     elog_countlog_set_level(elog_levels_t countlog_level);
uint16_t elog_countlog_get_counters(elog_levels_t level, elog_head_t* buffer, uint16_t number_of_cells);

uint32_t elog_countlog_get_number_of_errors();
uint32_t elog_countlog_get_number_of_warns();

uint32_t elog_countlog_delete_cells(elog_levels_t level_to_delete);
uint32_t elog_countlog_delete_all_cells();

// Internal API
uint16_t elog_countlog(const char* module, int16_t code, elog_levels_t level);
void     elog_timelog(const char* module, int16_t code, elog_levels_t level, uint16_t count, const char* fmt, ...);
