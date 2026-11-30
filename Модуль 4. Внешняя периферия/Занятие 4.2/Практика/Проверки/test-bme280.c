#include "bme280-driver.h"
#include "host-tests/bme280-model.h"

/* Проверки нужны и при сборке Release. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void init_valid_device(bme280_t *sensor)
{
    assert(bme280_init(sensor) == BME280_OK);
    assert(sensor->_init);
}

static void init_wrong_device(bme280_t *sensor)
{
    init_valid_device(sensor);
    bme280_model_t *model = sensor->interface;
    model->chip_id = 0x00;

    assert(bme280_init(sensor) == BME280_WRONG_DEVICE);
    assert(!sensor->_init && !sensor->ready);
}

static void check_id(bme280_t *sensor)
{
    init_valid_device(sensor);
    assert(bme280_check_id(sensor) == BME280_OK);

    bme280_model_t *model = sensor->interface;
    model->chip_id = 0x00;
    assert(bme280_check_id(sensor) == BME280_WRONG_DEVICE);
}

static void read_id(bme280_t *sensor)
{
    init_valid_device(sensor);
    uint8_t id = 0;
    assert(bme280_read_reg(sensor, 0xd0, &id, 1) == BME280_OK);
    assert(id == 0x60);
}

static void read_before_init(bme280_t *sensor)
{
    uint8_t id = 0xaa;
    assert(bme280_read_reg(sensor, 0xd0, &id, 1) == BME280_NOT_INITIALIZED);
    assert(id == 0xaa);
}

static void init_calibration(bme280_t *sensor)
{
    init_valid_device(sensor);
    assert(sensor->ready);
    assert(sensor->calibration.dig_T1 == 27504 && sensor->calibration.dig_T3 == -1000);
    assert(sensor->calibration.dig_H1 == 75 && sensor->calibration.dig_H4 == 300);
    assert(sensor->calibration.dig_H5 == -50 && sensor->calibration.dig_H6 == -10);
}

static void write_reg(bme280_t *sensor)
{
    init_valid_device(sensor);
    assert(bme280_write_reg(sensor, 0xf2, 0) == BME280_OK);

    uint8_t ctrl_hum = 0xff;
    assert(bme280_read_reg(sensor, 0xf2, &ctrl_hum, 1) == BME280_OK);
    assert(ctrl_hum == 0);
    assert(!sensor->ready);

    bme280_raw_t raw = {0};
    assert(bme280_measure_raw(sensor, &raw) == BME280_BAD_ARGUMENT);
}

static void check_raw(const bme280_raw_t *raw, uint16_t humidity)
{
    assert(raw->temperature == 519888);
    assert(raw->pressure == 415148);
    assert(raw->humidity == humidity);
}

static void raw_fresh(bme280_t *sensor)
{
    init_valid_device(sensor);
    bme280_raw_t raw = {0};
    assert(bme280_measure_raw(sensor, &raw) == BME280_OK);
    check_raw(&raw, 25000);

    bme280_model_t *model = sensor->interface;
    model->next_humidity = 28000;
    assert(bme280_measure_raw(sensor, &raw) == BME280_OK);
    check_raw(&raw, 28000);
}

static void raw_io_error(bme280_t *sensor)
{
    init_valid_device(sensor);
    bme280_model_t *model = sensor->interface;
    model->fail_data_read = true;

    bme280_raw_t raw = {.temperature = 1, .pressure = 2, .humidity = 3};
    assert(bme280_measure_raw(sensor, &raw) == BME280_IO_ERROR);
    assert(raw.temperature == 1 && raw.pressure == 2 && raw.humidity == 3);
    assert(!sensor->ready);
}

static void raw_timeout_recovery(bme280_t *sensor)
{
    init_valid_device(sensor);
    bme280_model_t *model = sensor->interface;
    model->measurement_stuck = true;

    bme280_raw_t raw = {.temperature = 1, .pressure = 2, .humidity = 3};
    assert(bme280_measure_raw(sensor, &raw) == BME280_TIMEOUT);
    assert(strcmp(model->last_message, "Истекло время ожидания измерения") == 0);
    assert(raw.temperature == 1 && raw.pressure == 2 && raw.humidity == 3);
    assert(!sensor->ready);

    init_valid_device(sensor);
    model->measurement_stuck = false;
    model->next_humidity = 30000;
    assert(bme280_measure_raw(sensor, &raw) == BME280_OK);
    check_raw(&raw, 30000);
}

static void measure_compensation(bme280_t *sensor)
{
    init_valid_device(sensor);
    bme280_sample_t sample = {0};
    assert(bme280_measure(sensor, &sample) == BME280_OK);
    assert(sample.temperature_centi_c == 2508);
    assert(sample.pressure_pa == 100653);
    assert(sample.humidity_milli_pct == 32504);
    printf("T=%ld P=%lu H=%lu\n", (long)sample.temperature_centi_c,
           (unsigned long)sample.pressure_pa, (unsigned long)sample.humidity_milli_pct);

    bme280_model_t *model = sensor->interface;
    model->next_humidity = 0;
    assert(bme280_measure(sensor, &sample) == BME280_OK);
    assert(sample.humidity_milli_pct == 0);

    model->next_humidity = UINT16_MAX;
    assert(bme280_measure(sensor, &sample) == BME280_OK);
    assert(sample.humidity_milli_pct == 100000);
}

static void measure_io_error(bme280_t *sensor)
{
    init_valid_device(sensor);
    bme280_model_t *model = sensor->interface;
    model->fail_data_read = true;

    bme280_sample_t sample = {
        .temperature_centi_c = -123,
        .pressure_pa = 100000,
        .humidity_milli_pct = 20000,
    };
    assert(bme280_measure(sensor, &sample) == BME280_IO_ERROR);
    assert(sample.temperature_centi_c == -123);
    assert(sample.pressure_pa == 100000);
    assert(sample.humidity_milli_pct == 20000);
}

static const struct {
    const char *name;
    void (*run)(bme280_t *sensor);
} tests[] = {
    {"stage-1-init", init_valid_device},
    {"stage-1-init-wrong-device", init_wrong_device},
    {"stage-1-check-id", check_id},
    {"stage-1-read-id", read_id},
    {"stage-1-read-before-init", read_before_init},
    {"stage-2-write-reg", write_reg},
    {"stage-2-raw-fresh", raw_fresh},
    {"stage-2-raw-io-error", raw_io_error},
    {"stage-2-raw-timeout-recovery", raw_timeout_recovery},
    {"stage-3-init-calibration", init_calibration},
    {"stage-3-measure-compensation", measure_compensation},
    {"stage-3-measure-io-error", measure_io_error},
};

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "test-bme280 <scenario>\n");
        return 2;
    }

    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i)
    {
        if (strcmp(argv[1], tests[i].name) != 0)
            continue;

        bme280_model_t model;
        bme280_model_init(&model);
        bme280_t sensor = {
            .interface = &model,
            .read = bme280_model_read,
            .write = bme280_model_write,
            .time_us = bme280_model_time_us,
            .log = bme280_model_log,
        };
        tests[i].run(&sensor);
        return 0;
    }

    fprintf(stderr, "Unknown scenario: %s\n", argv[1]);
    return 2;
}
