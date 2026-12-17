#include "pico-tick.h"

#include "pico/stdlib.h"

uint32_t PicoTick::get_ms()
{
    return (uint32_t)(time_us_64() / 1000);
}

uint64_t PicoTick::get_us()
{
    return time_us_64();
}

void PicoTick::sleep_ms(uint32_t ms)
{
    ::sleep_ms(ms);
}

void PicoTick::sleep_us(uint32_t us)
{
    ::sleep_us(us);
}
