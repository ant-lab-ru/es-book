#pragma once

#include <stdint.h>
#include <stdarg.h>

#include "ant-lib/elog-types.h"

#include "ant-lib/pif-tick.h"

class ElogTimelog
{
public:
    bool init(ILoggerElog* logger, ITick* tick, elog_levels_t default_level, bool drop_if_ovf);

    bool set_level(elog_levels_t timelog_level);
    bool set_level_logger(elog_levels_t timelog_level, ILoggerElog* new_logger);
    bool add_route(const char* module, ILoggerElog* new_logger);
    bool delete_route(const char* module);
    bool delete_all_routes();

    void timelog(const char* module, int16_t code, elog_levels_t level, uint16_t count, const char* fmt, va_list arg);

private:
    // true if timelog successfully inited
    bool _active = false;

    // stop timelog for a specific error if it counter ovf
    bool   _drop_if_ovf = true;
    ITick* _tick        = nullptr;

    // buffer to fill report message
    char _buffer[ELOG_REPORT_MAX_LEN] = {0};

    // logger array to log every level througth specified loggeer
    ILoggerElog* _logger[ELOG_LEVELS_COUNT] = {0};

    // custom routes for modules
    elog_route_t _route[ELOG_ROUTES_MAX_COUNT] = {};

    // enable array to set verbosity
    bool _en[ELOG_LEVELS_COUNT] = {0};
};
