#include "ant-lib/elog.h"
#include "ant-lib/elog-countlog.h"
#include "ant-lib/elog-timelog.h"

#include <stdarg.h>
#include <string.h>
#include <stdio.h>

static ElogCountlog _elog_countlog;
static ElogTimelog  _elog_timelog;

bool elog_timelog_init(ILoggerElog* logger, ITick* tick, elog_levels_t default_level, bool drop_if_ovf)
{
    return _elog_timelog.init(logger, tick, default_level, drop_if_ovf);
}

bool elog_timelog_set_level(elog_levels_t timelog_level)
{
    return _elog_timelog.set_level(timelog_level);
}

bool elog_timelog_set_level_logger(elog_levels_t timelog_level, ILoggerElog* new_logger)
{
    return _elog_timelog.set_level_logger(timelog_level, new_logger);
}

bool elog_timelog_add_route(const char* module, ILoggerElog* new_logger)
{
    return _elog_timelog.add_route(module, new_logger);
}

bool elog_timelog_delete_route(const char* module)
{
    return _elog_timelog.delete_route(module);
}

bool elog_timelog_delete_all_routes()
{
    return _elog_timelog.delete_all_routes();
}

bool elog_countlog_set_level(elog_levels_t countlog_level)
{
    return _elog_countlog.set_level(countlog_level);
}

uint16_t elog_countlog(const char* module, int16_t code, elog_levels_t level)
{
    return _elog_countlog.countlog(module, code, level);
}

void elog_timelog(const char* module, int16_t code, elog_levels_t level, uint16_t count, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    _elog_timelog.timelog(module, code, level, count, fmt, ap);
    va_end(ap);
}

uint16_t elog_countlog_get_counters(elog_levels_t level, elog_head_t* buffer, uint16_t number_of_cells)
{
    return _elog_countlog.get_counters(level, buffer, number_of_cells);
}

uint32_t elog_countlog_get_number_of_errors()
{
    return _elog_countlog.get_number_of_errors();
}

uint32_t elog_countlog_get_number_of_warns()
{
    return _elog_countlog.get_number_of_warnings();
}

uint32_t elog_countlog_delete_cells(elog_levels_t level_to_delete)
{
    return _elog_countlog.delete_cells(level_to_delete);
}

uint32_t elog_countlog_delete_all_cells()
{
    return _elog_countlog.delete_all_cells();
}
