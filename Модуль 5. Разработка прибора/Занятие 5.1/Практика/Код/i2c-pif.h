#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef bool (*i2c_pif_read_t)(void *context, uint8_t reg, uint8_t *buffer, size_t length);
typedef bool (*i2c_pif_write_t)(void *context, uint8_t reg, const uint8_t *data, size_t size);

typedef struct
{
    void *context;
    i2c_pif_read_t read;
    i2c_pif_write_t write;
} i2c_pif_t;
