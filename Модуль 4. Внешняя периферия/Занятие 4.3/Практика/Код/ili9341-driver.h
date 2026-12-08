#pragma once

#include "ili9341/ili9341-bus.h"

#include "pif/time-pif.h"
#include "mif/display-mif.h"

#define ILI9341_WIDTH 240
#define ILI9341_HEIGHT 320

typedef struct
{
    ili9341_bus_t bus;

    gpio_pif_t *reset;
    gpio_pif_t *backlight;
    time_pif_t *time;
} ili9341_driver_t;

void ili9341_init(ili9341_driver_t *driver, display_mif_t *display,
                  spi_pif_t *spi, gpio_pif_t *cs, gpio_pif_t *dc,
                  gpio_pif_t *reset, gpio_pif_t *backlight, time_pif_t *time);
bool ili9341_start(const ili9341_driver_t *driver);

bool ili9341_read_id(const ili9341_driver_t *driver, uint16_t *id);
bool ili9341_bus_test(const ili9341_driver_t *driver);

void ili9341_set_backlight(const ili9341_driver_t *driver, bool enabled);
bool ili9341_write_command(const ili9341_driver_t *driver, uint8_t command, const uint8_t *data, size_t size);
bool ili9341_read_command(const ili9341_driver_t *driver, uint8_t command, uint8_t *buffer, size_t length);

bool ili9341_display_write(void *context, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                           const uint32_t *pixels);
bool ili9341_display_fill(void *context, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          uint32_t color);
