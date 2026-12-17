#include "ant-lib/elog-dpi-impl.h"
#include "ant-lib/elog.h"

#include <string.h>
#include <stdlib.h>

int ElogDpiImpl::elog_countlog_get(countlog_cell_t value[20])
{
    uint16_t    ret          = 0;
    elog_head_t heads[20]    = {0};
    uint16_t    infos_count  = 0;
    uint16_t    warns_count  = 0;
    uint16_t    errors_count = 0;

    memset(value, 0, sizeof(countlog_cell_t) * 20);

    ret = elog_countlog_get_counters(ELOG_ERROR_LEVEL, heads, 20);

    if (ret > 0 && ret <= 20)
    {
        errors_count = ret;
    }

    for (int i = 0; i < errors_count; i++)
    {
        memcpy(value[i].module, &heads[i].module, sizeof(uint32_t));
        value[i].code  = (int16_t)heads[i].code;
        value[i].count = (uint16_t)heads[i].count;
        value[i].level = (uint8_t)heads[i].level;
    }

    int remain_count = 20 - errors_count;

    if (remain_count <= 0)
    {
        return DPI_OK;
    }

    ret = elog_countlog_get_counters(ELOG_WARN_LEVEL, heads, remain_count);

    if (ret > 0 && ret <= remain_count && ret <= 20)
    {
        warns_count = ret;
    }

    int i, k;
    for (i = errors_count, k = 0; i < errors_count + warns_count; i++, k++)
    {
        memcpy(value[i].module, &heads[k].module, sizeof(uint32_t));
        value[i].code  = (int16_t)heads[k].code;
        value[i].count = (uint16_t)heads[k].count;
        value[i].level = (uint8_t)heads[k].level;
    }

    remain_count = remain_count - warns_count;

    if (remain_count <= 0)
    {
        return DPI_OK;
    }

    ret = elog_countlog_get_counters(ELOG_INFO_LEVEL, heads, remain_count);

    if (ret > 0 && ret <= remain_count && ret <= 20)
    {
        infos_count = ret;
    }

    for (i = errors_count + warns_count, k = 0; i < errors_count + warns_count + infos_count; i++, k++)
    {
        memcpy(value[i].module, &heads[k].module, sizeof(uint32_t));
        value[i].code  = (int16_t)heads[k].code;
        value[i].count = (uint16_t)heads[k].count;
        value[i].level = (uint8_t)heads[k].level;
    }

    return DPI_OK;
}

int ElogDpiImpl::elog_errors_get(countlog_cell_t value[20])
{
    elog_head_t heads[20] = {0};

    elog_countlog_get_counters(ELOG_ERROR_LEVEL, heads, 20);

    for (int i = 0; i < 20; i++)
    {
        memcpy(value[i].module, &heads[i].module, sizeof(uint32_t));
        value[i].code  = (int16_t)heads[i].code;
        value[i].count = (uint16_t)heads[i].count;
        value[i].level = (uint8_t)heads[i].level;
    }

    return DPI_OK;
}

int ElogDpiImpl::elog_warns_get(countlog_cell_t value[20])
{
    elog_head_t heads[20] = {0};

    elog_countlog_get_counters(ELOG_WARN_LEVEL, heads, 20);

    for (int i = 0; i < 20; i++)
    {
        memcpy(value[i].module, &heads[i].module, sizeof(uint32_t));
        value[i].code  = (int16_t)heads[i].code;
        value[i].count = (uint16_t)heads[i].count;
        value[i].level = (uint8_t)heads[i].level;
    }

    return DPI_OK;
}

int ElogDpiImpl::elog_events_get(countlog_cell_t value[20])
{
    elog_head_t heads[20] = {0};

    elog_countlog_get_counters(ELOG_INFO_LEVEL, heads, 20);

    for (int i = 0; i < 20; i++)
    {
        memcpy(value[i].module, &heads[i].module, sizeof(uint32_t));
        value[i].code  = (int16_t)heads[i].code;
        value[i].count = (uint16_t)heads[i].count;
        value[i].level = (uint8_t)heads[i].level;
    }

    return DPI_OK;
}

int ElogDpiImpl::elog_errors_count_get(uint32_t* value)
{
    *value = elog_countlog_get_number_of_errors();
    return DPI_OK;
}

int ElogDpiImpl::elog_warns_count_get(uint32_t* value)
{
    *value = elog_countlog_get_number_of_warns();
    return DPI_OK;
}

/** delete countlog */
int ElogDpiImpl::elog_delete_countlog_exec(elog_vd_elog_delete_countlog_resp_t* resp, uint32_t timeout_ms)
{
    resp->count = elog_countlog_delete_all_cells();
    return DPI_OK;
}

/** delete errors from countlog */
int ElogDpiImpl::elog_delete_errors_exec(elog_vd_elog_delete_errors_resp_t* resp, uint32_t timeout_ms)
{
    resp->count = elog_countlog_delete_cells(ELOG_ERROR_LEVEL);
    return DPI_OK;
}

/** delete warns from countlog */
int ElogDpiImpl::elog_delete_warns_exec(elog_vd_elog_delete_warns_resp_t* resp, uint32_t timeout_ms)
{
    resp->count = elog_countlog_delete_cells(ELOG_WARN_LEVEL);
    return DPI_OK;
}

int ElogDpiImpl::elog_set_timelog_level_exec(const elog_vd_elog_set_timelog_level_args_t* args, uint32_t timeout_ms)
{
    bool ret = elog_countlog_delete_cells((elog_levels_t)args->level);
    return DPI_OK ? ret : DPI_ERR_Failed;
}
