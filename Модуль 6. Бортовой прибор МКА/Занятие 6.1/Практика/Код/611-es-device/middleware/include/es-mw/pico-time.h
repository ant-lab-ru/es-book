#pragma once

#include "ant-lib/mif-time.h"
#include "ant-lib/pif-tick.h"

class PicoTime : public ITime
{
public:
    int init(ITick* tick);

    uint32_t   get_ms() override;
    uint64_t   get_micros() override;
    time_ccs_t get_ccs_time() override;

    void set_unix_s(double unix_s);
    bool synced();

private:
    ITick*  _tick      = nullptr;
    bool    _synced    = false;
    int64_t _offset_us = 0;
};
