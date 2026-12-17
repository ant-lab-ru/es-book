#pragma once

#include "ant-lib/pif-gpio.h"
#include "ant-lib/pif-tick.h"
#include "ant-lib/pif-uart.h"

extern "C" {
#include "pif/gpio-pif.h"
#include "pif/i2c-pif.h"
#include "pif/spi-pif.h"
#include "pif/time-pif.h"
}

typedef struct
{
    ITick* tick;
    IGpio* led;
    IUart* usb;

    i2c_pif_t  bme280;
    spi_pif_t  lcd_spi;
    gpio_pif_t lcd_cs;
    gpio_pif_t lcd_dc;
    gpio_pif_t lcd_reset;
    gpio_pif_t lcd_backlight;
    time_pif_t time;
} es_pif_t;
