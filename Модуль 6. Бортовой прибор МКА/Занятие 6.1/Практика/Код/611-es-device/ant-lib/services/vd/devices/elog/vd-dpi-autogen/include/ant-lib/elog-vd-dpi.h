// clang-format off

/* DO NOT CHANGE THIS FILE!
 * This is autogen file that describes ELOG-VD virtual device interface
 */

#pragma once

#include <stdint.h>

#include "ant-lib/dpi-rc.h"

//==============================================================================
// Contract
//==============================================================================

/* Folded from what this description declares, by the rules of PSIG 1. */
#define ELOG_VD_DPI_PSIG 0xaea4e12au

//==============================================================================
// Custom types
//==============================================================================

typedef struct
{
    char     module[4];
    int16_t  code;
    uint16_t count;
    uint8_t  level;
    uint8_t  reserved;
} countlog_cell_t;

//==============================================================================
// Action arguments
//==============================================================================

typedef struct
{
    uint8_t level;
} elog_vd_elog_set_timelog_level_args_t;

//==============================================================================
// Action responses
//==============================================================================

typedef struct
{
    uint32_t count;
} elog_vd_elog_delete_countlog_resp_t;

typedef struct
{
    uint32_t count;
} elog_vd_elog_delete_errors_resp_t;

typedef struct
{
    uint32_t count;
} elog_vd_elog_delete_warns_resp_t;

//==============================================================================
// Layout
//==============================================================================

static_assert(sizeof(countlog_cell_t) == 10, "countlog_cell_t layout changed");

//==============================================================================
// ElogVdDpi definition
//==============================================================================

class ElogVdDpi
{
public:
    virtual int elog_countlog_get(countlog_cell_t value[20]);

    virtual int elog_errors_get(countlog_cell_t value[20]);

    virtual int elog_warns_get(countlog_cell_t value[20]);

    virtual int elog_events_get(countlog_cell_t value[20]);

    virtual int elog_errors_count_get(uint32_t* value);

    virtual int elog_warns_count_get(uint32_t* value);

    /** delete countlog */
    virtual int elog_delete_countlog_exec(elog_vd_elog_delete_countlog_resp_t* resp, uint32_t timeout_ms);

    /** delete errors from countlog */
    virtual int elog_delete_errors_exec(elog_vd_elog_delete_errors_resp_t* resp, uint32_t timeout_ms);

    /** delete warns from countlog */
    virtual int elog_delete_warns_exec(elog_vd_elog_delete_warns_resp_t* resp, uint32_t timeout_ms);

    virtual int elog_set_timelog_level_exec(const elog_vd_elog_set_timelog_level_args_t* args, uint32_t timeout_ms);
};

// clang-format on
