#pragma once

#include <stdint.h>

class IMutex
{
public:
    virtual bool lock(uint32_t timeout_ms = UINT32_MAX) = 0;
    virtual void unlock()                               = 0;
};
