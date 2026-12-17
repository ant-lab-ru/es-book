#include "es-mw/pico-time.h"

#include <time.h>

int PicoTime::init(ITick* tick)
{
    _tick = tick;
    return 0;
}

uint32_t PicoTime::get_ms()
{
    return _tick->get_ms();
}

uint64_t PicoTime::get_micros()
{
    return _tick->get_us();
}

time_ccs_t PicoTime::get_ccs_time()
{
    time_ccs_t out = {0};
    if (!_synced)
    {
        return out;
    }

    int64_t us = (int64_t)_tick->get_us() + _offset_us;
    if (us < 0)
    {
        return out;
    }

    time_t    tt = (time_t)(us / 1000000);
    struct tm g;
    gmtime_r(&tt, &g);

    out.year   = (uint16_t)(g.tm_year + 1900);
    out.month  = (uint8_t)(g.tm_mon + 1);
    out.day    = (uint8_t)g.tm_mday;
    out.hour   = (uint8_t)g.tm_hour;
    out.minute = (uint8_t)g.tm_min;
    out.second = (uint8_t)g.tm_sec;
    return out;
}

void PicoTime::set_unix_s(double unix_s)
{
    _offset_us = (int64_t)(unix_s * 1e6) - (int64_t)_tick->get_us();
    _synced    = true;
}

bool PicoTime::synced()
{
    return _synced;
}
