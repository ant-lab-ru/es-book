#pragma once

#include "ant-lib/elog-vd-dpi.h"

class ElogDpiImpl : public ElogVdDpi
{
public:
    int elog_countlog_get(countlog_cell_t value[20]) override;
    int elog_errors_get(countlog_cell_t value[20]) override;
    int elog_warns_get(countlog_cell_t value[20]) override;
    int elog_events_get(countlog_cell_t value[20]) override;
    int elog_errors_count_get(uint32_t* value) override;
    int elog_warns_count_get(uint32_t* value) override;
    /** delete countlog */
    int elog_delete_countlog_exec(elog_vd_elog_delete_countlog_resp_t* resp, uint32_t timeout_ms) override;
    /** delete errors from countlog */
    int elog_delete_errors_exec(elog_vd_elog_delete_errors_resp_t* resp, uint32_t timeout_ms) override;
    /** delete warns from countlog */
    int elog_delete_warns_exec(elog_vd_elog_delete_warns_resp_t* resp, uint32_t timeout_ms) override;
    int elog_set_timelog_level_exec(const elog_vd_elog_set_timelog_level_args_t* args, uint32_t timeout_ms) override;

private:
};
