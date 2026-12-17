#pragma once
#include <stdint.h>

class ITick
{
public:
    virtual uint32_t get_ms()              = 0;
    virtual uint64_t get_us()              = 0;
    virtual void     sleep_ms(uint32_t ms) = 0;
    virtual void     sleep_us(uint32_t us) = 0;
};
