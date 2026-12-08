#pragma once

#include "pif/gpio-pif.h"
#include "pif/spi-pif.h"

typedef struct
{
    spi_pif_t *spi;
    gpio_pif_t *cs;
    gpio_pif_t *dc;
} ili9341_bus_t;

bool ili9341_bus_write_command(const ili9341_bus_t *bus, uint8_t command, const uint8_t *data, size_t size);
bool ili9341_bus_read_command(const ili9341_bus_t *bus, uint8_t command, uint8_t *buffer, size_t length);
bool ili9341_bus_begin_write(const ili9341_bus_t *bus, uint8_t command);
bool ili9341_bus_write_data(const ili9341_bus_t *bus, const uint8_t *data, size_t size);
void ili9341_bus_end(const ili9341_bus_t *bus);
