#include "es-platform.h"
#include "board-pif.h"

#include "hardware/gpio.h"
#include "pico/stdlib.h"

EsPlatform::EsPlatform()
    : led(PICO_DEFAULT_LED_PIN)
{
}

es_pif_t EsPlatform::init()
{
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    led.put(true);

    usb.init();

    es_pif_t p = {};
    p.tick     = &tick;
    p.led      = &led;
    p.usb      = &usb;
    board_pif_init(&p);
    return p;
}
