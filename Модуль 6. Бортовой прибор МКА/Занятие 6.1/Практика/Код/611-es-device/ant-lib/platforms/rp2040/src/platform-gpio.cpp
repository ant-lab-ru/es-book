#include "ant-lib/platform-gpio.h"

void Gpio::put(bool value)
{
    gpio_put(_pin, value);
}

bool Gpio::get()
{
    return gpio_get(_pin);
}

void Gpio::toggle()
{
    gpio_put(_pin, !gpio_get(_pin));
}

void Gpio::blink(uint16_t count, uint16_t period_ms)
{
    for (int i = 0; i < 2 * count; i++)
    {
        toggle();
        sleep_ms(period_ms / 2);
    }
}
