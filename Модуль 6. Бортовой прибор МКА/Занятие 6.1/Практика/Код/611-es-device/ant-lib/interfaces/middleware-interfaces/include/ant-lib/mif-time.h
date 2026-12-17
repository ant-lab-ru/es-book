#pragma once
#include <cstdint>
#include "ant-lib/time-ccs.h"

class ITime
{
public:
    virtual uint32_t   get_ms()       = 0;
    virtual uint64_t   get_micros()   = 0;
    virtual time_ccs_t get_ccs_time() = 0;
};
