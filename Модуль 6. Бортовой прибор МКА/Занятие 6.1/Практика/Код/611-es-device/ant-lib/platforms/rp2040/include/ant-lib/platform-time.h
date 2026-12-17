#pragma once
#include "stdint.h"
#include "pico/stdlib.h"

// Interfaces
#include "ant-lib/pif-time.h"

class Time : public ITime
{
public:
    Time() {};

    uint32_t get_ms();
    uint64_t get_us();
    void     sleep_ms(uint32_t ms);
    void     sleep_us(uint64_t us);

private:
};
