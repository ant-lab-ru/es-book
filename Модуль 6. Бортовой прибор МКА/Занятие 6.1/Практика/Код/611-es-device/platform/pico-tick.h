#pragma once

#include "ant-lib/pif-tick.h"

class PicoTick : public ITick
{
public:
    uint32_t get_ms() override;
    uint64_t get_us() override;
    void     sleep_ms(uint32_t ms) override;
    void     sleep_us(uint32_t us) override;
};
