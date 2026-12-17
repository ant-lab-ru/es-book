#pragma once

#include "stdint.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"

// Interfaces
#include "ant-lib/pif-gpio.h"

class Gpio : public IGpio
{
public:
    Gpio(uint16_t GPIO_Pin) : _pin(GPIO_Pin) {};

    void put(bool value);
    bool get();
    void toggle();
    void blink(uint16_t count, uint16_t period_ms);

private:
    uint16_t _pin;
};
