// clang-format off

/* DO NOT CHANGE THIS FILE!
 * This is autogen file that describes ELOG-VD virtual device interface
 */

#include "ant-lib/elog-vd-dpi.h"

//==============================================================================
// Stubs
//==============================================================================

int ElogVdDpi::elog_countlog_get(countlog_cell_t[20])
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_errors_get(countlog_cell_t[20])
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_warns_get(countlog_cell_t[20])
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_events_get(countlog_cell_t[20])
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_errors_count_get(uint32_t*)
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_warns_count_get(uint32_t*)
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_delete_countlog_exec(elog_vd_elog_delete_countlog_resp_t*, uint32_t)
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_delete_errors_exec(elog_vd_elog_delete_errors_resp_t*, uint32_t)
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_delete_warns_exec(elog_vd_elog_delete_warns_resp_t*, uint32_t)
{
    return -DPI_ERR_Unsupported;
}

int ElogVdDpi::elog_set_timelog_level_exec(const elog_vd_elog_set_timelog_level_args_t*, uint32_t)
{
    return -DPI_ERR_Unsupported;
}

// clang-format on
