#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef size_t (*spi_pif_write_t)(void *context, const uint8_t *data, size_t size);
typedef size_t (*spi_pif_read_t)(void *context, uint8_t *buffer, size_t length);

typedef struct
{
    void *context;
    spi_pif_read_t read;
    spi_pif_write_t write;
} spi_pif_t;
