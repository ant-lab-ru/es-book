#include "ant-lib/elog-timelog.h"

#include <string.h>
#include <stdio.h>

bool ElogTimelog::init(ILoggerElog* logger, ITick* tick, elog_levels_t default_level, bool drop_if_ovf)
{
    _active = false;

    memset(_en, 0, sizeof(_en));
    memset(_logger, 0, sizeof(_logger));
    memset(_route, 0, sizeof(_route));

    if (!logger || !tick)
    {
        return false;
    }

    for (int i = 0; i < ELOG_LEVELS_COUNT; i++)
    {
        _logger[i] = logger;

        _en[i] = (i <= default_level) ? true : false;
    }

    _drop_if_ovf = drop_if_ovf;
    _tick        = tick;
    _active      = true;

    return true;
}

bool ElogTimelog::set_level(elog_levels_t timelog_level)
{
    if (!_active)
    {
        return false;
    }

    for (int i = 0; i < ELOG_LEVELS_COUNT; i++)
    {
        _en[i] = (i <= timelog_level) ? true : false;
    }

    return true;
}

bool ElogTimelog::set_level_logger(elog_levels_t timelog_level, ILoggerElog* new_logger)
{
    if (!_active)
    {
        return false;
    }

    if (!new_logger || timelog_level >= ELOG_LEVELS_COUNT)
    {
        return false;
    }

    _logger[timelog_level] = new_logger;
    return true;
}

bool ElogTimelog::add_route(const char* module, ILoggerElog* new_logger)
{
    if (!_active)
    {
        return false;
    }

    if (!module || !new_logger)
    {
        return false;
    }

    for (int i = 0; i < ELOG_ROUTES_MAX_COUNT; i++)
    {
        if (_route[i].logger)
        {
            continue;
        }

        _route[i].logger = new_logger;
        _route[i].module = *(uint32_t*)module;
        return true;
    }

    return false;
}

bool ElogTimelog::delete_route(const char* module)
{
    if (!_active)
    {
        return false;
    }

    if (!module)
    {
        return false;
    }

    for (int i = 0; i < ELOG_ROUTES_MAX_COUNT; i++)
    {
        if (_route[i].module == *(uint32_t*)module)
        {
            _route[i].logger = nullptr;
            _route[i].module = 0;
        }
    }

    return true;
}

bool ElogTimelog::delete_all_routes()
{
    if (!_active)
    {
        return false;
    }

    memset(_route, 0, sizeof(_route));
    return true;
}

void ElogTimelog::timelog(const char* module, int16_t code, elog_levels_t level, uint16_t count, const char* fmt,
                          va_list arg)
{
    if (!_active)
    {
        return;
    }

    if (_drop_if_ovf && count >= ELOG_COUNT_MAX_VALUE)
    {
        return; // Log overflow
    }

    if (level >= ELOG_LEVELS_COUNT || !module)
    {
        return; // Invalid level
    }

    if (!_en[level])
    {
        return; // Count log for this level off
    }

    uint32_t uptime = _tick->get_ms();

    elog_head_t head = {*(uint32_t*)module, code, level, count, uptime};
    memcpy(_buffer, &head, sizeof(elog_head_t));
    int len = sizeof(elog_head_t);

    int vsp_rc = vsnprintf(&_buffer[ELOG_REPORT_BASE_LEN], ELOG_REPORT_MSG_MAX_LEN, fmt, arg);

    if (vsp_rc >= 0 && vsp_rc < ELOG_REPORT_MSG_MAX_LEN)
    {
        len += vsp_rc;
    }

    for (int i = 0; i < ELOG_ROUTES_MAX_COUNT; i++)
    {
        if (_route[i].module != *(uint32_t*)module)
        {
            continue;
        }

        if (_route[i].logger)
        {
            _route[i].logger->log(_buffer, len);
        }

        return;
    }

    if (_logger[level])
    {
        _logger[level]->log(_buffer, len);
    }

    return;
}
