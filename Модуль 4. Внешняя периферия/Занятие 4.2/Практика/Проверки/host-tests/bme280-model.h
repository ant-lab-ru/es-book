#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t registers[256];
    uint64_t now_us;
    uint64_t ready_at_us;
    char last_message[96];

    uint8_t chip_id;
    uint16_t next_humidity;
    bool fail_data_read;
    bool measurement_stuck;
} bme280_model_t;

void bme280_model_init(bme280_model_t *model);
bool bme280_model_read(void *context, uint8_t reg, uint8_t *buffer, size_t length);
bool bme280_model_write(void *context, uint8_t reg, const uint8_t *data, size_t size);
uint64_t bme280_model_time_us(void *context);
void bme280_model_log(void *context, const char *message);
