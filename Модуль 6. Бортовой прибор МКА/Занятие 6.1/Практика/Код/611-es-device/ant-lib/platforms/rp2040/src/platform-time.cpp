#include "ant-lib/platform-time.h"

uint32_t Time::get_ms()
{
    return ::time_us_64() / 1000;
}

uint64_t Time::get_us()
{
    return ::time_us_64();
}

void Time::sleep_ms(uint32_t ms)
{
    ::sleep_ms(ms);
}

void Time::sleep_us(uint64_t us)
{
    ::sleep_us(us);
}
