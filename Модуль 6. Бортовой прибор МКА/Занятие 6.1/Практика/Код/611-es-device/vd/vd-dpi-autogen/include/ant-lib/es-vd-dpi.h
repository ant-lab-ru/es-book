// clang-format off

/* DO NOT CHANGE THIS FILE!
 * This is autogen file that describes ES-VD virtual device interface
 */

#pragma once

#include <stdint.h>

#include "ant-lib/dpi-rc.h"

//==============================================================================
// Contract
//==============================================================================

/* Folded from what this description declares, by the rules of PSIG 1. */
#define ES_VD_DPI_PSIG 0x3cbb82d1u

//==============================================================================
// EsVdDpi definition
//==============================================================================

class EsVdDpi
{
public:
    /** температура, °C (BME280) */
    virtual int temperature_c_get(float* value);

    /** давление, Па (BME280) */
    virtual int pressure_pa_get(float* value);

    /** относительная влажность, % (BME280) */
    virtual int humidity_pct_get(float* value);

    /** BME280 отвечает, измерения достоверны */
    virtual int sensor_valid_get(bool* value);

    /** период мигания светодиода, мс, 50..5000; телекоманда СБК */
    virtual int led_period_ms_get(uint16_t* value);
    virtual int led_period_ms_set(const uint16_t* value);

    /** принято телекоманд с включения */
    virtual int tc_count_get(uint32_t* value);
};

// clang-format on
