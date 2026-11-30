#include "bme280-model.h"

#include <stdio.h>
#include <string.h>

enum {
    CAL_TP_H1 = 0x88,
    CHIP_ID = 0xd0,
    RESET = 0xe0,
    CAL_H2_H6 = 0xe1,
    CTRL_HUM = 0xf2,
    STATUS = 0xf3,
    CTRL_MEAS = 0xf4,
    CONFIG = 0xf5,
    PRESS = 0xf7,
    TEMP = 0xfa,
    HUM = 0xfd,

    IM_UPDATE = 1,
    MEASURING = 1 << 3,
    MODE_MASK = 3,
    RESET_US = 3000,
    MEASUREMENT_US = 9000,
    CLOCK_STEP_US = 100,
};

static const uint8_t cal_tp_h1[] = {
    0x70, 0x6b, 0x43, 0x67, 0x18, 0xfc, 0x7d, 0x8e, 0x43, 0xd6,
    0xd0, 0x0b, 0x27, 0x0b, 0x8c, 0x00, 0xf9, 0xff, 0x8c, 0x3c,
    0xf8, 0xc6, 0x70, 0x17, 0x00, 0x4b,
};
static const uint8_t cal_h2_h6[] = {0x6a, 1, 0, 0x12, 0xec, 0xfc, 0xf6};

static void load_calibration(bme280_model_t *model)
{
    memcpy(model->registers + CAL_TP_H1, cal_tp_h1, sizeof cal_tp_h1);
    memcpy(model->registers + CAL_H2_H6, cal_h2_h6, sizeof cal_h2_h6);
}

static void reset_registers(bme280_model_t *model)
{
    memset(model->registers, 0, sizeof model->registers);
    model->registers[CHIP_ID] = model->chip_id;
    model->registers[PRESS] = 0x80;
    model->registers[TEMP] = 0x80;
    model->registers[HUM] = 0x80;
}

void bme280_model_init(bme280_model_t *model)
{
    *model = (bme280_model_t){.chip_id = 0x60, .next_humidity = 25000};
    reset_registers(model);
    load_calibration(model);
}

static void update(bme280_model_t *model)
{
    uint8_t *regs = model->registers;
    if (model->now_us < model->ready_at_us)
        return;

    if (regs[STATUS] & IM_UPDATE)
    {
        load_calibration(model);
        regs[STATUS] = 0;
    }
    if ((regs[STATUS] & MEASURING) && !model->measurement_stuck)
    {
        const uint8_t pressure[] = {0x65, 0x5a, 0xc0};
        const uint8_t temperature[] = {0x7e, 0xed, 0x00};
        if (regs[CTRL_MEAS] & 0x1c)
            memcpy(regs + PRESS, pressure, sizeof pressure);
        if (regs[CTRL_MEAS] & 0xe0)
            memcpy(regs + TEMP, temperature, sizeof temperature);
        if (regs[CTRL_HUM] & 7)
        {
            regs[HUM] = (uint8_t)(model->next_humidity >> 8);
            regs[HUM + 1] = (uint8_t)model->next_humidity;
        }
        regs[CTRL_MEAS] &= (uint8_t)~MODE_MASK;
        regs[STATUS] = 0;
    }
}

bool bme280_model_read(void *context, uint8_t reg, uint8_t *buffer, size_t length)
{
    bme280_model_t *model = context;
    if (!length || length > sizeof model->registers - reg)
        return false;

    update(model);
    if (reg == PRESS && model->fail_data_read)
    {
        model->fail_data_read = false;
        memset(buffer, 0xff, length);
        return false;
    }
    model->registers[CHIP_ID] = model->chip_id;
    memcpy(buffer, model->registers + reg, length);
    return true;
}

bool bme280_model_write(void *context, uint8_t reg, const uint8_t *data, size_t size)
{
    bme280_model_t *model = context;
    if (size != 1)
        return false;

    update(model);
    if (reg == RESET && data[0] == 0xb6)
    {
        reset_registers(model);
        model->registers[STATUS] = IM_UPDATE;
        model->ready_at_us = model->now_us + RESET_US;
        return true;
    }
    if (model->registers[STATUS] != 0)
        return true;

    switch (reg)
    {
    case CONFIG:
    case CTRL_HUM:
        model->registers[reg] = data[0];
        return true;
    case CTRL_MEAS:
        if ((data[0] & MODE_MASK) == MODE_MASK)
            return false;
        model->registers[reg] = data[0];
        if (data[0] & MODE_MASK)
        {
            model->registers[STATUS] = MEASURING;
            model->ready_at_us = model->now_us + MEASUREMENT_US;
        }
        return true;
    default:
        return false;
    }
}

uint64_t bme280_model_time_us(void *context)
{
    bme280_model_t *model = context;
    model->now_us += CLOCK_STEP_US;
    update(model);
    return model->now_us;
}

void bme280_model_log(void *context, const char *message)
{
    bme280_model_t *model = context;
    snprintf(model->last_message, sizeof model->last_message, "%s", message);
}
