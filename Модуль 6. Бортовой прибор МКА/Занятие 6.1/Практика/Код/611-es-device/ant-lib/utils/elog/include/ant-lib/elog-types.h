#pragma once

#include <stdint.h>
#include "elog-logger-if.h"

constexpr uint8_t  ELOG_MODULE_NAME_MAX_LEN = 4;
constexpr uint8_t  ELOG_REPORT_BASE_LEN     = 12;
constexpr uint16_t ELOG_REPORT_MAX_LEN      = 512;
constexpr uint16_t ELOG_REPORT_MSG_MAX_LEN  = ELOG_REPORT_MAX_LEN - ELOG_REPORT_BASE_LEN;

constexpr uint16_t ELOG_COUNT_MAX_VALUE = 16383;

constexpr uint8_t ELOG_ROUTES_MAX_COUNT = 8;

#ifndef ELOG_REPORT_CELLS_COUNT
#define ELOG_REPORT_CELLS_COUNT 64 // one cell 8 bytes, total 512 bytes
#endif

typedef enum : uint8_t
{
    ELOG_ERROR_LEVEL  = 0,
    ELOG_WARN_LEVEL   = 1,
    ELOG_INFO_LEVEL   = 2,
    ELOG_DEBUG_LEVEL  = 3,
    ELOG_LEVELS_COUNT = 4,
} elog_levels_t;

/**
 * @brief Compile time constans for excluding log messages from binary file to
 * save free flash space.
 */

#ifndef ELOG_DEBUG_FMT_ON
#define ELOG_DEBUG_FMT_ON 1
#endif

#ifndef ELOG_INFO_FMT_ON
#define ELOG_INFO_FMT_ON 1
#endif

#ifndef ELOG_EVENT_FMT_ON
#define ELOG_EVENT_FMT_ON 1
#endif

#ifndef ELOG_ERROR_FMT_ON
#define ELOG_ERROR_FMT_ON 1
#endif

#ifndef ELOG_WARN_FMT_ON
#define ELOG_WARN_FMT_ON 1
#endif

#pragma pack(push, 1)
typedef struct
{
    uint32_t module;
    int16_t  code;
    uint16_t level : 2;
    uint16_t count : 14;
    uint32_t uptime;
} elog_head_t;
#pragma pack(pop)

typedef struct
{
    uint32_t     module;
    ILoggerElog* logger;
} elog_route_t;
